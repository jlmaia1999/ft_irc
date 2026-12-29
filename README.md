# ft_irc

*This project has been created as part of the 42 curriculum by ddamiba, jomaia, mcardoso.*

# ft_irc

## Description

**ft_irc** is an IRC (Internet Relay Chat) server written from scratch in C++98, as part of the 42 curriculum. The goal of the project is to implement a working server that follows the IRC protocol closely enough for a real IRC client to connect to it, authenticate, join channels and talk to other users. The project also ships with a small companion **IRC bot**, which connects to the server like any other client.

Through this project we explored:

- Network programming with TCP sockets (`socket`, `bind`, `listen`, `accept`, `connect`, `send`, `recv`).
- Handling many simultaneous clients in a single process, with non-blocking sockets and `poll()`.
- Parsing and handling a text-based application protocol (RFC 1459 / RFC 2812).
- Managing server state: clients, channels, operators and channel modes.
- Writing a client that speaks the same protocol (the bot).

**Overview of what the server does:**

- Accepts multiple clients at the same time, without ever blocking on a single one.
- Requires every client to authenticate with the connection password before registering.
- Lets users register with a nickname and username, and receive the standard welcome replies (`001`–`004`).
- Supports channels, private messages, and channel operators with moderation commands (`KICK`, `INVITE`, `TOPIC`, `MODE`).
- Supports `PING` (keep-alive check) and `WHO` (listing users).
- Replies with the standard IRC numeric replies, so that clients such as HexChat behave correctly.
- Buffers incoming and outgoing data per client, so partial lines (for example a command typed in several chunks) are handled correctly. Lines are limited to 512 bytes, as in the protocol.
- Shuts down cleanly on `SIGINT` / `SIGQUIT`.

**Overview of the bot (`El_Manuel`):**

- A standalone program that connects to the server over TCP, registers as `El_Manuel` and joins `#general` automatically.
- Greets users who say `hi` or `hello`.
- Explains the server's commands on request with `help <command>`.
- Joins any channel it is invited to.

### Project structure

```
ft_irc/
├── main.cpp            Server entry point: argument handling, signals, server start
├── Makefile
├── server/             Server class: sockets, poll() loop, client/channel registry
├── client/             Client class: connection state, input/output buffers
├── channel/            Channel class: members, operators, modes, topic, invites
├── commands/           One class per IRC command, built on a common Command base
├── parsing/            Parser for raw IRC lines (prefix, command, parameters)
└── bot/                The IRC bot (El_Manuel)
```

## Instructions

### Requirements

- A **Linux** system.
- A C++ compiler (`c++` / `g++` / `gcc`) with C++98 support. The Makefile uses `c++` with `-Wall -Wextra -Werror -std=c++98`.
- `make`.
- An IRC client to test with. We used **HexChat** as our reference client. `nc` (netcat) can also be used for quick manual testing.

### Compilation

Clone the repository and compile everything with `make`:

```bash
git clone https://github.com/jlmaia1999/ft_irc.git
cd ft_irc
make
```

A plain `make` builds **both** executables: `ircserv` (the server) and `ircbot` (the bot).

| Rule | Description |
|------|-------------|
| `make` | Compiles the project and produces the `ircserv` and `ircbot` executables (object files go in `obj/`) |
| `make clean` | Removes the object files |
| `make fclean` | Removes the object files and both executables |
| `make re` | Recompiles everything from scratch |
| `make run` | Builds the server and starts it on port `8080` with password `pass` (shortcut for development) |
| `make run_bot` | Builds the bot and starts it against `127.0.0.1:8080` with password `pass` |
| `make rerun` | `make re` followed by `make run` |

### Execution

**Server**

```bash
./ircserv <port> <password>
```

- `<port>`: the port the server listens on for incoming connections (1–65535).
- `<password>`: the connection password every client must provide to register.

Example:

```bash
./ircserv 6667 mypassword
```

Stop the server with `Ctrl+C`.

**Bot**

Start the server first, then, in another terminal:

```bash
./ircbot <hostname> <port> <password>
```

