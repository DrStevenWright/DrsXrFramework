// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SceneComponent.h"
#include "DrsBase/DrsVotableState.h"
#include "Engine/EngineTypes.h"

#include "DrsPlaceholderLaserComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * A stand-in laser pointer, to be replaced by a real one. Attach it to an aim component: it draws a thin beam along its
 * forward axis to the first hit, or to MaxLength, with a dot at the hit. It ticks after its parent, so it follows the
 * aim pose of the same frame. It shows while at least one reason asks to show it and no reason asks to hide it, and
 * it also hides with its parent (such as a hidden hand).
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsPlaceholderLaserComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDrsPlaceholderLaserComponent();

	/** Asks to show the laser for a reason, or withdraws that request. Without a request to show it, the laser is off. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	void SetLaserShown(bool show, FName reason);

	/** Asks to hide the laser for a reason, or withdraws that request. Any request to hide it wins over requests to show it. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	void SetLaserHidden(bool hide, FName reason);

	/** Flips the request to show the laser for a reason. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	void ToggleLaserShown(FName reason) { SetLaserShown(!IsLaserShownFor(reason), reason); }

	UFUNCTION(BlueprintPure, Category = "DRS|Laser")
	bool IsLaserShownFor(FName reason) const { return ShowVotes.WasVoteCast(reason); }

	UFUNCTION(BlueprintPure, Category = "DRS|Laser")
	bool IsLaserHiddenFor(FName reason) const { return HideVotes.WasVoteCast(reason); }

	/** Whether the laser's own votes show it: at least one reason shows it and none hides it. It also hides with its parent. */
	UFUNCTION(BlueprintPure, Category = "DRS|Laser")
	bool IsLaserVisible() const { return ShowVotes.IsVoted() && !HideVotes.IsVoted(); }

	/** Whether the laser hit something this frame. */
	UFUNCTION(BlueprintPure, Category = "DRS|Laser")
	bool HasHit() const { return bHasHit; }

	/** What the laser hit this frame, valid while HasHit is true. */
	UFUNCTION(BlueprintPure, Category = "DRS|Laser")
	const FHitResult& GetHit() const { return Hit; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

protected:
	/** How far the laser reaches without a hit, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser", meta = (ClampMin = "1.0", Units = "cm"))
	float MaxLength = 1000.0f;

	/** The beam's thickness, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser", meta = (ClampMin = "0.01", Units = "cm"))
	float BeamThickness = 0.3f;

	/** The hit dot's diameter, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser", meta = (ClampMin = "0.01", Units = "cm"))
	float DotSize = 1.5f;

	/** The colour of the beam and the dot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser")
	FLinearColor Colour = FLinearColor(0.0f, 0.8f, 1.0f);

	/** The channel the laser traces on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	/** An unlit material with a "Color" vector parameter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser")
	TObjectPtr<UMaterialInterface> Material;

private:
	UStaticMeshComponent* CreatePart(const TCHAR* name, UStaticMesh* mesh);
	void UpdateLaser();
	void UpdatePartsHidden();

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> BeamMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> DotMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Dot;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MaterialInstance;

	Drs::TVotableState<FName> ShowVotes;
	Drs::TVotableState<FName> HideVotes;
	FHitResult Hit;
	bool bHasHit = false;
};
