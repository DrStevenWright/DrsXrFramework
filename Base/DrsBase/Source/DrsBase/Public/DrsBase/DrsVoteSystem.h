// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include <concepts>

namespace Drs
{
	/**
	 * A value that several systems can vote on. Each voter casts and withdraws its vote with its own ID (usually an
	 * FName or a UENUM). The derived types decide the result from the votes cast, and the default result applies while
	 * there are none. The voters are kept in the order they first cast a vote, for the types whose result depends on
	 * it. For a plain on/off state, use TVotableState instead.
	 * 
	 *	VoteIdType: Vote IDs are used to identify a specific vote and must be supplied when casting/withdrawing a vote.
	 *	            This template argument defines the type of that ID (usually an FName or an UENUM). It is used as the
	 *	            key of a TMap, and so needs operator== and GetTypeHash.
	 *	VoteType:   The Vote is a value being voted for. This template argument defines the type of that value.
	 *	ResultType: Optional argument that allows the vote result to be of a different type from the vote itself, as
	 *	            required by the implementation of the DecideResult virtual function. For conventional 'selection'
	 *	            votes, ResultType will match VoteType. On the other hand, if the result is some combination or
	 *	            aggregate of the votes, then this is not necessarily true.
	 */
	template <typename VoteIdType, typename VoteType, typename ResultType = VoteType>
	class TVoteSystemBase
	{
	public:
		static_assert(requires(const VoteIdType& voteId) { { voteId == voteId } -> std::convertible_to<bool>; GetTypeHash(voteId); },
			"TVoteSystem needs VoteIdType to support operator== and GetTypeHash.");

		explicit TVoteSystemBase(const ResultType& defaultResult)
			: DefaultResult(defaultResult)
			, VoteResult(defaultResult)
		{
		}

		virtual ~TVoteSystemBase() = default;

		/** The result of the current votes cast, or the default result if none are cast currently. */
		const ResultType& GetVoteResult() const { return VoteResult; }

		/** The result to give when no votes are cast. */
		const ResultType& GetDefaultResult() const { return DefaultResult; }

		/** Changes the default result. */
		void SetDefaultResult(const ResultType& defaultResult)
		{
			DefaultResult = defaultResult;
			if (!IsVoted())
			{
				VoteResult = defaultResult;
			}
		}

		/** Casts a vote (or changes an existing vote) and returns the new result. */
		virtual const ResultType& CastVote(const VoteIdType& voteId, const VoteType& vote)
		{
			if (!Votes.Contains(voteId))
			{
				VoteOrder.Add(voteId);
			}

			Votes.FindOrAdd(voteId) = vote;
			VoteResult = DecideResult();
			return VoteResult;
		}

		/** Withdraws a vote and returns the new result. */
		virtual const ResultType& WithdrawVote(const VoteIdType& voteId)
		{
			if (Votes.Remove(voteId) > 0)
			{
				VoteOrder.RemoveSingle(voteId);
				VoteResult = Votes.IsEmpty() ? DefaultResult : DecideResult();
			}

			return VoteResult;
		}

		/** Whether any votes are cast. */
		bool IsVoted() const { return !Votes.IsEmpty(); }

		/** Whether a vote has been cast with a specific ID. */
		bool WasVoteCast(const VoteIdType& voteId) const { return Votes.Contains(voteId); }

		/** The IDs of all cast votes, in the order they were first cast, for debug purposes. */
		void GetVoteIds(TArray<VoteIdType>& outVoteIds) const { outVoteIds = VoteOrder; }

	protected:
		/** Decides or calculates the result of the current votes. (Called only while at least one vote is cast.) */
		virtual ResultType DecideResult() const = 0;

		ResultType DefaultResult;
		ResultType VoteResult;
		TMap<VoteIdType, VoteType> Votes;

		/**
		 * The voters in the order they first cast a vote. (The order of Votes can't be used: a new vote may take the
		 * place a withdrawn vote left.)
		 */
		TArray<VoteIdType> VoteOrder;
	};

	
	/** A vote system whose result is the largest vote. VoteType needs operator>=. */
	template <typename VoteIdType, typename VoteType>
	class TVoteSystemMax : public TVoteSystemBase<VoteIdType, VoteType>
	{
	public:
		static_assert(requires(const VoteType& a, const VoteType& b) { { a >= b } -> std::convertible_to<bool>; },
			"TVoteSystemMax needs VoteType to support operator>=.");

		using Super = TVoteSystemBase<VoteIdType, VoteType>;
		using Super::Super;

