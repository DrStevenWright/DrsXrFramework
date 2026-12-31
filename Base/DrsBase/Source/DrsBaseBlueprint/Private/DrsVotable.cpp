// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsBaseBlueprint/DrsVotable.h"

#include "DrsBase/DrsLog.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsVotable)

DEFINE_LOG_CATEGORY_STATIC(LogDrsVotable, Log, All);

UDrsVotable* UDrsVotable::SpawnVotable(UObject* outer, FName name)
{
	if (!IsValid(outer))
	{
		DRS_LOG(LogDrsVotable, Error, "Cannot spawn Votable '%s': the owner is not valid.", *name.ToString());
		return nullptr;
	}

	return NewObject<UDrsVotable>(outer, name);
}

bool UDrsVotable::CastVote(FName vote)
{
	// A 'None' vote would show up as "Anonymous" and could never be told apart from another one.
	if (vote.IsNone())
	{
		DRS_LOG(LogDrsVotable, Warning, "Ignoring a vote with no name on Votable '%s'.", *GetName());
		return false;
	}

	return VotableState.CastVote(vote);
}

bool UDrsVotable::WithdrawVote(FName vote)
{
	DRS_CLOG(!VotableState.WasVoteCast(vote), LogDrsVotable, Warning, "Cannot withdraw vote '%s' from Votable '%s': it is not cast.", *vote.ToString(), *GetName());
	return VotableState.WithdrawVote(vote);
}

bool UDrsVotable::SetVoteCast(FName vote, bool isCast)
{
	return isCast ? CastVote(vote) : WithdrawVote(vote);
}

bool UDrsVotable::IsVoted() const
{
	return VotableState.IsVoted();
}

bool UDrsVotable::WasVoteCast(FName vote) const
{
	return VotableState.WasVoteCast(vote);
}

void UDrsVotable::PrintVotes() const
{
	DRS_LOG(LogDrsVotable, Log, "Votable '%s' has votes: %s.", *GetName(), *VotableState.GetVotesString());
}
