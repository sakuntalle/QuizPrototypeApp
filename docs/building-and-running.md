# Building and running QuizApp

QuizApp has three programs, all built from this repository:

| Program | What it is | Where it runs |
| --- | --- | --- |
| Server | A command-line program that holds the questions and runs the games | macOS, Linux, Windows |
| Desktop client | The client that players use, as a desktop program | macOS, Linux, Windows |
| Web client | The same client, as a web page that the server sends | Browsers; tested in Chrome and in Safari's engine |

The desktop build makes the server and the desktop client together. The web
client has its own build.

- [What to install](#what-to-install)
- [Building](#building)
- [Running the server](#running-the-server)
- [Running the desktop client](#running-the-desktop-client)
- [Running the web client](#running-the-web-client)
- [Playing from several computers](#playing-from-several-computers)
- [Running the tests](#running-the-tests)
- [Build options](#build-options)
- [When something goes wrong](#when-something-goes-wrong)

Run all commands from the root of the repository, unless they say otherwise.

## What to install

You install only CMake and a C++23 compiler, and on Linux also some system
libraries. The build downloads everything else by itself.

**macOS:** Xcode or its command-line tools (`xcode-select --install`), and CMake
3.25 or later, for example with `brew install cmake`. Tested with Apple Clang 21.

**Linux:** On Ubuntu 26.04:

```sh
sudo apt install g++ cmake python3 \
    libgl-dev libopengl-dev libegl1 libglib2.0-0t64 libdbus-1-3 libfontconfig1 \
    libsm6 libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 libxcb-keysyms1 \
    libxcb-shape0 libwayland-cursor0 libwayland-egl1
```

The packages after `python3` are system libraries that Qt uses. Python is only
for the web client. On another distribution, install the same libraries, CMake
3.25 or later, and a compiler with full C++23 support. Tested with GCC 15.

**Windows:** Visual Studio 2026 with the "Desktop development with C++" workload.
It includes CMake. Visual Studio also adds a terminal to the Start menu, called
"Developer PowerShell for VS". Use that one for all the commands in this guide,
because an ordinary terminal doesn't find CMake and the compiler.

### What the build downloads

| | Version | Used for | Defined in |
| --- | --- | --- | --- |
| Qt | 6.12.1 | Both clients | [cmake/QuizDownloads.cmake](../cmake/QuizDownloads.cmake) |
| Emscripten | 5.0.5 | The web client | [cmake/QuizDownloads.cmake](../cmake/QuizDownloads.cmake) |
| Boost | 1.92.0 | The server and both clients | [cmake/QuizDependencies.cmake](../cmake/QuizDependencies.cmake) |
| SQLite | 3.55.0 | The server | [cmake/QuizDependencies.cmake](../cmake/QuizDependencies.cmake) |
| Catch2 | 3.16.1 | The tests | [cmake/QuizDependencies.cmake](../cmake/QuizDependencies.cmake) |
| Node.js | 24.19.0 | Building the web client, and its tests | [cmake/QuizDownloads.cmake](../cmake/QuizDownloads.cmake) |
| Playwright, with Chromium and WebKit | 1.66.1 | The tests of the web client | [tests/e2e/web/package-lock.json](../tests/e2e/web/package-lock.json) |

The versions are locked: the build checks each download against a hash, and never
uses another Qt or Emscripten that is on your computer. Each part is downloaded
only when you build something that needs it, so that first build needs an internet
connection and takes longer. Qt, Emscripten, Node.js and the browsers are kept in
`build/deps` and shared by all builds.

## Building

One command builds what you choose with a preset:

```sh
cmake --workflow --preset desktop-binaries-debug
```

Run the same command again after changing the code. These are the presets:

| To build | For development | Optimized build |
| --- | --- | --- |
| The server and the desktop client | `desktop-binaries-debug` | `desktop-binaries-release` |
| Only the server | `server-only-debug` | `server-only-release` |
| The web client, on macOS and Linux | `web-debug` | `web-release` |

The optimized server and desktop client run at full speed. The optimized web
client is about half the size of the other one, so it loads faster.

Every preset also builds its tests. For the web client these need more than for the
others, so see how to [leave them out](#browsers-for-the-web-clients-tests) if you
only want to play.

Each preset has its own folder, `build/<preset>`, with the results in:

| | macOS | Linux | Windows |
| --- | --- | --- | --- |
| Server | `server/quiz_server` | `server/quiz_server` | `server\Debug\quiz_server.exe` |
| Desktop client | `client/quiz_client.app` | `client/quiz_client` | `client\Debug\quiz_client.exe` |
| Web client | `client/site` | `client/site` | |

On Windows, the optimized builds are in `Release` instead of `Debug`.

There are no installers yet. On macOS and Linux the desktop client uses the Qt in
`build/deps`, so a copy of it won't start on another computer.

The web client can't be built on Windows yet. Use macOS, Linux, or
[WSL](https://learn.microsoft.com/windows/wsl/) for it. Once built, it runs in the
browser on any system.

## Running the server

The first time, give it questions:

```sh
build/desktop-binaries-debug/server/quiz_server --import-questions storage/SampleQuestions.txt
```

It says when it is ready:

```
imported 5 questions from storage/SampleQuestions.txt
listening on 127.0.0.1 port 2016, with 5 questions
```

Stop it with Ctrl+C. From the second time on,
`build/desktop-binaries-debug/server/quiz_server` is enough, because it keeps the
questions in a database, `quiz.db`, in the folder you start it from.

| Option | Meaning | Default |
| --- | --- | --- |
| `--address <ip>` | Listen on this address. `0.0.0.0` lets other computers connect | `127.0.0.1`, this computer only |
| `--port <number>` | Listen on this port; `0` picks a free one | `2016` |
| `--database <file>` | Where the questions are kept | `quiz.db` |
| `--import-questions <file>` | Add these questions, if the database has none | |
| `--web-client <folder>` | Also send this web client to browsers, on the same port | |
| `--help` | Show the options | |

To write your own questions, see [Question files](../README.md#question-files).
`--import-questions` does nothing if the database already has questions. To
replace them, stop the server, delete `quiz.db`, and import the new file.

## Running the desktop client

Start the server first. Then:

**macOS**

```sh
open build/desktop-binaries-debug/client/quiz_client.app
```

**Linux**

```sh
build/desktop-binaries-debug/client/quiz_client
```

**Windows**

```powershell
build\desktop-binaries-debug\client\Debug\quiz_client.exe
```

Enter a name and press Connect. The server is already filled in as `localhost`,
for a server on the same computer.

A game needs two players. To try it alone, start the client twice: on macOS with
`open -n build/desktop-binaries-debug/client/quiz_client.app`, on the others by
running the same command in a second terminal. One of the two can also be the web
client.

## Running the web client

The server sends it to browsers, if you say where it is:

```sh
build/desktop-binaries-debug/server/quiz_server --web-client build/web-release/client/site
```

Then open <http://localhost:2016>. The page and the game use the same address, so
the server is already filled in.

To play alone, open the page in two windows, side by side. Browsers slow down
pages in hidden tabs.

The server reads the files when it starts. After building the web client again,
restart the server and reload the page.

## Playing from several computers

> Connections aren't encrypted yet, and there are no accounts. Do this only in a
> network you trust, and don't open the server to the internet.

1. Start the server so that other computers can reach it:

   ```sh
   build/desktop-binaries-debug/server/quiz_server --address 0.0.0.0 --web-client build/web-release/client/site
   ```

   If the computer's firewall asks, allow it.
2. Find the address of that computer in your network, such as `192.168.1.10`.
3. In a browser, open `http://192.168.1.10:2016`. In the desktop client, enter
   `192.168.1.10` as the server. If the server doesn't use port 2016, add the port
   there too: `192.168.1.10:3000`.

The page has to be opened with `http://`, not `https://`, because the server
doesn't support encrypted connections yet.

## Running the tests

After building with a preset, run its tests with the same name:

```sh
ctest --preset desktop-binaries-debug --parallel 4
```

The tests open no windows on your screen. Both clients go through the same tests,
including whole games on the real server:

| Preset | What it tests |
| --- | --- |
| `desktop-binaries-debug` | The server, and the desktop client |
| `server-only-debug` | The server |
| `web-debug` | The web client in a real browser, alone and in games against web and desktop clients |

The optimized builds have the same tests, under `desktop-binaries-release`,
`server-only-release` and `web-release`.

Three more presets run the same tests with extra checks, which stop a program at its
first mistake and print where it is. They are used like the others, in all the
commands:

| Preset | Checks | Finds |
| --- | --- | --- |
| `sanitize` | The server and the desktop client | Memory errors and undefined behaviour; on Windows, only memory errors |
| `sanitize-web` | The web client, on macOS and Linux | Memory errors and undefined behaviour |
| `sanitize-threads` | The server, on macOS and Linux | Data races between threads |

### Browsers for the web client's tests

The web build also builds what its tests need: the server, the desktop client and
the browsers. The browsers are separate from the ones you use yourself. If you only
want the web client, leave its tests out, which makes the build shorter:

```sh
cmake --preset web-release -DQUIZ_BUILD_TESTS=OFF
cmake --build --preset web-release
```

On Linux, the browsers need more system libraries. Install them once, after the
first build and before the first test:

```sh
sudo build/deps/node/*/bin/node tests/e2e/web/node_modules/playwright/cli.js install-deps chromium webkit
```

`QUIZ_BROWSER` chooses the browser:

| Value | Browser |
| --- | --- |
| `chromium` (default) | The engine of Chrome |
| `webkit` | The engine of Safari |
| `chrome` | The Chrome that is installed on your computer |

For example, to test in Safari's engine:

```sh
QUIZ_BROWSER=webkit ctest --preset web-debug --parallel 4
```

## Build options

Set these with `cmake --preset desktop-binaries-debug -D<option>=<value>`, and then
build as usual. CMake remembers them until you change them or delete the build
folder.

| Option | Meaning | Default |
| --- | --- | --- |
| `QUIZ_BUILD_CLIENT` | Build the client | `ON` |
| `QUIZ_BUILD_TESTS` | Build the tests | `ON` |
| `QUIZ_BOOST_DIR` | Folder that contains Boost's `boost/`, to use it instead of downloading Boost | |

## When something goes wrong

**"Can't download …"** The build tries each download three times. Check the
internet connection, and run the same command again.

**The build still uses an old setting.** Delete the build folder, such as
`build/desktop-binaries-debug`, and build again. To download Qt, Emscripten and the
browsers again as well, delete `build/deps`.

**"the database quiz.db has no questions"** Start the server once with
`--import-questions`. If you did that before, you probably started it from
another folder this time.

**The server says that the address is already in use.** Another server is still
running on that port. Stop it, or choose another port with `--port`, and enter
the port in the client too: `localhost:3000`.

**`ctest` stops with "Parse error" in a file that ends in `_tests.cmake`.** Two
`ctest` commands ran in the same build folder at the same time. Delete the file
that the message names, and run them one after the other.

**The client can't connect.** Check that the server is running and that the
address is right. From another computer, the server also has to be started with
`--address 0.0.0.0`.

**The web page stays on "Loading…".** The first visit downloads about 25 MB, so it
can take a while.

**The browser says "This is a quiz server without the web client."** Start the
server with `--web-client`.
