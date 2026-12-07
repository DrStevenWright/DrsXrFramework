// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsHandPoseAssetUtils.h"

#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimSequence.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "DrsBase/DrsLog.h"
#include "DrsXrGame/DrsHandJointLookup.h"
#include "DrsXrGame/DrsXrGame.h"
#include "DrsXrGame/DrsXrGameUtils.h"
#include "DrsXrGameEditor/DrsXrGameEditorSettings.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

#define LOCTEXT_NAMESPACE "DrsHandPoseAssetUtils"

namespace
{
	// The first free name baseName_001, baseName_002… in a folder, as a package name and an asset name.
	bool FindFreePoseName(const FString& folder, const FString& baseName, FString& outPackageName, FString& outAssetName)
	{
		for (int32 number = 1; number < 1000; ++number)
		{
			const FString assetName = FString::Printf(TEXT("%s_%03d"), *baseName, number);
			const FString packageName = folder / assetName;
			if (!FPackageName::DoesPackageExist(packageName) && !FindPackage(nullptr, *packageName))
			{
				outPackageName = packageName;
				outAssetName = assetName;
				return true;
			}
		}

		return false;
	}

	// The name of the other hand's copy, for toHand. Swaps every _L or _R marker that ends the name or is followed by an
	// underscore (AS_Fist_L, AS_HandPose_L_001), and every whole word Left or left, Right or right (AS_LeftFist,
	// AS_Fist_left), from the other hand to toHand. If none is found, adds toHand's marker.
	FString MirrorHandName(const FString& name, EDrsHand toHand)
	{
		const bool isToRight = (toHand == EDrsHand::Right);

		// What the other hand's name has, and what replaces it. A word in lower case can't start inside another word,
		// since nothing marks where it would begin.
		struct FSwap
		{
			const TCHAR* From;
			const TCHAR* To;
			bool bIsMarker;
			bool bIsCapitalised;
		};
		const FSwap swaps[] =
		{
			{ isToRight ? TEXT("_L") : TEXT("_R"), isToRight ? TEXT("_R") : TEXT("_L"), true, false },
			{ isToRight ? TEXT("Left") : TEXT("Right"), isToRight ? TEXT("Right") : TEXT("Left"), false, true },
			{ isToRight ? TEXT("left") : TEXT("right"), isToRight ? TEXT("right") : TEXT("left"), false, false },
		};

		const auto isStart = [&name](int32 index, const FSwap& swap)
		{
			if (swap.bIsMarker || index == 0 || name[index - 1] == TEXT('_'))
			{
				return true;
			}

			// A capitalised word may also follow a lower-case letter or a digit (HandLeft, Pose2Left).
			const TCHAR previous = name[index - 1];
			return swap.bIsCapitalised && (FChar::IsLower(previous) || FChar::IsDigit(previous));
		};

		const auto isEnd = [&name](int32 index, const FSwap& swap)
		{
			if (index == name.Len() || name[index] == TEXT('_'))
			{
				return true;
			}

			// A word may also be followed by a capital or a digit (LeftFist, Left2).
			const TCHAR next = name[index];
			return !swap.bIsMarker && (FChar::IsUpper(next) || FChar::IsDigit(next));
		};

		FString result;
		result.Reserve(name.Len() + 2);
		bool isSwapped = false;
		int32 index = 0;
		while (index < name.Len())
		{
			bool isMatch = false;
			for (const FSwap& swap : swaps)
			{
				const int32 length = FCString::Strlen(swap.From);
				if (FCString::Strncmp(*name + index, swap.From, length) == 0 && isStart(index, swap) && isEnd(index + length, swap))
				{
					result += swap.To;
					index += length;
					isMatch = true;
					isSwapped = true;
					break;
				}
			}

			if (!isMatch)
			{
				result.AppendChar(name[index]);
				++index;
			}
		}

		if (!isSwapped)
		{
			result += isToRight ? TEXT("_R") : TEXT("_L");
		}

		return result;
	}

	// A free name for a mirrored copy: the source's name with its hand markers swapped, numbered if that is taken.
	bool FindFreeMirrorName(const FString& folder, const FString& sourceName, EDrsHand targetHand, FString& outPackageName, FString& outAssetName)
	{
		const FString name = MirrorHandName(sourceName, targetHand);
		const FString packageName = folder / name;
		if (!FPackageName::DoesPackageExist(packageName) && !FindPackage(nullptr, *packageName))
		{
			outPackageName = packageName;
			outAssetName = name;
			return true;
		}

		return FindFreePoseName(folder, name, outPackageName, outAssetName);
	}

