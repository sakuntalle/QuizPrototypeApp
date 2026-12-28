#include "core/Question.h"

#include <gtest/gtest.h>

using quiz::Question;

namespace
{
	const Question kValid{"What is 2 + 2?", {"3", "4", "5", "6"}, 1};

	template <typename Change>
	bool IsValidAfter(Change change)
	{
		Question question = kValid;
		change(question);
		return question.IsValid();
	}
}

TEST(Question, ValidityCoversEveryField)
{
	EXPECT_TRUE(kValid.IsValid());
	EXPECT_FALSE(Question{}.IsValid());
	EXPECT_FALSE(IsValidAfter([](Question& question) { question.text.clear(); }));
	EXPECT_FALSE(IsValidAfter([](Question& question) { question.options[3].clear(); }));
	EXPECT_FALSE(IsValidAfter([](Question& question) { question.correctOption = 4; }));
}

TEST(Question, TextHasALimit)
{
	EXPECT_TRUE(IsValidAfter([](Question& question) { question.text.assign(Question::kMaxTextBytes, 'a'); }));
	EXPECT_FALSE(IsValidAfter([](Question& question) { question.text.assign(Question::kMaxTextBytes + 1, 'a'); }));
	EXPECT_TRUE(IsValidAfter([](Question& question) { question.options[0].assign(Question::kMaxOptionBytes, 'a'); }));
	EXPECT_FALSE(IsValidAfter([](Question& question) { question.options[0].assign(Question::kMaxOptionBytes + 1, 'a'); }));
}

TEST(Question, TextHasToBeUtf8)
{
	EXPECT_TRUE(IsValidAfter([](Question& question) { question.text = "Cât fac 2 + 2?"; }));
	EXPECT_FALSE(IsValidAfter([](Question& question) { question.text = "C\xe2t fac 2 + 2?"; }));
	EXPECT_FALSE(IsValidAfter([](Question& question) { question.options[2] = "\xff"; }));
}
