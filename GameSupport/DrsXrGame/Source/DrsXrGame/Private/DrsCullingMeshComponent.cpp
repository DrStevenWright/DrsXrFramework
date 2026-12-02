// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsCullingMeshComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsCullingMeshComponent)

UDrsCullingMeshComponent::UDrsCullingMeshComponent()
{
	// Drawn only into custom depth (never in the main pass or the depth pass), so it is invisible and occludes nothing.
	SetRenderCustomDepth(true);
	SetRenderInMainPass(false);
	bRenderInDepthPass = false;
	SetCastShadow(false);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
}

void UDrsCullingMeshComponent::OnRegister()
{
	Super::OnRegister();
	SetCullingTarget(Cast<USkinnedMeshComponent>(GetAttachParent()));
}

void UDrsCullingMeshComponent::SetCullingTarget(USkinnedMeshComponent* target)
{
	if (!IsValid(target))
	{
		SetLeaderPoseComponent(nullptr);
		return;
	}

	SetSkinnedAssetAndUpdate(target->GetSkinnedAsset());
	SetLeaderPoseComponent(target);
	
	if (GetAttachParent() != target)
	{
		AttachToComponent(target, FAttachmentTransformRules::SnapToTargetIncludingScale);
	}
}