	UAnimSequence* SavePoseSequence(USkeletalMesh& mesh, TArrayView<const FTransform> localPose, const FString& packageName, const FString& assetName)
	{
		USkeleton* skeleton = mesh.GetSkeleton();
		const FReferenceSkeleton& refSkeleton = mesh.GetRefSkeleton();
		if (!skeleton || localPose.Num() != refSkeleton.GetNum())
		{
			DRS_LOG(LogDrsXrGame, Error, "Can't save hand pose %s: %s has no skeleton, or the pose doesn't match its bones.", *assetName, *mesh.GetName());
			return nullptr;
		}

		UPackage* package = CreatePackage(*packageName);
		UAnimSequence* sequence = NewObject<UAnimSequence>(package, *assetName, RF_Public | RF_Standalone | RF_Transactional);
		sequence->SetSkeleton(skeleton);
		sequence->SetPreviewMesh(&mesh);

		// One frame, held: two identical keys per bone.
		IAnimationDataController& controller = sequence->GetController();
		controller.OpenBracket(LOCTEXT("CreateHandPose", "Create hand pose"), false);
		controller.InitializeModel();
		controller.SetFrameRate(FFrameRate(30, 1), false);
		controller.SetNumberOfFrames(FFrameNumber(1), false);
		for (int32 boneIndex = 0; boneIndex < refSkeleton.GetNum(); ++boneIndex)
		{
			const FName boneName = refSkeleton.GetBoneName(boneIndex);
			const FTransform& transform = localPose[boneIndex];
			const FVector3f location(transform.GetLocation());
			const FQuat4f rotation(transform.GetRotation().GetNormalized());
			const FVector3f scale(transform.GetScale3D());

			controller.AddBoneCurve(boneName, false);
			controller.SetBoneTrackKeys(boneName, { location, location }, { rotation, rotation }, { scale, scale }, false);
		}

		controller.NotifyPopulated();
		controller.CloseBracket(false);

		FAssetRegistryModule::AssetCreated(sequence);
		package->MarkPackageDirty();

		// Saved straight away, so a capture survives the end of play. It is saved directly rather than through the
		// editor's save, which would also add it to revision control: that fails for a folder in a submodule (such as the
		// framework's own content) and stops play with a dialog. The user adds new poses to revision control themselves.
		FSavePackageArgs saveArgs;
		saveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		const FString filename = FPackageName::LongPackageNameToFilename(packageName, FPackageName::GetAssetPackageExtension());
		if (!UPackage::SavePackage(package, sequence, *filename, saveArgs))
		{
			DRS_LOG(LogDrsXrGame, Error, "Created hand pose %s but couldn't save it to %s.", *packageName, *filename);
		}

		return sequence;
	}
}

namespace Drs::XrGame::Editor
{
	UAnimSequence* CreateHandPoseSequence(USkeletalMesh& mesh, TArrayView<const FTransform> localPose, const FString& folder, const FString& baseName)
	{
		FString packageName;
		FString assetName;
		if (!FindFreePoseName(folder, baseName, packageName, assetName))
		{
			DRS_LOG(LogDrsXrGame, Error, "No free name for hand pose %s in %s.", *baseName, *folder);
			return nullptr;
		}

		return SavePoseSequence(mesh, localPose, packageName, assetName);
	}

	TOptional<EDrsHand> FindHandForSequence(const UAnimSequence& sequence)
	{
		const UDrsXrGameEditorSettings* settings = GetDefault<UDrsXrGameEditorSettings>();
		for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
		{
			const UDrsHandJointLookup* joints = settings->GetJointLookup(hand);
			const USkeletalMesh* mesh = joints ? joints->GetMesh().LoadSynchronous() : nullptr;
			if (mesh && sequence.GetSkeleton() && mesh->GetSkeleton() == sequence.GetSkeleton())
			{
				return hand;
			}
		}

		return {};
	}

	UAnimSequence* MirrorHandPoseSequence(const UAnimSequence& source)
	{
		const TOptional<EDrsHand> sourceHand = FindHandForSequence(source);
		if (!sourceHand)
		{
			DRS_LOG(LogDrsXrGame, Error, "Can't mirror %s: it isn't for the skeleton of either hand's joint lookup (Project Settings > DRS > XR Game Editor).", *source.GetName());
			return nullptr;
		}

		const EDrsHand targetHand = (*sourceHand == EDrsHand::Left) ? EDrsHand::Right : EDrsHand::Left;
		const UDrsXrGameEditorSettings* settings = GetDefault<UDrsXrGameEditorSettings>();
		const UDrsHandJointLookup* sourceJoints = settings->GetJointLookup(*sourceHand);
		const UDrsHandJointLookup* targetJoints = settings->GetJointLookup(targetHand);
		USkeletalMesh* sourceMesh = sourceJoints ? sourceJoints->GetMesh().LoadSynchronous() : nullptr;
		USkeletalMesh* targetMesh = targetJoints ? targetJoints->GetMesh().LoadSynchronous() : nullptr;
		if (!sourceMesh || !targetMesh)
		{
			DRS_LOG(LogDrsXrGame, Error, "Can't mirror %s: both hands need a joint lookup with a mesh (Project Settings > DRS > XR Game Editor).", *source.GetName());
			return nullptr;
		}

		// The source's first frame, with the rest pose for any bone it has no track for.
		const FReferenceSkeleton& sourceSkeleton = sourceMesh->GetRefSkeleton();
		const IAnimationDataModel* model = source.GetDataModel();
		TArray<FTransform> sourcePose = sourceSkeleton.GetRefBonePose();
		for (int32 boneIndex = 0; boneIndex < sourcePose.Num(); ++boneIndex)
		{
			const FName boneName = sourceSkeleton.GetBoneName(boneIndex);
			if (model && model->IsValidBoneTrackName(boneName))
			{
				sourcePose[boneIndex] = model->GetBoneTrackTransform(boneName, FFrameNumber(0));
			}
		}

		const TArray<FTransform> targetPose = MirrorHandLocalPose(sourceSkeleton, *sourceJoints, sourcePose, targetMesh->GetRefSkeleton(), *targetJoints);

		FString packageName;
		FString assetName;
		const FString folder = FPackageName::GetLongPackagePath(source.GetPackage()->GetName());
		if (!FindFreeMirrorName(folder, source.GetName(), targetHand, packageName, assetName))
		{
			DRS_LOG(LogDrsXrGame, Error, "No free name to mirror %s in %s.", *source.GetName(), *folder);
			return nullptr;
		}

		return SavePoseSequence(*targetMesh, targetPose, packageName, assetName);
	}
}

#undef LOCTEXT_NAMESPACE
