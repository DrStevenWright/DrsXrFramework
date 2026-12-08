// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "DrsInput/MotionController/DrsMotionControllerSensorMode.h"
#include "DrsXrGame/Config/DrsXrConfigLookup.h"
#include "Engine/DataAsset.h"

#include "DrsMotionControllerConfig.generated.h"


namespace Drs::XrGame::Config
{
	/** Extends the general lookup query (local device and runtime) to include matching against controller profile and hand. */
	struct FMotionControllerQuery : FLookupQuery
	{
		/** The controller's interaction profile path, such as "/interaction_profiles/meta/touch_controller_plus". */
		FString InteractionProfile;

		EDrsHand Hand = EDrsHand::Left;
	};
}


/** Specifies how the hand mesh's offset from the motion controller is obtained. */
UENUM(BlueprintType)
enum class EDrsHandMeshOffsetMode : uint8
{
	/** Set directly by the owning pawn (e.g. in the constructor). */
	Pawn,

	/** Set per-platform via the config's 'Hand Mesh Offset' property. */
	Override,

	/** Positioned automatically by matching the hand mesh's palm socket to the motion controller's palm pose, with
	 * optional per-platform offset supplied via the config's 'Palm Socket Offset' property. */
	PalmSocket
};


/** The hand's transform relative to its motion controller. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsHandMeshOffset
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (Units = "cm"))
	FVector RelativeLocation = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	FTransform ToTransform() const { return FTransform(RelativeRotation, RelativeLocation); }
};


/** Configures a physical motion controller, specifying where the hand mesh should be positioned and which touch sensors are available. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsMotionControllerConfig
{
	GENERATED_BODY()

	/** Where the hand's transform relative to the controller comes from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	EDrsHandMeshOffsetMode HandMeshOffsetMode = EDrsHandMeshOffsetMode::Pawn;

	/** The hand's transform relative to the controller. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (EditCondition = "HandMeshOffsetMode == EDrsHandMeshOffsetMode::Override", EditConditionHides))
	FDrsHandMeshOffset HandMeshOffset;

	/** Optional offset after the mesh's palm socket is aligned to the OpenXR palm pose. The offset is defined in the
	 * space of the palm pose (X along the fingers, and Y along the palm normal). This option allows the runtime's palm
	 * to be essentially corrected.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (EditCondition = "HandMeshOffsetMode == EDrsHandMeshOffsetMode::PalmSocket", EditConditionHides))
	FDrsHandMeshOffset PalmSocketOffset;

	/** Whether the trigger's touch sensor works. Controllers don't report it, and some runtimes don't forward it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	EDrsMotionControllerSensorMode TriggerSensorMode = EDrsMotionControllerSensorMode::Detect;

	/** Whether the thumb's touch sensor works. Controllers don't report it, and some runtimes don't forward it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	EDrsMotionControllerSensorMode ThumbSensorMode = EDrsMotionControllerSensorMode::Detect;

	/** Whether the face buttons' touch sensors work. Controllers don't report them, and some runtimes don't forward it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	EDrsMotionControllerSensorMode ButtonSensorMode = EDrsMotionControllerSensorMode::Detect;
};


/** Extends the general lookup key to include controller profiles and hand types. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsMotionControllerConfigKey : public FDrsXrConfigLookupKey
{
	GENERATED_BODY()

	/**
	 * The hand(s) that this config entry applies to. An entry for both hands is authored for the left hand and mirrored
	 * for the right. An entry authored for a specific hand is mirrored only as a last resort, when no other entry matches
	 * that hand (including the default). To make an entry avasilable to the other hand ahead of later entries, set this
	 * property to 'Both'.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	EDrsHandMask Hands = EDrsHandMask::Both;

	/** The controller interaction profiles that this config entry applies to (e.g. "/interaction_profiles/meta/touch_controller_plus").
	 *  An empty profiles list matches any controller. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	TArray<FString> InteractionProfiles;

	bool Matches(const Drs::XrGame::Config::FMotionControllerQuery& query) const;
	
	/** Determines whether a config's transforms need to be mirrored for a specific hand. */
	EDrsHand GetAuthoredHand() const;
	
	virtual bool IsEmpty() const override;

#if WITH_EDITOR
	virtual void Validate(const FText& entryLabel, FDataValidationContext& context) const override;
#endif
};


/** An entry in the Motion Controller Config Lookup. */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsMotionControllerConfigEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	FDrsMotionControllerConfigKey Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	FDrsMotionControllerConfig Config;
};


/**
 * A lookup of motion controller configs, keyed against the devices and runtimes a project supports, with additional
 * variation for specific controller types and hands.
 */
UCLASS(BlueprintType)
class DRSXRGAME_API UDrsMotionControllerConfigLookup : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The first entry whose key matches, or null. */
	const FDrsMotionControllerConfigEntry* FindEntry(const Drs::XrGame::Config::FMotionControllerQuery& query) const;

	const TArray<FDrsMotionControllerConfigEntry>& GetEntries() const { return Entries; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& context) const override;
#endif

protected:
	/** The config lookup entries. The first matching entry will be used. An entry with an empty key matches everything,
	 *  and so belongs at the end, as the default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (TitleProperty = "Description"))
	TArray<FDrsMotionControllerConfigEntry> Entries;
};
