# Multithreaded Mail Server in C

A client-server email system written in C with TCP sockets and POSIX threads.
Users log in with an email address and can send, read and manage messages,
while the server serves several clients at the same time.

## Features

- Login with an email address
- Sending messages between users
- Reading received messages
- Message statistics by type
- Deleting a single message or clearing the whole inbox
- **Multithreaded server:** each client is handled in its own thread
- **Thread-safe** access to shared data using mutexes

## Architecture

**Server**
- Accepts client connections and starts a separate POSIX thread (`pthread`)
  for each client
- Keeps a shared in-memory database of users and their inboxes
- Protects shared data with mutex locks

**Client**
- Connects to the server over TCP
- Provides a command-line interface for the user

## Message structure

Each message contains:

| Field | Description |
|---|---|
| Sender | sender's email address |
| Receiver | receiver's email address |
| Type | `SALE`, `WORK`, `EDUCATION` or `OTHER` |
| Body | message text |
| Timestamp | time the message was sent |

## Thread safety

Several clients can access the database at the same time, so access is
synchronized on two levels:

- a **global mutex** protects the shared list of users;
- **each user has their own mutex** that protects their inbox.

Because each inbox has its own lock, operations on different users' inboxes
can run in parallel, and only operations on the same inbox wait for each
other. This prevents race conditions when sending, reading and deleting
messages.

## Project structure

```
.
├── server.c     server: accepting clients, threads, mail database
├── client.c     client: command-line interface
└── README.md
```

## Building

The server needs pthread support:

```bash
gcc server.c -o server -lpthread
gcc client.c -o client
```

## Running

1. Start the server:
   ```bash
   ./server
   ```
2. In another terminal, start a client:
   ```bash
   ./client
   ```
   To test multiple users, start several clients, each in its own terminal.

## Usage

After starting the client, enter your email address when prompted.

| Command | Description |
|---|---|
| `Send` | send a message to another user |
| `Check` | show how many messages you have |
| `Stat` | show message statistics by type |
| `Receive` | read your messages |
| `Delete` | delete a specific message |
| `Clear` | delete all messages |
| `Logout` | end the current session |

## Limitations

- Messages are kept only in memory, so they are lost when the server stops.
- There is no password; a user is identified only by their email address.
