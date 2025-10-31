#include <ctype.h>
#include <time.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "header.h"

static const char *RECORDS_FILE = "./data/records.txt";
static const char *TEMP_RECORDS_FILE = "./data/temp_records.txt";
static const char *USERS_FILE = "./data/users.txt";

static FILE *openFile(const char *path, const char *mode)
{
    FILE *fp = fopen(path, mode);
    if (fp == NULL)
    {
        perror("fopen");
        exit(1);
    }
    return fp;
}

static int equalsIgnoreCase(const char *a, const char *b)
{
    while (*a && *b)
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
        {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

static void assignRecordName(struct Record *r, const char *name)
{
    strncpy(r->name, name, sizeof(r->name) - 1);
    r->name[sizeof(r->name) - 1] = '\0';
}

static void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }
}

static void readAlphabeticInput(const char *prompt, char *buffer, size_t size)
{
    char format[16];
    snprintf(format, sizeof(format), "%%%zus", size - 1);

    while (1)
    {
        int valid = 1;
        printf("%s", prompt);
        if (scanf(format, buffer) != 1)
        {
            clearInputBuffer();
            printf("✖ Invalid input. Use letters only.\n");
            continue;
        }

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
            break;
        }

        printf("✖ Country must contain letters only.\n");
    }
}

static double readPositiveDouble(const char *prompt)
{
    char buffer[64];

    while (1)
    {
        char *endptr;
        double value;

        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
        {
            clearerr(stdin);
            continue;
        }

        if (strchr(buffer, '\n') == NULL)
        {
            clearInputBuffer();
        }

        value = strtod(buffer, &endptr);
        if (endptr == buffer)
        {
            printf("✖ Value must be numeric.\n");
            continue;
        }

        while (isspace((unsigned char)*endptr))
        {
            endptr++;
        }

        if (*endptr != '\0')
        {
            printf("✖ Value must be numeric.\n");
            continue;
        }

        if (value <= 0)
        {
            printf("✖ Value must be positive.\n");
            continue;
        }

        return value;
    }
}

static int readRecord(FILE *fp, struct Record *record)
{
    int month, day, year;
    int read = fscanf(fp, "%d %d %99s %d %d/%d/%d %99s %d %lf %9s",
                      &record->id,
                      &record->userId,
                      record->name,
                      &record->accountNbr,
                      &month,
                      &day,
                      &year,
                      record->country,
                      &record->phone,
                      &record->amount,
                      record->accountType);

    if (read == 11)
    {
        record->deposit.month = month;
        record->deposit.day = day;
        record->deposit.year = year;
        return 1;
    }

    return 0;
}

