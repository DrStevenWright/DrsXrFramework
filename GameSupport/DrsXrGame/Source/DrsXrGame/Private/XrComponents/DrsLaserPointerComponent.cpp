// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/XrComponents/DrsLaserPointerComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrsBase/DrsLog.h"
#include "DrsXrGame/DrsXrGame.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsLaserPointerComponent)

namespace
{
	namespace LaserParameter
	{
		const FName Colour(TEXT("Color"));
		const FName Fade(TEXT("Fade"));
		const FName BeamLength(TEXT("BeamLength"));
		const FName FadeInLength(TEXT("FadeInLength"));
		const FName FadeOutLength(TEXT("FadeOutLength"));
		const FName Profile(TEXT("Profile"));
		const FName CoreAndEdge(TEXT("CoreAndEdge"));
		const FName EdgeWidth(TEXT("EdgeWidth"));
		const FName DepthFadeDistance(TEXT("DepthFadeDistance"));
		const FName ConstantScreenWidth(TEXT("ConstantScreenWidth"));
		const FName WidenBeyondDistance(TEXT("WidenBeyondDistance"));
		const FName MaxWidthScale(TEXT("MaxWidthScale"));
		const FName ViewOffset(TEXT("ViewOffset"));
	}

	namespace LaserHideReason
	{
		const FName HandHidden(TEXT("DRS:HandHidden"));
	}

	// The beam and dot meshes are 100 units long and across.
	constexpr float LaserMeshSize = 100.0f;

	namespace LaserProfile
	{
		// The material's "Profile": how far across a part each pixel is.
		constexpr float ViewAngle = 0.0f;
		constexpr float Strip = 1.0f;
		constexpr float Disc = 2.0f;
	}

	// How far the disc dot sits off the surface, in cm per metre from the viewer (but at least this), so it doesn't flicker
	// into it: the depth buffer is coarser further away.
	constexpr float LaserDiscLiftPerMetre = 0.1f;
}

UDrsLaserPointerComponent::UDrsLaserPointerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	// With the aim components, which it also waits for (see BeginPlay).
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UDrsLaserPointerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (IsNetMode(NM_DedicatedServer))
	{
		SetComponentTickEnabled(false);
		return;
	}

	if (!Material)
	{
		DRS_LOG(LogDrsXrGame, Warning, "UDrsLaserPointerComponent: %s on %s has no Material, therefore the laser isn't drawn.",
			*GetName(), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
		return;
	}

	for (const TPair<const TCHAR*, UStaticMesh*>& mesh : { TPair<const TCHAR*, UStaticMesh*>(TEXT("StripMesh"), StripMesh),
		TPair<const TCHAR*, UStaticMesh*>(TEXT("CylinderMesh"), CylinderMesh), TPair<const TCHAR*, UStaticMesh*>(TEXT("DiscDotMesh"), DiscDotMesh),
		TPair<const TCHAR*, UStaticMesh*>(TEXT("SphereDotMesh"), SphereDotMesh) })
	{
		if (!mesh.Value)
		{
			DRS_LOG(LogDrsXrGame, Warning, "UDrsLaserPointerComponent: %s on %s has no %s, therefore that part isn't drawn.",
				*GetName(), *GetNameSafe(GetOwner()), mesh.Key);
		}
	}

	// Follow the aim pose of the same frame.
	if (USceneComponent* parent = GetAttachParent())
	{
		AddTickPrerequisiteComponent(parent);
	}

	// Hide with the hand mesh, taking its current state too.
	XrManager = UDrsXrManagerComponent::FindXrManager(this);
	if (UDrsHandMeshComponent* handMesh = XrManager.IsValid() ? XrManager->GetHandMesh(Hand) : nullptr)
	{
		handMesh->OnHandHiddenChanged.AddDynamic(this, &UDrsLaserPointerComponent::OnHandHiddenChanged);
		SetLaserHidden(handMesh->IsHandHidden(), LaserHideReason::HandHidden);
	}

	// One instance each, since only the beam fades in and widens.
	BeamMaterialInstance = UMaterialInstanceDynamic::Create(Material, this);
	DotMaterialInstance = UMaterialInstanceDynamic::Create(Material, this);

	Beam = CreatePart(TEXT("Beam"), BeamMaterialInstance);
	Dot = CreatePart(TEXT("Dot"), DotMaterialInstance);

	// Starts as the votes say, without a fade.
	Fade = IsLaserVisible() ? 1.0f : 0.0f;
	UpdateAppearance();
	if (Fade > 0.0f)
	{
		UpdateLaser();
	}

	UpdatePartsHidden();
}

void UDrsLaserPointerComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	if (UDrsHandMeshComponent* handMesh = XrManager.IsValid() ? XrManager->GetHandMesh(Hand) : nullptr)
	{
		handMesh->OnHandHiddenChanged.RemoveDynamic(this, &UDrsLaserPointerComponent::OnHandHiddenChanged);
	}

	XrManager = nullptr;
	for (UStaticMeshComponent* part : { Beam.Get(), Dot.Get() })
	{
		if (part)
		{
			part->DestroyComponent();
		}
	}

	Beam = nullptr;
	Dot = nullptr;
	Super::EndPlay(endPlayReason);
}

void UDrsLaserPointerComponent::OnHandHiddenChanged(UDrsHandMeshComponent* handMesh, bool isHidden)
{
	// Fades with the hand.
	if (HideVotes.SetVoteCast(LaserHideReason::HandHidden, isHidden))
	{
		OnVisibilityVotesChanged(handMesh ? handMesh->GetDefaultFadeTime() : FadeTime);
	}
}

void UDrsLaserPointerComponent::SetHand(EDrsHand hand)
{
	if (HasBegunPlay())
	{
		DRS_LOG(LogDrsXrGame, Error, "UDrsLaserPointerComponent: Hand cannot be changed after BeginPlay.");
		return;
	}

	Hand = hand;
}

UStaticMeshComponent* UDrsLaserPointerComponent::CreatePart(const TCHAR* name, UMaterialInstanceDynamic* materialInstance)
{
	// Named after this component, so that two lasers on one actor don't clash.
	const FName partName = MakeUniqueObjectName(GetOwner(), UStaticMeshComponent::StaticClass(), *FString::Printf(TEXT("%s_%s"), *GetName(), name));
	UStaticMeshComponent* part = NewObject<UStaticMeshComponent>(GetOwner(), partName, RF_Transient);
	part->SetMaterial(0, materialInstance);
	part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	part->SetGenerateOverlapEvents(false);
	part->SetCanEverAffectNavigation(false);
	part->SetCastShadow(false);
	part->bReceivesDecals = false;
	part->SetupAttachment(this);
	part->RegisterComponent();
	return part;
}

UStaticMesh* UDrsLaserPointerComponent::GetBeamMesh() const
{
	return BeamShape == EDrsLaserBeamShape::Strip ? StripMesh : CylinderMesh;
}

UStaticMesh* UDrsLaserPointerComponent::GetDotMesh() const
{
	return DotShape == EDrsLaserDotShape::Disc ? DiscDotMesh : SphereDotMesh;
}

float UDrsLaserPointerComponent::GetWidthScaleAt(const FVector& location) const
{
	// As the material widens the beam, so the dot keeps its size against the beam's end.
	if (!bConstantScreenWidth)
	{
		return 1.0f;
	}

	const float distance = FVector::Dist(GetViewOrigin(), location);
	return FMath::Clamp(distance / FMath::Max(WidenBeyondDistance, 1.0f), 1.0f, FMath::Max(MaxWidthScale, 1.0f));
}

FVector UDrsLaserPointerComponent::GetViewOrigin() const
{
	// The head rather than each eye, so that both eyes see the same strip and width.
	if (const UCameraComponent* camera = XrManager.IsValid() ? XrManager->GetCamera() : nullptr)
	{
		return camera->GetComponentLocation();
	}

	return GetComponentLocation();
}

void UDrsLaserPointerComponent::SetLaserShown(bool show, FName reason)
{
	if (ShowVotes.SetVoteCast(reason, show))
	{
		OnVisibilityVotesChanged(FadeTime);
	}
}

