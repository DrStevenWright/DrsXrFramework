// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DataAsset.h"

#include "DrsAimPoseConfig.generated.h"


/** When the aim direction should be smoothed. For example, tracked hands are more prone to jitter which can affect aim stability. */
UENUM(BlueprintType)
enum class EDrsAimSmoothing : uint8
{
	Never,
	TrackedHandsOnly,
	Always
};


/**
 * Config object describing how an aim pose is worked out - how much the aim direction follows the hand rather than
 * pointing away from the shoulder, and how much the result should be smoothed.
 */
UCLASS(BlueprintType)
class DRSXRGAME_API UDrsAimPoseConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	/** How much the aim follows the hand with a controller: 0 aims from the shoulder, 1 along the hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ControllerWeight = 0.8f;

	/** How much the aim follows the hand for a tracked hand: 0 aims from the shoulder, 1 along the hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TrackedHandWeight = 0.2f;

	/** When the aim direction is smoothed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim")
	EDrsAimSmoothing Smoothing = EDrsAimSmoothing::TrackedHandsOnly;

	/** How strongly a stationary aim is smoothed. Lower is smoother but lags more. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim", meta = (ClampMin = "0.01", EditCondition = "Smoothing != EDrsAimSmoothing::Never"))
	float MinCutoff = 1.0f;

	/** How quickly the smoothing eases off as the aim moves faster. Higher lags less. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim", meta = (ClampMin = "0.0", EditCondition = "Smoothing != EDrsAimSmoothing::Never"))
	float Beta = 2.0f;

	/** How strongly the aim's speed is smoothed before it eases off the smoothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim", meta = (ClampMin = "0.01", EditCondition = "Smoothing != EDrsAimSmoothing::Never"), AdvancedDisplay)
	float SpeedCutoff = 1.0f;
};
