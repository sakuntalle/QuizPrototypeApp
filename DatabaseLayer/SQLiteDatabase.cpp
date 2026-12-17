#include "SQLiteDatabase.h"

#include <sqlite3.h>

namespace
{
	SQLiteError MakeError(sqlite3* pDB, int nCode)
	{
		const char* szMessage = pDB ? sqlite3_errmsg(pDB) : sqlite3_errstr(nCode);
		return SQLiteError(nCode, szMessage ? szMessage : "unknown SQLite error");
	}
}

SQLiteError::SQLiteError(int nCode, const std::string& strMessage)
	: std::runtime_error(strMessage)
	, m_nCode(nCode)
{
}

SQLiteDatabase::SQLiteDatabase()
	: m_pDB(nullptr)
{
}

SQLiteDatabase::~SQLiteDatabase()
{
	close();
}

void SQLiteDatabase::open(const char* szPath)
{
	close();

	int nResult = sqlite3_open(szPath, &m_pDB);
	if (nResult != SQLITE_OK)
	{
		SQLiteError error = MakeError(m_pDB, nResult);
		close();
		throw error;
	}
}

void SQLiteDatabase::close()
{
	if (m_pDB)
	{
		sqlite3_close(m_pDB);
		m_pDB = nullptr;
	}
}

int SQLiteDatabase::exec(const char* szSQL)
{
	sqlite3* pDB = checkOpen();

	char* szError = nullptr;
	int nResult = sqlite3_exec(pDB, szSQL, nullptr, nullptr, &szError);
	if (nResult != SQLITE_OK)
	{
		std::string strMessage = szError ? szError : sqlite3_errstr(nResult);
		sqlite3_free(szError);
		throw SQLiteError(nResult, strMessage);
	}
	return sqlite3_changes(pDB);
}

int SQLiteDatabase::queryInt(const char* szSQL)
{
	SQLiteStatement query(*this, szSQL);
	if (!query.step())
	{
		throw SQLiteError(SQLITE_ERROR, std::string("query returned no rows: ") + szSQL);
	}
	return query.columnInt(0);
}

int SQLiteDatabase::changes() const
{
	return sqlite3_changes(checkOpen());
}

sqlite3* SQLiteDatabase::checkOpen() const
{
	if (!m_pDB)
	{
		throw SQLiteError(SQLITE_MISUSE, "database is not open");
	}
	return m_pDB;
}

SQLiteStatement::SQLiteStatement(SQLiteDatabase& db, const char* szSQL)
	: m_pDB(db.handle())
	, m_pStmt(nullptr)
{
	if (!m_pDB)
	{
		throw SQLiteError(SQLITE_MISUSE, "database is not open");
	}
	check(sqlite3_prepare_v2(m_pDB, szSQL, -1, &m_pStmt, nullptr));
}

SQLiteStatement::~SQLiteStatement()
{
	sqlite3_finalize(m_pStmt);
}

void SQLiteStatement::bind(int nParam, const std::string& strValue)
{
	check(sqlite3_bind_text(m_pStmt, nParam, strValue.c_str(),
		static_cast<int>(strValue.size()), SQLITE_TRANSIENT));
}

void SQLiteStatement::bind(int nParam, int nValue)
{
	check(sqlite3_bind_int(m_pStmt, nParam, nValue));
}

bool SQLiteStatement::step()
{
	int nResult = sqlite3_step(m_pStmt);
	if (nResult == SQLITE_ROW)
	{
		return true;
	}
	if (nResult == SQLITE_DONE)
	{
		return false;
	}
	throw MakeError(m_pDB, nResult);
}

void SQLiteStatement::reset()
{
	sqlite3_reset(m_pStmt);
	sqlite3_clear_bindings(m_pStmt);
}

int SQLiteStatement::columnInt(int nColumn) const
{
	return sqlite3_column_int(m_pStmt, nColumn);
}

std::string SQLiteStatement::columnText(int nColumn) const
{
	const unsigned char* szText = sqlite3_column_text(m_pStmt, nColumn);
	return szText ? reinterpret_cast<const char*>(szText) : std::string();
}

void SQLiteStatement::check(int nResult) const
{
	if (nResult != SQLITE_OK)
	{
		throw MakeError(m_pDB, nResult);
	}
}
