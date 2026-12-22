// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SkeletalMeshComponent.h"
#include "DrsBase/DrsHand.h"
#include "DrsBase/Patterns/DrsBadge.h"
#include "DrsBase/Patterns/DrsVotableState.h"
#include "DrsBase/Patterns/DrsVoteSystem.h"
#include "DrsXrGame/Config/DrsTrackedHandConfig.h"
#include "DrsXrGame/Hand/DrsHandJoint.h"
#include "DrsXrGame/Hand/DrsTrackedHandPose.h"
#include "DrsXrPlatform/Controller/DrsXrControllerType.h"

#include "DrsHandMeshComponent.generated.h"

class AController;
class APawn;
class UAnimSequence;
class UDrsCullingMeshComponent;
class UDrsHandJointLookup;
class UDrsXrManagerComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USkeletalMesh;
class UStaticMesh;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDrsHandColourChanged, class UDrsHandMeshComponent*, handMesh, FName, reason, bool, isFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDrsHandHiddenChanged, class UDrsHandMeshComponent*, handMesh, bool, isHidden);

namespace Drs::XrGame
{
	// A component below a hand mesh with this tag is hidden and shown along with the hand.
	const FName HideWithHandTag(TEXT("MatchHandHiddenState"));
}

namespace Drs::XrGame::HandHideReason
{
	const FName Untracked(TEXT("DRS: Untracked")); // The hand's motion controller isn't tracked.
	const FName Idle(TEXT("DRS: Idle"));           // The user is idle (e.g. headset removed or system menu open).
}