void UDrsLaserPointerComponent::SetLaserHidden(bool hide, FName reason)
{
	if (HideVotes.SetVoteCast(reason, hide))
	{
		OnVisibilityVotesChanged(FadeTime);
	}
}

void UDrsLaserPointerComponent::OnVisibilityVotesChanged(float fadeTime)
{
	// The fade itself happens as the laser ticks.
	CurrentFadeTime = FMath::Max(fadeTime, 0.0f);
	UpdatePartsHidden();
}

void UDrsLaserPointerComponent::UpdateFade(float deltaTime)
{
	const float target = IsLaserVisible() ? 1.0f : 0.0f;
	Fade = CurrentFadeTime > 0.0f ? FMath::FInterpConstantTo(Fade, target, deltaTime, 1.0f / CurrentFadeTime) : target;

	for (UMaterialInstanceDynamic* materialInstance : { BeamMaterialInstance.Get(), DotMaterialInstance.Get() })
	{
		if (materialInstance)
		{
			materialInstance->SetScalarParameterValue(LaserParameter::Fade, Fade);
		}
	}
}

void UDrsLaserPointerComponent::UpdatePartsHidden()
{
	// Drawn until it has faded out.
	const bool drawn = Fade > 0.0f;
	if (Beam)
	{
		Beam->SetHiddenInGame(!drawn);
	}

	if (Dot)
	{
		Dot->SetHiddenInGame(!drawn || !bHasHit);
	}
}

void UDrsLaserPointerComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	UpdateFade(deltaTime);
	if (Fade > 0.0f)
	{
		// Every frame, so the appearance can be tuned during play, and while fading out, so the laser keeps following.
		UpdateAppearance();
		UpdateLaser();
	}
	else
	{
		bHasHit = false;
	}

	UpdatePartsHidden();
}

void UDrsLaserPointerComponent::UpdateAppearance()
{
	if (!Beam || !Dot || !BeamMaterialInstance || !DotMaterialInstance)
	{
		return;
	}

	UStaticMesh* beamMesh = GetBeamMesh();
	if (Beam->GetStaticMesh() != beamMesh)
	{
		Beam->SetStaticMesh(beamMesh);
	}

	UStaticMesh* dotMesh = GetDotMesh();
	if (Dot->GetStaticMesh() != dotMesh)
	{
		Dot->SetStaticMesh(dotMesh);
	}

	// After the translucent hands, since the material dims itself where one is in front.
	Beam->SetTranslucentSortPriority(TranslucentSortPriority);
	Dot->SetTranslucentSortPriority(TranslucentSortPriority);

	// Widening moves the beam's vertices beyond its mesh's bounds.
	const float maxWidthScale = bConstantScreenWidth ? FMath::Max(MaxWidthScale, 1.0f) : 1.0f;
	if (Beam->BoundsScale != maxWidthScale)
	{
		Beam->SetBoundsScale(maxWidthScale);
	}

	BeamMaterialInstance->SetVectorParameterValue(LaserParameter::Colour, Colour);
	BeamMaterialInstance->SetScalarParameterValue(LaserParameter::FadeInLength, FMath::Max(FadeInLength, 0.0f));
	BeamMaterialInstance->SetScalarParameterValue(LaserParameter::Profile, BeamShape == EDrsLaserBeamShape::Strip ? LaserProfile::Strip : LaserProfile::ViewAngle);
	BeamMaterialInstance->SetScalarParameterValue(LaserParameter::CoreAndEdge, bCoreAndEdge ? 1.0f : 0.0f);
	BeamMaterialInstance->SetScalarParameterValue(LaserParameter::EdgeWidth, FMath::Max(EdgeWidth, 0.0f));
	BeamMaterialInstance->SetScalarParameterValue(LaserParameter::DepthFadeDistance, 0.0f);
	BeamMaterialInstance->SetScalarParameterValue(LaserParameter::ConstantScreenWidth, bConstantScreenWidth ? 1.0f : 0.0f);
	BeamMaterialInstance->SetScalarParameterValue(LaserParameter::WidenBeyondDistance, FMath::Max(WidenBeyondDistance, 1.0f));
	BeamMaterialInstance->SetScalarParameterValue(LaserParameter::MaxWidthScale, maxWidthScale);

	// The dot is one flat colour, with no fades; the laser scales it and sets its depth fade (see UpdateLaser).
	DotMaterialInstance->SetVectorParameterValue(LaserParameter::Colour, Colour);
	DotMaterialInstance->SetScalarParameterValue(LaserParameter::FadeInLength, 0.0f);
	DotMaterialInstance->SetScalarParameterValue(LaserParameter::FadeOutLength, 0.0f);
	DotMaterialInstance->SetScalarParameterValue(LaserParameter::Profile, DotShape == EDrsLaserDotShape::Disc ? LaserProfile::Disc : LaserProfile::ViewAngle);
	DotMaterialInstance->SetScalarParameterValue(LaserParameter::CoreAndEdge, 0.0f);
	DotMaterialInstance->SetScalarParameterValue(LaserParameter::EdgeWidth, FMath::Max(EdgeWidth, 0.0f));
	DotMaterialInstance->SetScalarParameterValue(LaserParameter::ConstantScreenWidth, 0.0f);
}