	protected:
		virtual VoteType DecideResult() const override
		{
			auto it = Super::Votes.CreateConstIterator();
			VoteType result = it.Value();
			for (++it; it; ++it)
			{
				result = FMath::Max(result, it.Value());
			}

			return result;
		}
	};

	
	/** A vote system whose result is the smallest vote. VoteType needs operator<=. */
	template <typename VoteIdType, typename VoteType>
	class TVoteSystemMin : public TVoteSystemBase<VoteIdType, VoteType>
	{
	public:
		static_assert(requires(const VoteType& a, const VoteType& b) { { a <= b } -> std::convertible_to<bool>; },
			"TVoteSystemMin needs VoteType to support operator<=.");

		using Super = TVoteSystemBase<VoteIdType, VoteType>;
		using Super::Super;

	protected:
		virtual VoteType DecideResult() const override
		{
			auto it = Super::Votes.CreateConstIterator();
			VoteType result = it.Value();
			for (++it; it; ++it)
			{
				result = FMath::Min(result, it.Value());
			}

			return result;
		}
	};

	
	/** A vote system whose result is the average vote. VoteType needs operator+= and division by an int32. */
	template <typename VoteIdType, typename VoteType>
	class TVoteSystemAverage : public TVoteSystemBase<VoteIdType, VoteType>
	{
	public:
		static_assert(requires(VoteType total, const VoteType& vote, int32 count) { total += vote; { total / count } -> std::convertible_to<VoteType>; },
			"TVoteSystemAverage needs VoteType to support operator+= and division by an int32.");

		using Super = TVoteSystemBase<VoteIdType, VoteType>;
		using Super::Super;

	protected:
		virtual VoteType DecideResult() const override
		{
			auto it = Super::Votes.CreateConstIterator();
			VoteType total = it.Value();
			for (++it; it; ++it)
			{
				total += it.Value();
			}

			return total / Super::Votes.Num();
		}
	};

	
	/**
	 * A vote system whose result is the vote that most voters cast. A tie goes to ArbitrateVotes, which by default picks
	 * the tied vote that was cast first. VoteType needs operator==.
	 */
	template <typename VoteIdType, typename VoteType>
	class TVoteSystemPopular : public TVoteSystemBase<VoteIdType, VoteType>
	{
	public:
		static_assert(requires(const VoteType& a, const VoteType& b) { { a == b } -> std::convertible_to<bool>; },
			"TVoteSystemPopular needs VoteType to support operator==.");

		using Super = TVoteSystemBase<VoteIdType, VoteType>;
		using Super::Super;

	protected:
		/**
		 * Chooses between votes with the same number of voters, given in the order they were first cast. Override for
		 * another rule, such as the largest.
		 */
		virtual VoteType ArbitrateVotes(const TArray<VoteType>& tiedVotes) const { return tiedVotes[0]; }

		virtual VoteType DecideResult() const override final
		{
			// Counted in the order the votes were first cast, so that the tied votes are in that order too.
			TArray<VoteType> uniqueVotes;
			TArray<int32> voteCounts;
			for (const VoteIdType& voteId : Super::VoteOrder)
			{
				const VoteType& vote = Super::Votes.FindChecked(voteId);
				const int32 index = uniqueVotes.Find(vote);
				if (index == INDEX_NONE)
				{
					uniqueVotes.Add(vote);
					voteCounts.Add(1);
				}
				else
				{
					++voteCounts[index];
				}
			}

			const int32 mostVotes = FMath::Max(voteCounts);
			TArray<VoteType> tiedVotes;
			for (int32 index = 0; index < uniqueVotes.Num(); ++index)
			{
				if (voteCounts[index] == mostVotes)
				{
					tiedVotes.Add(uniqueVotes[index]);
				}
			}

			return (tiedVotes.Num() == 1) ? tiedVotes[0] : ArbitrateVotes(tiedVotes);
		}
	};

	
	/**
	 * A vote system whose result is the most recently cast vote. (If a vote ID was used multiple times, then the result
	 * decision considers when that ID was *first* used. i.e. a voter who changes their vote keeps their place in the vote
	 * order.)
	 */
	template <typename VoteIdType, typename VoteType>
	class TVoteSystemMostRecent : public TVoteSystemBase<VoteIdType, VoteType>
	{
	public:
		using Super = TVoteSystemBase<VoteIdType, VoteType>;
		using Super::Super;

		/** The voter whose vote provides the result, or a default ID if no votes are cast. */
		VoteIdType GetMostRecentVoteId(const VoteIdType& defaultVoteId) const
		{
			return Super::VoteOrder.IsEmpty() ? defaultVoteId : Super::VoteOrder.Last();
		}

	protected:
		virtual VoteType DecideResult() const override final
		{
			return Super::Votes.FindChecked(Super::VoteOrder.Last());
		}
	};
}
