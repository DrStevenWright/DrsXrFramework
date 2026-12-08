// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SceneComponent.h"
#include "DrsBase/DrsHand.h"
#include "DrsBase/Patterns/DrsVotableState.h"
#include "Engine/EngineTypes.h"

#include "DrsPlaceholderLaserComponent.generated.h"

class UDrsHandMeshComponent;
class UDrsXrManagerComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * A stand-in laser pointer, to be replaced by a real one.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsPlaceholderLaserComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDrsPlaceholderLaserComponent();

	// ## Engine overrides ##
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;
	
	/** Assigns this laser to a specific hand during setup (e.g. owning pawn's constructor). The hand can't change once play has begun. */
	void SetHand(EDrsHand hand);

	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	EDrsHand GetHand() const { return Hand; }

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

	/** Whether the votes show the laser: at least one reason shows it and none hides it. Its hand mesh being hidden is one. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	bool IsLaserVisible() const { return ShowVotes.IsVoted() && !HideVotes.IsVoted(); }

	/** Whether the laser hit something this frame. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	bool HasHit() const { return bHasHit; }

	/** What the laser hit this frame, valid while HasHit is true. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Laser")
	const FHitResult& GetHit() const { return Hit; }

protected:
	/** The hand this laser pointer is attached to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Laser")
	EDrsHand Hand = EDrsHand::Left;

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

	UFUNCTION()
	void OnHandHiddenChanged(UDrsHandMeshComponent* handMesh, bool isHidden);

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

	TWeakObjectPtr<const UDrsXrManagerComponent> XrManager;

	Drs::TVotableState<FName> ShowVotes;
	Drs::TVotableState<FName> HideVotes;
	FHitResult Hit;
	bool bHasHit = false;
};
