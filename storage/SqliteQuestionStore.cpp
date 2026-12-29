#include "storage/SqliteQuestionStore.h"

#include <format>
#include <utility>

namespace quiz
{
	namespace
	{
		// Kept in the database as its user_version. To change the tables,
		// raise it and upgrade older databases in PrepareSchema.
		constexpr int kSchemaVersion = 1;

		constexpr const char* kCreateSchema = R"(
			CREATE TABLE questions(
				id             INTEGER PRIMARY KEY,
				text           TEXT NOT NULL,
				option0        TEXT NOT NULL,
				option1        TEXT NOT NULL,
				option2        TEXT NOT NULL,
				option3        TEXT NOT NULL,
				correct_option INTEGER NOT NULL CHECK (correct_option BETWEEN 0 AND 3)
			) STRICT;
		)";
		static_assert(protocol::kOptionCount == 4, "the questions table has four options");

		void PrepareSchema(SqliteDatabase& database)
		{
			SqliteTransaction transaction(database);
			const int version = database.QueryInt("PRAGMA user_version");
			if (version == kSchemaVersion)
			{
				return;
			}
			if (version != 0)
			{
				throw SqliteError(std::format("it has version {}, but this server only knows version {}", version, kSchemaVersion));
			}
			if (database.QueryInt("SELECT count(*) FROM sqlite_master") != 0)
			{
				throw SqliteError("it was not made by this server");
			}
			database.Execute(kCreateSchema);
			database.Execute(std::format("PRAGMA user_version = {}", kSchemaVersion));
			transaction.Commit();
		}
	}

	std::expected<std::unique_ptr<SqliteQuestionStore>, std::string> SqliteQuestionStore::Open(const std::filesystem::path& path)
	{
		try
		{
			SqliteDatabase database(path);
			PrepareSchema(database);
			return std::unique_ptr<SqliteQuestionStore>(new SqliteQuestionStore(std::move(database)));
		}
		catch (const SqliteError& error)
		{
			return std::unexpected(std::format("cannot use the database {}: {}", path.string(), error.what()));
		}
	}

	SqliteQuestionStore::SqliteQuestionStore(SqliteDatabase database)
		: m_database(std::move(database))
	{
	}

	std::expected<std::vector<Question>, std::string> SqliteQuestionStore::Load()
	{
		try
		{
			std::vector<Question> questions;
			SqliteStatement query(m_database,
				"SELECT text, option0, option1, option2, option3, correct_option FROM questions ORDER BY id");
			while (query.Step())
			{
				questions.push_back({
					.text = query.GetText(0),
					.options = {query.GetText(1), query.GetText(2), query.GetText(3), query.GetText(4)},
					.correctOption = static_cast<std::size_t>(query.GetInt(5)),
				});
			}
			return questions;
		}
		catch (const SqliteError& error)
		{
			return std::unexpected(std::format("cannot load the questions: {}", error.what()));
		}
	}

	std::expected<void, std::string> SqliteQuestionStore::Add(std::span<const Question> questions)
	{
		try
		{
			SqliteTransaction transaction(m_database);
			SqliteStatement insert(m_database,
				"INSERT INTO questions(text, option0, option1, option2, option3, correct_option) VALUES (?, ?, ?, ?, ?, ?)");
			for (const Question& question : questions)
			{
				if (!question.IsValid())
				{
					return std::unexpected(std::format("the question \"{}\" is not valid", question.text));
				}
				insert.Reset();
				int parameter = 1;
				insert.Bind(parameter++, question.text);
				for (const std::string& option : question.options)
				{
					insert.Bind(parameter++, option);
				}
				insert.Bind(parameter, static_cast<int>(question.correctOption));
				insert.Run();
			}
			insert.Reset();
			transaction.Commit();
			return {};
		}
		catch (const SqliteError& error)
		{
			return std::unexpected(std::format("cannot save the questions: {}", error.what()));
		}
	}
}
