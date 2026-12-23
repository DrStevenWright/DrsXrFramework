// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsCore/DrsPawn.h"

#include "Camera/CameraComponent.h"
#include "DrsBase/DrsLog.h"
#include "DrsCore/DrsCore.h"
#include "DrsCore/DrsCoreDebug.h"
#include "DrsCore/DrsCoreLibrary.h"
#include "DrsInput/DrsEnhancedInputComponent.h"
#include "DrsInput/DrsInputMappingContext.h"
#include "DrsInput/DrsInputUtils.h"
#include "DrsInput/MotionController/DrsMotionControllerInputComponent.h"
#include "DrsXrGame/XrComponents/DrsAimPoseComponent.h"
#include "DrsXrGame/XrComponents/DrsBodyComponent.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGame/XrComponents/DrsLaserPointerComponent.h"
#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"
#include "DrsXrGame/XrComponents/DrsXrMotionControllerComponent.h"
#include "DrsXrPlatform/DrsXrPlatformLibrary.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsPawn)

namespace
{
	// Each hand's transform relative to its motion controller. The motion controller config can override the ones for a
	// controller, but not the one for a tracked hand. With a controller the source is the palm pose, so the hand mesh
	// sits with the surface of its palm there (the palm bone is 5 cm along the wrist, its surface 1.6 cm further and
	// 1.8 cm below), fingers forward and thumb up. With hand tracking the source is the wrist joint, which has the same
	// axes as the mesh's wrist bone at its origin.
	const FTransform LeftControllerHandTransform(FRotator(0.0, 0.0, -90.0), FVector(-6.64, -1.83, 0.0));
	const FTransform RightControllerHandTransform(FRotator(0.0, 0.0, 90.0), FVector(-6.64, 1.83, 0.0));
	const FTransform TrackedHandTransform = FTransform::Identity;

	// Reason for adding the motion controller input context, and the priority to add it at. The context is fundamental,
	// so nothing may override it.
	const FName MotionControllerContextReason(TEXT("DrsPawnMotionController"));
	constexpr int32 MotionControllerContextPriority = TNumericLimits<int32>::Max();
	const FName GeneralControlsContextReason(TEXT("DrsPawnGeneralControls"));
	constexpr int32 GeneralControlsContextPriority = 0;

	// The general controls' action IDs (UDrsInputAction::ActionID).
	const FName LaserHoldActionIds[2] = { TEXT("Laser_Left_Hold"), TEXT("Laser_Right_Hold") };
	const FName LaserToggleActionIds[2] = { TEXT("Laser_Left_Toggle"), TEXT("Laser_Right_Toggle") };
	const FName QuitActionId(TEXT("Quit"));

	// The pawn's reasons for showing a laser.
	const FName LaserHoldReason(TEXT("DRS: Hold"));
	const FName LaserToggleReason(TEXT("DRS: Toggle"));

	// Gets the Enhanced Input subsystem of the local player that controls the pawn, if there is one.
	UEnhancedInputLocalPlayerSubsystem* GetControllingInputSubsystem(const APawn* pawn)
	{
		const APlayerController* controller = Cast<APlayerController>(pawn->GetController());
		return controller ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(controller->GetLocalPlayer()) : nullptr;
	}
}

