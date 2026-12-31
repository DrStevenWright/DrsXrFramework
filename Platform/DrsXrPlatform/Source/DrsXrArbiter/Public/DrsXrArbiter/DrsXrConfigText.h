// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

namespace Drs::XrArbiter
{
	/**
	 * Reads the arbiter's vendor and runtime tables from config. Each entry in those tables is a whole struct saved as
	 * one line of text, as Project Settings writes it, such as (Id="Meta",Keywords=("Meta","Oculus")).
	 *
	 * Normally reflection turns the config text back into the corresponding struct, when the settings object is loaded.
	 * The arbiter, however, runs at EarliestPossible and so can't wait for that. So it must read the raw strings from
	 * GConfig, parses each into an FConfigText, then ParseVendors and ParseRuntimes fill their structs from that.
	 */
	struct DRSXRARBITER_API FConfigText
	{
		/** Parses one value. Unset (with a warning logged) when the text is malformed. */
		static TOptional<FConfigText> Parse(const FString& text);

		/** A field's value, or null when there is no such field. Field names are not case-sensitive. */
		const FConfigText* Find(const TCHAR* fieldName) const;

		/** A field's text, or an empty string. */
		FString GetString(const TCHAR* fieldName) const;

		/** A field's text as a name, or 'None'. */
		FName GetName(const TCHAR* fieldName) const;

		/** A field's list of texts. A plain value counts as a list of one. */
		TArray<FString> GetStrings(const TCHAR* fieldName) const;

		/** A field's list of texts as names. */
		TArray<FName> GetNames(const TCHAR* fieldName) const;

		/** A field's list of values. A single value counts as a list of one. */
		TArray<FConfigText> GetItems(const TCHAR* fieldName) const;

		/** The text of a plain value, unquoted and unescaped. */
		FString Text;

		/** The values of a list, in order. */
		TArray<FConfigText> Items;

		/** The fields of a struct, in order. */
		TArray<TPair<FString, FConfigText>> Fields;

		/** Whether this was written in parentheses (a list or a struct, possibly empty). */
		bool bIsGroup = false;
	};
}
