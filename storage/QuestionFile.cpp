#include "storage/QuestionFile.h"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <format>
#include <optional>
#include <ranges>
#include <string_view>
#include <utility>

namespace quiz
{
	namespace
	{
		[[nodiscard]] std::optional<std::size_t> ToNumber(std::string_view text)
		{
			std::size_t number = 0;
			const char* const end = text.data() + text.size();
			const auto [parsed, error] = std::from_chars(text.data(), end, number);
			return error == std::errc{} && parsed == end ? std::optional(number) : std::nullopt;
		}

		[[nodiscard]] std::expected<Question, std::string> ReadQuestion(std::string_view line)
		{
			std::vector<std::string> fields;
			for (const auto field : std::views::split(line, ','))
			{
				fields.emplace_back(field.begin(), field.end());
			}

			Question question;
			const std::size_t expected = question.options.size() + 2;
			if (fields.size() != expected)
			{
				return std::unexpected(std::format("expected {} fields separated by commas, found {}", expected, fields.size()));
			}
			const std::optional<std::size_t> correctOption = ToNumber(fields.back());
			if (!correctOption || *correctOption >= question.options.size())
			{
				return std::unexpected(std::format("the last field must be the index of the correct answer, 0 to {}, not \"{}\"",
					question.options.size() - 1, fields.back()));
			}

			question.text = std::move(fields.front());
			std::ranges::move(fields | std::views::drop(1) | std::views::take(question.options.size()), question.options.begin());
			question.correctOption = *correctOption;
			if (!question.IsValid())
			{
				return std::unexpected("the question or an answer is empty, too long, or not UTF-8");
			}
			return question;
		}
	}

	std::expected<std::vector<Question>, std::string> ReadQuestions(std::istream& input)
	{
		std::vector<Question> questions;
		std::string line;
		for (std::size_t number = 1; std::getline(input, line); ++number)
		{
			// Files written on Windows end their lines with "\r\n".
			if (line.ends_with('\r'))
			{
				line.pop_back();
			}
			if (line.find_first_not_of(" \t") == std::string::npos)
			{
				continue;
			}
			std::expected<Question, std::string> question = ReadQuestion(line);
			if (!question)
			{
				return std::unexpected(std::format("line {}: {}", number, question.error()));
			}
			questions.push_back(std::move(*question));
		}
		if (input.bad())
		{
			return std::unexpected("reading failed");
		}
		return questions;
	}
}
