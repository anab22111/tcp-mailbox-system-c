MULTITHREADED MAIL SERVER IN C

A simple client-server email system written in C using TCP sockets and POSIX threads.
The system simulates basic mail functionality such as sending, receiving, and managing messages between users.

FEATURES
-> user login with mail address
-> send messages between users
-> recieve and read messages
-> message statistics (by type)
-> clear inbox
-> delete specific messages
-> multithreaded server (handles multiple clients simultaneously)
-> thread-safe operations using mutexes

ARCHITECTURE
This project follows a clients-server architecture:

	SERVER
	- Handles multiple clients using POSIX threads(pthread)
	- Maintains a shared in-memory email database
	- Uses mutex locks to ensure thread safety
	
	CLIENT
	- Connects to the server via TCP
	- Provides a command-line interface for user interaction
	
PROJECT STRUCTURE
.
--client.c
--server.c
--README.txt


HOW TO COMPILE
Use gcc with pthread support:

	gcc server.c -o server -lpthread
	gcc client.c -o client
	
HOW TO RUN
1. Start the server 
	./server
2. Start the client(in another terminal)
	./client
	
	
USAGE

*Login
	Enter your email when prompted
*Available Commands
	Logout Send Check Stat Receive Delete Clear
	
*Command Descriptions
	Send -> Send a message to another user
	Check -> See how many messages you have
	Stat -> View message statistics by type
	Receive -> Read messages
	Delete -> Delete a specific message
	Clear -> Delete all messages
	Logout -> Exit current session
	
*Message structure
	Each message contains:
	- Sender email
	- Receiver email
	- Message type:
		- SALE
		- WORK
		- EDUCATION
		- OTHER
	- Message body
	- Timestamp
	
	
THREAD SAFETY
- Global mutex protects shared user list
- Individual mutex per user protects inbox access
- Prevents race conditions during:
	Sending messages
	Reading messages
	Deleting messages
