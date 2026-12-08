// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"
#include "DrsBase/DrsHand.h"
#include "DrsInput/MotionController/DrsMotionControllerKeys.h"
#include "DrsInput/MotionController/DrsMotionControllerSensorMode.h"

#include "DrsMotionControllerInputComponent.generated.h"

class APlayerController;
class UDrsEnhancedInputComponent;
class UDrsInputMappingContext;
struct FInputActionValue;

/**
 * Forwards one hand's motion controller input as device-agnostic input keys (see FMotionControllerHandKeys).
 *
 * A global input mapping context binds every supported device's physical inputs to input actions with the matching action
 * IDs. This component binds to those actions and re-issues them as simulated key events on the player controller, so that
 * all other input mapping contexts only ever need to reference the device-agnostic keys.
 *
 * It also makes the touch sensors more reliable as a feature.
 * - While a controller has no working trigger sensor, pressing the trigger counts as touching it.
 * - While a controller has no working thumb sensor, pressing or moving the thumbstick counts as touching it, and the
 *   emulated touch comes to an end when the thumb moves to one of the other buttons.
 * - while a face button sensor is not working, pressing the button counts as touching it.
 * - A sensor that reports even once is trusted, until it seems stuck.
 *
 * Platform-specific behaviour such as controller capabilities, hand tracking or emulated inputs belongs in a higher
 * layer, which tells this component about the controller through its setters (SetTrackedHand and the sensor modes).
 */
