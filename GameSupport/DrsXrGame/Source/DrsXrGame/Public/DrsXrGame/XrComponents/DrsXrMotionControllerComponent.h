// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "DrsBase/Patterns/DrsBadge.h"
#include "DrsXrPlatform/Controller/DrsXrControllerType.h"
#include "MotionControllerComponent.h"

#include "DrsXrMotionControllerComponent.generated.h"

class UDrsXrManagerComponent;

/**
 * Custom version of MotionControllerComponent which automatically configures its motion source for physical controller
 * mode vs tracked hand mode. Also holds the controller in place while the application is out of XR focus, to prevent
 * glitches from unreliable tracking data.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsXrMotionControllerComponent : public UMotionControllerComponent
{
	GENERATED_BODY()

public:
	UDrsXrMotionControllerComponent();
	
	/** Assigns this motion controller to a specific hand during setup (e.g. owning pawn's constructor). The hand can't change once play has begun. */
	void SetHand(EDrsHand hand);

	UFUNCTION(BlueprintCallable, Category = "DRS|Motion Controller")
	EDrsHand GetHand() const { return Hand; }

	/** Sets whether a physical controller or a tracked hand drives this component. Only the XR manager sets it. */
	void SetControllerMode(Drs::TBadge<UDrsXrManagerComponent>, EDrsXrControllerMode mode);
	
	UFUNCTION(BlueprintCallable, Category = "DRS|Motion Controller")
	EDrsXrControllerMode GetControllerMode() const { return ControllerMode; }

	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

protected:
	virtual void OnRegister() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Motion Controller")
	EDrsHand Hand = EDrsHand::Left;

private:
	bool IsHandTracking() const { return ControllerMode == EDrsXrControllerMode::TrackedHand; }
	void UpdateMotionSource();
	void UpdateFocus();
	void UpdateTrackingStatus();
	void DrawDebug() const;

	EDrsXrControllerMode ControllerMode = EDrsXrControllerMode::PhysicalController;

	// The relative transform from the last frame with XR focus, held while focus is lost.
	TOptional<FTransform> LastFocusedRelativeTransform;
	bool bIsFrozen = false;
};
