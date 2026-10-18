#include <ctype.h>
#include <limits.h>
#include <time.h>
#include "header.h"

#define ACCOUNT_PROMPT_ERROR "✖ Account number must be a non-negative whole number."

static void assignRecordName(struct Record *r, const char *name)
{
    strncpy(r->name, name, sizeof(r->name) - 1);
    r->name[sizeof(r->name) - 1] = '\0';
}

static void readCountry(const char *prompt, char *buffer, size_t size)
{
    while (1)
    {
        int valid = 1;
        readToken(prompt, buffer, size, "Country");
        for (size_t i = 0; buffer[i] != '\0'; ++i)
        {
            if (!isalpha((unsigned char)buffer[i]))
            {
                valid = 0;
                break;
            }
        }
        if (valid)
        {
            return;
        }
        printf("✖ Country must contain letters only (no spaces, use e.g. UnitedKingdom).\n");
    }
}

static void readPhone(const char *prompt, char *buffer, size_t size)
{
    while (1)
    {
        size_t len;
        int valid = 1;

        readToken(prompt, buffer, size, "Phone number");
        len = strlen(buffer);
        for (size_t i = 0; i < len; ++i)
        {
            if (!isdigit((unsigned char)buffer[i]))
            {
                valid = 0;
                break;
            }
        }
        if (valid && len >= 6 && len <= 15)
        {
            return;
        }
        printf("✖ Phone number must contain 6 to 15 digits only.\n");
    }
}

static int isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int daysInMonth(int month, int year)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && isLeapYear(year))
    {
        return 29;
    }
    if (month >= 1 && month <= 12)
    {
        return days[month - 1];
    }
    return 0;
}

static int isValidDate(int month, int day, int year)
{
    if (year < 1900 || year > 2100 || month < 1 || month > 12)
    {
        return 0;
    }
    return day >= 1 && day <= daysInMonth(month, year);
}

static int compareDates(const struct Date *a, const struct Date *b)
{
    if (a->year != b->year)
        return a->year - b->year;
    if (a->month != b->month)
        return a->month - b->month;
    return a->day - b->day;
}

// Asks for the deposit date; an empty answer means today. Future dates are rejected.
static void readDepositDate(struct Date *date)
{
    struct Date today = {0, 0, 0};
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    char prompt[96];
    char buffer[64];

    if (lt != NULL)
    {
        today.month = lt->tm_mon + 1;
        today.day = lt->tm_mday;
        today.year = lt->tm_year + 1900;
    }
    snprintf(prompt, sizeof(prompt), "\nEnter today's date (mm/dd/yyyy) [Enter = %02d/%02d/%04d]: ",
             today.month, today.day, today.year);

    while (1)
    {
        struct Date d;
        char extra;

        readLine(prompt, buffer, sizeof(buffer));
        if (buffer[0] == '\0' && lt != NULL)
        {
            *date = today;
            return;
        }

        if (sscanf(buffer, "%d/%d/%d%c", &d.month, &d.day, &d.year, &extra) != 3)
        {
            printf("✖ Enter the date in mm/dd/yyyy format.\n");
            continue;
        }
        if (!isValidDate(d.month, d.day, d.year))
        {
            printf("✖ Invalid date. Enter a real date in mm/dd/yyyy format.\n");
            continue;
        }
        if (lt != NULL && compareDates(&d, &today) > 0)
        {
            printf("✖ The date cannot be in the future.\n");
            continue;
        }

        *date = d;
        return;
    }
}

static int isSavingsType(const char *type)
{
    return equalsIgnoreCase(type, "savings") || equalsIgnoreCase(type, "saving");
}

static int isFixedAccountType(const char *type)
{
    return equalsIgnoreCase(type, "fixed01") ||
           equalsIgnoreCase(type, "fixed02") ||
           equalsIgnoreCase(type, "fixed03");
}

