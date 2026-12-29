#pragma once

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

struct sqlite3;
struct sqlite3_stmt;

// A minimal C++ wrapper around the SQLite C API: only what the quiz server
// needs. Errors are reported by throwing SqliteError.
namespace quiz
{
	class SqliteError : public std::runtime_error
	{
	public:
		using std::runtime_error::runtime_error;
	};

	class SqliteDatabase
	{
	public:
		// Opens the database file, creating it if it doesn't exist.
		explicit SqliteDatabase(const std::filesystem::path& path);

		// Runs one or more SQL statements that return no rows.
		void Execute(const std::string& sql);

		// Runs a query and returns the first column of its first row.
		[[nodiscard]] int QueryInt(std::string_view sql);

	private:
		friend class SqliteStatement;

		struct Close
		{
			void operator()(sqlite3* database) const;
		};

		std::unique_ptr<sqlite3, Close> m_database;
	};

	// A prepared statement. Bind the parameters (numbered from 1), then call
	// Step() until it returns false, or Run() if it returns no rows. Call Reset()
	// to use it again.
	class SqliteStatement
	{
	public:
		SqliteStatement(SqliteDatabase& database, std::string_view sql);

		void Bind(int parameter, std::string_view value);
		void Bind(int parameter, int value);

		// Returns true when a row is available, false when there are no more.
		[[nodiscard]] bool Step();
		void Run();
		void Reset();

		// Values of the current row, with columns numbered from 0.
		[[nodiscard]] int GetInt(int column) const;
		[[nodiscard]] std::string GetText(int column) const;

	private:
		struct Finalize
		{
			void operator()(sqlite3_stmt* statement) const;
		};

		void Check(int result) const;

		sqlite3* m_database; // owned by the SqliteDatabase
		std::unique_ptr<sqlite3_stmt, Finalize> m_statement;
	};

	// Undoes everything since it was created, unless Commit() is called.
	class SqliteTransaction
	{
	public:
		explicit SqliteTransaction(SqliteDatabase& database);
		~SqliteTransaction();

		SqliteTransaction(const SqliteTransaction&) = delete;
		SqliteTransaction& operator=(const SqliteTransaction&) = delete;

		void Commit();

	private:
		SqliteDatabase& m_database;
		bool m_open = true;
	};
}
