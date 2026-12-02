// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsPlaceholderLaserComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsPlaceholderLaserComponent)

namespace
{
	const FName LaserColourParameterName(TEXT("Color"));

	// The engine's basic shapes are 100 cm across. The cylinder's axis is Z, so a pitch of -90 turns it onto X.
	constexpr float LaserBasicShapeSize = 100.0f;
	const FQuat LaserCylinderToForward = FRotator(-90.0f, 0.0f, 0.0f).Quaternion();
}

UDrsPlaceholderLaserComponent::UDrsPlaceholderLaserComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	// With the aim components, which it also waits for (see BeginPlay).
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> beamMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> dotMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> material(TEXT("/DrsXrGame/Laser/M_DrsPlaceholderLaser.M_DrsPlaceholderLaser"));
	BeamMesh = beamMesh.Object;
	DotMesh = dotMesh.Object;
	Material = material.Object;
}

void UDrsPlaceholderLaserComponent::BeginPlay()
{
	Super::BeginPlay();

	if (IsNetMode(NM_DedicatedServer))
	{
		SetComponentTickEnabled(false);
		return;
	}

	// Follow the aim pose of the same frame.
	if (USceneComponent* parent = GetAttachParent())
	{
		AddTickPrerequisiteComponent(parent);
	}

	if (Material)
	{
		MaterialInstance = UMaterialInstanceDynamic::Create(Material, this);
		MaterialInstance->SetVectorParameterValue(LaserColourParameterName, Colour);
	}

	Beam = CreatePart(TEXT("Beam"), BeamMesh);
	Dot = CreatePart(TEXT("Dot"), DotMesh);
	Dot->SetWorldScale3D(FVector(DotSize / LaserBasicShapeSize));
	UpdatePartsHidden();
}

void UDrsPlaceholderLaserComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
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

UStaticMeshComponent* UDrsPlaceholderLaserComponent::CreatePart(const TCHAR* name, UStaticMesh* mesh)
{
	// Named after this component, so that two lasers on one actor don't clash.
	const FName partName = MakeUniqueObjectName(GetOwner(), UStaticMeshComponent::StaticClass(), *FString::Printf(TEXT("%s_%s"), *GetName(), name));
	UStaticMeshComponent* part = NewObject<UStaticMeshComponent>(GetOwner(), partName, RF_Transient);
	part->SetStaticMesh(mesh);
	part->SetMaterial(0, MaterialInstance);
	part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	part->SetGenerateOverlapEvents(false);
	part->SetCanEverAffectNavigation(false);
	part->SetCastShadow(false);
	part->bReceivesDecals = false;
	part->SetupAttachment(this);
	part->RegisterComponent();

	// A part made while the parent is hidden starts hidden too. After that, visibility propagates from the parent.
	part->SetVisibility(IsVisible());
	return part;
}

void UDrsPlaceholderLaserComponent::SetLaserShown(bool show, FName reason)
{
	if (ShowVotes.SetVoteCast(reason, show))
	{
		UpdatePartsHidden();
	}
}

void UDrsPlaceholderLaserComponent::SetLaserHidden(bool hide, FName reason)
{
	if (HideVotes.SetVoteCast(reason, hide))
	{
		UpdatePartsHidden();
	}
}

void UDrsPlaceholderLaserComponent::UpdatePartsHidden()
{
	if (Beam)
	{
		Beam->SetHiddenInGame(!IsLaserVisible());
	}

	if (Dot)
	{
		Dot->SetHiddenInGame(!IsLaserVisible() || !bHasHit);
	}
}

void UDrsPlaceholderLaserComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	if (IsLaserVisible() && IsVisible())
	{
		UpdateLaser();
	}
	else
	{
		bHasHit = false;
	}

	UpdatePartsHidden();
}

void UDrsPlaceholderLaserComponent::UpdateLaser()
{
	UWorld* world = GetWorld();
	if (!world || !Beam || !Dot)
	{
		return;
	}

	const FVector start = GetComponentLocation();
	const FVector direction = GetForwardVector();
	const FCollisionQueryParams params(SCENE_QUERY_STAT(DrsPlaceholderLaser), false, GetOwner());
	bHasHit = world->LineTraceSingleByChannel(Hit, start, start + direction * MaxLength, TraceChannel, params);
	const float length = bHasHit ? Hit.Distance : MaxLength;

	// World transforms, so the beam keeps its size whatever the parents' scale.
	const float thicknessScale = BeamThickness / LaserBasicShapeSize;
	Beam->SetWorldTransform(FTransform(GetComponentQuat() * LaserCylinderToForward, start + direction * (length * 0.5f),
		FVector(thicknessScale, thicknessScale, length / LaserBasicShapeSize)));

	if (bHasHit)
	{
		Dot->SetWorldLocation(Hit.ImpactPoint);
	}
}
