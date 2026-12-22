// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "Engine/DeveloperSettings.h"

#include "DrsXrGameEditorSettings.generated.h"

class UDrsHandJointLookup;
class USoundBase;

/** Project settings for the hand pose capture and mirroring tools. */
UCLASS(Config = Editor, DefaultConfig, DisplayName = "Hand Pose Tools")
class DRSXRGAMEEDITOR_API UDrsXrGameEditorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The default capture folder, also used if CaptureFolder is cleared. */
	static constexpr const TCHAR* DefaultCaptureFolder = TEXT("/Game/Captures");

	UDrsXrGameEditorSettings();

	/** Where captured hand poses are saved (see Drs.XrGame.HandPoseCapture). If empty, /Game/Captures is used. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Pose Capture", meta = (ContentDir))
	FDirectoryPath CaptureFolder;

	/** Length of countdown (in seconds) before the capture is taken. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Pose Capture", meta = (Units = "s", ClampMin = "0.0"))
	float CaptureCountdown = 3.0f;

	/** Sound to be played on each second of the countdown. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Pose Capture")
	TSoftObjectPtr<USoundBase> CountdownSound;

	/** Sound to be played when countdown finished and the capture is triggered. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Pose Capture")
	TSoftObjectPtr<USoundBase> CaptureSound;

	/** Sound to be played if the capture fails (e.g. because the hand isn't tracked). */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Pose Capture")
	TSoftObjectPtr<USoundBase> CaptureFailedSound;

	/** The left hand mesh's joint lookup, used when mirroring a pose from one hand to another. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Pose Mirroring")
	TSoftObjectPtr<UDrsHandJointLookup> LeftJointLookup;

	/** The right hand mesh's joint lookup, used when mirroring a pose from one hand to another. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Pose Mirroring")
	TSoftObjectPtr<UDrsHandJointLookup> RightJointLookup;

	/** Returns the joint lookup to use for a specific hand. */
	UDrsHandJointLookup* GetJointLookup(EDrsHand hand) const;
};