static void readAccountType(char *accountType)
{
    static const char *types[] = {"savings", "current", "fixed01", "fixed02", "fixed03"};

    while (1)
    {
        char input[32];

        printf("\nChoose the type of account (enter number or name):\n");
        printf("\t1 - savings\n");
        printf("\t2 - current\n");
        printf("\t3 - fixed01 (for 1 year)\n");
        printf("\t4 - fixed02 (for 2 years)\n");
        printf("\t5 - fixed03 (for 3 years)\n");
        readLine("\n\tEnter your choice: ", input, sizeof(input));

        if (strlen(input) == 1 && input[0] >= '1' && input[0] <= '5')
        {
            strcpy(accountType, types[input[0] - '1']);
            return;
        }
        if (isSavingsType(input))
        {
            strcpy(accountType, "savings");
            return;
        }
        for (size_t i = 1; i < sizeof(types) / sizeof(types[0]); ++i)
        {
            if (equalsIgnoreCase(input, types[i]))
            {
                strcpy(accountType, types[i]);
                return;
            }
        }
        printf("✖ Insert a valid account type!\n");
    }
}

// Reads the next well-formed record, skipping malformed lines. Returns 0 at end of file.
static int readRecord(FILE *fp, struct Record *record)
{
    while (1)
    {
        int read = fscanf(fp, "%d %d %99s %d %d/%d/%d %99s %19s %lf %9s",
                          &record->id,
                          &record->userId,
                          record->name,
                          &record->accountNbr,
                          &record->deposit.month,
                          &record->deposit.day,
                          &record->deposit.year,
                          record->country,
                          record->phone,
                          &record->amount,
                          record->accountType);
        if (read == 11)
        {
            return 1;
        }
        if (read == EOF)
        {
            return 0;
        }

        int ch;
        while ((ch = fgetc(fp)) != '\n' && ch != EOF)
        {
        }
        if (ch == EOF)
        {
            return 0;
        }
    }
}

static void writeRecord(FILE *fp, const struct Record *record)
{
    fprintf(fp, "%d %d %s %d %02d/%02d/%04d %s %s %.2f %s\n",
            record->id,
            record->userId,
            record->name,
            record->accountNbr,
            record->deposit.month,
            record->deposit.day,
            record->deposit.year,
            record->country,
            record->phone,
            record->amount,
            record->accountType);
}

static void printRecord(const struct Record *record)
{
    printf("\nAccount number: %d\nDeposit Date: %02d/%02d/%04d\nCountry: %s\nPhone number: %s\nAmount deposited: $%.2f\nType Of Account: %s\n",
           record->accountNbr,
           record->deposit.month,
           record->deposit.day,
           record->deposit.year,
           record->country,
           record->phone,
           record->amount,
           record->accountType);
}

static int recordBelongsToUser(const struct Record *record, const struct User *user)
{
    return record->userId == user->id;
}

static void commitRecordChanges(void)
{
    if (rename(TEMP_RECORDS_FILE, RECORDS_FILE) != 0)
    {
        perror("rename");
        exit(1);
    }
}

static void discardTemporaryFile(void)
{
    remove(TEMP_RECORDS_FILE);
}

static void printInterestInfo(const struct Record *record)
{
    const struct Date *d = &record->deposit;
    double rate = 0;
    int years = 0;

    if (equalsIgnoreCase(record->accountType, "current"))
    {
        printf("\nYou will not get interests because the account is of type current\n");
        return;
    }

    if (isSavingsType(record->accountType))
    {
        printf("\nYou will get $%.2f as interest on day %d of every month\n",
               record->amount * 0.07 / 12.0, d->day);
        return;
    }

    if (equalsIgnoreCase(record->accountType, "fixed01"))
    {
        rate = 0.04;
        years = 1;
    }
    else if (equalsIgnoreCase(record->accountType, "fixed02"))
    {
        rate = 0.05;
        years = 2;
    }
    else if (equalsIgnoreCase(record->accountType, "fixed03"))
    {
        rate = 0.08;
        years = 3;
    }
    else
    {
        printf("\nInterest information unavailable for account type %s\n", record->accountType);
        return;
    }

    // a 29th of February deposit matures on the 28th in non-leap years
    int maturityYear = d->year + years;
    int maturityDay = d->day;
    if (maturityDay > daysInMonth(d->month, maturityYear))
    {
        maturityDay = daysInMonth(d->month, maturityYear);
    }

    printf("\nYou will get $%.2f as interest on %02d/%02d/%04d\n",
           record->amount * rate * years, d->month, maturityDay, maturityYear);
}

