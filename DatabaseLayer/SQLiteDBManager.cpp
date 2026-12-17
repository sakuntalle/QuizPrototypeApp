#include "stdafx.h"
#include <iostream>
#include "SQLiteDBManager.h"
#include <fstream>
#include <sstream>
#include <string>
#include <boost/algorithm/string/split.hpp>                                      
#include <boost/algorithm/string.hpp>
#include <vector>

SQLiteDBManager::SQLiteDBManager()
{
	// should be moved on a server parameter 
	CreateDB();	
}


SQLiteDBManager::~SQLiteDBManager()
{
}

bool SQLiteDBManager::CreateDB()
{
	try
	{
		mSQLiteDB.open(SQLITE_DB_PATH);

		mSQLiteDB.exec("begin transaction;");
		mSQLiteDB.exec("drop table if exists Questions;");
		mSQLiteDB.exec("create table Questions(ID integer primary key, \
				   							Text char(40), \
											Option0 char(20), \
											Option1 char(20), \
											Option2 char(20), \
											Option3 char(20), \
											AnswerIdx int \
											); ");
		
		mSQLiteDB.exec("commit transaction;");

		PopulateDB();

		return true;
	}
	catch (const SQLiteError& e)
	{
		std::cerr << e.code() << ":" << e.what() << std::endl;
		ASSERT(false);
		return false;
	}
}

bool SQLiteDBManager::PopulateDB()
{
	try
	{
		std::ifstream qFile(QUESTIONS_PATH);

		mSQLiteDB.exec("begin transaction;");

		SQLiteStatement insert(mSQLiteDB, "insert into Questions (Text, Option0, Option1, Option2, Option3, AnswerIdx) values (?, ?, ?, ?, ?, ?);");
		std::string line;

		while (std::getline(qFile, line))
		{
			std::vector<std::string> strQuestionItems;
			boost::algorithm::split(strQuestionItems, line, boost::is_any_of(","));

			ASSERT(strQuestionItems.size() == COLUMN_NO);

			insert.reset();
			for (int nColumn = 0; nColumn < 5; nColumn++)
			{
				insert.bind(nColumn + 1, strQuestionItems[nColumn]);
			}
			insert.bind(6, atoi(strQuestionItems[5].c_str()));
			insert.step();
			ASSERT(mSQLiteDB.changes() == 1);
		}

		mSQLiteDB.exec("commit transaction;");
		return true;

	}
	catch (const SQLiteError& e)
	{
		std::cerr << e.code() << ":" << e.what() << std::endl;
		ASSERT(false);
		return false;
	}

	return true;
}

bool SQLiteDBManager::GetQuestions(QuestionsMap& questions)
{
	try
	{
		mSQLiteDB.open(SQLITE_DB_PATH);

		size_t queryResSize = mSQLiteDB.queryInt("select count(*) from Questions;");

		SQLiteStatement query(mSQLiteDB, "select * from Questions;");

		questions.clear();
		questions.reserve(queryResSize);

		while (query.step())
		{
			questions.emplace(query.columnInt(0), QuestionItem(query.columnText(1).c_str(), query.columnText(2).c_str(), query.columnText(3).c_str(), query.columnText(4).c_str(), query.columnText(5).c_str(), query.columnInt(6)));
		}
	
		return true;
	}
	catch (const SQLiteError& e)
	{
		std::cerr << e.code() << ":" << e.what() << std::endl;
		ASSERT(false);
		return false;
	}
}