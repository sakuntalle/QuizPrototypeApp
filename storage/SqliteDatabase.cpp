#include "storage/SqliteDatabase.h"

#include <sqlite3.h>

#include <cstddef>

namespace quiz
{
	namespace
	{
		constexpr int kBusyTimeoutMs = 5000;

		// SQLite wants UTF-8, on Windows too.
		[[nodiscard]] std::string ToUtf8(const std::filesystem::path& path)
		{
			const std::u8string text = path.u8string();
			return {text.begin(), text.end()};
		}
	}

	void SqliteDatabase::Close::operator()(sqlite3* database) const
	{
		sqlite3_close(database);
	}

	SqliteDatabase::SqliteDatabase(const std::filesystem::path& path)
	{
		sqlite3* database = nullptr;
		const int result = sqlite3_open(ToUtf8(path).c_str(), &database);
		// Even a failed open returns a handle, which has to be closed.
		m_database.reset(database);
		if (result != SQLITE_OK)
		{
			throw SqliteError(database ? sqlite3_errmsg(database) : sqlite3_errstr(result));
		}
		sqlite3_busy_timeout(database, kBusyTimeoutMs);
	}

	void SqliteDatabase::Execute(const std::string& sql)
	{
		if (sqlite3_exec(m_database.get(), sql.c_str(), nullptr, nullptr, nullptr) != SQLITE_OK)
		{
			throw SqliteError(sqlite3_errmsg(m_database.get()));
		}
	}

	int SqliteDatabase::QueryInt(std::string_view sql)
	{
		SqliteStatement query(*this, sql);
		if (!query.Step())
		{
			throw SqliteError("the query returned no rows");
		}
		return query.GetInt(0);
	}

	void SqliteStatement::Finalize::operator()(sqlite3_stmt* statement) const
	{
		sqlite3_finalize(statement);
	}

	SqliteStatement::SqliteStatement(SqliteDatabase& database, std::string_view sql)
		: m_database(database.m_database.get())
	{
		sqlite3_stmt* statement = nullptr;
		const int result = sqlite3_prepare_v2(m_database, sql.data(), static_cast<int>(sql.size()), &statement, nullptr);
		m_statement.reset(statement);
		Check(result);
	}

	void SqliteStatement::Bind(int parameter, std::string_view value)
	{
		Check(sqlite3_bind_text64(m_statement.get(), parameter, value.data(), value.size(), SQLITE_TRANSIENT, SQLITE_UTF8));
	}

	void SqliteStatement::Bind(int parameter, int value)
	{
		Check(sqlite3_bind_int(m_statement.get(), parameter, value));
	}

	bool SqliteStatement::Step()
	{
		const int result = sqlite3_step(m_statement.get());
		if (result != SQLITE_ROW && result != SQLITE_DONE)
		{
			throw SqliteError(sqlite3_errmsg(m_database));
		}
		return result == SQLITE_ROW;
	}

	void SqliteStatement::Run()
	{
		if (Step())
		{
			throw SqliteError("the statement returned rows");
		}
	}

	void SqliteStatement::Reset()
	{
		sqlite3_reset(m_statement.get());
		sqlite3_clear_bindings(m_statement.get());
	}

	int SqliteStatement::GetInt(int column) const
	{
		return sqlite3_column_int(m_statement.get(), column);
	}

	std::string SqliteStatement::GetText(int column) const
	{
		const unsigned char* text = sqlite3_column_text(m_statement.get(), column);
		const int size = sqlite3_column_bytes(m_statement.get(), column);
		return text ? std::string(reinterpret_cast<const char*>(text), static_cast<std::size_t>(size)) : std::string();
	}

	void SqliteStatement::Check(int result) const
	{
		if (result != SQLITE_OK)
		{
			throw SqliteError(sqlite3_errmsg(m_database));
		}
	}

	SqliteTransaction::SqliteTransaction(SqliteDatabase& database)
		: m_database(database)
	{
		// Takes the write lock now, so what is read inside can't change.
		m_database.Execute("BEGIN IMMEDIATE");
	}

	SqliteTransaction::~SqliteTransaction()
	{
		if (m_open)
		{
			try
			{
				m_database.Execute("ROLLBACK");
			}
			catch (const SqliteError&)
			{
				// SQLite has already rolled back, as it does for some errors.
			}
		}
	}

	void SqliteTransaction::Commit()
	{
		m_database.Execute("COMMIT");
		m_open = false;
	}
}