static void stayOrReturn(int successFlag, const char *errorMessage, void (*retryFunc)(struct User), struct User u)
{
    int option;
    if (successFlag == 0)
    {
        printf("\n✖ %s\n", errorMessage != NULL ? errorMessage : "Operation failed!!");
        option = readIntInRange("\nEnter 0 to try again, 1 to return to main menu and 2 to exit: ", 0, 2, "✖ Choose 0, 1, or 2.");
        if (option == 0)
        {
            retryFunc(u);
        }
        else if (option == 1)
        {
            mainMenu(u);
        }
        else
        {
            system("clear");
            exit(0);
        }
        return;
    }

    option = readIntInRange("\nEnter 1 to go to the main menu and 0 to exit: ", 0, 1, "✖ Choose 0 or 1.");
    if (option == 1)
    {
        mainMenu(u);
    }
    else
    {
        system("clear");
        exit(0);
    }
}

static void success(struct User u)
{
    printf("\n✔ Success!\n");
    stayOrReturn(1, NULL, NULL, u);
}

static int accountNumberExists(int accountNbr, int *maxId)
{
    FILE *pf = openDataFile(RECORDS_FILE, "r");
    struct Record existing;
    int found = 0;

    if (maxId != NULL)
    {
        *maxId = -1;
    }
    while (readRecord(pf, &existing))
    {
        if (maxId != NULL && existing.id > *maxId)
        {
            *maxId = existing.id;
        }
        if (existing.accountNbr == accountNbr)
        {
            found = 1;
        }
    }
    fclose(pf);
    return found;
}

void createNewAcc(struct User u)
{
    struct Record newRecord = {0};
    int maxId;

    system("clear");
    printf("\t\t\t===== New record =====\n");

    readDepositDate(&newRecord.deposit);

    while (1)
    {
        newRecord.accountNbr = readIntInRange("\nEnter the account number: ", 0, INT_MAX, ACCOUNT_PROMPT_ERROR);
        if (!accountNumberExists(newRecord.accountNbr, &maxId))
        {
            break;
        }
        printf("✖ This account number is already in use.\n");
        if (readIntInRange("Enter 1 to try a different account number or 0 to return to main menu: ", 0, 1, "✖ Choose 0 or 1.") == 0)
        {
            mainMenu(u);
            return;
        }
    }

    readCountry("\nEnter the country: ", newRecord.country, sizeof(newRecord.country));
    readPhone("\nEnter the phone number: ", newRecord.phone, sizeof(newRecord.phone));
    newRecord.amount = readPositiveDouble("\nEnter amount to deposit: $");
    readAccountType(newRecord.accountType);

    newRecord.id = maxId + 1;
    newRecord.userId = u.id;
    assignRecordName(&newRecord, u.name);

    FILE *pf = openDataFile(RECORDS_FILE, "a+");
    // keep one record per line even if the file was edited without a trailing newline
    if (fseek(pf, -1, SEEK_END) == 0 && fgetc(pf) != '\n')
    {
        fseek(pf, 0, SEEK_END);
        fputc('\n', pf);
    }
    fseek(pf, 0, SEEK_END);
    writeRecord(pf, &newRecord);
    fclose(pf);

    success(u);
}