- `<hostname>`: the server's **IPv4 address** (for example `127.0.0.1`). Host names such as `localhost` are not resolved.
- `<port>` and `<password>`: the same values the server was started with.

Example:

```bash
./ircbot 127.0.0.1 6667 mypassword
```

The bot ignores `SIGINT` and `SIGQUIT`, so `Ctrl+C` will not stop it. Stop it with `kill` from another terminal, or with `Ctrl+Z` followed by `kill %1`. It also exits by itself if the server disconnects.

### Connecting to the server

**With HexChat (or any IRC client)**

1. Create a new network and set the server to `<hostname>/<port>` (for example `localhost/6667`).
2. Disable SSL/TLS (the server uses plain TCP).
3. Set the server password to the `<password>` given when launching `ircserv`.
4. Set your nickname and username, then connect.

**With netcat**

```bash
nc -C <hostname> <port>
```

The `-C` flag makes `nc` send `\r\n` line endings, as the IRC protocol expects. Once connected, register manually:

```
PASS mypassword
NICK mynick
USER myuser 0 * :My Real Name
```

Registration is complete once the password, a nickname and a username have all been accepted (in any order), at which point the server sends the welcome message.

## Commands

A quick reference of every supported command and its requirements. Arguments in `<angle brackets>` are required and arguments in `[square brackets]` are optional. Commands marked **registered** can only be used after completing `PASS`, `NICK` and `USER`; otherwise the server replies with `451` (not registered). Missing arguments are answered with `461` (not enough parameters), and unknown commands with `421`.

### Registration

| Command | Usage | Requirements / Notes |
|---------|-------|----------------------|
| `PASS` | `PASS <password>` | Must match the password given to `./ircserv`, otherwise `464` is returned. Cannot be used once registered (`462`). |
| `NICK` | `NICK <nickname>` | Must start with a letter or one of `[]\`_^{}\|` and contain only letters, digits, `-` or those special characters (`432` otherwise). Must be unique on the server (`433`). **Used during registration only**: it cannot be used to change nickname afterwards (`462`). |
| `USER` | `USER <username> <mode> <unused> [:<realname>]` | Needs at least three parameters. Cannot be used once registered (`462`). |
| `QUIT` | `QUIT [:<message>]` | Not restricted to registered users. Disconnects from the server, optionally with a quit message (defaults to "Client Quit"). |

### Channels

| Command | Usage | Requirements / Notes |
|---------|-------|----------------------|
| `JOIN` | `JOIN <#channel> [key]` | **Registered.** Channel names must start with `#` or `&` (`403` otherwise). The channel is created if it doesn't exist and its creator becomes operator. Refused with `471` if the channel is full (`+l`), `475` if the key is missing or wrong (`+k`), and `473` if it is invite-only (`+i`) and you weren't invited. On success you receive the member list and the topic. |
| `PART` | `PART <#channel> [:<message>]` | **Registered.** You must be in the channel (`442`). Empty channels are removed. |
| `TOPIC` | `TOPIC <#channel> [:<new topic>]` | **Registered.** Without a topic argument, shows the current topic. Setting a topic requires being in the channel (`442`), and being an operator if the channel is `+t` (`482`). The change is broadcast to the channel. |
| `INVITE` | `INVITE <nickname> <#channel>` | **Registered.** You must be in the channel (`442`), and be an operator if the channel is `+i` (`482`). The target must exist (`401`) and not already be in the channel (`443`). Invited users can join even if the channel is `+i`. |
| `KICK` | `KICK <#channel> <nickname> [:<reason>]` | **Registered.** Requires channel operator privileges (`482`). The target must exist (`401`) and be in the channel (`441`). If no reason is given, the kicker's nickname is used. |
| `MODE` | `MODE <#channel> [<+/-modes> [params]]` | **Registered.** You must be in the channel. `MODE <#channel>` alone shows the current modes (open to members); changing modes requires operator privileges (`482`). Several flags can be combined in one call, e.g. `MODE #chan +itk secret`. Unknown flags give `472`. Applied changes are broadcast to the channel. |

### Messaging and information

