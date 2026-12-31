// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/Patterns/DrsVotableState.h"
#include "UObject/Object.h"

#include "DrsVotable.generated.h"

/**
 * A true/false state that several voters can hold. It is true while any vote is cast and turns false once every vote is
 * withdrawn. Each voter casts and withdraws with its own name, which must not be 'None'.
 */
UCLASS(BlueprintType)
class DRSBASEBLUEPRINT_API UDrsVotable : public UObject
{
	GENERATED_BODY()

public:

	/**
	 * Creates a votable.
	 * @param outer The object that owns the votable. It keeps the votable alive.
	 * @param name The name of the votable, which appears in log messages.
	 * @return The new votable, or null if the owner is not valid.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Votable", meta = (WorldContext = "outer"))
	static UDrsVotable* SpawnVotable(UObject* outer, FName name);

	/**
	 * Casts a vote.
	 * @param vote The name of the vote to cast.
	 * @return Whether this vote changed the state (to true).
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Votable")
	UPARAM(DisplayName = "State Changed") bool CastVote(FName vote);

	/**
	 * Withdraws a vote.
	 * @param vote The name of the vote to withdraw.
	 * @return Whether this vote changed the state (to false).
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Votable")
	UPARAM(DisplayName = "State Changed") bool WithdrawVote(FName vote);

	/**
	 * Casts or withdraws a vote.
	 * @param vote The name of the vote to cast or withdraw.
	 * @param isCast Whether to cast the vote (true) or withdraw it (false).
	 * @return Whether this changed the state.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Votable")
	UPARAM(DisplayName = "State Changed") bool SetVoteCast(FName vote, bool isCast);

	/** Whether any vote is cast. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Votable")
	UPARAM(DisplayName = "Is Voted") bool IsVoted() const;

	/**
	 * Whether a specific vote is cast.
	 * @param vote The name of the vote to check.
	 */
	UFUNCTION(BlueprintCallable, Category = "DRS|Votable")
	UPARAM(DisplayName = "Is Cast") bool WasVoteCast(FName vote) const;

	/** Prints the cast votes to the log. */
	UFUNCTION(BlueprintCallable, Category = "DRS|Votable|Debug")
	void PrintVotes() const;

private:

	Drs::TVotableState<FName> VotableState;
};
