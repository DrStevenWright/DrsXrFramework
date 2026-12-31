// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "AnimationRuntime.h"
#include "Camera/CameraComponent.h"
#include "DrsBase/Patterns/DrsCounterfeitBadge.h"
#include "DrsInput/MotionController/DrsMotionControllerInputComponent.h"
#include "DrsXrGame/Config/DrsMotionControllerConfig.h"
#include "DrsXrGame/Config/DrsTrackedHandConfig.h"
#include "DrsXrGame/Config/DrsXrConfigLookup.h"
#include "DrsXrGame/DrsXrGameUtils.h"
#include "DrsXrGame/Hand/DrsHandJoint.h"
#include "DrsXrGame/Hand/DrsHandJointLookup.h"
#include "DrsXrGame/Hand/DrsTrackedHandPose.h"
#include "DrsXrGame/XrComponents/DrsAimPoseComponent.h"
#include "DrsXrGame/XrComponents/DrsBodyComponent.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGame/XrComponents/DrsXrComponentsInterface.h"
#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"
#include "DrsXrGame/XrComponents/DrsXrMotionControllerComponent.h"
#include "DrsXrGameTestTypes.h"
#include "Engine/World.h"
#include "HeadMountedDisplayTypes.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "ReferenceSkeleton.h"
#include "UObject/UnrealType.h"


