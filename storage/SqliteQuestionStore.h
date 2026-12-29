#pragma once

#include "storage/QuestionStore.h"
#include "storage/SqliteDatabase.h"

#include <filesystem>
#include <memory>

namespace quiz
{
	class SqliteQuestionStore : public QuestionStore
	{
	public:
		// Opens the database, creating it if it doesn't exist.
		[[nodiscard]] static std::expected<std::unique_ptr<SqliteQuestionStore>, std::string> Open(const std::filesystem::path& path);

		[[nodiscard]] std::expected<std::vector<Question>, std::string> Load() override;
		[[nodiscard]] std::expected<void, std::string> Add(std::span<const Question> questions) override;

	private:
		explicit SqliteQuestionStore(SqliteDatabase database);

		SqliteDatabase m_database;
	};
}
