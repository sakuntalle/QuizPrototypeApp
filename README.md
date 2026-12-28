# QuizApp

A multiplayer quiz game in C++23: a command-line server, and a Qt 6 client for
macOS, Linux, Windows and the web.

> **Work in progress.** The server and the desktop client work. The web client
> is next. This replaces an older Windows-only version, which is still in the
> Git history.

## How it works

Players connect to the server and log in with a name. As soon as two players
are waiting, the server starts a game between them: both get the same question
with four answers. The server checks each answer and tells the player whether
it was right. A game has one question for now.

Clients and server exchange JSON messages over WebSockets, described in
[protocol/Messages.h](protocol/Messages.h).

## Repository layout

| Path | Contents |
| --- | --- |
| `core/` | Matchmaking, lobbies and game rules, without networking, storage or UI |
| `protocol/` | The messages between the clients and the server |
| `storage/` | The questions, kept in SQLite |
| `server/` | The server (Boost.Asio and Boost.Beast) |
| `client/` | The client (Qt Quick and Qt WebSockets) |
| `UnitTests/` | Tests of the parts on their own |
| `AutomationTests/` | Whole games over real connections: scripted clients against the server, and the client's real windows against the real server program |
| `cmake/` | Build scripts, including the one that downloads the dependencies |

## Building

You need:

- CMake 3.25 or later
- A C++23 compiler. It is tested with Apple Clang 21 on macOS and GCC 15 on
  Linux, and not yet on Windows.
- Qt 6.8 or later with the Qt WebSockets module, for the client. To build only
  the server, add `-DQUIZ_BUILD_CLIENT=OFF` to the first command instead.

The first configure downloads the other dependencies.

```sh
cmake --preset debug -DCMAKE_PREFIX_PATH=<Qt folder, such as ~/Qt/6.12.1/macos>
cmake --build --preset debug
ctest --preset debug
```

Two more presets run the same tests with extra checks: `sanitize` for memory
errors and undefined behaviour, and `sanitize-threads` for data races.

To use Boost headers you already have, add
`-DQUIZ_BOOST_DIR=<folder that contains boost/>` to the first command.

## Running the server

```sh
build/debug/server/quiz_server --import-questions storage/SampleQuestions.txt
```

It listens on `127.0.0.1`, port 2016, and stops with Ctrl+C. The questions are
kept in `quiz.db`, so they only need to be imported once. Run it with `--help`
for all options.

Connections are not encrypted yet, so don't open the server to the internet.

## Running the client

On macOS, open `build/debug/client/quiz_client.app`. On Linux, run
`build/debug/client/quiz_client`, and on Windows
`build\debug\client\Debug\quiz_client.exe` with Qt's `bin` folder in the
`PATH`.

A game needs two players, so to try it alone, open the client twice (on macOS
with `open -n build/debug/client/quiz_client.app`).

## Question files

One question per line:

```
question,answer 1,answer 2,answer 3,answer 4,index of the correct answer (0-3)
```

Commas separate the fields, so questions and answers can't contain commas.

## Third-party code

This repository contains no third-party code. The build downloads these,
except for Qt, which you install yourself:

| Component | License |
| --- | --- |
| [Boost](https://www.boost.org/) 1.92.0 | Boost Software License 1.0 |
| [Qt](https://www.qt.io/) 6, for the client | LGPLv3 (GPLv3 for web builds) |
| [SQLite](https://www.sqlite.org/) 3.55.0 | Public domain |
| [GoogleTest](https://github.com/google/googletest) 1.18.0, for the tests | BSD 3-Clause License |

## License

The code in this repository is released under the BSD 3-Clause License. See [LICENSE](LICENSE).