void checkAllAccounts(struct User u)
{
    FILE *pf = openDataFile(RECORDS_FILE, "r");
    struct Record record;
    int found = 0;

    system("clear");
    printf("\t\t====== All accounts from user, %s =====\n\n", u.name);
    while (readRecord(pf, &record))
    {
        if (recordBelongsToUser(&record, &u))
        {
            printf("_____________________\n");
            printRecord(&record);
            found = 1;
        }
    }
    fclose(pf);

    if (!found)
    {
        printf("\nYou don't own any accounts yet.\n");
    }
    stayOrReturn(1, NULL, NULL, u);
}

void updateAccount(struct User u)
{
    struct Record record;
    int accountNumber;
    int recordFound = 0;

    system("clear");
    printf("\t\t====== Update account =====\n");
    accountNumber = readIntInRange("\nEnter the account number to update: ", 0, INT_MAX, ACCOUNT_PROMPT_ERROR);

    FILE *pf = openDataFile(RECORDS_FILE, "r");
    FILE *tmp = openDataFile(TEMP_RECORDS_FILE, "w");

    while (readRecord(pf, &record))
    {
        if (!recordFound && recordBelongsToUser(&record, &u) && record.accountNbr == accountNumber)
        {
            recordFound = 1;
            printRecord(&record);
            printf("\nWhich field do you want to update?\n");
            printf("\t1 - Country\n");
            printf("\t2 - Phone number\n");
            if (readIntInRange("\nEnter your choice: ", 1, 2, "✖ Choose 1 or 2.") == 1)
            {
                readCountry("Enter new country: ", record.country, sizeof(record.country));
            }
            else
            {
                readPhone("Enter new phone number: ", record.phone, sizeof(record.phone));
            }
        }
        writeRecord(tmp, &record);
    }

    fclose(pf);
    fclose(tmp);

    if (!recordFound)
    {
        char message[128];
        discardTemporaryFile();
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, updateAccount, u);
        return;
    }

    commitRecordChanges();
    success(u);
}

void checkAccountinformation(struct User u)
{
    struct Record record;
    int accountNumber;
    int found = 0;

    system("clear");
    printf("\t\t====== Account details =====\n");
    accountNumber = readIntInRange("\nEnter the account number: ", 0, INT_MAX, ACCOUNT_PROMPT_ERROR);

    FILE *pf = openDataFile(RECORDS_FILE, "r");
    while (readRecord(pf, &record))
    {
        if (recordBelongsToUser(&record, &u) && record.accountNbr == accountNumber)
        {
            printRecord(&record);
            printInterestInfo(&record);
            found = 1;
            break;
        }
    }
    fclose(pf);

    if (!found)
    {
        char message[128];
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, checkAccountinformation, u);
        return;
    }
    stayOrReturn(1, NULL, NULL, u);
}