static void writeRecord(FILE *fp, const struct Record *record)
{
    fprintf(fp, "%d %d %s %d %02d/%02d/%04d %s %d %.2f %s\n\n",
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

static int recordBelongsToUser(const struct Record *record, const struct User *user)
{
    return (record->userId == user->id) || (strcmp(record->name, user->name) == 0);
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

static int loadUserByName(const char *name, struct User *user)
{
    FILE *fp = openFile(USERS_FILE, "r");
    int found = 0;

    while (fscanf(fp, "%d %49s %49s", &user->id, user->name, user->password) == 3)
    {
        if (strcmp(user->name, name) == 0)
        {
            found = 1;
            break;
        }
    }

    fclose(fp);
    return found;
}

static int isFixedAccountType(const char *type)
{
    return equalsIgnoreCase(type, "fixed01") ||
           equalsIgnoreCase(type, "fixed02") ||
           equalsIgnoreCase(type, "fixed03");
}

static void printInterestInfo(const struct Record *record)
{
    if (equalsIgnoreCase(record->accountType, "current"))
    {
        printf("You will not get interests because the account is of type current.\n");
        return;
    }

    if (equalsIgnoreCase(record->accountType, "saving") || equalsIgnoreCase(record->accountType, "savings"))
    {
        double interest = (record->amount * 0.07) / 12.0;
        printf("You will get $%.2f as interest on day %d of every month.\n",
               interest, record->deposit.day);
        return;
    }

    if (equalsIgnoreCase(record->accountType, "fixed01"))
    {
        double interest = record->amount * 0.04;
        printf("You will get $%.2f as interest on day %d after 1 year.\n",
               interest, record->deposit.day);
        return;
    }

    if (equalsIgnoreCase(record->accountType, "fixed02"))
    {
        double interest = record->amount * 0.05 * 2.0;
        printf("You will get $%.2f as interest on day %d after 2 years.\n",
               interest, record->deposit.day);
        return;
    }

    if (equalsIgnoreCase(record->accountType, "fixed03"))
    {
        double interest = record->amount * 0.08 * 3.0;
        printf("You will get $%.2f as interest on day %d after 3 years.\n",
               interest, record->deposit.day);
        return;
    }

    printf("Interest information unavailable for account type %s.\n", record->accountType);
}

static void stayOrReturn(int successFlag, const char *errorMessage, void (*retryFunc)(struct User), struct User u)
{
    int option;
    if (successFlag == 0)
    {
        system("clear");
        if (errorMessage != NULL)
        {
            printf("\n✖ %s\n", errorMessage);
        }
        else
        {
            printf("\n✖ Operation failed!!\n");
        }
    invalid:
        printf("\nEnter 0 to try again, 1 to return to main menu and 2 to exit:");
        scanf("%d", &option);
        if (option == 0)
        {
            retryFunc(u);
        }
        else if (option == 1)
        {
            system("clear");
            mainMenu(u);
        }
        else if (option == 2)
        {
            exit(0);
        }
        else
        {
            printf("Insert a valid operation!\n");
            goto invalid;
        }
        return;
    }

    printf("\nEnter 1 to go to the main menu and 0 to exit:");
    scanf("%d", &option);
    if (option == 1)
    {
        system("clear");
        mainMenu(u);
    }
    else
    {
        system("clear");
        exit(1);
    }
}

static void success(struct User u)
{
    int option;
    printf("\n✔ Success!\n\n");
invalid:
    printf("Enter 1 to go to the main menu and 0 to exit!\n");
    scanf("%d", &option);
    system("clear");
    if (option == 1)
    {
        mainMenu(u);
    }
    else if (option == 0)
    {
        exit(1);
    }
    else
    {
        printf("Insert a valid operation!\n");
        goto invalid;
    }
}

void createNewAcc(struct User u)
{
    while (1)
    {
        FILE *pf = openFile(RECORDS_FILE, "a+");
        struct Record newRecord = {0};
        struct Record existing = {0};
        int maxId = -1;
        int duplicate = 0;

        system("clear");
        printf("\t\t\t===== New record =====\n");

        time_t now = time(NULL);
        struct tm *localTime = NULL;

        if (now != (time_t)-1)
        {
            localTime = localtime(&now);
        }

        if (localTime != NULL)
        {
            newRecord.deposit.month = localTime->tm_mon + 1;
            newRecord.deposit.day = localTime->tm_mday;
            newRecord.deposit.year = localTime->tm_year + 1900;
            printf("\nUsing today's date: %02d/%02d/%04d\n",
                   newRecord.deposit.month,
                   newRecord.deposit.day,
                   newRecord.deposit.year);
        }
        else
        {
            printf("\nUnable to read system date. Enter today's date(mm/dd/yyyy):");
            scanf("%d/%d/%d", &newRecord.deposit.month, &newRecord.deposit.day, &newRecord.deposit.year);
        }
        printf("\nEnter the account number:");
        scanf("%d", &newRecord.accountNbr);

        rewind(pf);
        while (readRecord(pf, &existing))
        {
            if (existing.id > maxId)
            {
                maxId = existing.id;
            }
            if (existing.accountNbr == newRecord.accountNbr)
            {
                duplicate = 1;
            }
        }

        if (duplicate)
        {
            char optionInput[8];
            int option;
            printf("✖ This account number is already in use.\n");
        retryOption:
            printf("\nEnter 1 to try a different account number or 0 to return to main menu:");
            if (scanf("%7s", optionInput) != 1)
            {
                clearInputBuffer();
                printf("✖ Invalid input. Printable characters only.\n");
                goto retryOption;
            }
            clearInputBuffer();

            int printable = 1;
            for (size_t i = 0; optionInput[i] != '\0'; ++i)
            {
                if (!isprint((unsigned char)optionInput[i]))
                {
                    printable = 0;
                    break;
                }
            }

            if (!printable)
            {
                printf("✖ Printable characters only.\n");
                goto retryOption;
            }

            if (strcmp(optionInput, "1") == 0)
            {
                option = 1;
            }
            else if (strcmp(optionInput, "0") == 0)
            {
                option = 0;
            }
            else
            {
                printf("Insert a valid operation!\n");
                goto retryOption;
            }

            if (option == 1)
            {
                fclose(pf);
                continue;
            }
            else if (option == 0)
            {
                fclose(pf);
                system("clear");
                mainMenu(u);
                return;
            }
        }

        readAlphabeticInput("\nEnter the country:", newRecord.country, sizeof(newRecord.country));
        while (1)
        {
            int ch;
            printf("\nEnter the phone number:");
            if (scanf("%d", &newRecord.phone) != 1)
            {
                clearInputBuffer();
                printf("✖ Phone must contain digits only.\n");
                continue;
            }
            ch = getchar();
            while (ch == ' ' || ch == '\t' || ch == '\r')
            {
                ch = getchar();
            }
            if (ch != '\n' && ch != EOF)
            {
                clearInputBuffer();
                printf("✖ Phone must contain digits only.\n");
                continue;
            }
            if (newRecord.phone < 0)
            {
                printf("✖ Phone must be a positive number.\n");
                continue;
            }
            break;
        }
        newRecord.amount = readPositiveDouble("\nEnter amount to deposit: $");

        while (1)
        {
            int accountChoice;
            printf("\nChoose the type of account:\n");
            printf("\t1 - saving\n");
            printf("\t2 - current\n");
            printf("\t3 - fixed01 (for 1 year)\n");
            printf("\t4 - fixed02 (for 2 years)\n");
            printf("\t5 - fixed03 (for 3 years)\n");
            printf("\n\tEnter your choice: ");
            scanf("%d", &accountChoice);

            switch (accountChoice)
            {
            case 1:
                strcpy(newRecord.accountType, "saving");
                break;
            case 2:
                strcpy(newRecord.accountType, "current");
                break;
            case 3:
                strcpy(newRecord.accountType, "fixed01");
                break;
            case 4:
                strcpy(newRecord.accountType, "fixed02");
                break;
            case 5:
                strcpy(newRecord.accountType, "fixed03");
                break;
            default:
                printf("Insert a valid operation!\n");
                continue;
            }
            break;
        }

        newRecord.id = maxId + 1;
        newRecord.userId = u.id;
        assignRecordName(&newRecord, u.name);

        fseek(pf, 0, SEEK_END);
        writeRecord(pf, &newRecord);

        fclose(pf);
        success(u);
        return;
    }
}

void checkAllAccounts(struct User u)
{
    FILE *pf = openFile(RECORDS_FILE, "r");
    struct Record record;
    int found = 0;

    system("clear");
    printf("\t\t====== All accounts from user, %s =====\n\n", u.name);
    while (readRecord(pf, &record))
    {
        if (recordBelongsToUser(&record, &u))
        {
            printf("_____________________\n");
            printf("\nAccount number:%d\nDeposit Date:%d/%d/%d \ncountry:%s \nPhone number:%d \nAmount deposited: $%.2f \nType Of Account:%s\n",
                   record.accountNbr,
                   record.deposit.day,
                   record.deposit.month,
                   record.deposit.year,
                   record.country,
                   record.phone,
                   record.amount,
                   record.accountType);
            found = 1;
        }
    }

    fclose(pf);
    if (!found)
    {
        char message[128];
        snprintf(message, sizeof(message), "No accounts found for %s.", u.name);
        stayOrReturn(0, message, checkAllAccounts, u);
    }
    else
    {
        success(u);
    }
}

void updateAccount(struct User u)
{
    struct Record record;
    int accountNumber;
    int recordFound = 0;
    int updated = 0;

    system("clear");
    printf("\t\t====== Update account =====\n");
    printf("\nEnter the account number to update: ");
    scanf("%d", &accountNumber);

    FILE *pf = openFile(RECORDS_FILE, "r");
    FILE *tmp = openFile(TEMP_RECORDS_FILE, "w");

    while (readRecord(pf, &record))
    {
        if (!recordFound && recordBelongsToUser(&record, &u) && record.accountNbr == accountNumber)
        {
            int option;
            recordFound = 1;
            printf("\nSelect the field to update:\n");
            printf("\t1 - Country\n");
            printf("\t2 - Phone number\n");
            printf("\t3 - Cancel\n");
            printf("\nEnter your choice: ");
            scanf("%d", &option);

            switch (option)
            {
            case 1:
                readAlphabeticInput("Enter new country: ", record.country, sizeof(record.country));
                updated = 1;
                break;
            case 2:
                while (1)
                {
                    int ch;
                    printf("Enter new phone number: ");
                    if (scanf("%d", &record.phone) != 1)
                    {
                        clearInputBuffer();
                        printf("✖ Phone must contain digits only.\n");
                        continue;
                    }
                    ch = getchar();
                    while (ch == ' ' || ch == '\t' || ch == '\r')
                    {
                        ch = getchar();
                    }
                    if (ch != '\n' && ch != EOF)
                    {
                        clearInputBuffer();
                        printf("✖ Phone must contain digits only.\n");
                        continue;
                    }
                    if (record.phone < 0)
                    {
                        printf("✖ Phone must be a positive number.\n");
                        continue;
                    }
                    break;
                }
                updated = 1;
                break;
            case 3:
                printf("\nOperation cancelled. Keeping existing information.\n");
                break;
            default:
                printf("\nInvalid option. Keeping existing information.\n");
                break;
            }
        }

        writeRecord(tmp, &record);
    }

    fclose(pf);
    fclose(tmp);

    if (!recordFound)
    {
        discardTemporaryFile();
        char message[128];
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, updateAccount, u);
        return;
    }

    if (!updated)
    {
        discardTemporaryFile();
        stayOrReturn(0, "No changes were applied.", updateAccount, u);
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
    printf("\nEnter the account number: ");
    scanf("%d", &accountNumber);

    FILE *pf = openFile(RECORDS_FILE, "r");
    while (readRecord(pf, &record))
    {
        if (recordBelongsToUser(&record, &u) && record.accountNbr == accountNumber)
        {
            printf("\nAccount number:%d\nDeposit Date:%d/%d/%d \ncountry:%s \nPhone number:%d \nAmount deposited: $%.2f \nType Of Account:%s\n",
                   record.accountNbr,
                   record.deposit.day,
                   record.deposit.month,
                   record.deposit.year,
                   record.country,
                   record.phone,
                   record.amount,
                   record.accountType);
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
    }
    else
    {
        stayOrReturn(1, NULL, checkAccountinformation, u);
    }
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
    printf("\nEnter the account number: ");
    scanf("%d", &accountNumber);

    FILE *pf = openFile(RECORDS_FILE, "r");
    FILE *tmp = openFile(TEMP_RECORDS_FILE, "w");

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
                int option;
                double amount;

                printf("\nSelect transaction type:\n");
                printf("\t1 - Deposit\n");
                printf("\t2 - Withdraw\n");
                printf("\nEnter your choice: ");
                scanf("%d", &option);
                printf("Enter the amount: $");
                scanf("%lf", &amount);

                if (amount <= 0)
                {
                    printf("\n✖ Amount must be positive.\n");
                }
                else if (option == 1)
                {
                    record.amount += amount;
                    transactionDone = 1;
                }
                else if (option == 2)
                {
                    if (amount > record.amount)
                    {
                        printf("\n✖ Insufficient balance.\n");
                    }
                    else
                    {
                        record.amount -= amount;
                        transactionDone = 1;
                    }
                }
                else
                {
                    printf("\n✖ Invalid transaction type.\n");
                }
            }
        }

        writeRecord(tmp, &record);
    }

    fclose(pf);
    fclose(tmp);

    if (!accountLocated)
    {
        discardTemporaryFile();
        char message[128];
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, makeTransaction, u);
        return;
    }

    if (blockedByType)
    {
        discardTemporaryFile();
        stayOrReturn(0, "Transactions are not allowed for fixed accounts.", makeTransaction, u);
        return;
    }

    if (!transactionDone)
    {
        discardTemporaryFile();
        stayOrReturn(0, "Transaction failed. Please try again.", makeTransaction, u);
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
    printf("\nEnter the account number to remove: ");
    scanf("%d", &accountNumber);

    FILE *pf = openFile(RECORDS_FILE, "r");
    FILE *tmp = openFile(TEMP_RECORDS_FILE, "w");

    while (readRecord(pf, &record))
    {
        if (!removed && recordBelongsToUser(&record, &u) && record.accountNbr == accountNumber)
        {
            removed = 1;
            continue;
        }

        writeRecord(tmp, &record);
    }

    fclose(pf);
    fclose(tmp);

    if (!removed)
    {
        discardTemporaryFile();
        char message[128];
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, removeAccount, u);
        return;
    }

    commitRecordChanges();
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
    printf("\nEnter the account number to transfer: ");
    scanf("%d", &accountNumber);
    printf("Enter the username of the new owner: ");
    scanf("%49s", newOwnerName);

    if (!loadUserByName(newOwnerName, &newOwner))
    {
        stayOrReturn(0, "New owner not found!!", transferOwner, u);
        return;
    }

    FILE *pf = openFile(RECORDS_FILE, "r");
    FILE *tmp = openFile(TEMP_RECORDS_FILE, "w");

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
        discardTemporaryFile();
        char message[128];
        snprintf(message, sizeof(message), "No account %d found for %s.", accountNumber, u.name);
        stayOrReturn(0, message, transferOwner, u);
        return;
    }

    commitRecordChanges();
    success(u);
}
