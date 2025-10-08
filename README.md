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
make        # builds the atm executable using the provided object files
```

If you prefer to bypass the Makefile or need a clean build:

```sh
gcc src/*.c -o atm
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
- `data/temp_records.txt`: created during write operations and renamed into place once updates succeed.

## Project Structure
```
atm-system/
|-- src/
|   |-- main.c
|   |-- system.c
|   |-- auth.c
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
- Consider adding automated tests or input validation before deploying in a real-world scenario, as the current version trusts console input.
