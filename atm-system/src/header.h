#ifndef HEADER_H
#define HEADER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RECORDS_FILE "./data/records.txt"
#define TEMP_RECORDS_FILE "./data/records.tmp"
#define USERS_FILE "./data/users.txt"

struct Date
{
    int month, day, year;
};

// all fields for each record of an account
struct Record
{
    int id;
    int userId;
    char name[100];
    char country[100];
    char phone[20];
    char accountType[10];
    int accountNbr;
    double amount;
    struct Date deposit;
    struct Date withdraw;
};

struct User
{
    int id;
    char name[50];
    char password[50];
};

// authentication functions
int loginMenu(struct User *u);
void registerMenu(struct User *u);
int findUserByName(const char *name, struct User *out);

// system function
void createNewAcc(struct User u);
void mainMenu(struct User u);
void checkAllAccounts(struct User u);
void updateAccount(struct User u);
void checkAccountinformation(struct User u);
void makeTransaction(struct User u);
void removeAccount(struct User u);
void transferOwner(struct User u);

// input / file helpers (utils.c)
FILE *openDataFile(const char *path, const char *mode);
int equalsIgnoreCase(const char *a, const char *b);
void clearInputBuffer(void);
void readLine(const char *prompt, char *buffer, size_t size);
void readToken(const char *prompt, char *buffer, size_t size, const char *what);
void readHiddenToken(const char *prompt, char *buffer, size_t size, const char *what);
int readIntInRange(const char *prompt, int min, int max, const char *rangeMessage);
double readPositiveDouble(const char *prompt);

// owner-transfer notifications (notify.c)
void startNotificationListener(const struct User *u);
void stopNotificationListener(void);
void notifyUser(const struct User *receiver, const char *message);

#endif
