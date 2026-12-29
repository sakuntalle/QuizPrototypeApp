#include "core/Question.h"

#include <catch2/catch_test_macros.hpp>

using quiz::Question;

namespace
{
	const Question kValid{.text = "What is 2 + 2?", .options = {"3", "4", "5", "6"}, .correctOption = 1};

	template <typename Change>
	[[nodiscard]] bool IsValidAfter(Change change)
	{
		Question question = kValid;
		change(question);
		return question.IsValid();
	}
}

TEST_CASE("A question is only valid if every field is", "[question]")
{
	CHECK(kValid.IsValid());
	CHECK_FALSE(Question{}.IsValid());
	CHECK_FALSE(IsValidAfter([](Question& question) { question.text.clear(); }));
	CHECK_FALSE(IsValidAfter([](Question& question) { question.options[3].clear(); }));
	CHECK_FALSE(IsValidAfter([](Question& question) { question.correctOption = 4; }));
}

TEST_CASE("The text of a question has a limit", "[question]")
{
	CHECK(IsValidAfter([](Question& question) { question.text.assign(Question::kMaxTextBytes, 'a'); }));
	CHECK_FALSE(IsValidAfter([](Question& question) { question.text.assign(Question::kMaxTextBytes + 1, 'a'); }));
	CHECK(IsValidAfter([](Question& question) { question.options[0].assign(Question::kMaxOptionBytes, 'a'); }));
	CHECK_FALSE(IsValidAfter([](Question& question) { question.options[0].assign(Question::kMaxOptionBytes + 1, 'a'); }));
}

TEST_CASE("The text of a question has to be UTF-8", "[question]")
{
	CHECK(IsValidAfter([](Question& question) { question.text = "Cât fac 2 + 2?"; }));
	CHECK_FALSE(IsValidAfter([](Question& question) { question.text = "C\xe2t fac 2 + 2?"; }));
	CHECK_FALSE(IsValidAfter([](Question& question) { question.options[2] = "\xff"; }));
}
