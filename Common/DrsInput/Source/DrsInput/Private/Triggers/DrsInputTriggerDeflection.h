// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.
#pragma once
#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "DrsInput/DrsInputSettings.h"
#include "DrsInput/MotionController/DrsMotionControllerKeys.h"
#include "EnhancedPlayerInput.h"
#include "InputTriggers.h"
#include "Misc/DataValidation.h"

#include "DrsInputTriggerDeflection.generated.h"

class UEnhancedPlayerInput;

// Allowed thumbstick directions as flags.
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EDrsDeflectionDirections : uint8
{
	None = 0 UMETA(Hidden),
	Up = (1 << 0),
	Down = (1 << 1),
	Left = (1 << 2),
	Right = (1 << 3),
	UpLeft = (1 << 4),
	UpRight = (1 << 5),
	DownLeft = (1 << 6),
	DownRight = (1 << 7),
};
ENUM_CLASS_FLAGS(EDrsDeflectionDirections)

/**
 * Input trigger that requires a controller's thumbstick to have been deflected in some specific direction (or directions).
 * This includes checking of the *initial* deflection direction, in order to capture deliberate deflection inputs, rather
 * than false positives that may occur when rotating the thumbstick from one quadrant to another. (The threshold defining
 * what is considered a deflection is defined in the DrsInput project settings.)
 * 
 * Deflection triggers are intended to be used in combination with other triggers in order to craft more sophisticated
 * input behaviour. In order for this to work reliably, you may need to choose the actuation threshold carefully on the
 * other triggers. In this role, one-shot Hold triggers can sometimes be more reliable than Pressed triggers (being
 * more resistant to input race conditions).
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Deflection", NotInputConfigurable = "true"))
class UDrsInputTriggerDeflection : public UInputTrigger
{
	GENERATED_BODY()

	UDrsInputTriggerDeflection()
	{
		ActuationThreshold = 0.0f;
	}

protected:
	
	// Specifies which thumbstick needs to be deflected to satisfy this trigger.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger Settings", meta = (DisplayThumbnail = "false"))
	EDrsHand Hand = EDrsHand::Left;
	
	// Allowed direction(s) for the thumbstick deflection.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger Settings", meta = (Bitmask, BitmaskEnum = "/Script/DrsInput.EDrsDeflectionDirections", DisplayThumbnail = "false"))
	int32 AllowedDeflectionDirections = static_cast<int32>(EDrsDeflectionDirections::Up);

	// Specifies whether the initial deflection direction (i.e. the direction when the thumbstick first crossed the
	// deflection threshold) must satisfy the direction requirements. Without this criterion, the trigger condition could
	// be satisfied by rotating an already-deflected thumbstick into the target direction.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger Settings", meta = (DisplayThumbnail = "false"))
	bool bCheckInitialDeflectionDirection = true;

	// Specifies whether the current deflection direction must satisfy the direction requirements.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger Settings", meta = (DisplayThumbnail = "false"))
	bool bCheckCurrentDeflectionDirection = true;
	
	// Tolerated angular deviation from the allowed directions.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger Settings", meta = (DisplayThumbnail = "false", Units = "deg", ClampMin = 0, ClampMax = 90))
	float AllowedAngle = 45.0f;

	// By default, 'Allowed Angle' applies symmetrically either side of the allowed direction. The
	// 'Allowed Angle Shift' property allows asymmetric angle ranges to be constructed. (Positive shift value rotates the
	// angle range clockwise and negative, anti-clockwise.)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger Settings", meta = (DisplayThumbnail = "false", Units = "deg", ClampMin = -45, ClampMax = 45))
	float AllowedAngleShift = 0.0f;

	virtual ETriggerEventsSupported GetSupportedTriggerEvents() const override
	{
		return ETriggerEventsSupported::Instant;
	}
	
	virtual ETriggerType GetTriggerType_Implementation() const override
	{
		return ETriggerType::Implicit;
	}
	
	virtual ETriggerState UpdateState_Implementation(const UEnhancedPlayerInput* playerInput, FInputActionValue modifiedValue, float deltaTime) override
	{
		UpdateDeflection(playerInput);
		return IsDeflectionValid() ? ETriggerState::Triggered : ETriggerState::None;
	}
	
	// The engine replaces trigger instances when it rebuilds the control mappings (for example whenever any context is
	// added or removed), and only carries over the base class state. Without this, the initial deflection direction of a
	// stick that is already deflected would be captured again from its current direction.
	virtual void ReceiveTriggerReinstanced_Implementation(const UInputTrigger* oldTrigger) override
	{
		Super::ReceiveTriggerReinstanced_Implementation(oldTrigger);
		if (const UDrsInputTriggerDeflection* old = Cast<const UDrsInputTriggerDeflection>(oldTrigger))
		{
			InitialDeflectionDirection = old->InitialDeflectionDirection;
			CurrentDeflectionDirection = old->CurrentDeflectionDirection;
		}
	}

	virtual FString GetDebugState() const override
	{
		return IsActuated(LastValue) ? (IsDeflectionValid() ? FString("Deflection:Valid") : FString("Deflection:Invalid" )) : FString();
	}
	
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& context) const override
	{
		EDataValidationResult result = Super::IsDataValid(context);

		if (AllowedDeflectionDirections == static_cast<int32>(EDrsDeflectionDirections::None))
		{
			context.AddError(INVTEXT("Deflection trigger: No allowed directions specified."));
			result = EDataValidationResult::Invalid;
		}

		if (!bCheckInitialDeflectionDirection && !bCheckCurrentDeflectionDirection)
		{
			context.AddError(INVTEXT("Deflection trigger: Either initial or current deflection direction checks must be enabled."));
			result = EDataValidationResult::Invalid;
		}

		if (FMath::Abs(AllowedAngleShift) >= AllowedAngle)
		{
			context.AddError(INVTEXT("Deflection trigger: AllowedAngleShift must not exceed the range defined by AllowedAngle."));
			result = EDataValidationResult::Invalid;
		}

		if (AllowedAngle + FMath::Abs(AllowedAngleShift) > 90.0f)
		{
			context.AddError(INVTEXT("Deflection trigger: AllowedAngle plus the size of AllowedAngleShift must not exceed 90 degrees, or the range is cut off at the neighbouring direction."));
			result = EDataValidationResult::Invalid;
		}
		
		return result;
	}

	// The allowed-angle cosines are cached, so drop them when a setting changes.
	virtual void PostEditChangeProperty(FPropertyChangedEvent& propertyChangedEvent) override
	{
		Super::PostEditChangeProperty(propertyChangedEvent);
		AllowedClockwiseCosine.Reset();
		AllowedAntiClockwiseCosine.Reset();
	}
#endif

private:

	// Tracks the thumbstick's deflection using the device-agnostic 2D thumbstick key. That key holds the input as
	// forwarded (and possibly filtered) by the motion controller input component, so this trigger responds to exactly
	// what the rest of the game sees. Triggers are evaluated every frame, even while their own action is idle.
	void UpdateDeflection(const UEnhancedPlayerInput* playerInput)
	{
		const FKey thumbstickKey = Drs::Input::GetMotionControllerKeysForHand(Hand).Thumbstick2D.InputKey;
		const FVector rawValue = playerInput ? playerInput->GetRawVectorKeyValue(thumbstickKey) : FVector::ZeroVector;
		const FVector2D thumbstickValue(rawValue.X, rawValue.Y);

		const float deflectionThreshold = UDrsInputSettings::Get().ThumbstickDeflectionThreshold;
		if (thumbstickValue.SizeSquared() <= FMath::Square(deflectionThreshold))
		{
			CurrentDeflectionDirection.Reset();
			InitialDeflectionDirection.Reset();

			return;
		}

		CurrentDeflectionDirection = thumbstickValue.GetSafeNormal();
		if (!InitialDeflectionDirection.IsSet())
		{
			InitialDeflectionDirection = CurrentDeflectionDirection;
		}
	}

	// Direction of the thumbstick when it first crossed the deflection threshold, and its direction now. Unset while
	// the thumbstick is not deflected.
	TOptional<FVector2D> InitialDeflectionDirection;
	TOptional<FVector2D> CurrentDeflectionDirection;

	bool IsDeflectionValid() const
	{
		bool checkCurrentDeflectionDirection = bCheckCurrentDeflectionDirection;
		
		if (bCheckInitialDeflectionDirection)
		{
			const TOptional<FVector2D>& deflection = InitialDeflectionDirection;
			if (!deflection.IsSet())
			{
				// If initial deflection direction has not been recorded yet, then use current direction as a temporary
				// substitute. This should help the deflection trigger activate at the same time as accompanying triggers.
				// This is particularly important for continuous triggers such as 'Pulse'.
				checkCurrentDeflectionDirection = true;
			}
			else if (!IsDeflectionValid(deflection.GetValue()))
			{
				return false;
			}
		}

		if (checkCurrentDeflectionDirection)
		{
			const TOptional<FVector2D>& deflection = CurrentDeflectionDirection;
			if (!(deflection.IsSet() && IsDeflectionValid(deflection.GetValue())))
			{
				return false;
			}
		}
		
		return true;
	}
	
	bool IsDeflectionValid(const FVector2D& deflectionDirection) const
	{
		// Identify which direction(s) the thumbstick is/was deflected in. We could do this by comparing rotation angles,
		// but this long-winded quadrant-based method is more efficient (8 comparisons and no trigonometric functions,
		// except one-off calls with cached results.)
		static const FVector2D upRightDiagonal = FVector2D(1.0, 1.0).GetSafeNormal();
		static const FVector2D upLeftDiagonal = FVector2D(-1.0, 1.0).GetSafeNormal();
		const float upRightDiagonalProjection = deflectionDirection | upRightDiagonal;
		const float upLeftDiagonalProjection = deflectionDirection | upLeftDiagonal;
		const float allowedClockwiseAngleCosine = GetAllowedAngleClockwiseCosine();
		const float allowedAntiClockwiseAngleCosine = GetAllowedAngleAntiClockwiseCosine();

		int32 deflectionDirectionFlags = 0;
		
		if (deflectionDirection.Y >= 0.f)
		{
			if (deflectionDirection.X >= 0.f)
			{
				if (deflectionDirection.Y >= allowedClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::Up);
				}

				if (deflectionDirection.X >= allowedAntiClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::Right);
				}
			}
			else
			{
				if (deflectionDirection.Y >= allowedAntiClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::Up);
				}

				if (-deflectionDirection.X >= allowedClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::Left);
				}
			}
		}
		else
		{
			if (deflectionDirection.X >= 0.f)
			{
				if (-deflectionDirection.Y >= allowedAntiClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::Down);
				}

				if (deflectionDirection.X >= allowedClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::Right);
				}
			}
			else
			{
				if (-deflectionDirection.Y >= allowedClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::Down);
				}

				if (-deflectionDirection.X >= allowedAntiClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::Left);
				}
			}
		}

		if (upRightDiagonalProjection >= 0.f)
		{
			if (upLeftDiagonalProjection >= 0.f)
			{
				if (upRightDiagonalProjection >= allowedAntiClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::UpRight);
				}

				if (upLeftDiagonalProjection >= allowedClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::UpLeft);
				}
			}
			else
			{
				if (upRightDiagonalProjection >= allowedClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::UpRight);
				}

				if (-upLeftDiagonalProjection >= allowedAntiClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::DownRight);
				}
			}
		}
		else
		{
			if (upLeftDiagonalProjection >= 0.f)
			{
				if (-upRightDiagonalProjection >= allowedClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::DownLeft);
				}

				if (upLeftDiagonalProjection >= allowedAntiClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::UpLeft);
				}
			}
			else
			{
				if (-upRightDiagonalProjection >= allowedAntiClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::DownLeft);
				}

				if (-upLeftDiagonalProjection >= allowedClockwiseAngleCosine)
				{
					deflectionDirectionFlags |= static_cast<int32>(EDrsDeflectionDirections::DownRight);
				}
			}
		}
		
		// Compare deflection directions against the allowed.
		return ((deflectionDirectionFlags & AllowedDeflectionDirections) != 0);
	}
	
	float GetAllowedAngleClockwiseCosine() const
	{
		if (!AllowedClockwiseCosine.IsSet())
		{
			if (AllowedAngleShift != 0.f)
			{
				const float clampedShift = FMath::Clamp(AllowedAngleShift, -AllowedAngle, AllowedAngle);
				const float cosine = FMath::Cos(FMath::DegreesToRadians(AllowedAngle + clampedShift));
				AllowedClockwiseCosine = cosine;
			}
			else
			{
				const float cosine = FMath::Cos(FMath::DegreesToRadians(AllowedAngle));
				AllowedClockwiseCosine = cosine;
				AllowedAntiClockwiseCosine = cosine;
			}
		}
		
		return AllowedClockwiseCosine.GetValue();
	}

	float GetAllowedAngleAntiClockwiseCosine() const
	{
		if (!AllowedAntiClockwiseCosine.IsSet())
		{
			if (AllowedAngleShift != 0.f)
			{
				const float clampedShift = FMath::Clamp(AllowedAngleShift, -AllowedAngle, AllowedAngle);
				const float cosine = FMath::Cos(FMath::DegreesToRadians(AllowedAngle - clampedShift));
				AllowedAntiClockwiseCosine = cosine;
			}
			else
			{
				const float cosine = FMath::Cos(FMath::DegreesToRadians(AllowedAngle));
				AllowedClockwiseCosine = cosine;
				AllowedAntiClockwiseCosine = cosine;
			}
		}
		
		return AllowedAntiClockwiseCosine.GetValue();
	}
	
	mutable TOptional<float> AllowedClockwiseCosine;
	mutable TOptional<float> AllowedAntiClockwiseCosine;
};
