#pragma once
#ifndef SQLiteDatabase_h__
#define SQLiteDatabase_h__

#include <stdexcept>
#include <string>

struct sqlite3;
struct sqlite3_stmt;

// A minimal C++ wrapper around the SQLite C API: only what the quiz server
// needs. Errors are reported by throwing SQLiteError.

class SQLiteError : public std::runtime_error
{
public:
	SQLiteError(int nCode, const std::string& strMessage);

	// The SQLite result code (SQLITE_ERROR, SQLITE_CANTOPEN, ...).
	int code() const { return m_nCode; }

private:
	int m_nCode;
};

class SQLiteDatabase
{
public:
	SQLiteDatabase();
	~SQLiteDatabase();

	// Opens (or creates) the database file, closing any database already open.
	void open(const char* szPath);
	void close();

	// Runs one or more SQL statements that return no rows. Returns the number
	// of rows changed by the last one.
	int exec(const char* szSQL);

	// Runs a query and returns the first column of its first row as an integer.
	int queryInt(const char* szSQL);

	// The number of rows changed by the most recent statement.
	int changes() const;

	sqlite3* handle() const { return m_pDB; }

private:
	SQLiteDatabase(const SQLiteDatabase&);
	SQLiteDatabase& operator=(const SQLiteDatabase&);

	sqlite3* checkOpen() const;

	sqlite3* m_pDB;
};

// A prepared statement. Bind parameters (numbered from 1), then call step()
// until it returns false; call reset() to run it again.
class SQLiteStatement
{
public:
	SQLiteStatement(SQLiteDatabase& db, const char* szSQL);
	~SQLiteStatement();

	void bind(int nParam, const std::string& strValue);
	void bind(int nParam, int nValue);

	// Runs the statement up to its next row. Returns true when a row is
	// available, false when the statement has finished.
	bool step();
	void reset();

	// Column values of the current row, numbered from 0. NULL reads as 0 or "".
	int columnInt(int nColumn) const;
	std::string columnText(int nColumn) const;

private:
	SQLiteStatement(const SQLiteStatement&);
	SQLiteStatement& operator=(const SQLiteStatement&);

	void check(int nResult) const;

	sqlite3* m_pDB;
	sqlite3_stmt* m_pStmt;
};

#endif // SQLiteDatabase_h__