void UDrsLaserPointerComponent::UpdateLaser()
{
	UWorld* world = GetWorld();
	if (!world || !Beam || !Dot)
	{
		return;
	}

	const FVector direction = GetForwardVector();
	const FVector start = GetComponentLocation() + direction * FMath::Max(StartOffset, 0.0f);
	// Against the meshes' triangles, so that the hit is on what is drawn: simple collision can be far off it, such as a
	// convex hull filling a ring's hole.
	const FCollisionQueryParams params(SCENE_QUERY_STAT(DrsLaserPointer), true, GetOwner());
	bHasHit = world->LineTraceSingleByChannel(Hit, start, start + direction * MaxLength, TraceChannel, params);
	// With a hit, the beam stops short of the dot, by its radius and the gap, both widened as the dot is.
	const float hitWidthScale = bHasHit ? GetWidthScaleAt(Hit.ImpactPoint) : 1.0f;
	const float length = bHasHit
		? FMath::Max(Hit.Distance - (DotSize * 0.5f + FMath::Max(EndGap, 0.0f)) * hitWidthScale, 0.01f)
		: MaxLength;

	// World transforms, so the beam keeps its size whatever the parents' scale. The beam's pivot is its start.
	const float thicknessScale = BeamThickness / LaserMeshSize;
	Beam->SetWorldTransform(FTransform(GetComponentQuat(), start, FVector(length / LaserMeshSize, thicknessScale, thicknessScale)));

	if (BeamMaterialInstance)
	{
		BeamMaterialInstance->SetScalarParameterValue(LaserParameter::BeamLength, length);
		BeamMaterialInstance->SetScalarParameterValue(LaserParameter::FadeOutLength, bHasHit ? FMath::Max(FadeOutLength, 0.0f) * hitWidthScale : 0.0f);
		// Relative to the start, so the material needs no large world coordinates.
		BeamMaterialInstance->SetVectorParameterValue(LaserParameter::ViewOffset, GetViewOrigin() - start);
	}

	if (bHasHit)
	{
		// Widened as the beam is at the hit. The disc lies on the surface, facing out of it.
		const float dotSize = DotSize * hitWidthScale;
		const float dotScale = dotSize / LaserMeshSize;
		if (DotShape == EDrsLaserDotShape::Disc)
		{
			const FVector normal = Hit.ImpactNormal;
			const float lift = LaserDiscLiftPerMetre * FMath::Max(FVector::Dist(GetViewOrigin(), Hit.ImpactPoint) / 100.0f, 1.0f);
			Dot->SetWorldTransform(FTransform(normal.ToOrientationQuat(), Hit.ImpactPoint + normal * lift, FVector(dotScale)));
		}
		else
		{
			Dot->SetWorldTransform(FTransform(FQuat::Identity, Hit.ImpactPoint, FVector(dotScale)));
		}

		if (DotMaterialInstance)
		{
			const float fade = DotShape == EDrsLaserDotShape::Sphere ? FMath::Clamp(DotIntersectionFade, 0.0f, 1.0f) * dotSize : 0.0f;
			DotMaterialInstance->SetScalarParameterValue(LaserParameter::DepthFadeDistance, fade);
		}
	}
}
