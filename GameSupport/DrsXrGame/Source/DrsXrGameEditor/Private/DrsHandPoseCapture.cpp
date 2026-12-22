// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsHandPoseCapture.h"

#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "DrsBase/DrsLog.h"
#include "DrsHandPoseAssetUtils.h"
#include "DrsXrGame/DrsXrGame.h"
#include "DrsXrGame/DrsXrGameDebug.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGameEditor/DrsXrGameEditorSettings.h"
#include "Editor.h"
#include "Engine/Console.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/UObjectIterator.h"

namespace
{
	// The on-screen message key, so each message replaces the last.
	constexpr uint64 CaptureMessageKey = 0x44527348616e6450; // "DRsHandP"

	// The cue in front of the camera: how far away, its text height, its ring and how long the result shows.
	constexpr float CueDistance = 50.0f;
	constexpr float CueTextSize = 6.0f;
	constexpr float CueRingRadius = 6.0f;
	constexpr float CueRingThickness = 0.4f;
	constexpr int32 CueRingSegments = 48;
	constexpr float CueResultTime = 1.5f;

	// Starts a countdown when the spacebar is pressed in capture mode, whatever the game binds to it.
	// Whether a space typed now is text: a Slate text box has keyboard focus, or the play world's console is open.
	bool IsTypingText(const FSlateApplication& slateApp, const UWorld* playWorld)
	{
		static const FName EditableTextType(TEXT("SEditableText"));
		static const FName MultiLineEditableTextType(TEXT("SMultiLineEditableText"));
		if (const TSharedPtr<SWidget> focused = slateApp.GetKeyboardFocusedWidget())
		{
			if (focused->GetType() == EditableTextType || focused->GetType() == MultiLineEditableTextType)
			{
				return true;
			}
		}

		const UGameViewportClient* viewport = playWorld->GetGameViewport();
		return viewport && viewport->ViewportConsole && viewport->ViewportConsole->ConsoleState != NAME_None;
	}

	class FHandPoseCaptureInputProcessor : public IInputProcessor
	{
	public:
		explicit FHandPoseCaptureInputProcessor(TWeakPtr<Drs::XrGame::Editor::FHandPoseCapture> capture)
			: Capture(MoveTemp(capture))
		{
		}

		virtual void Tick(const float deltaTime, FSlateApplication& slateApp, TSharedRef<ICursor> cursor) override
		{
		}

		virtual bool HandleKeyDownEvent(FSlateApplication& slateApp, const FKeyEvent& keyEvent) override
		{
			const TSharedPtr<Drs::XrGame::Editor::FHandPoseCapture> capture = Capture.Pin();
			if (!capture || !capture->IsCaptureModeOn() || keyEvent.GetKey() != EKeys::SpaceBar || keyEvent.IsRepeat() || !GEditor || !GEditor->PlayWorld)
			{
				return false;
			}

			if (IsTypingText(slateApp, GEditor->PlayWorld))
			{
				return false;
			}

			capture->StartCountdown();
			return true;
		}

		virtual const TCHAR* GetDebugName() const override
		{
			return TEXT("DrsHandPoseCapture");
		}

	private:
		TWeakPtr<Drs::XrGame::Editor::FHandPoseCapture> Capture;
	};

	// Plays a capture sound in the play world, which reaches the headset's audio.
	void PlayCaptureSound(const TSoftObjectPtr<USoundBase>& sound)
	{
		UWorld* world = GEditor ? GEditor->PlayWorld.Get() : nullptr;
		if (USoundBase* loaded = sound.LoadSynchronous(); loaded && world)
		{
			UGameplayStatics::PlaySound2D(world, loaded);
		}
	}

	FString GetCaptureFolder()
	{
		const FString folder = GetDefault<UDrsXrGameEditorSettings>()->CaptureFolder.Path;
		return folder.IsEmpty() ? FString(UDrsXrGameEditorSettings::DefaultCaptureFolder) : folder;
	}

	// The locally controlled pawn's hand mesh for a hand, in the play world.
	UDrsHandMeshComponent* FindLocalHandMesh(UWorld& world, EDrsHand hand)
	{
		for (TObjectIterator<UDrsHandMeshComponent> it; it; ++it)
		{
			const APawn* pawn = Cast<APawn>(it->GetOwner());
			if (it->GetWorld() == &world && it->GetHand() == hand && pawn && pawn->IsLocallyControlled())
			{
				return *it;
			}
		}

		return nullptr;
	}

