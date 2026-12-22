// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Containers/Ticker.h"
#include "DrsBase/DrsHand.h"
#include "UObject/WeakObjectPtr.h"

class AActor;
class IInputProcessor;
class UTextRenderComponent;
class UWorld;

namespace Drs::XrGame::Editor
{
	/**
	 * Captures tracked hand poses as sequences during play in the editor. The Drs.XrGame.HandPoseCapture console variable
	 * (Off, Left, Right or Both; see Drs::XrGame::Debug::HandPoseCapture) turns capture mode on for those hands.
	 * While it is on, the spacebar starts a countdown
	 * (UDrsXrGameEditorSettings::CaptureCountdown), then each chosen hand that is tracked is saved as a one-frame sequence
	 * in the capture folder. Only the finger rotations are kept, on the mesh's own bone lengths, so the pose fits the
	 * mesh rather than the hand that made it. A cue in the centre of the view shows the countdown and the result. The same variable shows those hands that way, so what is seen is what is saved.
	 */
	class FHandPoseCapture : public TSharedFromThis<FHandPoseCapture>
	{
	public:
		void Register();
		void Unregister();

		bool IsCaptureModeOn() const;

		/** Starts the countdown to a capture, if capture mode is on and nothing is counting down. Returns whether it started. */
		bool StartCountdown();

	private:
		void HandleCaptureChanged(EDrsHandMask hands);
		bool Tick(float deltaTime);

		// Captures the chosen hands. Returns how many were saved, of how many were chosen.
		TPair<int32, int32> Capture();

		// The cue in front of the camera: a line of text inside a ring drawn round to fraction (1 is a full ring).
		void UpdateCue(UWorld& world, const FString& text, const FColor& colour, float fraction);
		void DestroyCue();
		static void ShowMessage(const FString& message, float duration, const FColor& colour);

		FDelegateHandle CaptureChangedHandle;
		TSharedPtr<IInputProcessor> InputProcessor;
		FTSTicker::FDelegateHandle TickerHandle;
		float CountdownTotal = 0.0f;
		float CountdownRemaining = 0.0f;
		int32 LastShownSecond = INDEX_NONE;
		bool bHasCaptured = false;
		float ResultRemaining = 0.0f;
		FString ResultText;
		FColor ResultColour = FColor::White;
		TWeakObjectPtr<AActor> CueActor;
		TWeakObjectPtr<UTextRenderComponent> CueText;
	};
}
