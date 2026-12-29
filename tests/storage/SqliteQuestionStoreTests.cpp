#include "storage/SqliteQuestionStore.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <string>
#include <system_error>
#include <tuple>
#include <vector>

using namespace quiz;
using Catch::Matchers::ContainsSubstring;

namespace
{
	const Question kFirst{.text = "What is 2 + 2?", .options = {"3", "4", "5", "6"}, .correctOption = 1};
	const Question kSecond{.text = "Quotes ' \" and | and , and ăîșț?", .options = {"a", "b", "c", "d"}, .correctOption = 3};

	class SqliteQuestionStoreTest
	{
	protected:
		SqliteQuestionStoreTest()
		{
			std::filesystem::create_directory(m_folder);
		}

		~SqliteQuestionStoreTest()
		{
			std::error_code ignored;
			std::filesystem::remove_all(m_folder, ignored);
		}

		[[nodiscard]] std::unique_ptr<SqliteQuestionStore> Open() const
		{
			return SqliteQuestionStore::Open(m_path).value();
		}

		std::filesystem::path m_folder = std::filesystem::temp_directory_path()
			/ ("quiz-ăî-" + std::to_string(std::random_device{}()));
		std::filesystem::path m_path = m_folder / "quiz.db";
	};
}

TEST_CASE_METHOD(SqliteQuestionStoreTest, "A new database is empty", "[question-store]")
{
	CHECK(Open()->Load().value().empty());
}

// The old server deleted all questions each time it started.
TEST_CASE_METHOD(SqliteQuestionStoreTest, "Questions are still there after reopening the database", "[question-store]")
{
	REQUIRE(Open()->Add(std::vector{kFirst, kSecond}));
	const std::vector<Question> questions = Open()->Load().value();
	REQUIRE(questions.size() == 2);
	CHECK(questions[0].text == kFirst.text);
	CHECK(questions[0].options == kFirst.options);
	CHECK(questions[0].correctOption == kFirst.correctOption);
	CHECK(questions[1].text == kSecond.text);
	CHECK(questions[1].correctOption == kSecond.correctOption);
}

TEST_CASE_METHOD(SqliteQuestionStoreTest, "Either all questions are added or none", "[question-store]")
{
	const auto store = Open();
	CHECK_THAT(store->Add(std::vector{kFirst, Question{.text = "Broken?", .options = {}, .correctOption = 0}}).error(), ContainsSubstring("Broken?"));
	CHECK(store->Load().value().empty());
	CHECK(store->Add(std::vector{kFirst}));
	CHECK(store->Load().value().size() == 1);
}

TEST_CASE_METHOD(SqliteQuestionStoreTest, "A database from a newer server is refused", "[question-store]")
{
	std::ignore = Open();
	SqliteDatabase(m_path).Execute("PRAGMA user_version = 2");
	CHECK_THAT(SqliteQuestionStore::Open(m_path).error(), ContainsSubstring("version 2"));
}

// Such as the Quiz.db of the old server.
TEST_CASE_METHOD(SqliteQuestionStoreTest, "Databases of other programs are left alone", "[question-store]")
{
	SqliteDatabase(m_path).Execute("CREATE TABLE Questions(ID INTEGER); INSERT INTO Questions VALUES (7)");
	CHECK_THAT(SqliteQuestionStore::Open(m_path).error(), ContainsSubstring("not made by this server"));
	CHECK(SqliteDatabase(m_path).QueryInt("SELECT ID FROM Questions") == 7);
}

TEST_CASE_METHOD(SqliteQuestionStoreTest, "Database files that can't be used are reported", "[question-store]")
{
	CHECK_THAT(SqliteQuestionStore::Open(m_folder / "missing" / "quiz.db").error(), ContainsSubstring("quiz.db"));
	std::ofstream(m_path) << std::string(5000, 'x');
	CHECK_THAT(SqliteQuestionStore::Open(m_path).error(), ContainsSubstring("not a database"));
}