UCLASS(BlueprintType, ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSINPUT_API UDrsMotionControllerInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDrsMotionControllerInputComponent();

	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;
	
	//---------------------------------------------
	// Input bindings
	//---------------------------------------------
	
	bool AreInputBindingsAdded() const { return bInputBindingsAdded; }
	void AddInputBindings(UDrsEnhancedInputComponent* inputComponent, const UDrsInputMappingContext* context);
	void RemoveInputBindings(UDrsEnhancedInputComponent* inputComponent);
	void HandleInput(const Drs::Input::FMotionInputKey& key, bool isActive, float value);
	
	//---------------------------------------------
	// Accessors
	//---------------------------------------------
	
	/** Assigns this mesh to a specific hand during setup (e.g. owning pawn's constructor). The hand can't change once play has begun. */
	void SetHand(EDrsHand hand);

	UFUNCTION(BlueprintCallable, Category = "DRS|Input")
	EDrsHand GetHand() const { return Hand; }

	/** Sets whether a tracked hand drives this hand. A tracked hand has no touch sensors, so no touches are made up for it. */
	void SetTrackedHand(bool isTrackedHand);
	
	//---------------------------------------------
	// Sensors
	//---------------------------------------------
	
	/**
	 * Specifies whether the trigger touch sensor is known to exist or not exist, or else should be autodetected from
	 * input events. Touch events from an unsupported sensor are ignored, and are instead simulated from movement of the
	 * trigger button. Until the controller sends a real touch event, the finger is assumed to rest on the trigger.
	 */
	void SetTriggerSensorMode(EDrsMotionControllerSensorMode mode);

	/**
	 * Specifies whether the thumbstick touch sensor is known to exist or not exist, or else should be autodetected from
	 * input events. Touch events from an unsupported sensor are ignored, and are instead simulated from other thumbstick
	 * inputs. Until the controller sends a real touch event, the thumb is assumed to rest on the thumbstick.
	 */
	void SetThumbSensorMode(EDrsMotionControllerSensorMode mode);

	/**
	 * Specifies whether the face buttons touch sensors are known to exist or not exist, or else should be autodetected
	 * from input events. Touch events from an unsupported sensor are ignored, and are instead simulated from movement
	 * of the face buttons.
	 */
	void SetButtonSensorMode(EDrsMotionControllerSensorMode mode);

	/** Whether the controller's trigger has trusted sensor input. */
	bool HasTriggerSensor() const { return bHasTriggerSensor; }

	/** Whether the controller's thumbstick has trusted sensor input. */
	bool HasThumbSensor() const { return bHasThumbSensor; }

	/** Whether the controller's face buttons have trusted sensor input. */
	bool HasButtonSensor() const { return bHasButtonSensor; }
	
	//---------------------------------------------
	// Input state
	//---------------------------------------------
	
	/** The grip axis, from 0 (released) to 1 (fully squeezed). */
	UFUNCTION(BlueprintCallable, Category = "DRS|Input")
	float GetGripAxis() const { return GripAxisValue; }

	/** The trigger axis, from 0 (released) to 1 (fully pressed). */
	UFUNCTION(BlueprintCallable, Category = "DRS|Input")
	float GetTriggerAxis() const { return TriggerAxisValue; }
	
	/** Whether the trigger is touched (either forwarded from the sensor or simulated based on other inputs). */
	UFUNCTION(BlueprintCallable, Category = "DRS|Input")
	bool IsTriggerTouched() const { return bIsTriggerTouched; }

	/** Whether the thumbstick is touched (either forwarded from the sensor or simulated based on other inputs). */
	UFUNCTION(BlueprintCallable, Category = "DRS|Input")
	bool IsThumbTouched() const { return bIsThumbTouched; }

	/** Whether face button 1 (such as A or X) is touched (either forwarded from the sensor or simulated based on other inputs). */
	UFUNCTION(BlueprintCallable, Category = "DRS|Input")
	bool IsButton1Touched() const { return bIsButtonTouched[0]; }

	/** Whether face button 2 (such as B or Y) is touched (either forwarded from the sensor or simulated based on other inputs). */
	UFUNCTION(BlueprintCallable, Category = "DRS|Input")
	bool IsButton2Touched() const { return bIsButtonTouched[1]; }

	/** Whether the menu button is pressed. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Input")
	bool IsMenuPressed() const { return bIsMenuPressed; }
	
protected:
	
	//---------------------------------------------
	// Key forwarding
	//---------------------------------------------
	
	APlayerController* GetPlayerController() const;
	
	/** Forwards a press, or an analogue update, on the key. */
	void ForwardKeyPressed(const Drs::Input::FMotionInputKey& key, float value);

	/** Forwards a release on the key, if the key is currently being forwarded as pressed. */
	void ForwardKeyReleased(const Drs::Input::FMotionInputKey& key);
	
	/** Releases every key that is currently being forwarded as pressed. */
	void ReleaseAllForwardedKeys();

private:

	//---------------------------------------------
	// Input bindings
	//---------------------------------------------
	
	void BindButton(UDrsEnhancedInputComponent* inputComponent, const UDrsInputMappingContext* context, const Drs::Input::FMotionInputKey& key);
	void BindAxis(UDrsEnhancedInputComponent* inputComponent, const UDrsInputMappingContext* context, const Drs::Input::FMotionInputKey& key);
	void OnButtonStarted(const Drs::Input::FMotionInputKey* key);
	void OnInputEnded(const Drs::Input::FMotionInputKey* key);
	void OnAxisTriggered(const FInputActionValue& value, const Drs::Input::FMotionInputKey* key);
	void RebuildMappingsForAssumedTouch();
	
	//---------------------------------------------
	// Sensors
	//---------------------------------------------
	
	void HandleTriggerTouch(bool isTouched);
	void HandleThumbTouch(bool isTouched);
	void HandleButtonTouch(int32 buttonIndex, bool isTouched);
	void SetTriggerTouched(bool isTouched);
	void SetThumbTouched(bool isTouched);
	void SetButtonTouched(int32 buttonIndex, bool isTouched);

	//---------------------------------------------
	// Sensors - thumbstick
	//---------------------------------------------
	void OnThumbLeftThumbstick();
	void SimulateThumbTouch(bool isTouched);
	void CheckThumbSensor();
	void ConfirmThumbSensorFault();
	float GetThumbstickIdleTime() const;
	double GetTime() const;
	
	// Hand this component forwards input for.
	UPROPERTY(EditAnywhere, BlueprintGetter = GetHand, Category = "DRS|Input")
	EDrsHand Hand = EDrsHand::Left;
	
	bool bInputBindingsAdded = false;
	bool bIsTrackedHand = false;

	// Keys that are currently being forwarded as pressed.
	TSet<FKey> ForwardedKeys;
	
	//---------------------------------------------
	// Sensors
	//---------------------------------------------
	
	EDrsMotionControllerSensorMode TriggerSensorMode = EDrsMotionControllerSensorMode::Detect;
	EDrsMotionControllerSensorMode ThumbSensorMode = EDrsMotionControllerSensorMode::Detect;
	EDrsMotionControllerSensorMode ButtonSensorMode = EDrsMotionControllerSensorMode::Detect;
	
	// Touch state, and whether each sensor is trusted. 
	bool bIsTriggerTouched = false;
	bool bIsThumbTouched = false;
	bool bIsButtonTouched[2] = { false, false }; // Index 0 is button 1, 1 is button 2.
	bool bHasTriggerSensor = false;
	bool bHasThumbSensor = false;
	bool bHasButtonSensor = false;

	// The trigger sensor sometimes reports a lift while the trigger is still pressed, so that lift waits for the release.
	bool bIsTriggerLiftPending = false;
	bool bIsTriggerDown = false;
	float TriggerAxisValue = 0.0f;
	float GripAxisValue = 0.0f;
	bool bIsMenuPressed = false;

	// Thumbstick deflection, for how long the thumbstick has been at rest.
	FVector2D ThumbstickValue = FVector2D::ZeroVector;
	double ThumbstickActiveTime = -1.0e9;

	// Used to confirm a suspected stuck thumb sensor (negative while not suspected).
	double ThumbSensorCheckTime = -1.0;
};
