# Architecture

How the server, the desktop client and the web client are built, and what happens
in them during a game. To build and run them, see
[building-and-running.md](building-and-running.md).

- [Overview](#overview)
- [A whole game](#a-whole-game)
- [The server](#the-server)
- [The clients](#the-clients)
- [What is different in the web client](#what-is-different-in-the-web-client)
- [When a connection is lost](#when-a-connection-is-lost)

## Overview

```mermaid
flowchart TD
    desktop["<b>Desktop client</b><br>on macOS, Linux and Windows"]
    web["<b>Web client</b><br>in a browser"]
    server["<b>quiz_server</b>"]
    database[("Questions,<br>in SQLite")]
    files["Files of the<br>web client"]
    desktop <-->|"the game,<br>over a WebSocket"| server
    web <-->|"the page, over HTTP;<br>the game, over a WebSocket"| server
    server -->|"reads at the start"| database
    server -->|"reads at the start"| files
```

- The desktop client and the web client are the same program, built for different
  systems. They share the screens, the logic and the messages.
- The server decides everything: who plays with whom, which question they get, and
  whether an answer is right. `GameStarted` doesn't say which answer that is.
- The server uses one port for the games and for sending the web client to
  browsers.

The code is split into libraries. An arrow means "uses":

```mermaid
flowchart TD
    quiz_server["<b>quiz_server</b><br>server/main.cpp"] --> server_lib["<b>server/</b><br>connections"]
    quiz_server --> storage["<b>storage/</b><br>questions in SQLite"]
    quiz_client["<b>quiz_client</b><br>client/main.cpp"] --> client_ui["<b>client/</b><br>screens and GameClient"]
    server_lib --> core["<b>core/</b><br>players and games"]
    storage --> core
    core --> protocol["<b>protocol/</b><br>messages"]
    client_ui --> protocol
```

`core/` has the rules of the game and knows nothing of networks or databases, so
its tests need neither. `protocol/` is the only code that the clients and the
server share.

## A whole game

Ana and Bogdan play. The messages are described in
[protocol/Messages.h](../protocol/Messages.h).

```mermaid
sequenceDiagram
    participant Ana
    participant Server
    participant Bogdan
    Ana->>Server: Login "Ana"
    Server->>Ana: KeepAlive
    Server->>Ana: LoggedIn
    Note over Ana: waits for another player
    Bogdan->>Server: Login "Bogdan"
    Server->>Bogdan: KeepAlive
    Server->>Bogdan: LoggedIn
    Note over Server: two players wait, so a game starts
    Server->>Ana: GameStarted, with the question and options
    Server->>Bogdan: GameStarted, with the same question
    Ana->>Server: Answer 2
    Server->>Ana: AnswerChecked, wrong
    Ana->>Server: Answer 1
    Server->>Ana: AnswerChecked, correct
    Note over Bogdan: closes the window
    Server->>Ana: OpponentForfeit "Bogdan"
```

- Only the player who answered is told whether the answer was right.
- After a wrong answer, a player can try again.
- A game has one question for now, and lasts until its players leave.
- `KeepAlive` is sent again every 10 seconds. See
  [When a connection is lost](#when-a-connection-is-lost).

## The server

### Its parts

```mermaid
flowchart TD
    GameServer["<b>GameServer</b><br>accepts connections, passes messages<br>between players and the game"]
    GameServer -->|"one for each player"| Session["<b>Session</b><br>one WebSocket connection"]
    GameServer -->|"for browsers"| WebRequests["<b>AnswerWebRequests()</b><br>sends the web client"]
    WebRequests --> WebFiles["<b>WebFiles</b><br>its files, in memory"]
    GameServer -->|"one"| GameHub["<b>GameHub</b><br>all the players and games"]
    GameHub -->|"one"| Matchmaker["<b>Matchmaker</b><br>the players who wait"]
    GameHub -->|"many"| Game["<b>Game</b><br>its players and their question"]
```

Each part knows only its own job. `Session` carries text and knows nothing of the
game. `GameHub` sends nothing: it returns the messages and who they are for, and
`GameServer` sends them.

### How it starts

The server needs at least one question to start. It also stops with an error message
if any of the other steps fails, such as when the port is taken.

```mermaid
flowchart TD
    options["Read the<br>command line"] --> web["Load the web client,<br>if --web-client is given"]
    web --> open["Open the<br>database"]
    open --> empty{"Does the DB have<br>any questions?"}
    empty -->|yes| hub["Make the<br>GameHub"]
    empty -->|no| given{"Is --import-questions<br>given?"}
    given -->|yes| import["Import the questions<br>into the DB"]
    given -->|no| fail["Stop with an error"]
    import --> hub
    hub --> listen["Listen on<br>the port"]
    listen --> run["Run until<br>it is stopped"]
```

The database is closed before the server starts to listen. During the games, the
questions are only in memory.

### The life of a connection

Browsers and players arrive on the same port. The first request shows which of the
two it is.

```mermaid
flowchart TD
    accept["<b>Accept()</b><br>a new connection"] --> request{"<b>Serve()</b><br>what does it ask for?"}
    request -->|"a file"| file["Send the file"]
    file --> request
    request -->|"a WebSocket"| play["<b>Play()</b><br>makes a Session"]
    play --> read["<b>Session::Read()</b><br>waits for a message"]
    read -->|"a message"| handle["<b>Handle()</b>"]
    handle --> read
    read -->|"the connection is closed"| leave["<b>GameHub::Leave()</b><br>the opponents are told"]
```

A client that connects has 10 seconds to log in, or it is disconnected.

### How a message is handled

A player answers a question. A solid arrow is a message or a function call, and a
dashed arrow is what a call returns.

```mermaid
sequenceDiagram
    participant Client
    participant Session
    participant GameServer
    participant Protocol as protocol
    participant GameHub
    Client->>Session: Answer 1
    Session-->>GameServer: Read() returns its JSON text
    GameServer->>Protocol: ParseClientMessage(text)
    Protocol-->>GameServer: Answer, or an error code
    GameServer->>GameHub: Answer(player, option)
    GameHub-->>GameServer: AnswerChecked, for this player
    GameServer->>Session: Deliver() calls Send(text)
    Note over Session: puts it in a queue and returns at once
    Session->>Client: AnswerChecked, correct
```

- `Login` takes the same way, to `GameHub::Join()`. If it starts a game, that
  returns messages for all the players of the game.
- After a message that isn't valid, or a login from another version, the client
  gets an `Error` and is disconnected. For a name that isn't accepted, or an answer
  outside a game, it only gets the `Error`. Our own clients disconnect after every
  `Error`, and show the reason.
- Each `Session` sends its queue in the background, so a slow player doesn't hold
  up the others. A client with 256 unsent messages isn't reading, and is
  disconnected.

### Players and games

What `GameHub` does with a player:

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Waiting: Join()
    Waiting --> Playing: enough players wait
    Playing --> [*]: Leave()
```

A player can also leave while waiting.

A `Game` is made when enough players wait, and removed when the last of them
leaves. Players don't go back to waiting: to play again, they connect again.
Games have 2 players for now, and `GameHub` allows up to 10.

### Threads in the server

The server runs on one thread and has no locks. Each connection has its own
coroutine, which pauses at every `co_await`. Meanwhile, the thread works for the
others.

```mermaid
sequenceDiagram
    participant Ana
    box The server
        participant ForAna as Coroutine for<br>Ana's connection
        participant Thread as The server's<br>only thread
        participant ForBogdan as Coroutine for<br>Bogdan's connection
    end
    participant Bogdan
    Note over ForAna,ForBogdan: both coroutines are paused in Read()
    Ana->>Thread: Answer 1
    Thread->>ForAna: continues it
    Note over ForAna: Handle(), without a pause
    ForAna->>Thread: pauses in Read() again
    Bogdan->>Thread: Answer 2
    Thread->>ForBogdan: continues it
    Note over ForBogdan: Handle(), without a pause
    ForBogdan->>Thread: pauses in Read() again
```

`Handle()` and `GameHub` never pause, so two messages can't change a game at the
same time. It also means that slow work in them would hold up every player.

## The clients

### Their parts

```mermaid
flowchart TD
    Main["<b>Main.qml</b><br>shows one of the screens"]
    Main --> ConnectPage["<b>ConnectPage.qml</b>"]
    Main --> WaitingPage["<b>WaitingPage.qml</b>"]
    Main --> GamePage["<b>GamePage.qml</b>"]
    ConnectPage -->|"connectToServer()"| GameClient
    WaitingPage -->|"leave()"| GameClient
    GamePage -->|"answer(), leave()"| GameClient
    GameClient["<b>GameClient</b>, in C++<br>the state, the question, the answer"]
    GameClient <-->|"messages"| socket["<b>QWebSocket</b><br>the connection"]
```

`GameClient` holds everything that the screens show, and knows nothing about how
they look. The screens call its functions, and are bound to its properties: when
one of them changes, Qt updates whatever uses it. The screens keep nothing of the
game themselves.

### What the player sees

`GameClient::state` decides which screen `Main.qml` shows:

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Disconnected
    Disconnected --> Connecting: connectToServer()
    Connecting --> Waiting: LoggedIn
    Waiting --> Playing: GameStarted
```

From any of them, the client goes back to `Disconnected` when the player clicks
"Cancel" or "Leave game", or when something goes wrong with the connection.

| State | Screen |
| --- | --- |
| `Disconnected` | `ConnectPage`, with the reason in `problem` if something went wrong |
| `Connecting`, `Waiting` | `WaitingPage` |
| `Playing` | `GamePage` |

During a game, `answerState` decides how the answer buttons look and whether they
can be clicked:

```mermaid
stateDiagram-v2
    [*] --> None: GameStarted
    None --> Checking: answer()
    Checking --> Correct: right
    Checking --> Incorrect: wrong
    Incorrect --> Checking: answer() again
```

The buttons are disabled in `Checking` and `Correct`.

### What happens after a click

```mermaid
sequenceDiagram
    actor Player
    participant GamePage as GamePage.qml
    participant GameClient
    participant Server
    Player->>GamePage: clicks an option
    GamePage->>GameClient: answer(1)
    GameClient->>GamePage: answerState is Checking
    Note over GamePage: the buttons are disabled
    GameClient->>Server: Answer 1
    Server->>GameClient: AnswerChecked, correct
    Note over GameClient: handleText() reads the message,<br>handle() changes the state
    GameClient->>GamePage: answerState is Correct
    Note over GamePage: shows "That's right!"
```

All of our code runs on one thread, the one that also handles the clicks.
`GameClient` never waits for the server, as that would freeze the window: it sends,
returns, and continues when Qt reports that something has arrived.

## What is different in the web client

The web client is the same code, compiled to WebAssembly. The browser gets it from
the quiz server:

```mermaid
sequenceDiagram
    participant Browser
    participant Server as quiz_server
    Browser->>Server: GET /
    Server->>Browser: index.html, which shows "Loading…"
    Browser->>Server: GET quiz_client.js, qtloader.js, quiz_client.wasm
    Server->>Browser: the program
    Note over Browser: main() starts, as on a desktop
    Browser->>Server: opens a WebSocket when the player connects
    Server->>Browser: the game, as with a desktop client
```

| | Desktop client | Web client |
| --- | --- | --- |
| Is started from | A program on the computer | A page, [client/web/index.html](../client/web/index.html) |
| Is drawn in | A window | The page |
| "Server" is filled in with | `localhost` | The address that the page came from |
| The WebSocket connection is made by | Qt | The browser, through the same `QWebSocket` class |
| Code only for it | None | [client/WebPage.cpp](../client/WebPage.cpp): finds the page's address, and tells screen readers where things are after they move |

The server keeps the files of the web client in memory. A browser keeps them too,
and asks each time whether they have changed, so it downloads the program again
only after an update.

## When a connection is lost

A connection can break without either side being told, such as when the network
goes away. Both sides therefore watch for silence:

```mermaid
sequenceDiagram
    participant Client
    participant Server
    loop every 10 seconds
        Server->>Client: KeepAlive
    end
    Note over Client,Server: the network goes away
    Note over Client: after 40 seconds at most:<br>"The connection to the server was lost."
    Note over Server: after 60 seconds:<br>the opponents get OpponentForfeit
```

- **The client** checks every 20 seconds whether anything has arrived since the last
  check, so it notices after 40 seconds at most. The server sends a message for
  this because browsers don't tell pages about WebSocket's own pings.
- **The server** uses those pings, which every client answers by itself.
- **When the server is stopped**, it closes the connections with a reason, and the
  clients show "The server was shut down."

A client doesn't reconnect by itself. The player goes back to `ConnectPage`, sees
the reason, and can connect again. Games are only in memory, so they end with the
server.
