// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsXrGame/Hand/DrsHandJoint.h"
#include "Engine/DataAsset.h"

#include "DrsHandJointLookup.generated.h"

class USkeletalMesh;
class USkinnedMeshComponent;

/**
 * Hand joint lookup object for a specific skeletal mesh.
 */
UCLASS(BlueprintType)
class DRSXRGAME_API UDrsHandJointLookup : public UDataAsset
{
	GENERATED_BODY()

public:
	UDrsHandJointLookup();

	/** The skeletal hand mesh this lookup applies to. */
	const TSoftObjectPtr<USkeletalMesh>& GetMesh() const { return Mesh; }
	
	/** The bone or socket name of a DRS hand joint. 'None' if the lookup doesn't include it. */
	FName GetJointName(EDrsHandJoint joint) const;

	/** The DRS hand joint with a specific bone or socket name. 'Invalid' if not found. */
	EDrsHandJoint FindJoint(FName name) const;
	
	/** The world-space transform of a specific DRS hand joint. If not found, falls back to the parent joint, all the way
	 *  up to the component transform as a last resort. */
	FTransform GetJointTransform(EDrsHandJoint joint, const USkinnedMeshComponent& handMesh) const;

	/** A parent-space transform of specific DRS hand joint. Root joint transform is given in component-space. */
	FTransform GetLocalJointTransform(EDrsHandJoint joint, const USkinnedMeshComponent& handMesh) const;

	/** A component-space transform of a specific DRS hand joint in the mesh's reference pose. */
	FTransform GetRestJointTransform(EDrsHandJoint joint, const USkeletalMesh& mesh) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& context) const override;
#endif

protected:
	/** The skeletal hand mesh this lookup applies to. */
	UPROPERTY(EditAnywhere, Category = "DRS|Hand")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	/** The bone or socket name of each DRS hand joint. 'None' leaves the joint to fall back to its parent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Hand", meta = (ReadOnlyKeys))
	TMap<EDrsHandJoint, FName> JointNames;

private:
	/** Helper for deriving a hand joint's transform from a given skeletal mesh. */
	TOptional<FTransform> FindJointTransform(EDrsHandJoint joint, const USkinnedMeshComponent& handMesh) const;

	/** Helper for deriving a hand joint's component-space reference pose from a given skeletal mesh. */
	TOptional<FTransform> FindRestJointTransform(EDrsHandJoint joint, const USkeletalMesh& mesh) const;
};
