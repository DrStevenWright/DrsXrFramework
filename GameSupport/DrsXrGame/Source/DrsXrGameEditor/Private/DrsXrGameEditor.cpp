// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "Animation/AnimSequence.h"
#include "ContentBrowserMenuContexts.h"
#include "DrsHandPoseAssetUtils.h"
#include "DrsHandPoseCapture.h"
#include "Modules/ModuleManager.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "DrsXrGameEditor"


namespace
{
	// Adds "Mirror to Other DRS Hand" to the Content Browser's menu for animation sequences.
	void RegisterMirrorMenu()
	{
		UToolMenu* menu = UToolMenus::Get()->ExtendMenu("ContentBrowser.AssetContextMenu.AnimSequence");
		FToolMenuSection& section = menu->FindOrAddSection("GetAssetActions");
		section.AddDynamicEntry("DrsMirrorHandPose", FNewToolMenuSectionDelegate::CreateLambda([](FToolMenuSection& inSection)
		{
			const UContentBrowserAssetContextMenuContext* context = inSection.FindContext<UContentBrowserAssetContextMenuContext>();
			if (!context)
			{
				return;
			}

			// Only offered when the selected sequence(s) is for a DRS hand's skeleton.
			TArray<TWeakObjectPtr<UAnimSequence>> sequences;
			for (UAnimSequence* sequence : context->LoadSelectedObjects<UAnimSequence>())
			{
				if (!Drs::XrGame::Editor::FindHandForSequence(*sequence))
				{
					return;
				}

				sequences.Add(sequence);
			}

			if (sequences.IsEmpty())
			{
				return;
			}

			inSection.AddMenuEntry(
				"DrsMirrorHandPose",
				LOCTEXT("MirrorHandPose", "Mirror to Other Hand"),
				LOCTEXT("MirrorHandPoseTooltip", "Saves the opposite-hand version of each selected hand pose."),
				FSlateIcon(),
				FUIAction(FExecuteAction::CreateLambda([sequences]()
				{
					for (const TWeakObjectPtr<UAnimSequence>& sequence : sequences)
					{
						if (sequence.IsValid())
						{
							Drs::XrGame::Editor::MirrorHandPoseSequence(*sequence);
						}
					}
				})));
		}));
	}
}


// XR Game editor tools module.
class FDrsXrGameEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		Capture = MakeShared<Drs::XrGame::Editor::FHandPoseCapture>();
		Capture->Register();

		MenuStartupHandle = UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateLambda([]()
		{
			FToolMenuOwnerScoped owner(UE_MODULE_NAME);
			RegisterMirrorMenu();
		}));
	}

	virtual void ShutdownModule() override
	{
		if (Capture)
		{
			Capture->Unregister();
			Capture.Reset();
		}

		if (UObjectInitialized())
		{
			UToolMenus::UnRegisterStartupCallback(MenuStartupHandle);
			UToolMenus::UnregisterOwner(UE_MODULE_NAME);
		}
	}

private:
	TSharedPtr<Drs::XrGame::Editor::FHandPoseCapture> Capture;
	FDelegateHandle MenuStartupHandle;
};

IMPLEMENT_MODULE(FDrsXrGameEditorModule, DrsXrGameEditor)

#undef LOCTEXT_NAMESPACE