ADrsPawn::ADrsPawn()
{
	PrimaryActorTick.bCanEverTick = false;

	// The hands collide, so the engine's default for pawns would refuse to spawn one whose hands overlap something at the
	// player start. The user's real position decides where an XR pawn is, so spawn it there regardless.
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	XrManager = CreateDefaultSubobject<UDrsXrManagerComponent>(TEXT("XrManager"));
	
	TrackingOrigin = CreateDefaultSubobject<USceneComponent>(TEXT("TrackingOrigin"));
	TrackingOrigin->SetupAttachment(RootComponent);

	Body = CreateDefaultSubobject<UDrsBodyComponent>(TEXT("Body"));
	Body->SetupAttachment(TrackingOrigin);
	
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(TrackingOrigin);
	Camera->bLockToHmd = true;

	LeftController = CreateDefaultSubobject<UDrsXrMotionControllerComponent>(TEXT("LeftController"));
	LeftController->SetupAttachment(TrackingOrigin);
	LeftController->SetHand(EDrsHand::Left);

	RightController = CreateDefaultSubobject<UDrsXrMotionControllerComponent>(TEXT("RightController"));
	RightController->SetupAttachment(TrackingOrigin);
	RightController->SetHand(EDrsHand::Right);

	LeftHand = CreateDefaultSubobject<UDrsHandMeshComponent>(TEXT("LeftHand"));
	LeftHand->SetupAttachment(LeftController);
	LeftHand->SetHand(EDrsHand::Left);
	LeftHand->SetModeRelativeTransforms(LeftControllerHandTransform, TrackedHandTransform);

	RightHand = CreateDefaultSubobject<UDrsHandMeshComponent>(TEXT("RightHand"));
	RightHand->SetupAttachment(RightController);
	RightHand->SetHand(EDrsHand::Right);
	RightHand->SetModeRelativeTransforms(RightControllerHandTransform, TrackedHandTransform);

	// The XR manager attaches these to the hand mesh's sockets, named by its joint lookup.
	LeftPalm = CreateDefaultSubobject<USceneComponent>(TEXT("LeftPalm"));
	LeftPalm->SetupAttachment(LeftHand);
	RightPalm = CreateDefaultSubobject<USceneComponent>(TEXT("RightPalm"));
	RightPalm->SetupAttachment(RightHand);
	LeftWrist = CreateDefaultSubobject<USceneComponent>(TEXT("LeftWrist"));
	LeftWrist->SetupAttachment(LeftHand);
	RightWrist = CreateDefaultSubobject<USceneComponent>(TEXT("RightWrist"));
	RightWrist->SetupAttachment(RightHand);
	LeftFingertip = CreateDefaultSubobject<USceneComponent>(TEXT("LeftFingertip"));
	LeftFingertip->SetupAttachment(LeftHand);
	RightFingertip = CreateDefaultSubobject<USceneComponent>(TEXT("RightFingertip"));
	RightFingertip->SetupAttachment(RightHand);

	LeftPointerAim = CreateDefaultSubobject<UDrsAimPoseComponent>(TEXT("LeftPointerAim"));
	LeftPointerAim->SetupAttachment(LeftHand);
	LeftPointerAim->SetHand(EDrsHand::Left);

	RightPointerAim = CreateDefaultSubobject<UDrsAimPoseComponent>(TEXT("RightPointerAim"));
	RightPointerAim->SetupAttachment(RightHand);
	RightPointerAim->SetHand(EDrsHand::Right);

	LeftPointerLaser = CreateDefaultSubobject<UDrsLaserPointerComponent>(TEXT("LeftPointerLaser"));
	LeftPointerLaser->SetupAttachment(LeftPointerAim);
	LeftPointerLaser->SetHand(EDrsHand::Left);

	RightPointerLaser = CreateDefaultSubobject<UDrsLaserPointerComponent>(TEXT("RightPointerLaser"));
	RightPointerLaser->SetupAttachment(RightPointerAim);
	RightPointerLaser->SetHand(EDrsHand::Right);

	LeftTeleportAim = CreateDefaultSubobject<UDrsAimPoseComponent>(TEXT("LeftTeleportAim"));
	LeftTeleportAim->SetupAttachment(LeftHand);
	LeftTeleportAim->SetHand(EDrsHand::Left);

	RightTeleportAim = CreateDefaultSubobject<UDrsAimPoseComponent>(TEXT("RightTeleportAim"));
	RightTeleportAim->SetupAttachment(RightHand);
	RightTeleportAim->SetHand(EDrsHand::Right);

	LeftMotionInput = CreateDefaultSubobject<UDrsMotionControllerInputComponent>(TEXT("LeftMotionInput"));
	LeftMotionInput->SetHand(EDrsHand::Left);

	RightMotionInput = CreateDefaultSubobject<UDrsMotionControllerInputComponent>(TEXT("RightMotionInput"));
	RightMotionInput->SetHand(EDrsHand::Right);
}