	// Saves a captured pose as a new one-frame sequence in the folder, named baseName with the first free number
	// (baseName_001). Returns the saved sequence, or null on failure.
	UAnimSequence* CreateHandPoseSequence(USkeletalMesh& mesh, TArrayView<const FTransform> localPose, const FString& folder, const FString& baseName)
	{
		FString packageName;
		FString assetName;
		if (!Drs::XrGame::Editor::FindFreePoseName(folder, baseName, packageName, assetName))
		{
			DRS_LOG(LogDrsXrGame, Error, "No free name for hand pose %s in %s.", *baseName, *folder);
			return nullptr;
		}

		return Drs::XrGame::Editor::SavePoseSequence(mesh, localPose, packageName, assetName);
	}
}

namespace Drs::XrGame::Editor
{
	void FHandPoseCapture::Register()
	{
		CaptureChangedHandle = Drs::XrGame::Debug::HandPoseCapture.OnChanged().AddSP(this, &FHandPoseCapture::HandleCaptureChanged);

		if (FSlateApplication::IsInitialized())
		{
			InputProcessor = MakeShared<FHandPoseCaptureInputProcessor>(AsWeak());
			FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor);
		}
	}

	void FHandPoseCapture::Unregister()
	{
		Drs::XrGame::Debug::HandPoseCapture.OnChanged().Remove(CaptureChangedHandle);
		CaptureChangedHandle.Reset();

		if (InputProcessor && FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
		}

		InputProcessor.Reset();
		FTSTicker::RemoveTicker(TickerHandle);
		TickerHandle.Reset();
		DestroyCue();
	}

	bool FHandPoseCapture::IsCaptureModeOn() const
	{
		return Drs::XrGame::Debug::HandPoseCapture.Get() != EDrsHandMask::None;
	}

	void FHandPoseCapture::HandleCaptureChanged(EDrsHandMask hands)
	{
		if (hands == EDrsHandMask::None)
		{
			FTSTicker::RemoveTicker(TickerHandle);
			TickerHandle.Reset();
			DestroyCue();
			ShowMessage(TEXT("Hand pose capture off"), 2.0f, FColor::White);
			return;
		}

		const TCHAR* handsName = (hands == EDrsHandMask::Both) ? TEXT("both hands") : (hands == EDrsHandMask::Left) ? TEXT("left hand") : TEXT("right hand");
		ShowMessage(FString::Printf(TEXT("Hand pose capture on (%s): press Space to capture into %s"), handsName, *GetCaptureFolder()), 4.0f, FColor::Cyan);
	}

	bool FHandPoseCapture::StartCountdown()
	{
		if (!IsCaptureModeOn() || TickerHandle.IsValid())
		{
			return false;
		}

		CountdownTotal = GetDefault<UDrsXrGameEditorSettings>()->CaptureCountdown;
		CountdownRemaining = CountdownTotal;
		LastShownSecond = INDEX_NONE;
		bHasCaptured = false;
		ResultRemaining = 0.0f;
		TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this, &FHandPoseCapture::Tick));
		return true;
	}

	bool FHandPoseCapture::Tick(float deltaTime)
	{
		UWorld* world = GEditor ? GEditor->PlayWorld.Get() : nullptr;
		if (!IsCaptureModeOn() || !world)
		{
			DestroyCue();
			TickerHandle.Reset();
			return false;
		}

		if (CountdownRemaining > 0.0f)
		{
			const int32 second = FMath::CeilToInt(CountdownRemaining);
			if (second != LastShownSecond)
			{
				LastShownSecond = second;
				PlayCaptureSound(GetDefault<UDrsXrGameEditorSettings>()->CountdownSound);
			}

			UpdateCue(*world, FString::FromInt(second), FColor::Yellow, (CountdownTotal > 0.0f) ? CountdownRemaining / CountdownTotal : 0.0f);
			CountdownRemaining -= deltaTime;
			return true;
		}

		if (!bHasCaptured)
		{
			bHasCaptured = true;
			const TPair<int32, int32> result = Capture();
			const int32 saved = result.Key;
			const int32 chosen = result.Value;
			ResultText = (saved == chosen) ? TEXT("SAVED") : (saved > 0) ? TEXT("PARTLY SAVED") : TEXT("NOT SAVED");
			ResultColour = (saved == chosen) ? FColor::Green : (saved > 0) ? FColor::Orange : FColor::Red;
			ResultRemaining = CueResultTime;
		}

		if (ResultRemaining > 0.0f)
		{
			UpdateCue(*world, ResultText, ResultColour, 1.0f);
			ResultRemaining -= deltaTime;
			return true;
		}

		DestroyCue();
		TickerHandle.Reset();
		return false;
	}

	TPair<int32, int32> FHandPoseCapture::Capture()
	{
		UWorld* world = GEditor ? GEditor->PlayWorld.Get() : nullptr;
		if (!world)
		{
			return { 0, 0 };
		}

		int32 chosen = 0;
		TArray<FString> saved;
		for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
		{
			if (!Drs::XrGame::Debug::HandPoseCapture.IsSet(hand))
			{
				continue;
			}

			++chosen;
			const TCHAR* side = (hand == EDrsHand::Left) ? TEXT("L") : TEXT("R");
			UDrsHandMeshComponent* handMesh = FindLocalHandMesh(*world, hand);
			USkeletalMesh* mesh = handMesh ? handMesh->GetSkeletalMeshAsset() : nullptr;
			if (!mesh || !handMesh->IsHandTracking() || handMesh->IsHandHidden())
			{
				DRS_LOG(LogDrsXrGame, Warning, "No tracked %s hand to capture.", side);
				continue;
			}

			// The tracked pose stretches and scales the bones to the user's hand, so only the rotations are kept, on the
			// mesh's own bone lengths.
			const TArray<FTransform>& pose = handMesh->GetBoneSpaceTransforms();
			TArray<FTransform> localPose = mesh->GetRefSkeleton().GetRefBonePose();
			for (int32 boneIndex = 0; boneIndex < localPose.Num() && boneIndex < pose.Num(); ++boneIndex)
			{
				localPose[boneIndex].SetRotation(pose[boneIndex].GetRotation().GetNormalized());
			}

			if (const UAnimSequence* sequence = CreateHandPoseSequence(*mesh, localPose, GetCaptureFolder(), FString::Printf(TEXT("AS_HandPose_%s"), side)))
			{
				saved.Add(sequence->GetName());
			}
		}

		const UDrsXrGameEditorSettings* settings = GetDefault<UDrsXrGameEditorSettings>();
		PlayCaptureSound(saved.IsEmpty() ? settings->CaptureFailedSound : settings->CaptureSound);
		if (!saved.IsEmpty())
		{
			DRS_LOG(LogDrsXrGame, Display, "Captured %s in %s.", *FString::Join(saved, TEXT(", ")), *GetCaptureFolder());
		}

		return { saved.Num(), chosen };
	}

	void FHandPoseCapture::UpdateCue(UWorld& world, const FString& text, const FColor& colour, float fraction)
	{
		const APlayerCameraManager* camera = UGameplayStatics::GetPlayerCameraManager(&world, 0);
		if (!camera)
		{
			return;
		}

		if (!CueActor.IsValid() || CueActor->GetWorld() != &world || !CueText.IsValid())
		{
			DestroyCue();

			FActorSpawnParameters spawnParameters;
			spawnParameters.ObjectFlags |= RF_Transient;
			spawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AActor* actor = world.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, spawnParameters);
			if (!actor)
			{
				return;
			}

			UTextRenderComponent* textComponent = NewObject<UTextRenderComponent>(actor, TEXT("HandPoseCaptureCue"));
			actor->SetRootComponent(textComponent);
			textComponent->RegisterComponent();
			textComponent->SetHorizontalAlignment(EHTA_Center);
			textComponent->SetVerticalAlignment(EVRTA_TextCenter);
			textComponent->SetWorldSize(CueTextSize);
			textComponent->SetCastShadow(false);
			CueActor = actor;
			CueText = textComponent;
		}

		// In the middle of the view, facing the camera (the text faces along its +X).
		const FVector eye = camera->GetCameraLocation();
		const FRotator view = camera->GetCameraRotation();
		const FVector centre = eye + view.Vector() * CueDistance;
		CueActor->SetActorLocationAndRotation(centre, (eye - centre).Rotation());
		CueText->SetText(FText::FromString(text));
		CueText->SetTextRenderColor(colour);

		// The ring runs clockwise from the top, and shrinks as the countdown runs down.
		const FRotationMatrix viewAxes(view);
		const FVector right = viewAxes.GetUnitAxis(EAxis::Y);
		const FVector up = viewAxes.GetUnitAxis(EAxis::Z);
		const int32 segments = FMath::CeilToInt(CueRingSegments * FMath::Clamp(fraction, 0.0f, 1.0f));
		const auto ringPoint = [&](int32 index)
		{
			const float angle = UE_TWO_PI * static_cast<float>(index) / CueRingSegments;
			return centre + (up * FMath::Cos(angle) + right * FMath::Sin(angle)) * CueRingRadius;
		};

		for (int32 index = 0; index < segments; ++index)
		{
			DrawDebugLine(&world, ringPoint(index), ringPoint(index + 1), colour, false, -1.0f, SDPG_Foreground, CueRingThickness);
		}
	}

	void FHandPoseCapture::DestroyCue()
	{
		if (AActor* actor = CueActor.Get())
		{
			actor->Destroy();
		}

		CueActor.Reset();
		CueText.Reset();
	}

	void FHandPoseCapture::ShowMessage(const FString& message, float duration, const FColor& colour)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(CaptureMessageKey, duration, colour, message);
		}
	}
}
