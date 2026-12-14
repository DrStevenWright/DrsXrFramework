// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Kismet/BlueprintFunctionLibrary.h"

#include "DrsBaseLibrary.generated.h"


/**
 * Global level Blueprint helpers.
 */
UCLASS()
class DRSBASEBLUEPRINT_API UDrsBaseLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	/** Returns whether play-in-editor mode is running. */
	UFUNCTION(BlueprintPure, Category = "DRS|Build")
	static bool IsPlayInEditor() { return GIsPlayInEditorWorld; }

	/** Returns whether this is an editor build (as opposed to a packaged game). */
	UFUNCTION(BlueprintPure, Category = "DRS|Build")
	static bool IsEditorBuild() { return WITH_EDITOR != 0; }

	/** Returns whether this is a packaged Development build. */
	UFUNCTION(BlueprintPure, Category = "DRS|Build")
	static bool IsDevelopmentBuild() { return UE_BUILD_DEVELOPMENT && !WITH_EDITOR; }

	/** Returns whether this is a packaged Shipping build. */
	UFUNCTION(BlueprintPure, Category = "DRS|Build")
	static bool IsShippingBuild() { return UE_BUILD_SHIPPING && !WITH_EDITOR; }
	
	/** Returns whether the build platform is Android. */
	UFUNCTION(BlueprintPure, Category = "DRS|Build")
	static bool IsPlatformAndroid() { return PLATFORM_ANDROID != 0; }

	/** Returns whether the build platform is Windows. */
	UFUNCTION(BlueprintPure, Category = "DRS|Build")
	static bool IsPlatformWindows() { return PLATFORM_WINDOWS != 0; }
};