/**
 * A custom mesh component for representing the user's hands.
 * 
 * Includes support for:
 * - Motion controlled hands
 * - Tracked hands
 * - Colour changes
 * - Cross-concern visibility handling
 * - Translucency and fading
 * - Divergence from and blend-back to motion controller
 * 
 * Requirements:
 * - Must be attached to a Motion Controller Component.
 * - Must be assigned to a specific hand via SetHand.
 * - Owning pawn must also have an XR Manager Component.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsHandMeshComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UDrsHandMeshComponent();

	/** Assigns this mesh to a specific hand during setup (e.g. owning pawn's constructor). The hand can't change once play has begun. */
	void SetHand(EDrsHand hand);

	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	EDrsHand GetHand() const { return Hand; }

	//------------------------------------------------------------------------------------------------------------------
	// Hand joints
	//------------------------------------------------------------------------------------------------------------------
	
	/** The bone or socket names of this mesh's joints. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	UDrsHandJointLookup* GetJointLookup() const { return JointLookup; }

	/** A joint's transform in world space. A joint the mesh lacks falls back to its parent joint. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	FTransform GetJointTransform(EDrsHandJoint joint) const;

	/** A joint's transform relative to its parent joint, or to the component itself for the root joint. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	FTransform GetLocalJointTransform(EDrsHandJoint joint) const;

	/** A joint's transform relative to the component in the mesh's reference pose, so unaffected by animation. */
	FTransform GetRestJointTransform(EDrsHandJoint joint) const;

	/** A joint's bone or socket name on this mesh, or None. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	FName GetJointName(EDrsHandJoint joint) const;

	//------------------------------------------------------------------------------------------------------------------
	// Tracked hands
	//------------------------------------------------------------------------------------------------------------------
	
	/** Sets how the tracked hand is sized and smoothed. The XR manager sets it from the device's tracked-hand config. */
	void SetTrackedHandConfig(const FDrsTrackedHandConfig& config) { TrackedHandConfig = config; }
	const FDrsTrackedHandConfig& GetTrackedHandConfig() const { return TrackedHandConfig; }

	/** The tracked hand's pose on this mesh, worked out each tick, or null without one (with a controller, or before tracking). */
	const Drs::XrGame::TrackedHand::FPose* GetTrackedPose() const { return bHasTrackedPose ? &TrackedPose : nullptr; }

	/** The tracked hand's thickness scale against the mesh at rest, from the last tracked pose, or 1 without one. */
	float GetTrackedThicknessScale() const { return TrackedThicknessScale; }

	//------------------------------------------------------------------------------------------------------------------
	// Controller mode
	//------------------------------------------------------------------------------------------------------------------

	/** Sets whether a physical controller or a tracked hand drives the hand, and moves to that mode's transform. The XR manager sets it. */
	void SetControllerMode(Drs::TBadge<UDrsXrManagerComponent>, EDrsXrControllerMode mode);

	/** Whether the hand is in tracked-hand mode rather than following a physical controller. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	bool IsHandTracking() const { return bIsHandTracking; }
	
	/** Sets the hand's transform relative to its motion controller, for each controller mode. */
	void SetModeRelativeTransforms(const FTransform& controllerTransform, const FTransform& trackedHandTransform);

	/** Sets the hand's transform relative to a physical controller. */
	void SetControllerRelativeTransform(const FTransform& controllerTransform);

	/** The hand's transform relative to a physical controller. */
	const FTransform& GetControllerRelativeTransform() const { return ControllerRelativeTransform; }

	/** The hand's transform relative to its motion controller in the current mode, when nothing has moved it. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	const FTransform& GetDefaultRelativeTransform() const { return bIsHandTracking ? TrackedHandRelativeTransform : ControllerRelativeTransform; }

	//------------------------------------------------------------------------------------------------------------------
	// Controller posing
	//------------------------------------------------------------------------------------------------------------------

	/**
	 * Holds a fixed pose instead of the one the controller's inputs give, such as while holding an object. It blends in
	 * and out over about 0.1 s. Only with a controller: a tracked hand ignores it, and a controller mode change clears
	 * it. The pose must be for this hand's skeleton; one for another skeleton is ignored, with a warning.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	void SetFixedPose(UAnimSequence* pose);

	/** Goes back to the pose the controller's inputs give. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	void ClearFixedPose() { FixedPose = nullptr; }

	/** The fixed pose the hand holds, if any. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	UAnimSequence* GetFixedPose() const { return FixedPose; }

	//------------------------------------------------------------------------------------------------------------------
	// Hiding
	//------------------------------------------------------------------------------------------------------------------

	/**
	 * Hides or shows the hand for a specified reason. The hand stays hidden until all specified reasons have been withdrawn.
	 * Hidden hands also have their collision disabled. Any child component tagged with "MatchHandHiddenState" will automatically
	 * toggle its hidden state alongside the hand mesh.
	 * @param fadeTime: The length of the fade transition (0.0 for instant transitions, a negative value uses DefaultFadeTime).
	 * @param replicate: Optionally replicates the hide call to other clients.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand", meta = (AdvancedDisplay = "fadeTime,replicate"))
	void HideHand(bool hide, FName reason, float fadeTime = -1.0f, bool replicate = false);

	/** Whether any reason hides the hand. It may still be fading out. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	bool IsHandHidden() const { return HiddenState.IsVoted(); }

	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	bool IsHandHiddenForReason(FName reason) const { return HiddenState.WasVoteCast(reason); }

	/** How long the hand takes to fade out or in when it is hidden or shown, unless the code says otherwise. */
	float GetDefaultFadeTime() const { return DefaultFadeTime; }

	/** The reasons the hand is hidden, for debug output. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand|Debug")
	FString GetHandHiddenString() const { return HiddenState.GetVotesString(); }

	/** Broadcast when the hand becomes hidden or shown, as the votes change: a hidden hand may still be fading out. */
	UPROPERTY(BlueprintAssignable, Category = "DRS|Hand")
	FDrsHandHiddenChanged OnHandHiddenChanged;

	//------------------------------------------------------------------------------------------------------------------
	// Translucency
	//------------------------------------------------------------------------------------------------------------------

	/**
	 * Asks for the hand to be translucent or opaque, for a reason. When several reasons ask, the newest reason wins, and
	 * when it is withdrawn the next newest takes over; with none, the hand follows the device's hand translucency mode
	 * (Drs.XrGame.HandTranslucencyMode): translucent with TranslucentByDefault, otherwise opaque. A translucent hand
	 * shows TranslucentMaterial instead of its own material, and each has its own default colour. To switch, the hand
	 * fades out, swaps material and fades back in: a fade-out under way finishes first, a fade-in turns round, and
	 * otherwise it fades over DefaultFadeTime. A hidden hand just swaps. Safe to call at any time, including before play
	 * begins and while the hand is hidden or fading.
	 * @param replicate: Optionally replicates the translucency change to other clients.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand", meta = (AdvancedDisplay = "replicate"))
	void SetHandTranslucent(bool translucent, FName reason, bool replicate = false);

	/**
	 * Withdraws a reason's translucency vote. With replicate, the call is also made on the other machines' copies of this
	 * hand (see the XR manager).
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand", meta = (AdvancedDisplay = "replicate"))
	void UnsetHandTranslucent(FName reason, bool replicate = false);

	/**
	 * Whether the hand is translucent: the newest reason asks for it (or, with none, the hand translucency mode is
	 * TranslucentByDefault), the hand has a TranslucentMaterial, and the mode isn't OpaqueOnly. It may still be fading
	 * out of its other material.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	bool IsHandTranslucent() const;

	/** The reason whose vote decides the hand's translucency, or None when the hand translucency mode does. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	FName GetReasonForCurrentHandTranslucency() const { return TranslucentVotes.GetMostRecentVoteId(NAME_None); }

	/** The reasons asking for translucency or opacity, oldest first, for debug output. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand|Debug")
	FString GetHandTranslucentString() const;

	//------------------------------------------------------------------------------------------------------------------
	// Collision
	//------------------------------------------------------------------------------------------------------------------

	/**
	 * Sets the collision the hand has while it is shown. A hidden hand has none, and gets this back when it is shown
	 * again. Neither has a hand of a pawn that the local player doesn't control. The hand's bodies come from its mesh's
	 * physics asset and follow the posed bones.
	 */
	virtual void SetCollisionEnabled(ECollisionEnabled::Type newType) override;

	/** Whether the hand collides while it is shown: not on a pawn that the local player doesn't control. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	bool IsHandCollisionEnabled() const;

	/**
	 * Shows or hides the collision view: the hand's collision shapes, drawn with CollisionViewMaterial as they are now,
	 * at their current size and following the posed bones. It draws only shapes that collide, so a hidden hand shows
	 * none. It is independent of the mesh's own visibility, and works in shipping builds (it doesn't use debug drawing).
	 * It isn't replicated.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	void SetShowCollision(bool show);

	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	bool IsShowingCollision() const { return bShowCollision; }

	//------------------------------------------------------------------------------------------------------------------
	// Transform control
	//------------------------------------------------------------------------------------------------------------------

	/**
	 * Takes control of the hand's transform for a reason, such as holding it against a surface. While any reason has
	 * control, nothing else moves the hand relative to its controller, so the code that has control can.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	void RequestControlOfHandTransform(FName reason);

	/**
	 * Gives back control of the hand's transform. Once no reason has control, the hand returns to its controller over
	 * returnTime seconds, or over DefaultReturnTime if it is negative.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand", meta = (AdvancedDisplay = "returnTime"))
	void ReleaseControlOfHandTransform(FName reason, float returnTime = -1.0f);

	/** Whether code controls the hand's transform, or the hand is still returning to its controller. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	bool IsHandTransformOverridden() const { return ControlState.IsVoted() || ReturnTimeRemaining > 0.0f; }

	/** Where the hand would be in the world if nothing had moved it from its controller. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	FTransform GetDefaultWorldTransform() const;

	/** How far the hand has been moved from its default transform, relative to that transform. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	FTransform GetLocalErrorTransform() const;

	/** How far the hand has been moved from its default transform, in world space. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	FTransform GetWorldErrorTransform() const;

	//------------------------------------------------------------------------------------------------------------------
	// Colour
	//------------------------------------------------------------------------------------------------------------------

	/**
	 * Asks for the hand to be a colour, for a reason. When several reasons ask for colours, the newest reason's colour
	 * wins, and when it is withdrawn the next newest takes over. duration is how long the change takes, in seconds.
	 * @param replicate: Optionally replicates the colour change to other clients.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand", meta = (AdvancedDisplay = "duration,replicate"))
	void SetHandColour(const FLinearColor& colour, FName reason, float duration = 0.0f, bool replicate = false);

	/**
	 * Withdraws a reason's colour. duration is how long the change to the next colour takes, if this colour was showing.
	 * With replicate, the call is also made on the other machines' copies of this hand (see the XR manager).
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand", meta = (AdvancedDisplay = "duration,replicate"))
	void UnsetHandColour(FName reason, float duration = 0.0f, bool replicate = false);

	/** The reason whose colour the hand shows, or None for the default colour. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Hand")
	FName GetReasonForCurrentHandColour() const { return ColourVotes.GetMostRecentVoteId(NAME_None); }

	/** The hands' default tint: a skin tone for opaque hands, or a stylised blue for translucent ones. */
	static FLinearColor GetDefaultHandColour(bool isTranslucent);

	/** Broadcast when the hand starts changing colour, and again when it finishes. An instant change broadcasts once, as finished. */
	UPROPERTY(BlueprintAssignable, Category = "DRS|Hand")
	FDrsHandColourChanged OnHandColourChanged;

	virtual void OnRegister() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& context) const override;
