// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "InputAction.h"

#include "DrsInputAction.generated.h"

/** Custom class for input actions used by DRS. */
UCLASS(BlueprintType)
class DRSINPUT_API UDrsInputAction : public UInputAction
{
	GENERATED_BODY()

public:

	UDrsInputAction()
	{
		ActionDescription = FText::AsCultureInvariant(ActionDescription);
	}
	
	FName GetActionID() const { return ActionID; }

	EDrsHandMask GetHands() const { return Hands; }

protected:

	// Custom ID to allow DRS code to reference input action assets without needing to expose them as properties and
	// without being coupled to a specific asset name. For an action that supplies a device-agnostic motion controller key,
	// this must be the key's name (e.g. "Left_Trigger_Press").
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "DRS|Input")
	FName ActionID = NAME_None;

	// Optionally tag the hand(s) that this action is associated with. 'None' means that the action is not hand-specific.
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "DRS|Input")
	EDrsHandMask Hands = EDrsHandMask::None;
};
