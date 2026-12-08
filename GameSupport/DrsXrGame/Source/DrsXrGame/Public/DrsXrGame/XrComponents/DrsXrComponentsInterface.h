// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "UObject/Interface.h"

#include "DrsXrComponentsInterface.generated.h"

class UCameraComponent;
class UDrsAimPoseComponent;
class UDrsBodyComponent;
class UDrsHandMeshComponent;
class UDrsMotionControllerInputComponent;
class UDrsXrMotionControllerComponent;
class USceneComponent;

namespace Drs::XrGame
{
	/** What validating XR components found wrong, as the names of the components. */
	struct FXrComponentsErrors
	{
		TArray<FString> Missing;
		TArray<FString> BadAttachment; // Reports the expected attachment.
		TArray<FString> BadHand;

		bool IsEmpty() const { return Missing.IsEmpty() && BadHand.IsEmpty() && BadAttachment.IsEmpty(); }
	};
}


/** A pawn's XR components for an individual hand. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsXrHandComponents
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<UDrsXrMotionControllerComponent> MotionController;

	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<UDrsHandMeshComponent> HandMesh;
	
	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<UDrsAimPoseComponent> PointerAim;
	
	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<USceneComponent> Palm;
	
	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<USceneComponent> Wrist;
	
	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<USceneComponent> Fingertip;
	
	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<UDrsMotionControllerInputComponent> MotionInput;
	
	bool Validate(EDrsHand hand, const USceneComponent* trackingOrigin, Drs::XrGame::FXrComponentsErrors& outErrors) const;
};


/** A pawn's XR components. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsXrComponents
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<USceneComponent> TrackingOrigin;
	
	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	TObjectPtr<UDrsBodyComponent> Body;

	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	FDrsXrHandComponents Left;

	UPROPERTY(BlueprintReadWrite, Category = "DRS|XR Game")
	FDrsXrHandComponents Right;

	const FDrsXrHandComponents& GetHand(EDrsHand hand) const { return (hand == EDrsHand::Left) ? Left : Right; }
	
	bool Validate(FString& outErrors) const;
};


UINTERFACE(MinimalAPI, BlueprintType)
class UDrsXrComponentsInterface : public UInterface
{
	GENERATED_BODY()
};


/** Implemented by the pawn to supply its XR components to the XR manager. */
class DRSXRGAME_API IDrsXrComponentsInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "DRS|XR Game")
	FDrsXrComponents GetXrComponents() const;
};
