// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SceneComponent.h"
#include "DrsBase/DrsHand.h"
#include "DrsBase/Patterns/DrsVotableState.h"
#include "Engine/EngineTypes.h"

#include "DrsLaserPointerComponent.generated.h"

class UDrsHandMeshComponent;
class UDrsXrManagerComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;


/**
 * Shape of the laser pointer beam.
 */
UENUM(BlueprintType)
enum class EDrsLaserBeamShape : uint8
{
	// A flat strip, rotated to face the viewer.
	Strip,

	// A tube, constructed from a supplied cylinder mesh.
	Cylinder
};


/**
 * Shape of the laser pointer cursor.
 */
UENUM(BlueprintType)
enum class EDrsLaserDotShape : uint8
{
	// A flat disc aligned with the surface.
	Disc,

	// A sphere centred on the hit point.
	Sphere
};


/**
 * 
 * Component representing a laser pointer, with which the user can interact with their surroundings from a distance.
 * This includes a beam, traced along the forward direction of the DRS Aim Pose component to which the laser is attached,
 * up to the first hit against the environment. A cursor shape indicates the location of the hit.
 * 
 * Prerequisites: The DRS Laser Pointer component must be attached to an appropriate DRS Aim Pose component.
 * Prerequisites: The DRS Laser Pointer component's owning pawn class must include a DRS XR Manager component.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsLaserPointerComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDrsLaserPointerComponent();

	// ## Engine overrides ##
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

	//------------------------------------------------------------------------------------------------------------------
	// Accessors
	//------------------------------------------------------------------------------------------------------------------
	
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	EDrsHand GetHand() const { return Hand; }
	void SetHand(EDrsHand hand); // Configuration only.

	/** Asks to show the laser for a reason, or withdraws that request. Without a request to show it, the laser is off. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	void SetLaserShown(bool show, FName reason);

	/** Asks to hide the laser for a reason, or withdraws that request. Any request to hide it wins over requests to show it. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	void SetLaserHidden(bool hide, FName reason);

	/** Flips the request to show the laser for a reason. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	void ToggleLaserShown(FName reason) { SetLaserShown(!IsLaserShownFor(reason), reason); }

	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	bool IsLaserShownFor(FName reason) const { return ShowVotes.WasVoteCast(reason); }

	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	bool IsLaserHiddenFor(FName reason) const { return HideVotes.WasVoteCast(reason); }

	/** Whether the votes show the laser: at least one reason shows it and none hides it. Its hand mesh being hidden is one.
	 * It may still be fading in or out. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	bool IsLaserVisible() const { return ShowVotes.IsVoted() && !HideVotes.IsVoted(); }

	/** Whether the laser hit something this frame. It still traces while it fades out. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	bool HasHit() const { return bHasHit; }

	/** What the laser hit this frame, valid while HasHit is true. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	const FHitResult& GetHit() const { return Hit; }

protected:
	//------------------------------------------------------------------------------------------------------------------
	// Properties
	//------------------------------------------------------------------------------------------------------------------
	
	/** The hand this laser pointer is attached to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser")
	EDrsHand Hand = EDrsHand::Left;

	/** How far the laser reaches from its start without a hit, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser", meta = (ClampMin = "1.0", Units = "cm"))
	float MaxLength = 1000.0f;

	/** How far ahead of its aim the laser starts, in cm, so that it starts clear of the hand. The trace starts there too, so
	 * nothing nearer is hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser", meta = (ClampMin = "0.0", Units = "cm"))
	float StartOffset = 8.0f;

	/** How long the laser takes to fade in or out when the votes show or hide it, through the material's "Fade" parameter,
	 * which multiplies its opacity. When its hand mesh hides or shows it, it fades with the hand, over the hand mesh's
	 * default fade time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser", meta = (ClampMin = "0.0", Units = "s"))
	float FadeTime = 0.5f;

	/** The channel the laser traces on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	/** The beam's shape. It can change during play. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	EDrsLaserBeamShape BeamShape = EDrsLaserBeamShape::Strip;

	/** The strip beam's mesh (see the class comment for its layout). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	TObjectPtr<UStaticMesh> StripMesh;

	/** The cylinder beam's mesh (see the class comment for its layout). Its number of sides sets how round the beam is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	TObjectPtr<UStaticMesh> CylinderMesh;

	/** The dot's shape. It can change during play. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	EDrsLaserDotShape DotShape = EDrsLaserDotShape::Sphere;

	/** The disc dot's mesh (see the class comment for its layout). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	TObjectPtr<UStaticMesh> DiscDotMesh;

	/** The sphere dot's mesh, 100 units across, centred on its pivot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	TObjectPtr<UStaticMesh> SphereDotMesh;

	/** The material of the beam and the dot (see the class comment for its parameters). Without one the laser isn't drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	TObjectPtr<UMaterialInterface> Material;

	/** The colour of the beam and the dot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	FLinearColor Colour = FLinearColor(0.0f, 0.8f, 1.0f);

	/** The beam's thickness, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "0.01", Units = "cm"))
	float BeamThickness = 0.3f;

	/** The hit dot's diameter, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "0.01", Units = "cm"))
	float DotSize = 1.5f;

	/** How far the beam fades in from its start, in cm, so that it doesn't start abruptly. 0 for no fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "0.0", Units = "cm"))
	float FadeInLength = 5.0f;

	/** The clear gap between the beam's end and the dot's edge when the laser hits something, in cm at close range. It
	 * widens with the dot (see 'Constant Screen Width'), so it looks the same at any distance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "0.0", Units = "cm"))
	float EndGap = 1.5f;

	/** How far the beam fades out before its end when the laser hits something, in cm at close range, widening like the
	 * gap. 0 for no fade. Without a hit the beam ends at 'Max Length' unfaded. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "0.0", Units = "cm"))
	float FadeOutLength = 3.0f;

	/** Whether the beam has a bright core and a dark edge, so it shows against light and dark backgrounds. The dot is one
	 * flat colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	bool bCoreAndEdge = true;

	/** The beam's dark edge's width on screen, in pixels, so it stays the same at any distance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "0.0", EditCondition = "bCoreAndEdge"))
	float EdgeWidth = 2.0f;

	/** How far the sphere dot fades out where it meets the surface hit, as a fraction of its diameter, so that it doesn't
	 * cut into the surface with a hard edge. 0 for no fade. The disc lies on the surface, so it doesn't fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DotIntersectionFade = 0.25f;

	/** Whether the beam widens with distance from the viewer, so that it keeps its on-screen width instead of thinning to a
	 * flickering line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	bool bConstantScreenWidth = true;

	/** The distance from the viewer's head, in cm, beyond which each point of the beam widens in proportion to its distance,
	 * keeping the on-screen width the beam has at this distance. Nearer points keep the beam's thickness. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "1.0", Units = "cm", EditCondition = "bConstantScreenWidth"))
	float WidenBeyondDistance = 50.0f;

	/** The most the beam and the dot widen to keep their on-screen width, as a multiple of their size. Beyond that they thin
	 * again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance", meta = (ClampMin = "1.0", EditCondition = "bConstantScreenWidth"))
	float MaxWidthScale = 8.0f;

	/** The beam's and the dot's translucent sort priority. Above the translucent hands' (0), so the laser draws after them
	 * and, where a hand is in front, dims itself instead of being drawn over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser|Appearance")
	int32 TranslucentSortPriority = 1;

private:
	//------------------------------------------------------------------------------------------------------------------
	// Internal
	//------------------------------------------------------------------------------------------------------------------
	
	UStaticMeshComponent* CreatePart(const TCHAR* name, UMaterialInstanceDynamic* materialInstance);
	UStaticMesh* GetBeamMesh() const;
	UStaticMesh* GetDotMesh() const;
	float GetWidthScaleAt(const FVector& location) const;
	FVector GetViewOrigin() const;
	void UpdateLaser();
	void UpdateAppearance();
	void UpdatePartsHidden();
	void OnVisibilityVotesChanged(float fadeTime);
	void UpdateFade(float deltaTime);

	UFUNCTION()
	void OnHandHiddenChanged(UDrsHandMeshComponent* handMesh, bool isHidden);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Dot;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeamMaterialInstance;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DotMaterialInstance;

	TWeakObjectPtr<const UDrsXrManagerComponent> XrManager;

	Drs::TVotableState<FName> ShowVotes;
	Drs::TVotableState<FName> HideVotes;
	FHitResult Hit;
	bool bHasHit = false;

	// How far faded in the laser is, from 0 (not drawn) to 1, and the time its current fade takes.
	float Fade = 0.0f;
	float CurrentFadeTime = 0.0f;
};
