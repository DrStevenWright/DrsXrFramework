// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsXrGame/Config/DrsXrConfigLookup.h"
#include "Engine/DataAsset.h"

#include "DrsTrackedHandConfig.generated.h"

/** How strongly jitter in tracked hands is smoothed. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsTrackedHandPoseBlend
{
	GENERATED_BODY()

	/** How quickly the hand follows its tracked position and rotation. Higher follows more closely; 0 disables smoothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (ClampMin = "0.0"))
	float RootBlendSpeed = 20.0f;

	/** How quickly the fingers follow their tracked pose. Higher follows more closely; 0 disables smoothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (ClampMin = "0.0"))
	float PoseBlendSpeed = 10.0f;

	/** How much faster the fingers catch up as they fall further behind. 0 disables smoothing catch-up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (ClampMin = "0.0"))
	float PoseBlendGainFactor = 0.1f;

	/** The finger pose error at which the catch-up reaches its full gain. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (ClampMin = "0.1", Units = "deg"))
	float PoseBlendMaxError = 1.0f;
};


/** How tracked hands are sized and smoothed on a device and runtime. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsTrackedHandConfig
{
	GENERATED_BODY()

	/** Take the hand's size from the runtime. If the runtime reports only a default-sized hand, disable this and set 'Scale' instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	bool bAutoScale = true;

	/** The hand's scale when it isn't taken from the runtime. The hand is scaled about the wrist, so its joints move with it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (EditCondition = "!bAutoScale", EditConditionHides, ClampMin = "0.5", ClampMax = "2.0"))
	float Scale = 1.0f;

	/**
	 * Place the hand mesh's wrist behind the tracked knuckles, at the mesh's palm length, rather than at the runtime's
	 * wrist joint. Runtimes place the wrist differently (some well up the forearm), but the knuckles reliably.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	bool bFitWristToKnuckles = true;

	/** Smooth jitter in the hand's movement and pose. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	bool bEnablePoseBlend = false;

	/** How strongly the jitter is smoothed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (EditCondition = "bEnablePoseBlend", EditConditionHides))
	FDrsTrackedHandPoseBlend PoseBlend;
};


/** Extends the general lookup key to include matching criteria specific to hand tracking mode. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsTrackedHandConfigKey : public FDrsXrConfigLookupKey
{
	GENERATED_BODY()

	/** The query for tracked hand entries. It adds nothing to the general one yet. */
	struct FQuery : FDrsXrConfigLookupKey::FQuery {};
};


/** An entry in the Tracked Hand Config Lookup. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsTrackedHandConfigEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	FDrsTrackedHandConfigKey Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	FDrsTrackedHandConfig Config;
};


/** A lookup of tracked hand configs, keyed against the devices and runtimes a project supports. */
UCLASS(BlueprintType)
class DRSXRGAME_API UDrsTrackedHandConfigLookup : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The first entry whose key matches, or null. */
	const FDrsTrackedHandConfigEntry* FindEntry(const FDrsTrackedHandConfigKey::FQuery& query) const;

	const TArray<FDrsTrackedHandConfigEntry>& GetEntries() const { return Entries; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& context) const override;
#endif

protected:
	/** The config lookup entries. The first matching entry will be used. An entry with an empty key matches everything,
	 *  and so belongs at the end, as the default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (TitleProperty = "Description"))
	TArray<FDrsTrackedHandConfigEntry> Entries;
};
