# chat-app

A simple TCP chat application in C (Linux). Written as an exercise for a Udemy course on Linux system programming. It is a learning project, not production software.

## Features

- Chat between 2 users
- Group chat: every message is broadcast to all other connected clients
- Chat history: the server appends every message to `history.txt` and replays it to each new client
- File sharing: `/send <file>` transfers a file to the other clients

Not implemented (optional in the assignment): data encryption and user authentication.

## Build

```
gcc -Wall -o server server.c
gcc -Wall -o client client.c
```

## Run

Start the server (listens on port 5000):

```
./server
```

Start one or more clients in other terminals (connects to 127.0.0.1:5000):

```
./client
```

Type a line and press Enter to send it. To share a file from the current directory:

```
/send notes.txt
```

Receivers save it as `recv_notes.txt`.

## How it works

- Both programs use `poll()` to wait on several file descriptors at once. The server watches the listening socket and every client socket, and the client watches the keyboard and the server socket.
- File transfer uses a small header line, `FILE <name> <size>\n`, followed by exactly `<size>` bytes. TCP is a byte stream with no message boundaries, so the receiver counts down the remaining bytes to know where the file ends.
- File bytes and the header are relayed to the other clients but are not saved to `history.txt`, so replaying the history never contains partial files.
- Received file names containing `/` are refused, and files are saved with a `recv_` prefix so a transfer never overwrites the sender's original.

## Limitations

- One file transfer at a time; a chat message arriving in the same read as the last bytes of a file is mixed in.
- Up to 10 file descriptors (about 9 clients).
- No encryption and no authentication. Everything travels in plain text.
- Localhost only: the client address `127.0.0.1` is hard-coded.