FDrsXrComponents ADrsPawn::GetXrComponents_Implementation() const
{
	FDrsXrComponents components;
	components.TrackingOrigin = TrackingOrigin;
	components.Camera = Camera;
	components.Body = Body;

	components.Left.MotionController = LeftController;
	components.Left.HandMesh = LeftHand;
	components.Left.MotionInput = LeftMotionInput;
	components.Left.PointerAim = LeftPointerAim;
	components.Left.Palm = LeftPalm;
	components.Left.Wrist = LeftWrist;
	components.Left.Fingertip = LeftFingertip;

	components.Right.MotionController = RightController;
	components.Right.HandMesh = RightHand;
	components.Right.MotionInput = RightMotionInput;
	components.Right.PointerAim = RightPointerAim;
	components.Right.Palm = RightPalm;
	components.Right.Wrist = RightWrist;
	components.Right.Fingertip = RightFingertip;
	return components;
}

void ADrsPawn::BeginPlay()
{
	Super::BeginPlay();

	// Enables the HMD and stereo render mode, sets the floor tracking origin and checks the XR selection.
	// These are engine-global, and the pawn may not be possessed yet at BeginPlay (e.g. one spawned on a client or during
	// play), so check the net mode rather than the controller. If SetupHmd fails, the logs will show why.
	if (!IsNetMode(NM_DedicatedServer))
	{
		UDrsXrPlatformLibrary::SetupHmd();
	}

	XrManager->OnControllerModeChanged.AddDynamic(this, &ADrsPawn::HandleControllerModeChanged);

	Drs::Core::Debug::DebugPointerAim.OnChanged().AddUObject(this, &ADrsPawn::HandleAimDebugChanged);
	Drs::Core::Debug::DebugTeleportAim.OnChanged().AddUObject(this, &ADrsPawn::HandleAimDebugChanged);
	UpdateAimDebug();
}

void ADrsPawn::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	Drs::Core::Debug::DebugPointerAim.OnChanged().RemoveAll(this);
	Drs::Core::Debug::DebugTeleportAim.OnChanged().RemoveAll(this);
	RemoveInputContexts();

	Super::EndPlay(endPlayReason);
}

void ADrsPawn::UpdateAimDebug()
{
	using namespace Drs::Core;

	for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
	{
		const bool isLeft = (hand == EDrsHand::Left);
		UDrsAimPoseComponent* pointerAim = isLeft ? LeftPointerAim : RightPointerAim;
		UDrsAimPoseComponent* teleportAim = isLeft ? LeftTeleportAim : RightTeleportAim;

		pointerAim->SetDrawDebug(Debug::DebugPointerAim.IsSet(hand));
		teleportAim->SetDrawDebug(Debug::DebugTeleportAim.IsSet(hand));
	}

	// A hand's shoulder is drawn while either of its aims is.
	Body->SetDrawDebug(Debug::DebugPointerAim.Get() | Debug::DebugTeleportAim.Get());
}

void ADrsPawn::HandleAimDebugChanged(EDrsHandMask hands)
{
	UpdateAimDebug();
}

void ADrsPawn::SetupPlayerInputComponent(UInputComponent* playerInputComponent)
{
	Super::SetupPlayerInputComponent(playerInputComponent);

	// The engine only calls this for a pawn that is controlled by a local player, so the controller is known here and
	// the contexts go to that player's subsystem.
	AddInputContexts();

	UDrsEnhancedInputComponent* drsInput = Cast<UDrsEnhancedInputComponent>(playerInputComponent);
	if (!drsInput)
	{
		DRS_LOG(LogDrsCore, Error, "The input component is not a UDrsEnhancedInputComponent, so motion controller input will not be forwarded. Set DefaultInputComponentClass in the project's input settings.");
		return;
	}

	LeftMotionInput->AddInputBindings(drsInput, MotionControllerContext);
	RightMotionInput->AddInputBindings(drsInput, MotionControllerContext);
	BindGeneralControls(drsInput);
}

void ADrsPawn::UnPossessed()
{
	// The input component is destroyed along with the possession, so remove the bindings (which also releases any
	// forwarded keys) and the context while the controller is still known.
	UDrsEnhancedInputComponent* drsInput = Cast<UDrsEnhancedInputComponent>(InputComponent);
	LeftMotionInput->RemoveInputBindings(drsInput);
	RightMotionInput->RemoveInputBindings(drsInput);
	RemoveInputContexts();

	Super::UnPossessed();
}

