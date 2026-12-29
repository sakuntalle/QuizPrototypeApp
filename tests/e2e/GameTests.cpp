#include "Player.h"
#include "ServerProcess.h"

#include <QTest>

#include <catch2/catch_test_macros.hpp>

#include <memory>

namespace
{
	// Games between two players. Ana always connects first, so it matters who
	// has which client.
	class Game
	{
	protected:
		ServerProcess server;
		std::unique_ptr<Player> ana = OpenClient(ClientsToTest().first, server.Address());
		std::unique_ptr<Player> bogdan = OpenClient(ClientsToTest().second, server.Address());
	};

	// What doesn't depend on the other player's client.
	class OnePlayer
	{
	protected:
		ServerProcess server;
		std::unique_ptr<Player> ana = OpenClient(ClientsToTest().first, server.Address());
	};
}

// Tests with the tag [two-players] run for every combination of clients, and
// the others once for each client. See tests/CMakeLists.txt.

TEST_CASE_METHOD(Game, "Two players play", "[two-players]")
{
	ana->Screenshot("1-connect");
	ana->ConnectTo(server.Address(), "Ana");
	CHECK(ana->Shows("Waiting for another player"));
	ana->Screenshot("2-waiting");

	bogdan->ConnectTo(server.Address(), "Bogdan");
	CHECK(ana->Shows("Playing against Bogdan"));
	CHECK(bogdan->Shows("Playing against Ana"));
	CHECK(ana->Shows("What is 2 + 2?"));
	ana->Screenshot("3-question");

	ana->Click("four");
	CHECK(ana->Shows("That's right!"));
	CHECK_FALSE(ana->CanClick("three"));
	ana->Screenshot("4-right");

	bogdan->Click("three");
	CHECK(bogdan->Shows("That's wrong."));
	bogdan->Screenshot("5-wrong");
	bogdan->Click("four");
	CHECK(bogdan->Shows("That's right!"));
}

TEST_CASE_METHOD(Game, "A player is told when the opponent closes their window", "[two-players]")
{
	ana->ConnectTo(server.Address(), "Ana");
	CHECK(ana->Shows("Waiting"));
	bogdan->ConnectTo(server.Address(), "Bogdan");
	CHECK(ana->Shows("Playing against Bogdan"));
	bogdan->CloseWindow();
	CHECK(ana->Shows("Bogdan left the game"));
	ana->Screenshot("6-left");
}

TEST_CASE_METHOD(Game, "A player who cancels is not matched", "[two-players]")
{
	const std::unique_ptr<Player> corina = OpenClient(ClientsToTest().first, server.Address());
	ana->ConnectTo(server.Address(), "Ana");
	CHECK(ana->Shows("Waiting"));
	ana->Click("Cancel");
	CHECK(ana->Shows("Your name"));
	QTest::qWait(100); // for the server to notice

	bogdan->ConnectTo(server.Address(), "Bogdan");
	CHECK(bogdan->Shows("Waiting"));
	corina->ConnectTo(server.Address(), "Corina");
	CHECK(bogdan->Shows("Playing against Corina"));
}

TEST_CASE_METHOD(Game, "Players can leave and play again", "[two-players]")
{
	for (int round = 0; round < 2; ++round)
	{
		ana->ConnectTo(server.Address(), "Ana");
		CHECK(ana->Shows("Waiting"));
		bogdan->ConnectTo(server.Address(), "Bogdan");
		CHECK(ana->Shows("What is 2 + 2?"));
		CHECK(bogdan->Shows("What is 2 + 2?"));
		CHECK(ana->CanClick("four"));
		ana->Click("four");
		CHECK(ana->Shows("That's right!"));
		ana->Click("Leave game");
		CHECK(bogdan->Shows("Ana left the game"));
		bogdan->Click("Leave game");
		CHECK(bogdan->Shows("Your name"));
		QTest::qWait(100);
	}
}

// The web client suggests the server that its page came from.
TEST_CASE_METHOD(OnePlayer, "The client suggests a server")
{
	CHECK(ana->Shows(ClientsToTest().first == ClientKind::Web ? server.Address() : "localhost"));
}

TEST_CASE_METHOD(OnePlayer, "The client works with the keyboard")
{
	ana->TypeAtOnce("Ana");
	CHECK(ana->Shows("Ana"));
	ana->Type("Server", server.Address());
	ana->PressEnter();
	CHECK(ana->Shows("Waiting for another player"));
}

TEST_CASE_METHOD(OnePlayer, "Mistakes are explained")
{
	ana->Click("Connect");
	CHECK(ana->Shows("Please enter your name."));
	ana->ConnectTo("not an address", "Ana");
	CHECK(ana->Shows("The server address doesn't look right."));
	ana->Screenshot("7-problem");
}

TEST_CASE_METHOD(OnePlayer, "The client survives a server that crashes and comes back")
{
	ana->ConnectTo(server.Address(), "Ana");
	CHECK(ana->Shows("Waiting"));
	server.Kill();
	CHECK(ana->Shows("The connection to the server was lost."));

	ana->Click("Connect");
	CHECK(ana->Shows("Can't connect to a quiz server"));

	server.Start();
	ana->Click("Connect");
	CHECK(ana->Shows("Waiting for another player"));
}

#ifndef Q_OS_WIN
TEST_CASE_METHOD(OnePlayer, "The player is told when the server shuts down")
{
	ana->ConnectTo(server.Address(), "Ana");
	CHECK(ana->Shows("Waiting"));
	server.Stop();
	CHECK(ana->Shows("The server was shut down."));
}
#endif