#endif
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;
	virtual void CollectPSOPrecacheData(const FPSOPrecacheParams& basePrecachePSOParams, FMaterialInterfacePSOPrecacheParamsList& outParams) override;
	virtual void SetSkeletalMesh(USkeletalMesh* newMesh, bool reinitPose = true) override;
	virtual void FinalizeBoneTransform() override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand")
	EDrsHand Hand = EDrsHand::Left;

	/** Hide the mesh while the parent motion controller has no tracking. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand")
	bool bHideWhenUntracked = true;

	/**
	 * A move longer than this in one update teleports the hand's physics bodies instead of moving them with velocity, so
	 * a jump (when tracking starts or returns, or the pawn teleports) doesn't fling the objects in its path.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxHandPhysicsStep = 30.0f;

	/** How long the hand takes to return to its controller when code releases control of it, unless the code says otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand", meta = (ClampMin = "0.0", Units = "s"))
	float DefaultReturnTime = 0.25f;

	/** How long the hand takes to fade out or in when it is hidden or shown, unless the code says otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand", meta = (ClampMin = "0.0", Units = "s"))
	float DefaultFadeTime = 0.2f;

	virtual void OnUpdateTransform(EUpdateTransformFlags updateTransformFlags, ETeleportType teleport = ETeleportType::None) override;
	virtual void OnCreatePhysicsState() override;

	/** The bone or socket names of this mesh's joints. Change it along with the mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand")
	TObjectPtr<UDrsHandJointLookup> JointLookup;

	/**
	 * Multiplies a tracked hand's width and depth, leaving its lengths alone. The tracked joints give only lengths, so
	 * the width follows the finger length at the mesh's own proportions; this corrects a mesh that is plumper or slimmer
	 * than typical hands. Change it along with the mesh.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float TrackedHandThickness = 1.0f;

	/**
	 * The material shown instead of the mesh's own while the hand is translucent (see SetHandTranslucent). Like the
	 * mesh's own, it needs "Color" and "Fade" parameters.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand")
	TObjectPtr<UMaterialInterface> TranslucentMaterial;

	/** The material of the collision view's shapes (see SetShowCollision). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand")
	TObjectPtr<UMaterialInterface> CollisionViewMaterial;

	/** The hand's transform relative to its motion controller while a physical controller drives it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand")
	FTransform ControllerRelativeTransform = FTransform::Identity;

	/** The hand's transform relative to its motion controller while the hand is tracked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand")
	FTransform TrackedHandRelativeTransform = FTransform::Identity;

private:
	struct FColourTransition
	{
		FLinearColor FromColour;
		FLinearColor ToColour;
		float Duration = 0.0f;
		float Alpha = 0.0f;
	};

	void SetUpMaterials();
	void SetUpTranslucentMaterial();
	void LogIfTranslucencyUnavailable() const;
	void SwitchMaterial();
	void UpdateMaterial();
	bool IsMaterialSwapPending() const;
	UMaterialInstanceDynamic* GetActiveMaterialInstance() const;
	void DrawDebugJoints() const;
	void UpdateHiding();
	float GetFadeTarget() const;
	void UpdateFade(float deltaTime);
	void ApplyFade(float fade);
	void SetMeshHidden(bool hidden);
	void UpdateCullingMeshHidden();
	void UpdateCollision();
	void UpdateIsRemote();

	UFUNCTION()
	void HandlePawnControllerChanged(APawn* pawn, AController* oldController, AController* newController);

	void UpdateBodyScale(float deltaTime);
	void SetUpCollisionView();
	UInstancedStaticMeshComponent* CreateCollisionViewPart(const TCHAR* suffix, UStaticMesh* mesh);
	void UpdateCollisionView();
	void UpdateTrackedPose(float deltaTime);
	void UpdateRestShape();
	void WarnAboutScaledBodies() const;
	void UpdateReturn(float deltaTime);
	void UpdateColourTransition(float deltaTime);
	void ChangeColour(const FLinearColor& colour, float duration);
	void ApplyColour(const FLinearColor& colour);
	FLinearColor GetAppliedColour() const;
	UDrsXrManagerComponent* GetReplicationManager();

	// The XR manager that relays replication via RPCs.
	TWeakObjectPtr<UDrsXrManagerComponent> ReplicationManager;

	// Translucency: the culling mesh, and an instance of each material, made at BeginPlay and swapped into slot 0. The
	// translucent ones aren't made with the OpaqueOnly hand translucency mode.
	UPROPERTY(Transient)
	TObjectPtr<UDrsCullingMeshComponent> CullingMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> OpaqueMaterialInstance;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TranslucentMaterialInstance;

	// The default result follows the hand translucency mode (see OnRegister).
	Drs::TVoteSystemMostRecent<FName, bool> TranslucentVotes{ false };

	// Whether slot 0 holds the translucent instance. It lags IsHandTranslucent while the hand fades out to swap.
	bool bShowsTranslucentMaterial = false;

	bool bIsHandTracking = false;
	FDrsTrackedHandConfig TrackedHandConfig;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> FixedPose;

	// The collision the hand has while shown: what was set in the Details panel, or by SetCollisionEnabled.
	TOptional<ECollisionEnabled::Type> ShownCollision;

	// Whether the hand belongs to a pawn that the local player doesn't control, so it has no collision. Set in play.
	bool bIsRemote = false;

	// Where the hand was at its last transform update, to spot jumps. Unset until the first update.
	TOptional<FVector> LastUpdateLocation;

	// Tracked posing: the bones that follow tracked joints (rebuilt when the mesh or joint lookup changes), the smoothing
	// state, and the last pose, kept while the hand loses tracking (when it is hidden anyway).
	Drs::XrGame::TrackedHand::FRestShape RestShape;
	TWeakObjectPtr<const USkeletalMesh> RestShapeMesh;
	TWeakObjectPtr<const UDrsHandJointLookup> RestShapeJointLookup;
	Drs::XrGame::TrackedHand::FBlendState BlendState;
	Drs::XrGame::TrackedHand::FPose TrackedPose;
	bool bHasTrackedPose = false;
	float TrackedThicknessScale = 1.0f;

	// The scale the physics bodies were last resized to (see UpdateBodyScale), and how long the hand's size has differed.
	TOptional<float> AppliedBodyScale;
	float BodyScaleChangeTime = 0.0f;

	// The collision view: whether it is shown, and its shapes, made the first time it is shown. A capsule is a cylinder
	// and two spheres.
	bool bShowCollision = false;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CollisionViewCylinderMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CollisionViewSphereMesh;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> CollisionViewCylinders;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> CollisionViewSpheres;

	Drs::TVotableState<FName> HiddenState;

	// The fade applied to the material (1 shown, 0 gone), where it is heading, and how fast (per second).
	float Fade = 1.0f;
	float FadeTarget = 1.0f;
	float FadeRate = 0.0f;

	// Transform control, and the timed return to the controller once it is released.
	Drs::TVotableState<FName> ControlState;
	FTransform ReturnStartTransform;
	float ReturnDuration = 0.0f;
	float ReturnTimeRemaining = 0.0f;

	Drs::TVoteSystemMostRecent<FName, FLinearColor> ColourVotes{ GetDefaultHandColour(false) };
	TOptional<FColourTransition> ColourTransition;
	FLinearColor AppliedColour = GetDefaultHandColour(false);
};
