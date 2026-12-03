// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SceneComponent.h"

#include "DrsAimPoseComponent.generated.h"

class UDrsAimPoseConfig;
class UDrsBodyComponent;

/**
 * A component defining the source and forward direction of an aimable ray (e.g. laser pointer, teleport beam). Aim behaviour
 * is procedural and therefore works consistently across different controller types and for tracked hands. The aim origin
 * is defined by the hand mesh's "Aim_SOCKET", and the aim direction is a blend of the socket's forward direction and the
 * shoulder-to-socket direction. This component should be attached to a pawn's DrsHandMeshComponent and supplied with an
 * appropriate AimPoseConfig object. The pawn also needs a DrsBodyComponent.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsAimPoseComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDrsAimPoseComponent();
	
	virtual void BeginPlay() override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

	/** Supplies/changes the current aim behaviour for this component. If none is specified, the config's class defaults will be used. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Aim")
	void SetConfig(UDrsAimPoseConfig* config) { Config = config; }

	/** Toggles debug drawing of this aim's transform, and the directions it blends. */
	void SetDrawDebug(bool isDrawn) { bDrawDebug = isDrawn; }
	
protected:
	/** Current config describing the aim behaviour of this component. If null, the config's class defaults will be used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim")
	TObjectPtr<UDrsAimPoseConfig> Config;

private:
	const UDrsAimPoseConfig* GetConfig() const;
	void UpdateAim(float deltaTime);
	FVector FilterDirection(const FVector& direction, float deltaTime);
	void UpdateDebugDraw(const FVector& origin, const FVector& shoulder, const FVector& shoulderRay, const FVector& handForward) const;

	// The owning pawn's shoulder estimate, shared by its aims.
	TWeakObjectPtr<UDrsBodyComponent> Body;

	FVector FilteredDirection = FVector::ZeroVector;
	FVector FilteredDirectionSpeed = FVector::ZeroVector;
	bool bHasFilteredDirection = false;
	bool bDrawDebug = false;
};
