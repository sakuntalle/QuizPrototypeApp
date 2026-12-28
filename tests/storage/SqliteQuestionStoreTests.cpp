#include "storage/SqliteQuestionStore.h"

#include <gmock/gmock.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <string>
#include <system_error>
#include <tuple>
#include <vector>

using namespace quiz;
using testing::HasSubstr;
using testing::IsEmpty;
using testing::SizeIs;

namespace
{
	const Question kFirst{"What is 2 + 2?", {"3", "4", "5", "6"}, 1};
	const Question kSecond{"Quotes ' \" and | and , and ăîșț?", {"a", "b", "c", "d"}, 3};

	class SqliteQuestionStoreTest : public testing::Test
	{
	protected:
		SqliteQuestionStoreTest()
		{
			std::filesystem::create_directory(m_folder);
		}

		~SqliteQuestionStoreTest() override
		{
			std::error_code ignored;
			std::filesystem::remove_all(m_folder, ignored);
		}

		std::unique_ptr<SqliteQuestionStore> Open() const
		{
			return SqliteQuestionStore::Open(m_path).value();
		}

		std::filesystem::path m_folder = std::filesystem::temp_directory_path()
			/ ("quiz-ăî-" + std::to_string(std::random_device{}()));
		std::filesystem::path m_path = m_folder / "quiz.db";
	};
}

TEST_F(SqliteQuestionStoreTest, ANewDatabaseIsEmpty)
{
	EXPECT_THAT(Open()->Load().value(), IsEmpty());
}

// The old server deleted all questions each time it started.
TEST_F(SqliteQuestionStoreTest, QuestionsAreStillThereAfterReopening)
{
	ASSERT_TRUE(Open()->Add(std::vector{kFirst, kSecond}));
	const std::vector<Question> questions = Open()->Load().value();
	ASSERT_THAT(questions, SizeIs(2));
	EXPECT_EQ(questions[0].text, kFirst.text);
	EXPECT_EQ(questions[0].options, kFirst.options);
	EXPECT_EQ(questions[0].correctOption, kFirst.correctOption);
	EXPECT_EQ(questions[1].text, kSecond.text);
	EXPECT_EQ(questions[1].correctOption, kSecond.correctOption);
}

TEST_F(SqliteQuestionStoreTest, AddsAllQuestionsOrNone)
{
	const auto store = Open();
	EXPECT_THAT(store->Add(std::vector{kFirst, Question{"Broken?", {}, 0}}).error(), HasSubstr("Broken?"));
	EXPECT_THAT(store->Load().value(), IsEmpty());
	EXPECT_TRUE(store->Add(std::vector{kFirst}));
	EXPECT_THAT(store->Load().value(), SizeIs(1));
}

TEST_F(SqliteQuestionStoreTest, RefusesADatabaseFromANewerServer)
{
	std::ignore = Open();
	SqliteDatabase(m_path).Execute("PRAGMA user_version = 2");
	EXPECT_THAT(SqliteQuestionStore::Open(m_path).error(), HasSubstr("version 2"));
}

// Such as the Quiz.db of the old server.
TEST_F(SqliteQuestionStoreTest, LeavesOtherDatabasesAlone)
{
	SqliteDatabase(m_path).Execute("CREATE TABLE Questions(ID INTEGER); INSERT INTO Questions VALUES (7)");
	EXPECT_THAT(SqliteQuestionStore::Open(m_path).error(), HasSubstr("not made by this server"));
	EXPECT_EQ(SqliteDatabase(m_path).QueryInt("SELECT ID FROM Questions"), 7);
}

TEST_F(SqliteQuestionStoreTest, ReportsFilesItCannotUse)
{
	EXPECT_THAT(SqliteQuestionStore::Open(m_folder / "missing" / "quiz.db").error(), HasSubstr("quiz.db"));
	std::ofstream(m_path) << std::string(5000, 'x');
	EXPECT_THAT(SqliteQuestionStore::Open(m_path).error(), HasSubstr("not a database"));
}
