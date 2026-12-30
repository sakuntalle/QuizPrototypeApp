# QuizApp

A multiplayer quiz game in C++23: a command-line server, and a Qt 6 client for
macOS, Linux, Windows and the web.

> **Work in progress.** The server, the desktop client and the web client work.
> This replaces an older Windows-only version, which is still in the Git
> history.

## How it works

Players connect to the server and log in with a name. As soon as two players
are waiting, the server starts a game between them: both get the same question
with four answers. The server checks each answer and tells the player whether
it was right. A game has one question for now.

Clients and server exchange JSON messages over WebSockets, described in
[protocol/Messages.h](protocol/Messages.h). The server also sends the web client
to browsers, on the same port. [docs/architecture.md](docs/architecture.md) shows
how all of it works, with diagrams.

## Repository layout

| Path | Contents |
| --- | --- |
| `core/` | Matchmaking, games and their rules, without networking, storage or UI |
| `protocol/` | The messages between the clients and the server |
| `storage/` | The questions, kept in SQLite |
| `server/` | The server (Boost.Asio and Boost.Beast) |
| `client/` | The client (Qt Quick and Qt WebSockets) |
| `tests/` | Tests of each part, in a folder of the same name; `tests/e2e/` tests the real desktop and web clients, with the same tests for both, and plays whole games against the real server program |
| `cmake/` | Build scripts, including the one that downloads the dependencies |
| `docs/` | How everything works, and how to build and run it |

## Building and running

You need CMake and a C++23 compiler. The build downloads the rest, including Qt.
This builds the server and the desktop client, and starts the server:

```sh
cmake --workflow --preset desktop-binaries-debug
build/desktop-binaries-debug/server/quiz_server --import-questions storage/SampleQuestions.txt
```

The full guide is in
[docs/building-and-running.md](docs/building-and-running.md): what to install on
macOS, Linux and Windows, the web client, playing from several computers, and
the tests.

Connections are not encrypted yet, so don't open the server to the internet.

## Question files

One question per line:

```
question,answer 1,answer 2,answer 3,answer 4,index of the correct answer (0-3)
```

Commas separate the fields, so questions and answers can't contain commas.

## Third-party code

This repository contains no third-party code. The build downloads these:

| Component | License |
| --- | --- |
| [Boost](https://www.boost.org/) 1.92.0 | Boost Software License 1.0 |
| [Qt](https://www.qt.io/) 6.12.1, for the client | LGPLv3 (GPLv3 for web builds) |
| [Emscripten](https://emscripten.org/) 5.0.5, for building the web client | MIT License and University of Illinois/NCSA License |
| [SQLite](https://www.sqlite.org/) 3.55.0 | Public domain |
| [CLI11](https://github.com/CLIUtils/CLI11) 2.7.2 | BSD 3-Clause |
| [Catch2](https://github.com/catchorg/Catch2) 3.16.1, for the tests | Boost Software License 1.0 |
| [Python](https://github.com/astral-sh/python-build-standalone) 3.13.18, for building the web client | Python Software Foundation License |
| [Node.js](https://nodejs.org/) 24.19.0, for building and testing the web client | MIT License |
| [Playwright](https://playwright.dev/) 1.66.1, for the tests of the web client | Apache License 2.0 |

## License

The code in this repository is released under the BSD 3-Clause License. See [LICENSE](LICENSE).
