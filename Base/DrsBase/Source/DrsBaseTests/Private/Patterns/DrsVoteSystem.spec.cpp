// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.
//
// The vote systems in DrsVoteSystem.h. Each case builds its own vote system, since that takes one line.

#include "DrsBase/Patterns/DrsVoteSystem.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

BEGIN_DEFINE_SPEC(FDrsBaseVoteSystemSpec, TEXT("Drs.Base.VoteSystem"), EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
END_DEFINE_SPEC(FDrsBaseVoteSystemSpec)

void FDrsBaseVoteSystemSpec::Define()
{
	// The behaviour shared by every vote system, checked through the simplest one.
	Describe(TEXT("Base"), [this]()
	{
		It(TEXT("gives the default result while no votes are cast"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(4);
			TestFalse(TEXT("Not voted"), votes.IsVoted());
			TestEqual(TEXT("Default result"), votes.GetVoteResult(), 4);
		});

		It(TEXT("returns the new result from CastVote and WithdrawVote"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(0);
			TestEqual(TEXT("Cast"), votes.CastVote(TEXT("A"), 3), 3);
			TestEqual(TEXT("Withdraw"), votes.WithdrawVote(TEXT("A")), 0);
		});

		It(TEXT("replaces a voter's earlier vote"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 7);
			votes.CastVote(TEXT("A"), 2);
			TestEqual(TEXT("Changed vote"), votes.GetVoteResult(), 2);

			TArray<FName> voteIds;
			votes.GetVoteIds(voteIds);
			TestEqual(TEXT("One voter"), voteIds.Num(), 1);
		});

		It(TEXT("ignores withdrawing a vote that was never cast"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 3);
			TestEqual(TEXT("Unchanged result"), votes.WithdrawVote(TEXT("B")), 3);
			TestTrue(TEXT("Still voted"), votes.IsVoted());
		});

		It(TEXT("reports which voters have cast a vote"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 1);
			TestTrue(TEXT("A cast"), votes.WasVoteCast(TEXT("A")));
			TestFalse(TEXT("B not cast"), votes.WasVoteCast(TEXT("B")));
		});

		It(TEXT("lists the voters in the order they first voted, also after a withdrawal"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 1);
			votes.CastVote(TEXT("B"), 2);
			votes.WithdrawVote(TEXT("A"));
			votes.CastVote(TEXT("C"), 3);
			votes.CastVote(TEXT("B"), 4);

			TArray<FName> voteIds;
			votes.GetVoteIds(voteIds);
			TestEqual(TEXT("Voter order"), voteIds, TArray<FName>{ TEXT("B"), TEXT("C") });
		});

		It(TEXT("returns to the default once the last vote is withdrawn"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(-1);
			votes.CastVote(TEXT("A"), 3);
			votes.CastVote(TEXT("B"), 5);
			votes.WithdrawVote(TEXT("A"));
			votes.WithdrawVote(TEXT("B"));
			TestFalse(TEXT("No votes left"), votes.IsVoted());
			TestEqual(TEXT("Default again"), votes.GetVoteResult(), -1);
		});

		It(TEXT("applies a new default only while no votes are cast"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(0);
			votes.SetDefaultResult(5);
			TestEqual(TEXT("New default while no votes"), votes.GetVoteResult(), 5);

			votes.CastVote(TEXT("A"), 1);
			votes.SetDefaultResult(9);
			TestEqual(TEXT("Result unchanged while voted"), votes.GetVoteResult(), 1);
			TestEqual(TEXT("Default stored"), votes.GetDefaultResult(), 9);

			votes.WithdrawVote(TEXT("A"));
			TestEqual(TEXT("New default after the last vote"), votes.GetVoteResult(), 9);
		});
	});

	Describe(TEXT("Max"), [this]()
	{
		It(TEXT("gives the largest vote, including below zero"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), -3);
			TestEqual(TEXT("One negative vote"), votes.GetVoteResult(), -3);
			votes.CastVote(TEXT("B"), 7);
			votes.CastVote(TEXT("C"), -2);
			TestEqual(TEXT("Largest"), votes.GetVoteResult(), 7);
		});

		It(TEXT("falls back to the next largest when the largest is withdrawn"), [this]()
		{
			Drs::TVoteSystemMax<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 3);
			votes.CastVote(TEXT("B"), 7);
			TestEqual(TEXT("Next largest"), votes.WithdrawVote(TEXT("B")), 3);
		});
	});

	Describe(TEXT("Min"), [this]()
	{
		It(TEXT("gives the smallest vote"), [this]()
		{
			Drs::TVoteSystemMin<FName, float> votes(1.0f);
			votes.CastVote(TEXT("A"), 0.5f);
			votes.CastVote(TEXT("B"), 0.25f);
			TestEqual(TEXT("Smallest"), votes.GetVoteResult(), 0.25f);
		});

		It(TEXT("follows a voter changing its vote"), [this]()
		{
			Drs::TVoteSystemMin<FName, float> votes(1.0f);
			votes.CastVote(TEXT("A"), 0.5f);
			votes.CastVote(TEXT("B"), 0.25f);
			votes.CastVote(TEXT("B"), 0.75f);
			TestEqual(TEXT("After the change"), votes.GetVoteResult(), 0.5f);
		});
	});

	Describe(TEXT("Average"), [this]()
	{
		It(TEXT("gives the mean of the votes"), [this]()
		{
			Drs::TVoteSystemAverage<FName, float> votes(0.0f);
			votes.CastVote(TEXT("A"), 1.0f);
			votes.CastVote(TEXT("B"), 2.0f);
			votes.CastVote(TEXT("C"), 6.0f);
			TestEqual(TEXT("Mean"), votes.GetVoteResult(), 3.0f);
		});

		It(TEXT("recalculates when a vote is withdrawn"), [this]()
		{
			Drs::TVoteSystemAverage<FName, float> votes(0.0f);
			votes.CastVote(TEXT("A"), 1.0f);
			votes.CastVote(TEXT("B"), 3.0f);
			TestEqual(TEXT("Mean of the rest"), votes.WithdrawVote(TEXT("A")), 3.0f);
		});
	});

	Describe(TEXT("Popular"), [this]()
	{
		It(TEXT("gives the vote with the most voters"), [this]()
		{
			Drs::TVoteSystemPopular<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 1);
			votes.CastVote(TEXT("B"), 2);
			votes.CastVote(TEXT("C"), 2);
			TestEqual(TEXT("Most voters"), votes.GetVoteResult(), 2);
		});

		It(TEXT("gives a tie to the vote cast first"), [this]()
		{
			Drs::TVoteSystemPopular<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 1);
			votes.CastVote(TEXT("B"), 2);
			TestEqual(TEXT("First of the tied votes"), votes.GetVoteResult(), 1);
		});

		It(TEXT("gives a tie to the vote cast first after a withdrawal"), [this]()
		{
			// C's vote may be stored in the place A's vote left, but B's vote was cast first.
			Drs::TVoteSystemPopular<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 1);
			votes.CastVote(TEXT("B"), 2);
			votes.WithdrawVote(TEXT("A"));
			votes.CastVote(TEXT("C"), 1);
			TestEqual(TEXT("B's vote, cast first"), votes.GetVoteResult(), 2);
		});
	});

	Describe(TEXT("MostRecent"), [this]()
	{
		It(TEXT("gives the newest voter's vote"), [this]()
		{
			Drs::TVoteSystemMostRecent<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 1);
			votes.CastVote(TEXT("B"), 2);
			TestEqual(TEXT("Newest vote"), votes.GetVoteResult(), 2);
			TestEqual(TEXT("Newest voter"), votes.GetMostRecentVoteId(NAME_None), FName(TEXT("B")));
		});

		It(TEXT("keeps a voter's place when it changes its vote"), [this]()
		{
			Drs::TVoteSystemMostRecent<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 1);
			votes.CastVote(TEXT("B"), 2);
			votes.CastVote(TEXT("A"), 3);
			TestEqual(TEXT("Still B's vote"), votes.GetVoteResult(), 2);
			TestEqual(TEXT("Still B"), votes.GetMostRecentVoteId(NAME_None), FName(TEXT("B")));
		});

		It(TEXT("falls back to the previous voter when the newest withdraws"), [this]()
		{
			Drs::TVoteSystemMostRecent<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 3);
			votes.CastVote(TEXT("B"), 2);
			TestEqual(TEXT("A's vote"), votes.WithdrawVote(TEXT("B")), 3);
			TestEqual(TEXT("A"), votes.GetMostRecentVoteId(NAME_None), FName(TEXT("A")));
		});

		It(TEXT("gives the defaults once every voter withdraws"), [this]()
		{
			Drs::TVoteSystemMostRecent<FName, int32> votes(0);
			votes.CastVote(TEXT("A"), 1);
			votes.WithdrawVote(TEXT("A"));
			TestEqual(TEXT("Default result"), votes.GetVoteResult(), 0);
			TestEqual(TEXT("Default voter ID"), votes.GetMostRecentVoteId(TEXT("Nobody")), FName(TEXT("Nobody")));
		});
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