| Command | Usage | Requirements / Notes |
|---------|-------|----------------------|
| `PRIVMSG` | `PRIVMSG <target> :<message>` | **Registered.** `<target>` is a nickname (private message) or a `#channel`/`&channel` (message to the other members). Returns `401` if the target doesn't exist, `404` if you're not in the channel, and `412` if there is no text. |
| `PING` | `PING <token>` | Not restricted to registered users. Needs one parameter. The server answers with `PONG` carrying the same token. Useful to check that the connection is alive. |
| `WHO` | `WHO [<#channel> \| <nickname>]` | **Registered.** With a `#channel` it lists that channel's members, with a nickname it lists that user, and with no argument (or `*`) it lists every connected user. Each match is returned as a `352` line (channel, username, host, server, nickname, status, real name), where the status is `H` and operators of the channel are marked with `@`. The list always ends with `315`. Unknown channels or nicknames simply give an empty list. |

### Channel modes (`MODE`)

| Mode | Effect | Parameter |
|------|--------|-----------|
| `i` | Invite-only channel | none |
| `t` | Only channel operators can change the topic | none |
| `k` | Channel key (password) required to join | `<key>` when setting (`+k`), up to 23 characters. Not needed for `-k` |
| `o` | Give/take channel operator privilege | `<nickname>` (always required, must be in the channel) |
| `l` | Limit on the number of users in the channel | `<limit>` when setting (`+l`), a positive integer. Not needed for `-l` |

Examples:

```
MODE #general +it
MODE #general +k secret
MODE #general +o alice
MODE #general +l 20
MODE #general -k
```

## Bot

The bot (`El_Manuel`) is a regular IRC client written in C++98 that lives in the `bot/` folder. It registers with the server's password, then joins `#general` as soon as it receives the welcome message. Because it connects like any other user, it needs the server to be running first, and it will take the operator role of `#general` if it is the first one to join (so you may want to join `#general` before it, or give yourself `+o` afterwards).

**Interacting with the bot**

You can talk to it in a channel it is in, or by sending it a private message. It answers in the same place it was addressed.

| You say | The bot replies |
|---------|-----------------|
| `hi` or `hello` | A greeting (`Buenos dias, <your nick>`) |
| `help` | The list of commands it can explain |
| `help <command>` | The syntax and a short explanation of that command |

Commands covered by `help`: `JOIN`, `PRIVMSG`, `PART`, `QUIT`, `TOPIC`, `KICK`, `INVITE`, `PING` and `WHO`. Matching is case-insensitive.

**Inviting the bot to another channel**

```
INVITE El_Manuel #mychannel
```

The bot joins any channel it is invited to. Remember that on an invite-only channel only operators can send invitations.

**Example**

```
/msg El_Manuel help kick
<El_Manuel> KICK <#channel> <nick> [reason]: Removes a user from a channel. Only channel operators can use it.
```

### Notes and limitations

- `NOTICE` and `CAP` are not implemented, so they are answered with `421` (unknown command). Clients like HexChat still connect and work normally.
- The server answers `PING` but does not send its own pings to clients, so idle connections are not timed out.
- Messages longer than 512 bytes are rejected with `417`.
- The server only supports plain TCP over IPv4 (no TLS).
- The bot only accepts an IPv4 address as hostname, and its `help` does not cover `MODE`.

## Resources

### References

- RFC 1459 – Internet Relay Chat Protocol: https://www.rfc-editor.org/info/rfc1459/
- RFC 2812 – Internet Relay Chat: Client Protocol: https://www.rfc-editor.org/info/rfc2812/
- IRC numeric replies reference: https://alien.net.au/irc/irc2numerics.html
- Modern IRC command reference: https://dd.ircdocs.horse/refs/commands/

### Use of AI

AI (Claude, by Anthropic) was used throughout the project in the role of a **consultant**, and as a source of **additional information that was not easily found through standard searching**. It was used, for example, to clarify ambiguous parts of the IRC specifications and the expected behaviour of clients such as HexChat, and to help find information on less well-documented details of the protocol.

All design decisions, the implementation of the server and the bot, and the final testing were carried out by the project authors.