IMPLEMENT_MODULE(FDefaultModuleImpl, DrsXrGameTests)

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FDrsXrConfigLookupKey::FQuery MakeQuery(const TCHAR* deviceName, const TCHAR* runtimeType)
	{
		FDrsXrConfigLookupKey::FQuery query;
		query.DeviceName = deviceName;
		query.RuntimeType = runtimeType;
		return query;
	}

	FDrsMotionControllerConfigKey::FQuery MakeControllerQuery(const TCHAR* deviceName, const TCHAR* runtimeType, const TCHAR* profile, EDrsHand hand)
	{
		FDrsMotionControllerConfigKey::FQuery query;
		query.DeviceName = deviceName;
		query.RuntimeType = runtimeType;
		query.InteractionProfile = profile;
		query.Hand = hand;
		return query;
	}

	FDrsTrackedHandConfigEntry MakeTrackedHandEntry(const TCHAR* description, TArray<FString> keywords, TArray<FName> runtimes)
	{
		FDrsTrackedHandConfigEntry entry;
		entry.Description = description;
		entry.Key.DeviceNameKeywords = MoveTemp(keywords);
		entry.Key.RuntimeTypes = MoveTemp(runtimes);
		return entry;
	}

	// The bone for a tracked joint (an EHandKeypoint index) in MakeTestHandSkeleton.
	FName GetTestHandBoneName(int32 joint)
	{
		return *FString::Printf(TEXT("Joint_%d"), joint);
	}

	// A joint lookup with a bone name, or 'None', for each tracked joint. Its names are only editable as asset data, so
	// they're set through reflection.
	UDrsHandJointLookup* MakeTestHandJointLookup(TFunctionRef<FName(int32 joint)> getBoneName)
	{
		UDrsHandJointLookup* lookup = NewObject<UDrsHandJointLookup>();
		const FMapProperty* property = FindFProperty<FMapProperty>(UDrsHandJointLookup::StaticClass(), TEXT("JointNames"));
		check(property);

		TMap<EDrsHandJoint, FName>& names = *property->ContainerPtrToValuePtr<TMap<EDrsHandJoint, FName>>(lookup);
		for (int32 joint = 0; joint < EHandKeypointCount; ++joint)
		{
			names.Add(Drs::Hand::ToHandJoint(static_cast<EHandKeypoint>(joint)), getBoneName(joint));
		}

		return lookup;
	}

	// A hand built in code, so the tests don't depend on content: a bone for every tracked joint, parents first, with
	// the palm and each finger's metacarpal on the wrist and each finger joint 3 cm along X from the one before.
	FReferenceSkeleton MakeTestHandSkeleton()
	{
		FReferenceSkeleton skeleton;
		{
			// The modifier finishes the skeleton when it goes out of scope.
			FReferenceSkeletonModifier modifier(skeleton, nullptr);
			const auto addBone = [&modifier, &skeleton](EHandKeypoint joint, EHandKeypoint parent, const FVector& location)
			{
				const int32 parentIndex = (joint == EHandKeypoint::Wrist) ? INDEX_NONE : skeleton.FindRawBoneIndex(GetTestHandBoneName(static_cast<int32>(parent)));
				const FName name = GetTestHandBoneName(static_cast<int32>(joint));
				modifier.Add(FMeshBoneInfo(name, name.ToString(), parentIndex), FTransform(location));
			};

			addBone(EHandKeypoint::Wrist, EHandKeypoint::Wrist, FVector::ZeroVector);
			addBone(EHandKeypoint::Palm, EHandKeypoint::Wrist, FVector(5.0, 0.0, 0.0));

			// Each finger's joints are consecutive keypoints, from its metacarpal to its tip.
			const EHandKeypoint metacarpals[] = { EHandKeypoint::ThumbMetacarpal, EHandKeypoint::IndexMetacarpal, EHandKeypoint::MiddleMetacarpal,
				EHandKeypoint::RingMetacarpal, EHandKeypoint::LittleMetacarpal };
			const EHandKeypoint tips[] = { EHandKeypoint::ThumbTip, EHandKeypoint::IndexTip, EHandKeypoint::MiddleTip, EHandKeypoint::RingTip, EHandKeypoint::LittleTip };
			for (int32 finger = 0; finger < UE_ARRAY_COUNT(metacarpals); ++finger)
			{
				addBone(metacarpals[finger], EHandKeypoint::Wrist, FVector(2.0, (finger - 2) * 2.0, 0.0));
				for (int32 joint = static_cast<int32>(metacarpals[finger]) + 1; joint <= static_cast<int32>(tips[finger]); ++joint)
				{
					addBone(static_cast<EHandKeypoint>(joint), static_cast<EHandKeypoint>(joint - 1), FVector(3.0, 0.0, 0.0));
				}
			}
		}

		return skeleton;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameLookupKeyMatchingTest, "Drs.XrGame.Lookup.KeyMatching", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameLookupKeyMatchingTest::RunTest(const FString& parameters)
{
	FDrsXrConfigLookupKey emptyKey;
	TestTrue(TEXT("An empty key is empty"), emptyKey.IsEmpty());
	TestTrue(TEXT("An empty key matches a known device"), emptyKey.Matches(MakeQuery(TEXT("Meta Quest 3"), TEXT("Oculus"))));
	TestTrue(TEXT("An empty key matches an unknown device"), emptyKey.Matches(MakeQuery(TEXT(""), TEXT(""))));

	FDrsXrConfigLookupKey questKey;
	questKey.DeviceNameKeywords = { TEXT("quest") };
	TestFalse(TEXT("A key with a keyword isn't empty"), questKey.IsEmpty());
	TestTrue(TEXT("Device keywords ignore case"), questKey.Matches(MakeQuery(TEXT("Meta Quest 3"), TEXT("Oculus"))));
	TestFalse(TEXT("A keyword doesn't match another device"), questKey.Matches(MakeQuery(TEXT("PICO 4"), TEXT("Android"))));
	TestFalse(TEXT("A keyword never matches an unknown device"), questKey.Matches(MakeQuery(TEXT(""), TEXT("Oculus"))));

	FDrsXrConfigLookupKey ignoredKey;
	ignoredKey.DeviceNameKeywords = { FString() };
	ignoredKey.RuntimeTypes = { NAME_None };
	TestTrue(TEXT("Empty keywords and None runtimes are ignored"), ignoredKey.IsEmpty());
	TestTrue(TEXT("A key of ignored values matches anything"), ignoredKey.Matches(MakeQuery(TEXT(""), TEXT(""))));

	FDrsXrConfigLookupKey androidKey;
	androidKey.RuntimeTypes = { TEXT("Android") };
	TestTrue(TEXT("A runtime matches"), androidKey.Matches(MakeQuery(TEXT("PICO 4"), TEXT("Android"))));
	TestFalse(TEXT("A runtime doesn't match another runtime"), androidKey.Matches(MakeQuery(TEXT("Meta Quest 3"), TEXT("Oculus"))));
	TestFalse(TEXT("A runtime never matches an unknown runtime"), androidKey.Matches(MakeQuery(TEXT("Meta Quest 3"), TEXT(""))));

	const TCHAR* touchPlus = TEXT("/interaction_profiles/meta/touch_controller_plus");
	FDrsMotionControllerConfigKey controllerKey;
	controllerKey.InteractionProfiles = { touchPlus };
	controllerKey.Hands = EDrsHandMask::Right;
	TestFalse(TEXT("A controller key with a profile isn't empty"), controllerKey.IsEmpty());
	TestTrue(TEXT("A profile and hand match"), controllerKey.Matches(MakeControllerQuery(TEXT("Meta Quest 3"), TEXT("Oculus"), touchPlus, EDrsHand::Right)));
	TestFalse(TEXT("A right-hand key doesn't match the left hand"), controllerKey.Matches(MakeControllerQuery(TEXT("Meta Quest 3"), TEXT("Oculus"), touchPlus, EDrsHand::Left)));
	TestFalse(TEXT("A profile never matches an unknown profile"), controllerKey.Matches(MakeControllerQuery(TEXT("Meta Quest 3"), TEXT("Oculus"), TEXT(""), EDrsHand::Right)));

	FDrsMotionControllerConfigKey noHandsKey;
	noHandsKey.Hands = EDrsHandMask::None;
	TestFalse(TEXT("A key for neither hand isn't empty"), noHandsKey.IsEmpty());
	TestFalse(TEXT("A key for neither hand never matches"), noHandsKey.Matches(MakeControllerQuery(TEXT(""), TEXT(""), TEXT(""), EDrsHand::Left)));
	TestTrue(TEXT("A default controller key is empty"), FDrsMotionControllerConfigKey().IsEmpty());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameLookupFirstMatchTest, "Drs.XrGame.Lookup.FirstMatch", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameLookupFirstMatchTest::RunTest(const FString& parameters)
{
	const TArray<FDrsTrackedHandConfigEntry> entries =
	{
		MakeTrackedHandEntry(TEXT("PICO"), { TEXT("Pico") }, {}),
		MakeTrackedHandEntry(TEXT("Quest on Android"), { TEXT("Quest") }, { TEXT("Android") }),
		MakeTrackedHandEntry(TEXT("Quest"), { TEXT("Quest") }, {}),
		MakeTrackedHandEntry(TEXT("Default"), {}, {}),
	};

	const auto findDescription = [&entries](const FDrsXrConfigLookupKey::FQuery& query)
	{
		const FDrsTrackedHandConfigEntry* entry = Drs::XrConfig::FindFirstEntry(entries, query);
		return entry ? entry->Description : FString();
	};

	TestEqual(TEXT("The first matching entry wins"), findDescription(MakeQuery(TEXT("Meta Quest 3"), TEXT("Android"))), FString(TEXT("Quest on Android")));
	TestEqual(TEXT("Later entries match when earlier ones don't"), findDescription(MakeQuery(TEXT("Meta Quest 3"), TEXT("Oculus"))), FString(TEXT("Quest")));
	TestEqual(TEXT("An empty key acts as the default"), findDescription(MakeQuery(TEXT("Valve Index"), TEXT("SteamVR"))), FString(TEXT("Default")));
	TestNull(TEXT("No entries, no match"), Drs::XrConfig::FindFirstEntry(TArray<FDrsTrackedHandConfigEntry>(), MakeQuery(TEXT("Meta Quest 3"), TEXT("Oculus"))));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameLookupMirroredHandTest, "Drs.XrGame.Lookup.MirroredHand", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameLookupMirroredHandTest::RunTest(const FString& parameters)
{
	FDrsMotionControllerConfigKey bothKey;
	TestEqual(TEXT("An entry for both hands is authored for the left"), bothKey.GetAuthoredHand(), EDrsHand::Left);
	TestTrue(TEXT("An entry for both hands serves the right hand"), bothKey.Matches(MakeControllerQuery(TEXT(""), TEXT(""), TEXT(""), EDrsHand::Right)));

	FDrsMotionControllerConfigKey rightKey;
	rightKey.Hands = EDrsHandMask::Right;
	TestEqual(TEXT("A right-only entry is authored for the right"), rightKey.GetAuthoredHand(), EDrsHand::Right);

	// A pair of controller transforms that are mirror images of each other.
	const FTransform left(FRotator(0.0, 0.0, -90.0), FVector(-6.64, -1.83, 0.0));
	const FTransform right(FRotator(0.0, 0.0, 90.0), FVector(-6.64, 1.83, 0.0));
	const FTransform mirrored = Drs::XrGame::MirrorHandRelativeTransform(left);
	TestTrue(TEXT("Mirrored location"), mirrored.GetLocation().Equals(right.GetLocation(), 1e-4));
	TestTrue(TEXT("Mirrored rotation"), mirrored.GetRotation().Equals(right.GetRotation(), 1e-4));

	const FTransform skewed(FRotator(20.0, 35.0, -50.0), FVector(3.0, -4.0, 5.0), FVector(1.0, 2.0, 3.0));
	const FTransform roundTrip = Drs::XrGame::MirrorHandRelativeTransform(Drs::XrGame::MirrorHandRelativeTransform(skewed));
	TestTrue(TEXT("Mirroring twice gives the original"), roundTrip.Equals(skewed, 1e-4));

	const FQuat quatMirror = Drs::XrGame::MirrorHandRelativeRotation(skewed.GetRotation());
	const FQuat rotatorMirror = Drs::XrGame::MirrorHandRelativeRotation(skewed.Rotator()).Quaternion();
	TestTrue(TEXT("The quaternion and rotator mirrors agree"), quatMirror.Equals(rotatorMirror, 1e-4) || quatMirror.Equals(-rotatorMirror, 1e-4));

	// Hand placement mirrors only a config's offset, relying on the other hand's mirrored socket to mirror the result.
	// That needs mirroring to commute with composition and inversion. Unit scale, since FTransform can't compose
	// non-uniform scale under rotation exactly.
	using Drs::XrGame::MirrorHandRelativeTransform;
	const FTransform a(FRotator(0.0, 0.0, 90.0), FVector(4.75, 0.0, -1.67));
	const FTransform b(FRotator(5.0, -10.0, 15.0), FVector(1.0, -0.5, 0.25));
	TestTrue(TEXT("Mirroring commutes with composition"), MirrorHandRelativeTransform(a * b).Equals(MirrorHandRelativeTransform(a) * MirrorHandRelativeTransform(b), 1e-4));
	TestTrue(TEXT("Mirroring commutes with inversion"), MirrorHandRelativeTransform(a.Inverse()).Equals(MirrorHandRelativeTransform(a).Inverse(), 1e-4));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameHandJointParentsTest, "Drs.XrGame.HandJoint.Parents", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameHandJointParentsTest::RunTest(const FString& parameters)
{
	using Drs::Hand::GetParentHandJoint;

	TestEqual(TEXT("The wrist is the root"), GetParentHandJoint(EDrsHandJoint::Wrist), EDrsHandJoint::Invalid);
	TestEqual(TEXT("The palm hangs from the wrist"), GetParentHandJoint(EDrsHandJoint::Palm), EDrsHandJoint::Wrist);
	TestEqual(TEXT("A metacarpal hangs from the wrist"), GetParentHandJoint(EDrsHandJoint::LittleMetacarpal), EDrsHandJoint::Wrist);
	TestEqual(TEXT("A finger joint hangs from the one before"), GetParentHandJoint(EDrsHandJoint::IndexTip), EDrsHandJoint::IndexDistal);
	TestEqual(TEXT("The palm socket hangs from the palm"), GetParentHandJoint(EDrsHandJoint::PalmSocket), EDrsHandJoint::Palm);
	TestEqual(TEXT("The index tip socket hangs from the index tip"), GetParentHandJoint(EDrsHandJoint::IndexTipSocket), EDrsHandJoint::IndexTip);
	TestEqual(TEXT("The wrist socket hangs from the wrist"), GetParentHandJoint(EDrsHandJoint::WristSocket), EDrsHandJoint::Wrist);
	TestEqual(TEXT("The aim socket hangs from the wrist"), GetParentHandJoint(EDrsHandJoint::AimSocket), EDrsHandJoint::Wrist);

	for (int32 index = 0; index < Drs::Hand::HandJointCount; ++index)
	{
		const EDrsHandJoint joint = static_cast<EDrsHandJoint>(index);
		EDrsHandJoint current = joint;
		int32 steps = 0;
		while (current != EDrsHandJoint::Wrist && current != EDrsHandJoint::Invalid && steps <= Drs::Hand::HandJointCount)
		{
			current = GetParentHandJoint(current);
			++steps;
		}

		TestEqual(FString::Printf(TEXT("Joint %d's parents end at the wrist"), index), current, EDrsHandJoint::Wrist);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameHandJointKeypointMappingTest, "Drs.XrGame.HandJoint.KeypointMapping", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameHandJointKeypointMappingTest::RunTest(const FString& parameters)
{
	for (int32 index = 0; index < EHandKeypointCount; ++index)
	{
		const EHandKeypoint keypoint = static_cast<EHandKeypoint>(index);
		const EDrsHandJoint joint = Drs::Hand::ToHandJoint(keypoint);
		const TOptional<EHandKeypoint> roundTrip = Drs::Hand::ToHandKeypoint(joint);
		TestTrue(FString::Printf(TEXT("Keypoint %d maps to a tracked joint"), index), Drs::Hand::IsTrackedHandJoint(joint));
		TestTrue(FString::Printf(TEXT("Keypoint %d maps back"), index), roundTrip.IsSet() && roundTrip.GetValue() == keypoint);
	}

	TestFalse(TEXT("A DRS socket has no keypoint"), Drs::Hand::ToHandKeypoint(EDrsHandJoint::AimSocket).IsSet());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameHandMeshVotesTest, "Drs.XrGame.HandMesh.Votes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameHandMeshVotesTest::RunTest(const FString& parameters)
{
	UDrsHandMeshComponent* handMesh = NewObject<UDrsHandMeshComponent>();
	handMesh->SetHand(EDrsHand::Right);

	// Hiding lasts while any reason hides the handMesh.
	handMesh->HideHand(true, TEXT("A"));
	handMesh->HideHand(true, TEXT("B"));
	handMesh->HideHand(false, TEXT("A"));
	TestTrue(TEXT("Still hidden by B"), handMesh->IsHandHidden() && handMesh->IsHandHiddenForReason(TEXT("B")) && !handMesh->IsHandHiddenForReason(TEXT("A")));
	TestFalse(TEXT("Hidden hands aren't visible"), handMesh->IsVisible());
	handMesh->HideHand(false, TEXT("B"));
	TestTrue(TEXT("Shown once no reason hides it"), !handMesh->IsHandHidden() && handMesh->IsVisible());

	// Hiding fades only once play has begun; before then it is instant, whatever the fade time.
	handMesh->HideHand(true, TEXT("A"), 1.0f);
	TestFalse(TEXT("Hidden at once before play"), handMesh->IsVisible());
	handMesh->HideHand(false, TEXT("A"), 1.0f);
	TestTrue(TEXT("Shown at once before play"), handMesh->IsVisible());

	// The hidden event follows the votes, once per change of the handMesh's hidden state.
	UDrsXrGameTestHiddenListener* listener = NewObject<UDrsXrGameTestHiddenListener>();
	handMesh->OnHandHiddenChanged.AddDynamic(listener, &UDrsXrGameTestHiddenListener::HandleHandHiddenChanged);
	handMesh->HideHand(true, TEXT("A"));
	handMesh->HideHand(true, TEXT("B"));
	handMesh->HideHand(false, TEXT("A"));
	handMesh->HideHand(false, TEXT("B"));
	TestEqual(TEXT("One event per change"), listener->Events, TArray<bool>({ true, false }));
	handMesh->OnHandHiddenChanged.RemoveAll(listener);

	// Hiding doesn't propagate: only children tagged to hide with the handMesh do.
	USceneComponent* tagged = NewObject<USceneComponent>();
	tagged->ComponentTags.Add(Drs::Hand::HideWithHandTag);
	tagged->AttachToComponent(handMesh, FAttachmentTransformRules::KeepRelativeTransform);
	USceneComponent* untagged = NewObject<USceneComponent>();
	untagged->AttachToComponent(handMesh, FAttachmentTransformRules::KeepRelativeTransform);
	handMesh->HideHand(true, TEXT("A"));
	TestTrue(TEXT("A tagged child hides with the hand"), tagged->bHiddenInGame);
	TestTrue(TEXT("An untagged child doesn't"), !untagged->bHiddenInGame && untagged->IsVisible());
	handMesh->HideHand(false, TEXT("A"));
	TestFalse(TEXT("A tagged child shows with the hand"), tagged->bHiddenInGame);
	tagged->DetachFromComponent(FDetachmentTransformRules::KeepRelativeTransform);
	untagged->DetachFromComponent(FDetachmentTransformRules::KeepRelativeTransform);

	// A hidden handMesh has no collision, and gets back what it had, or what was set meanwhile, when shown.
	TestEqual(TEXT("Hands collide by default"), handMesh->GetCollisionEnabled(), ECollisionEnabled::QueryAndPhysics);
	handMesh->HideHand(true, TEXT("A"));
	TestEqual(TEXT("Hidden hands don't collide"), handMesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	handMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TestEqual(TEXT("Still none while hidden"), handMesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestTrue(TEXT("But it will collide when shown"), handMesh->IsHandCollisionEnabled());
	handMesh->HideHand(false, TEXT("A"));
	TestEqual(TEXT("Shown with the collision set while hidden"), handMesh->GetCollisionEnabled(), ECollisionEnabled::QueryOnly);

	// The newest colour wins, and withdrawing it falls back to the next newest, then the handMesh's default.
	TestEqual(TEXT("No colour reason by default"), handMesh->GetReasonForCurrentHandColour(), FName());
	handMesh->SetHandColour(FLinearColor::Red, TEXT("A"));
	handMesh->SetHandColour(FLinearColor::Green, TEXT("B"));
	TestEqual(TEXT("The newest reason's colour"), handMesh->GetReasonForCurrentHandColour(), FName(TEXT("B")));
	handMesh->UnsetHandColour(TEXT("B"));
	TestEqual(TEXT("Back to the older reason"), handMesh->GetReasonForCurrentHandColour(), FName(TEXT("A")));
	handMesh->UnsetHandColour(TEXT("A"));
	TestEqual(TEXT("Back to the default"), handMesh->GetReasonForCurrentHandColour(), FName());

	// Each mode has its own default transform, which a mode change applies unless code controls the transform.
	const auto setMode = [handMesh](EDrsXrControllerMode mode) { handMesh->SetControllerMode(Drs::CounterfeitBadge<UDrsXrManagerComponent>(), mode); };
	const FTransform controllerTransform(FRotator(0.0, 0.0, 90.0), FVector(-6.64, 1.83, 0.0));
	handMesh->SetControllerRelativeTransform(controllerTransform);
	TestTrue(TEXT("Controller mode transform"), handMesh->GetRelativeTransform().Equals(controllerTransform));
	setMode(EDrsXrControllerMode::TrackedHand);
	TestTrue(TEXT("Tracked mode transform"), handMesh->IsHandTracking() && handMesh->GetRelativeTransform().Equals(FTransform::Identity));
	setMode(EDrsXrControllerMode::Unknown);
	TestTrue(TEXT("Unknown keeps the mode"), handMesh->IsHandTracking());

	handMesh->RequestControlOfHandTransform(TEXT("Grab"));
	const FTransform moved(FVector(10.0, 0.0, 0.0));
	handMesh->SetRelativeTransform(moved);
	setMode(EDrsXrControllerMode::PhysicalController);
	TestTrue(TEXT("Controlled hands keep their transform"), handMesh->IsHandTransformOverridden() && handMesh->GetRelativeTransform().Equals(moved));
	TestTrue(TEXT("Error from the default"), handMesh->GetLocalErrorTransform().Equals(moved.GetRelativeTransform(controllerTransform)));
	handMesh->ReleaseControlOfHandTransform(TEXT("Grab"), 0.0f);
	TestTrue(TEXT("An instant release snaps back"), !handMesh->IsHandTransformOverridden() && handMesh->GetRelativeTransform().Equals(controllerTransform));

	handMesh->RequestControlOfHandTransform(TEXT("Grab"));
	handMesh->ReleaseControlOfHandTransform(TEXT("Grab"), 0.5f);
	TestTrue(TEXT("A timed release is still overridden while it returns"), handMesh->IsHandTransformOverridden());

	// The transform a hand is first registered with is its controller mode's, and later registrations keep it.
	UWorld* world = UWorld::CreateWorld(EWorldType::Inactive, false);
	UDrsHandMeshComponent* placed = NewObject<UDrsHandMeshComponent>(world->SpawnActor<AActor>());
	placed->SetRelativeTransform(controllerTransform);
	placed->RegisterComponent();
	TestTrue(TEXT("Read when first registered"), placed->GetControllerRelativeTransform().Equals(controllerTransform));
	placed->SetRelativeTransform(moved);
	placed->ReregisterComponent();
	TestTrue(TEXT("Not read again"), placed->GetControllerRelativeTransform().Equals(controllerTransform));

	UDrsHandMeshComponent* preset = NewObject<UDrsHandMeshComponent>(world->SpawnActor<AActor>());
	preset->SetControllerRelativeTransform(controllerTransform);
	preset->SetRelativeTransform(moved);
	preset->RegisterComponent();
	TestTrue(TEXT("A transform set before registration is kept"), preset->GetControllerRelativeTransform().Equals(controllerTransform));
	world->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameXrComponentsValidateTest, "Drs.XrGame.XrComponents.Validate", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameXrComponentsValidateTest::RunTest(const FString& parameters)
{
	// Built and attached as a pawn would, with the palm, wrist and fingertip left for the manager to attach.
	const auto makeHand = [](EDrsHand hand, USceneComponent* trackingOrigin)
	{
		FDrsXrHandComponents components;
		components.MotionController = NewObject<UDrsXrMotionControllerComponent>();
		components.MotionController->SetHand(hand);
		components.MotionController->SetupAttachment(trackingOrigin);
		components.HandMesh = NewObject<UDrsHandMeshComponent>();
		components.HandMesh->SetHand(hand);
		components.HandMesh->SetupAttachment(components.MotionController);
		components.MotionInput = NewObject<UDrsMotionControllerInputComponent>();
		components.MotionInput->SetHand(hand);
		components.PointerAim = NewObject<UDrsAimPoseComponent>();
		components.PointerAim->SetHand(hand);
		components.PointerAim->SetupAttachment(components.HandMesh);
		components.Palm = NewObject<USceneComponent>();
		components.Wrist = NewObject<USceneComponent>();
		components.Fingertip = NewObject<USceneComponent>();
		return components;
	};

	const auto makeComponents = [&makeHand]()
	{
		FDrsXrComponents components;
		components.TrackingOrigin = NewObject<USceneComponent>();
		components.Camera = NewObject<UCameraComponent>();
		components.Camera->SetupAttachment(components.TrackingOrigin);
		components.Body = NewObject<UDrsBodyComponent>();
		components.Body->SetupAttachment(components.TrackingOrigin);
		components.Left = makeHand(EDrsHand::Left, components.TrackingOrigin);
		components.Right = makeHand(EDrsHand::Right, components.TrackingOrigin);
		return components;
	};

	// The whole set: valid only when complete, and a failure always says why.
	const auto testInvalid = [this](const TCHAR* what, const FDrsXrComponents& components)
	{
		FString errors;
		TestFalse(what, components.Validate(errors));
		TestFalse(FString::Printf(TEXT("%s is explained"), what), errors.IsEmpty());
	};

	FString errors;
	TestTrue(TEXT("Valid with every component"), makeComponents().Validate(errors));
	TestTrue(TEXT("No errors when valid"), errors.IsEmpty());

	FDrsXrComponents components = makeComponents();
	components.TrackingOrigin = nullptr;
	testInvalid(TEXT("Without a tracking origin"), components);

	components = makeComponents();
	components.Camera = nullptr;
	testInvalid(TEXT("Without a camera"), components);

	components = makeComponents();
	components.Body = nullptr;
	testInvalid(TEXT("Without a body"), components);

	components = makeComponents();
	components.Camera = NewObject<UCameraComponent>();
	testInvalid(TEXT("With a camera off the tracking origin"), components);

	components = makeComponents();
	components.Right.Palm = nullptr;
	testInvalid(TEXT("With a hand component missing"), components);

	components = makeComponents();
	components.Left = makeHand(EDrsHand::Right, components.TrackingOrigin);
	testInvalid(TEXT("With a hand's components set for the other hand"), components);

	// A hand: each problem is reported once, in its own category.
	components = makeComponents();
	FDrsXrComponents::FErrors handErrors;
	TestTrue(TEXT("A complete hand is valid"), components.ValidateHand(EDrsHand::Left, handErrors) && handErrors.IsEmpty());

	FDrsXrHandComponents& hand = components.Left;
	hand = makeHand(EDrsHand::Left, components.TrackingOrigin);
	hand.MotionInput = nullptr;
	hand.Palm = nullptr;
	hand.Fingertip = nullptr;
	handErrors = FDrsXrComponents::FErrors();
	TestFalse(TEXT("A hand with components missing is invalid"), components.ValidateHand(EDrsHand::Left, handErrors));
	TestEqual(TEXT("Each missing component is reported"), handErrors.Missing.Num(), 3);
	TestTrue(TEXT("Only as missing"), handErrors.BadAttachment.IsEmpty() && handErrors.BadHand.IsEmpty());

	hand = makeHand(EDrsHand::Right, components.TrackingOrigin);
	handErrors = FDrsXrComponents::FErrors();
	TestFalse(TEXT("A hand set for the other hand is invalid"), components.ValidateHand(EDrsHand::Left, handErrors));
	TestEqual(TEXT("Each component with a hand is reported"), handErrors.BadHand.Num(), 4);
	TestTrue(TEXT("Only as set for the other hand"), handErrors.Missing.IsEmpty() && handErrors.BadAttachment.IsEmpty());

	// A hand mesh attached elsewhere is reported, and so is the pointer aim still attached to the old one.
	hand = makeHand(EDrsHand::Left, components.TrackingOrigin);
	hand.HandMesh = NewObject<UDrsHandMeshComponent>();
	hand.HandMesh->SetHand(EDrsHand::Left);
	hand.HandMesh->SetupAttachment(components.TrackingOrigin);
	handErrors = FDrsXrComponents::FErrors();
	TestFalse(TEXT("A hand attached wrongly is invalid"), components.ValidateHand(EDrsHand::Left, handErrors));
	TestEqual(TEXT("Each wrong attachment is reported"), handErrors.BadAttachment.Num(), 2);
	TestTrue(TEXT("Only as attached wrongly"), handErrors.Missing.IsEmpty() && handErrors.BadHand.IsEmpty());

	// A missing component's attachment isn't also reported.
	hand = makeHand(EDrsHand::Left, components.TrackingOrigin);
	hand.MotionController = nullptr;
	handErrors = FDrsXrComponents::FErrors();
	components.ValidateHand(EDrsHand::Left, handErrors);
	TestTrue(TEXT("A missing parent is reported only as missing"), handErrors.Missing.Num() == 1 && handErrors.BadAttachment.IsEmpty());

	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameHandPoseTest, "Drs.XrGame.HandPose", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameHandPoseTest::RunTest(const FString& parameters)
{
	// A hand's rest shape: every tracked joint has a bone, parents first, and the finger bones stretch.
	const FReferenceSkeleton skeleton = MakeTestHandSkeleton();
	const Drs::TrackedHand::FRestShape shape = Drs::TrackedHand::BuildRestShape(skeleton, *MakeTestHandJointLookup(GetTestHandBoneName));
	TestEqual(TEXT("Every tracked joint has a bone"), shape.Bones.Num(), EHandKeypointCount);
	TestTrue(TEXT("The fingers have a length at rest"), shape.RestFingerLength > 10.0f);
	TestEqual(TEXT("Every finger but the thumb has a palm bone pair"), Drs::TrackedHand::FindPalmBones(shape).Num(), 4);

	bool isParentFirst = true;
	int32 stretchedBones = 0;
	for (int32 index = 0; index < shape.Bones.Num(); ++index)
	{
		isParentFirst &= (index == 0) || shape.Bones[index - 1].BoneIndex < shape.Bones[index].BoneIndex;
		stretchedBones += (shape.Bones[index].LengthAxis != INDEX_NONE) ? 1 : 0;
	}

	TestTrue(TEXT("Bones are sorted parents first"), isParentFirst);
	TestEqual(TEXT("Every finger bone but the tips stretches"), stretchedBones, EHandKeypointCount - 7);

	// Joints at the rest pose fit the skeleton exactly: no thickness or length change.
	TArray<FVector> restLocations;
	restLocations.Init(FVector::ZeroVector, EHandKeypointCount);
	for (const Drs::TrackedHand::FBone& bone : shape.Bones)
	{
		restLocations[bone.Joint] = FAnimationRuntime::GetComponentSpaceTransformRefPose(skeleton, bone.BoneIndex).GetLocation();
	}

	TestEqual(TEXT("Rest finger length matches"), Drs::TrackedHand::GetTotalFingerLength(restLocations), shape.RestFingerLength, 0.01f);
	using Drs::TrackedHand::EFinger;
	const TStaticArray<float, Drs::TrackedHand::EFingerCount> fingerLengths = Drs::TrackedHand::GetFingerLengths(restLocations);
	const float indexLength = FVector::Dist(restLocations[static_cast<int32>(EHandKeypoint::IndexProximal)], restLocations[static_cast<int32>(EHandKeypoint::IndexIntermediate)])
		+ FVector::Dist(restLocations[static_cast<int32>(EHandKeypoint::IndexIntermediate)], restLocations[static_cast<int32>(EHandKeypoint::IndexDistal)])
		+ FVector::Dist(restLocations[static_cast<int32>(EHandKeypoint::IndexDistal)], restLocations[static_cast<int32>(EHandKeypoint::IndexTip)]);
	TestEqual(TEXT("A finger runs from its proximal joint to its tip"), fingerLengths[static_cast<int32>(EFinger::Index)], indexLength, 0.01f);
	TestEqual(TEXT("The total leaves out the thumb"), shape.RestFingerLength, fingerLengths[static_cast<int32>(EFinger::Index)] + fingerLengths[static_cast<int32>(EFinger::Middle)]
		+ fingerLengths[static_cast<int32>(EFinger::Ring)] + fingerLengths[static_cast<int32>(EFinger::Little)], 0.01f);
	TestEqual(TEXT("Rest thickness scale is 1"), Drs::TrackedHand::GetThicknessScale(shape, restLocations), 1.0f, 0.001f);
	for (const Drs::TrackedHand::FBone& bone : shape.Bones)
	{
		TestTrue(FString::Printf(TEXT("Joint %d rest scale is 1"), bone.Joint), Drs::TrackedHand::GetBoneScale(bone, restLocations, 1.0f).Equals(FVector::OneVector, 0.001f));
	}

	// A hand scaled about the wrist is thicker by the same factor, and its bones keep their rest length.
	TArray<FVector> scaledLocations = restLocations;
	Drs::TrackedHand::ScaleAboutWrist(scaledLocations, 1.2f);
	TestTrue(TEXT("The wrist stays put"), scaledLocations[static_cast<int32>(EHandKeypoint::Wrist)].Equals(restLocations[static_cast<int32>(EHandKeypoint::Wrist)]));
	const float thickness = Drs::TrackedHand::GetThicknessScale(shape, scaledLocations);
	TestEqual(TEXT("Scaled thickness"), thickness, 1.2f, 0.001f);
	TestTrue(TEXT("Scaled bones need no extra stretch"), Drs::TrackedHand::GetBoneScale(shape.Bones[2], scaledLocations, thickness).Equals(FVector(1.2f), 0.001f));

	// The wrist is placed behind the knuckles at the mesh's palm length, scaled, wherever the runtime put it.
	const int32 wristIndex = static_cast<int32>(EHandKeypoint::Wrist);
	const int32 middleProximal = static_cast<int32>(EHandKeypoint::MiddleProximal);
	TArray<FVector> fittedLocations = restLocations;
	Drs::TrackedHand::FitWristToKnuckles(shape, fittedLocations, 1.0f);
	TestTrue(TEXT("A rest wrist stays put"), fittedLocations[wristIndex].Equals(restLocations[wristIndex], 0.001f));

	const FVector palmDirection = (restLocations[wristIndex] - restLocations[middleProximal]).GetSafeNormal();
	fittedLocations[wristIndex] += palmDirection * 2.0f;
	Drs::TrackedHand::FitWristToKnuckles(shape, fittedLocations, 1.2f);
	TestEqual(TEXT("A wrist placed too far back moves to the scaled palm length"), Drs::TrackedHand::GetPalmLength(fittedLocations), shape.RestPalmLength * 1.2f, 0.001f);
	TestTrue(TEXT("The wrist stays on the line from the knuckle"), (fittedLocations[wristIndex] - restLocations[middleProximal]).GetSafeNormal().Equals(palmDirection, 0.001f));

	// Smoothing passes the first frame through, then trails behind a moved finger without separating the bones.
	TArray<FQuat> rotations;
	rotations.Init(FQuat::Identity, EHandKeypointCount);
	TArray<FVector> locations = restLocations;
	// No catch-up gain: with it, a joint far behind (past PoseBlendMaxError) snaps to its target.
	FDrsTrackedHandPoseBlend blend;
	blend.RootBlendSpeed = 0.0f;
	blend.PoseBlendGainFactor = 0.0f;
	Drs::TrackedHand::FBlendState state;
	Drs::TrackedHand::BlendPose(blend, state, FTransform::Identity, rotations, locations, 1.0f / 72.0f);
	TestTrue(TEXT("First frame passes through"), locations[10].Equals(restLocations[10]) && state.bIsPoseInitialised);

	const int32 indexProximal = static_cast<int32>(EHandKeypoint::IndexProximal);
	TArray<FQuat> bentRotations;
	bentRotations.Init(FQuat::Identity, EHandKeypointCount);
	for (int32 joint = indexProximal; joint <= static_cast<int32>(EHandKeypoint::IndexTip); ++joint)
	{
		bentRotations[joint] = FQuat(FVector::YAxisVector, FMath::DegreesToRadians(40.0f));
	}

	TArray<FVector> bentLocations = restLocations;
	Drs::TrackedHand::BlendPose(blend, state, FTransform::Identity, bentRotations, bentLocations, 1.0f / 72.0f);
	const float trailing = FMath::RadiansToDegrees(bentRotations[indexProximal].AngularDistance(FQuat(FVector::YAxisVector, FMath::DegreesToRadians(40.0f))));
	TestTrue(TEXT("A moved finger trails behind"), trailing > 1.0f);
	const float boneLength = FVector::Dist(bentLocations[indexProximal], bentLocations[indexProximal + 1]);
	TestEqual(TEXT("Bones stay joined"), boneLength, static_cast<float>(FVector::Dist(restLocations[indexProximal], restLocations[indexProximal + 1])), 0.01f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGameHandPoseMirrorTest, "Drs.XrGame.HandPoseMirror", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGameHandPoseMirrorTest::RunTest(const FString& parameters)
{
	using Drs::XrGame::MirrorHandLocalPose;
	using Drs::XrGame::MirrorHandRelativeRotation;

	// Two small hands, built here rather than loaded, with their bones in different orders and at their own rest
	// locations, and a bone that follows no joint.
	const auto makeSkeleton = [](std::initializer_list<TPair<const TCHAR*, FVector>> bones)
	{
		FReferenceSkeleton skeleton;
		{
			// The modifier finishes the skeleton when it goes out of scope.
			FReferenceSkeletonModifier modifier(skeleton, nullptr);
			for (const TPair<const TCHAR*, FVector>& bone : bones)
			{
				const int32 parent = (skeleton.GetRawBoneNum() == 0) ? INDEX_NONE : 0;
				modifier.Add(FMeshBoneInfo(bone.Key, bone.Key, parent), FTransform(bone.Value));
			}
		}

		return skeleton;
	};

	const FReferenceSkeleton left = makeSkeleton({ { TEXT("Wrist_L"), FVector::ZeroVector }, { TEXT("Thumb_L"), FVector(2.0, -3.0, 0.0) },
		{ TEXT("Index_L"), FVector(9.0, -2.0, 0.0) }, { TEXT("Extra_L"), FVector(1.0, 1.0, 1.0) } });
	const FReferenceSkeleton right = makeSkeleton({ { TEXT("Wrist_R"), FVector::ZeroVector }, { TEXT("Extra_R"), FVector(1.0, 1.0, 1.0) },
		{ TEXT("Index_R"), FVector(10.0, 2.0, 0.0) }, { TEXT("Thumb_R"), FVector(2.5, 3.0, 0.0) } });

	const auto boneNames = [](const TCHAR* side)
	{
		return [side](int32 joint) -> FName
		{
			switch (static_cast<EHandKeypoint>(joint))
			{
			case EHandKeypoint::Wrist: return *FString::Printf(TEXT("Wrist_%s"), side);
			case EHandKeypoint::ThumbMetacarpal: return *FString::Printf(TEXT("Thumb_%s"), side);
			case EHandKeypoint::IndexProximal: return *FString::Printf(TEXT("Index_%s"), side);
			default: return NAME_None;
			}
		};
	};

	const UDrsHandJointLookup& leftJoints = *MakeTestHandJointLookup(boneNames(TEXT("L")));
	const UDrsHandJointLookup& rightJoints = *MakeTestHandJointLookup(boneNames(TEXT("R")));

	const int32 indexBone = left.FindBoneIndex(TEXT("Index_L"));
	const int32 thumbBone = left.FindBoneIndex(TEXT("Thumb_L"));
	TArray<FTransform> leftPose = left.GetRefBonePose();

	// A left pose with a curled index and a turned thumb.
	leftPose[indexBone].SetRotation(leftPose[indexBone].GetRotation() * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(60.0f)));
	leftPose[thumbBone].SetRotation(leftPose[thumbBone].GetRotation() * FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(25.0f)));

	// Mirrored to the right, each joint's bone takes the mirrored rotation, and bones keep their own lengths.
	const TArray<FTransform> rightPose = MirrorHandLocalPose(left, leftJoints, leftPose, right, rightJoints);
	TestEqual(TEXT("A transform for every right bone"), rightPose.Num(), right.GetNum());
	const int32 rightIndexBone = right.FindBoneIndex(TEXT("Index_R"));
	TestTrue(TEXT("The right index takes the mirrored rotation"), rightPose[rightIndexBone].GetRotation().Equals(MirrorHandRelativeRotation(leftPose[indexBone].GetRotation()), 1.0e-4f));
	TestTrue(TEXT("The right index keeps its own rest location"), rightPose[rightIndexBone].GetLocation().Equals(right.GetRefBonePose()[rightIndexBone].GetLocation()));
	const int32 rightExtraBone = right.FindBoneIndex(TEXT("Extra_R"));
	TestTrue(TEXT("A bone that follows no joint keeps its rest pose"), rightPose[rightExtraBone].Equals(right.GetRefBonePose()[rightExtraBone]));

	// Mirrored back, the pose's rotations return.
	const TArray<FTransform> roundTrip = MirrorHandLocalPose(right, rightJoints, rightPose, left, leftJoints);
	TestTrue(TEXT("The index returns"), roundTrip[indexBone].GetRotation().Equals(leftPose[indexBone].GetRotation(), 1.0e-4f));
	TestTrue(TEXT("The thumb returns"), roundTrip[thumbBone].GetRotation().Equals(leftPose[thumbBone].GetRotation(), 1.0e-4f));

	return true;
}

#endif
