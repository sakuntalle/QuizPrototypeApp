#include "core/Matchmaker.h"

#include <gmock/gmock.h>

using quiz::Matchmaker;
using quiz::PlayerId;
using testing::ElementsAre;
using testing::Optional;

namespace
{
	constexpr PlayerId kAna{1};
	constexpr PlayerId kBogdan{2};
	constexpr PlayerId kCorina{3};
}

TEST(Matchmaker, GroupsPlayersInTheOrderTheyArrived)
{
	Matchmaker matchmaker(3);
	EXPECT_EQ(matchmaker.Add(kCorina), std::nullopt);
	EXPECT_EQ(matchmaker.Add(kAna), std::nullopt);
	EXPECT_THAT(matchmaker.Add(kBogdan), Optional(ElementsAre(kCorina, kAna, kBogdan)));
	EXPECT_EQ(matchmaker.WaitingCount(), 0u);
}

TEST(Matchmaker, StartsOverAfterAFullGroup)
{
	Matchmaker matchmaker(2);
	EXPECT_EQ(matchmaker.Add(kAna), std::nullopt);
	EXPECT_NE(matchmaker.Add(kBogdan), std::nullopt);
	EXPECT_EQ(matchmaker.Add(kCorina), std::nullopt);
	EXPECT_THAT(matchmaker.Add(kAna), Optional(ElementsAre(kCorina, kAna)));
}

TEST(Matchmaker, SkipsPlayersWhoStoppedWaiting)
{
	Matchmaker matchmaker(2);
	EXPECT_EQ(matchmaker.Add(kAna), std::nullopt);
	matchmaker.Remove(kAna);
	EXPECT_EQ(matchmaker.WaitingCount(), 0u);
	EXPECT_EQ(matchmaker.Add(kBogdan), std::nullopt);
	EXPECT_THAT(matchmaker.Add(kCorina), Optional(ElementsAre(kBogdan, kCorina)));
}

TEST(Matchmaker, NeverMatchesAPlayerWithThemselves)
{
	Matchmaker matchmaker(2);
	EXPECT_EQ(matchmaker.Add(kAna), std::nullopt);
	EXPECT_EQ(matchmaker.Add(kAna), std::nullopt);
	EXPECT_EQ(matchmaker.WaitingCount(), 1u);
}

TEST(Matchmaker, IgnoresRemovingSomeoneWhoDoesNotWait)
{
	Matchmaker matchmaker(2);
	EXPECT_EQ(matchmaker.Add(kAna), std::nullopt);
	matchmaker.Remove(kBogdan);
	EXPECT_EQ(matchmaker.WaitingCount(), 1u);
}
