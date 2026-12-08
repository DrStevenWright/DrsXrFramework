// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SkinnedMeshComponent.h"

#include "DrsCullingMeshComponent.generated.h"

/**
 * An invisible copy of a translucent skinned mesh that hides the mesh's own internal surfaces. For example, for a translucent
 * hand mesh, this would prevent the fingers showing through each other. The culling mesh follows the pose of the skinned
 * mesh it is attached to, and draws only into custom depth, which the translucent material compares against.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent), HideCategories = (Animation, Collision, Lighting, LOD, Mesh, Navigation, Physics, Rendering, SkeletalMesh, VirtualTexture))
class DRSXRGAME_API UDrsCullingMeshComponent : public USkinnedMeshComponent
{
	GENERATED_BODY()

public:
	UDrsCullingMeshComponent();
	
	/** UActorComponent */
	virtual void OnRegister() override;

	/** USkinnedMeshComponent */
	virtual void RefreshBoneTransforms(FActorComponentTickFunction* tickFunction) override {} // The pose comes from the target, so there is nothing to update.

	/** Copies the target's mesh and follows its pose, or stops following one if the target is null. Call it again when the target's mesh changes. */
	void SetCullingTarget(USkinnedMeshComponent* target);
};
