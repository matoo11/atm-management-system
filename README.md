# ATM Management System

## Overview
Command-line ATM simulator written in C that lets registered users manage multiple bank accounts from a single terminal session. Authentication, account management, and persistence are handled with simple text files so the program is easy to inspect and extend.

## Features
- Login or register new users with hidden password input stored in `data/users.txt`
- Create current, saving, and fixed-term accounts while recording contact details and initial deposits
- Review a single account (with interest projections) or list every account owned by the logged-in user
- Update country or phone information for an existing account
- Perform deposits and withdrawals on eligible accounts while blocking transactions on fixed-term products
- Transfer ownership of an account to another registered user or permanently delete an account

## Requirements
- POSIX-like environment (tested on Linux) with a terminal that supports `system("clear")`
- `gcc` (or any C99-compatible compiler)
- `make` (optional, simplifies compilation)

## Building
From the `atm-system` directory:

```sh
make        # builds the atm executable (make re = clean rebuild, make run = build + run)
```

If you prefer to bypass the Makefile or need a clean build:

```sh
gcc -std=c99 -D_DEFAULT_SOURCE src/*.c -o atm
```

You can remove intermediate object files with:

```sh
make clean
```

## Running
After building, launch the program with:

```sh
./atm
```

You will be greeted with the login/register menu. Password entry is not echoed to the terminal thanks to the use of `termios`.

## Usage Tips
1. Log in with an existing user or register a new one (sample data ships with `Alice` and `Michel`).
2. Navigate the main menu to create accounts, inspect balances, update contact data, or manage ownership.
3. Transactions are limited to deposit/withdraw on non-fixed accounts; interest schedules for fixed accounts are displayed in the account details screen.
4. All changes are immediately persisted to the `data` directory, so you can inspect the text files between runs if needed.

## Data Files
- `data/users.txt`: stores `id username password`, one user per line.
- `data/records.txt`: stores account records as `id userId name accountNumber depositDate country phone amount accountType`.
- `data/records.tmp`: created during write operations and renamed into place once updates succeed.
- The `data` folder and both files are created automatically if missing.

## Bonus: Transfer Notifications
Every logged-in session forks a child process that listens on a named pipe (`/tmp/atm_notify_<uid>_<userId>.fifo`).
When an account is transferred, the sender writes a message into the receiver's pipe, so a receiver logged in on another
terminal is notified instantly. The pipe and child process are removed on exit (including Ctrl-C).

Try it: open two terminals, log in as `Alice` in one and `Michel` in the other, then transfer one of Michel's accounts to Alice.

## Project Structure
```
atm-system/
|-- src/
|   |-- main.c
|   |-- system.c
|   |-- auth.c
|   |-- utils.c    (input validation + file helpers)
|   |-- notify.c   (pipe/child-process notifications)
|   `-- header.h
|-- data/
|   |-- records.txt
|   `-- users.txt
|-- Makefile
`-- atm        (generated executable)
```

## Development Notes
- The program targets standard C (C99) and only uses the standard library plus `<termios.h>` for password masking.
- `system("clear")` is used for UI refresh; substitute an alternative if you port to Windows.
- All console input is validated (menus, account numbers, dates, country, phone, amounts); invalid input re-prompts instead of crashing.
- Fixed accounts show the total interest and the maturity date, e.g. `You will get $40.93 as interest on 10/10/2003`.