void ADrsPawn::AddInputContexts()
{
	UEnhancedInputLocalPlayerSubsystem* subsystem = GetControllingInputSubsystem(this);
	if (!subsystem)
	{
		return;
	}

	if (!MotionControllerContext)
	{
		DRS_LOG(LogDrsCore, Warning, "No motion controller input context is set, so motion controller input will not be forwarded.");
	}
	else if (!bMotionControllerContextAdded)
	{
		Drs::Input::AddInputContextToSubsystem(subsystem, MotionControllerContext, MotionControllerContextPriority, MotionControllerContextReason);
		bMotionControllerContextAdded = true;
	}

	if (!GeneralControlsContext)
	{
		DRS_LOG(LogDrsCore, Warning, "No general controls input context is set, so the laser and quit controls won't work.");
	}
	else if (!bGeneralControlsContextAdded)
	{
		Drs::Input::AddInputContextToSubsystem(subsystem, GeneralControlsContext, GeneralControlsContextPriority, GeneralControlsContextReason);
		bGeneralControlsContextAdded = true;
	}
}

void ADrsPawn::RemoveInputContexts()
{
	if (bMotionControllerContextAdded)
	{
		Drs::Input::RemoveInputContextFromSubsystem(GetControllingInputSubsystem(this), MotionControllerContext, MotionControllerContextReason);
		bMotionControllerContextAdded = false;
	}

	if (bGeneralControlsContextAdded)
	{
		Drs::Input::RemoveInputContextFromSubsystem(GetControllingInputSubsystem(this), GeneralControlsContext, GeneralControlsContextReason);
		bGeneralControlsContextAdded = false;
	}
}

void ADrsPawn::BindGeneralControls(UDrsEnhancedInputComponent* input)
{
	if (!GeneralControlsContext)
	{
		return;
	}

	// The actions are found by ID, so the context can be replaced without code changes. The bindings go with the input
	// component when the pawn is unpossessed.
	const auto findAction = [this](FName actionId)
	{
		const UInputAction* action = GeneralControlsContext->FindActionByID(actionId);
		if (!action)
		{
			DRS_LOG(LogDrsCore, Warning, "%s has no action with ID '%s'.", *GeneralControlsContext->GetName(), *actionId.ToString());
		}

		return action;
	};

	for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
	{
		const int32 index = static_cast<int32>(hand);
		if (const UInputAction* hold = findAction(LaserHoldActionIds[index]))
		{
			input->BindAction(hold, ETriggerEvent::Started, this, &ADrsPawn::HandleLaserHold, hand, true);
			input->BindAction(hold, ETriggerEvent::Completed, this, &ADrsPawn::HandleLaserHold, hand, false);
			input->BindAction(hold, ETriggerEvent::Canceled, this, &ADrsPawn::HandleLaserHold, hand, false);
		}

		if (const UInputAction* toggle = findAction(LaserToggleActionIds[index]))
		{
			input->BindAction(toggle, ETriggerEvent::Started, this, &ADrsPawn::HandleLaserToggle, hand);
		}
	}

	if (const UInputAction* quit = findAction(QuitActionId))
	{
		input->BindAction(quit, ETriggerEvent::Started, this, &ADrsPawn::HandleQuit);
	}
}

void ADrsPawn::HandleLaserHold(EDrsHand hand, bool isHeld)
{
	GetPointerLaser(hand)->SetLaserShown(isHeld, LaserHoldReason);
}

void ADrsPawn::HandleLaserToggle(EDrsHand hand)
{
	GetPointerLaser(hand)->ToggleLaserShown(LaserToggleReason);
}

void ADrsPawn::HandleQuit()
{
	UDrsCoreLibrary::ExitDrsApplication(this);
}

void ADrsPawn::HandleControllerModeChanged(EDrsHand hand, EDrsXrControllerMode mode)
{
	// A tracked hand can't press the toggle again, and a trigger release may never arrive, so the new mode starts with
	// the laser off.
	UDrsLaserPointerComponent* laser = GetPointerLaser(hand);
	laser->SetLaserShown(false, LaserHoldReason);
	laser->SetLaserShown(false, LaserToggleReason);
}

UDrsLaserPointerComponent* ADrsPawn::GetPointerLaser(EDrsHand hand) const
{
	return (hand == EDrsHand::Left) ? LeftPointerLaser : RightPointerLaser;
}
