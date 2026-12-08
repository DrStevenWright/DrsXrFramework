// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "DrsXrGameTestTypes.generated.h"

class UDrsHandMeshComponent;

/** Records a hand mesh's hidden events, for the hand mesh vote tests. */
UCLASS()
class UDrsXrGameTestHiddenListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleHandHiddenChanged(UDrsHandMeshComponent* handMesh, bool isHidden)
	{
		Events.Add(isHidden);
	}

	/** Each event's hidden state, in order. */
	TArray<bool> Events;
};
