#include "core/Matchmaker.h"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <vector>

using quiz::Matchmaker;
using quiz::PlayerId;

namespace
{
	constexpr PlayerId kAna{1};
	constexpr PlayerId kBogdan{2};
	constexpr PlayerId kCorina{3};
}

TEST_CASE("The matchmaker groups players in the order they arrived", "[matchmaker]")
{
	Matchmaker matchmaker(3);
	CHECK(matchmaker.Add(kCorina) == std::nullopt);
	CHECK(matchmaker.Add(kAna) == std::nullopt);
	CHECK(matchmaker.Add(kBogdan) == std::vector{kCorina, kAna, kBogdan});
	CHECK(matchmaker.WaitingCount() == 0);
}

TEST_CASE("The matchmaker starts over after a full group", "[matchmaker]")
{
	Matchmaker matchmaker(2);
	CHECK(matchmaker.Add(kAna) == std::nullopt);
	CHECK(matchmaker.Add(kBogdan) != std::nullopt);
	CHECK(matchmaker.Add(kCorina) == std::nullopt);
	CHECK(matchmaker.Add(kAna) == std::vector{kCorina, kAna});
}

TEST_CASE("The matchmaker skips players who stopped waiting", "[matchmaker]")
{
	Matchmaker matchmaker(2);
	CHECK(matchmaker.Add(kAna) == std::nullopt);
	matchmaker.Remove(kAna);
	CHECK(matchmaker.WaitingCount() == 0);
	CHECK(matchmaker.Add(kBogdan) == std::nullopt);
	CHECK(matchmaker.Add(kCorina) == std::vector{kBogdan, kCorina});
}

TEST_CASE("The matchmaker never matches a player with themselves", "[matchmaker]")
{
	Matchmaker matchmaker(2);
	CHECK(matchmaker.Add(kAna) == std::nullopt);
	CHECK(matchmaker.Add(kAna) == std::nullopt);
	CHECK(matchmaker.WaitingCount() == 1);
}

TEST_CASE("The matchmaker ignores removing someone who doesn't wait", "[matchmaker]")
{
	Matchmaker matchmaker(2);
	CHECK(matchmaker.Add(kAna) == std::nullopt);
	matchmaker.Remove(kBogdan);
	CHECK(matchmaker.WaitingCount() == 1);
}