void makeTransaction(struct User u)
{
    struct Record record;
    int accountNumber;
    int accountLocated = 0;
    int transactionDone = 0;
    int blockedByType = 0;

    system("clear");
    printf("\t\t====== Transaction =====\n");
    accountNumber = readIntInRange("\nEnter the account number: ", 0, INT_MAX, ACCOUNT_PROMPT_ERROR);

    FILE *pf = openDataFile(RECORDS_FILE, "r");
    FILE *tmp = openDataFile(TEMP_RECORDS_FILE, "w");

    while (readRecord(pf, &record))
    {
        if (!accountLocated && recordBelongsToUser(&record, &u) && record.accountNbr == accountNumber)
        {
            accountLocated = 1;
            if (isFixedAccountType(record.accountType))
            {
                blockedByType = 1;
            }
            else
            {
                printf("\nCurrent balance: $%.2f\n", record.amount);
                printf("\nSelect transaction type:\n");
                printf("\t1 - Deposit\n");
                printf("\t2 - Withdraw\n");
                int option = readIntInRange("\nEnter your choice: ", 1, 2, "✖ Choose 1 or 2.");
                double amount = readPositiveDouble("Enter the amount: $");

                if (option == 1)
                {
                    record.amount += amount;
                    transactionDone = 1;
                }
                else if (amount <= record.amount)
                {
                    record.amount -= amount;
                    transactionDone = 1;
                }
                if (transactionDone)
                {
                    printf("\nNew balance: $%.2f\n", record.amount);
                }
            }
        }
        writeRecord(tmp, &record);
    }

    fclose(pf);
    fclose(tmp);

    if (!accountLocated)
    {
        char message[128];
        discardTemporaryFile();
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, makeTransaction, u);
        return;
    }

    if (blockedByType)
    {
        discardTemporaryFile();
        stayOrReturn(0, "Accounts of type fixed01, fixed02 and fixed03 are not allowed to make transactions!", makeTransaction, u);
        return;
    }

    if (!transactionDone)
    {
        discardTemporaryFile();
        stayOrReturn(0, "Insufficient balance! The amount to withdraw is bigger than the balance.", makeTransaction, u);
        return;
    }

    commitRecordChanges();
    success(u);
}

void removeAccount(struct User u)
{
    struct Record record;
    int accountNumber;
    int removed = 0;

    system("clear");
    printf("\t\t====== Remove account =====\n");
    accountNumber = readIntInRange("\nEnter the account number to remove: ", 0, INT_MAX, ACCOUNT_PROMPT_ERROR);

    FILE *pf = openDataFile(RECORDS_FILE, "r");
    FILE *tmp = openDataFile(TEMP_RECORDS_FILE, "w");

    while (readRecord(pf, &record))
    {
        if (!removed && recordBelongsToUser(&record, &u) && record.accountNbr == accountNumber)
        {
            printRecord(&record);
            removed = 1;
            continue;
        }
        writeRecord(tmp, &record);
    }

    fclose(pf);
    fclose(tmp);

    if (!removed)
    {
        char message[128];
        discardTemporaryFile();
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, removeAccount, u);
        return;
    }

    commitRecordChanges();
    printf("\nAccount %d has been removed.\n", accountNumber);
    success(u);
}

void transferOwner(struct User u)
{
    struct Record record;
    int accountNumber;
    char newOwnerName[50];
    struct User newOwner;
    int transferred = 0;

    system("clear");
    printf("\t\t====== Transfer ownership =====\n");
    accountNumber = readIntInRange("\nEnter the account number to transfer: ", 0, INT_MAX, ACCOUNT_PROMPT_ERROR);
    readToken("Enter the username of the new owner: ", newOwnerName, sizeof(newOwnerName), "Username");

    if (!findUserByName(newOwnerName, &newOwner))
    {
        stayOrReturn(0, "User not found!", transferOwner, u);
        return;
    }
    if (newOwner.id == u.id)
    {
        stayOrReturn(0, "You already own this account.", transferOwner, u);
        return;
    }

    FILE *pf = openDataFile(RECORDS_FILE, "r");
    FILE *tmp = openDataFile(TEMP_RECORDS_FILE, "w");

    while (readRecord(pf, &record))
    {
        if (!transferred && recordBelongsToUser(&record, &u) && record.accountNbr == accountNumber)
        {
            record.userId = newOwner.id;
            assignRecordName(&record, newOwner.name);
            transferred = 1;
        }
        writeRecord(tmp, &record);
    }

    fclose(pf);
    fclose(tmp);

    if (!transferred)
    {
        char message[128];
        discardTemporaryFile();
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, transferOwner, u);
        return;
    }

    commitRecordChanges();

    char message[200];
    snprintf(message, sizeof(message), "%s transferred account %d to you!", u.name, accountNumber);
    notifyUser(&newOwner, message);

    printf("\nAccount %d now belongs to %s.\n", accountNumber, newOwner.name);
    success(u);
}
