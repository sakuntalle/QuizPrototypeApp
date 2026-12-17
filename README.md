# QuizApp

A prototype two-player quiz game for Windows, written in C++ with MFC. A server
pairs up connected players and sends them multiple-choice questions; each
player answers in a desktop client.

## How it works

- **QuizServer** loads the questions into a SQLite database and listens for
  players on `127.0.0.1:2016`.
- **QuizClient** connects to the server with a player name. As soon as two
  players are connected, the server starts a game between them. Each client
  shows both players' names and a question with four answers, and tells the
  player whether their answer was right.

As a prototype, a game currently stops after the first question, and the score
fields in the client are not updated yet. The server only listens on
localhost, so the server and both clients run on the same machine.

## Repository layout

| Path | Contents |
| --- | --- |
| `QuizServer/` | The server app, its CMake file, and `QuizDB/` (the questions) |
| `QuizClient/` | The client app and its CMake file |
| `CommLayer/` | Networking and messages shared by both apps (Boost.Asio, Boost.Serialization) |
| `DatabaseLayer/` | SQLite access used by the server |
| `External/` | Third-party code: CppSQLite3 (SQLite and Boost are downloaded by the build) |
| `UnitTests/`, `AutomationTests/` | Placeholders; no tests yet |

## Building

The project builds on Windows only, with MSVC, as 32-bit. It was written for
Visual Studio 2013 (toolset v120) and Boost 1.60.

> The CMake build replaced the original Visual Studio 2013 solutions and has
> not yet been tested on Windows. Reports and fixes are welcome.

You need:

- Windows, with Visual Studio 2013 or a later Visual Studio that has the v120
  toolset installed
- CMake 3.18 or later
- An internet connection for the first configure, which downloads SQLite and
  Boost (see below)

From the repository root:

```bat
cmake -S . -B build -A Win32 -T v120
cmake --build build --config Debug
```

The executables are written to `build\bin\Debug\` (or `Release\`). The build
copies the question files to `build\bin\QuizDB\`, where the server looks for
them.

### SQLite

SQLite is not included in this repository. The first time you configure a
build folder, CMake downloads the SQLite 3.13.0 amalgamation (2 MB, checked
against a pinned SHA-256) from sqlite.org into `build\_deps\sqlite\` and
compiles it into the server. To use a copy you already have, pass
`-DQUIZ_SQLITE_DIR=<folder with sqlite3.c and sqlite3.h>`.

### Boost

Boost 1.60.0 is not included in this repository. The first time you configure
a build folder, CMake downloads the Boost 1.60.0 source release (71 MB, checked
against its official SHA-256), and builds the four libraries the apps use:
system, serialization, date_time and regex. This takes a few minutes and
happens once per build folder. The download and its build stay in
`build\_deps\boost\`.

To use a Boost you already have instead, unpack it to `External\boost_1_60_0`
(git ignores that folder) or pass `-DQUIZ_BOOST_ROOT=<boost folder>`, with its
compiled libraries in `<boost folder>\stage\lib` (or set
`QUIZ_BOOST_LIBRARYDIR`). To build those libraries yourself:

```bat
cd <boost folder>
bootstrap.bat
b2 toolset=msvc-12.0 address-model=32 link=static runtime-link=shared threading=multi variant=debug,release --with-system --with-serialization --with-date_time --with-regex stage
```

Pass `-DQUIZ_FETCH_BOOST=OFF` to turn off the automatic download.

## Questions

The questions live in `QuizServer/QuizDB/Questions.txt`, one per line:

```
question,answer 1,answer 2,answer 3,answer 4,index of the correct answer (0-3)
```

Commas separate the fields, so questions and answers cannot contain commas.
The server rebuilds `Quiz.db` from this file every time it starts.

## Third-party code

| Component | Location | License |
| --- | --- | --- |
| CppSQLite3, by Rob Groves | `External/CppSQLite3/` | Permissive license, see `External/CppSQLite3/LICENSE.txt` |

The build also downloads these, which are not part of this repository:

| Component | License |
| --- | --- |
| [SQLite](https://www.sqlite.org/) 3.13.0 | Public domain |
| [Boost](https://www.boost.org/) 1.60.0 | Boost Software License 1.0 |

## License

The code in this repository, apart from the third-party code above, is
released under the BSD 3-Clause License. See [LICENSE](LICENSE).
