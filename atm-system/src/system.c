#include "header.h"

const char *RECORDS = "./data/records.txt";
const char *TEMP_RECORDS = "./data/temp_records.txt";
int getAccountFromFile(FILE *ptr, char name[50], struct Record *r)
{
    return fscanf(ptr, "%d %d %s %d %d/%d/%d %s %d %lf %s",
                  &r->id,
                  &r->userId,
                  name,
                  &r->accountNbr,
                  &r->deposit.month,
                  &r->deposit.day,
                  &r->deposit.year,
                  r->country,
                  &r->phone,
                  &r->amount,
                  r->accountType) != EOF;
}

void saveAccountToFile(FILE *ptr, struct User u, struct Record r)
{
    fprintf(ptr, "%d %d %s %d %d/%d/%d %s %d %.2lf %s\n\n",
            r.id,
            u.id,
            u.name,
            r.accountNbr,
            r.deposit.month,
            r.deposit.day,
            r.deposit.year,
            r.country,
            r.phone,
            r.amount,
            r.accountType);
}

void stayOrReturn(int notGood, void f(struct User u), struct User u)
{
    int option;
    if (notGood == 0)
    {
        system("clear");
        printf("\n✖ Record not found!!\n");
    invalid:
        printf("\nEnter 0 to try again, 1 to return to main menu and 2 to exit:");
        scanf("%d", &option);
        if (option == 0)
            f(u);
        else if (option == 1)
            mainMenu(u);
        else if (option == 2)
            exit(0);
        else
        {
            printf("Insert a valid operation!\n");
            goto invalid;
        }
    }
    else
    {
        printf("\nEnter 1 to go to the main menu and 0 to exit:");
        scanf("%d", &option);
    }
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

void success(struct User u)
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
    struct Record r;
    struct Record cr;
    char userName[50];
    FILE *pf = fopen(RECORDS, "a+");

noAccount:
    system("clear");
    printf("\t\t\t===== New record =====\n");

    printf("\nEnter today's date(mm/dd/yyyy):");
    scanf("%d/%d/%d", &r.deposit.month, &r.deposit.day, &r.deposit.year);
    printf("\nEnter the account number:");
    scanf("%d", &r.accountNbr);

    while (getAccountFromFile(pf, userName, &cr))
    {
        if (strcmp(userName, u.name) == 0 && cr.accountNbr == r.accountNbr)
        {
            printf("✖ This Account already exists for this user\n\n");
            goto noAccount;
        }
    }
    printf("\nEnter the country:");
    scanf("%s", r.country);
    printf("\nEnter the phone number:");
    scanf("%d", &r.phone);
    printf("\nEnter amount to deposit: $");
    scanf("%lf", &r.amount);
    printf("\nChoose the type of account:\n\t-> saving\n\t-> current\n\t-> fixed01(for 1 year)\n\t-> fixed02(for 2 years)\n\t-> fixed03(for 3 years)\n\n\tEnter your choice:");
    scanf("%s", r.accountType);

    saveAccountToFile(pf, u, r);

    fclose(pf);
    success(u);
}

void checkAllAccounts(struct User u)
{
    char userName[100];
    struct Record r;

    FILE *pf = fopen(RECORDS, "r");

    system("clear");
    printf("\t\t====== All accounts from user, %s =====\n\n", u.name);
    while (getAccountFromFile(pf, userName, &r))
    {
        if (strcmp(userName, u.name) == 0)
        {
            printf("_____________________\n");
            printf("\nAccount number:%d\nDeposit Date:%d/%d/%d \ncountry:%s \nPhone number:%d \nAmount deposited: $%.2f \nType Of Account:%s\n",
                   r.accountNbr,
                   r.deposit.day,
                   r.deposit.month,
                   r.deposit.year,
                   r.country,
                   r.phone,
                   r.amount,
                   r.accountType);
        }
    }
    fclose(pf);
    success(u);
}

// aaaa

void updateAccount(struct User u)
{
    char userName[100];
    struct Record r;
    int accountNumber;
    int updated = 0;
    int recordFound = 0;

    system("clear");
    printf("\t\t====== Update account =====\n");
    printf("\nEnter the account number to update: ");
    scanf("%d", &accountNumber);

    FILE *pf = openFile(RECORDS, "r");
    FILE *tmp = openFile(TEMP_RECORDS, "w");

    while (getAccountFromFile(pf, userName, &r))
    {
        assignRecordName(&r, userName);
        if (!recordFound && recordBelongsToUser(&r, &u) && r.accountNbr == accountNumber)
        {
            recordFound = 1;
            int option;
            printf("\nSelect the field to update:\n");
            printf("\t1 - Country\n");
            printf("\t2 - Phone number\n");
            printf("\t3 - Account type\n");
            printf("\t4 - Deposit date\n");
            printf("\t5 - Amount\n");
            printf("\t6 - Cancel\n");
            printf("\nEnter your choice: ");
            scanf("%d", &option);

            switch (option)
            {
            case 1:
                printf("Enter new country: ");
                scanf("%99s", r.country);
                updated = 1;
                break;
            case 2:
                printf("Enter new phone number: ");
                scanf("%d", &r.phone);
                updated = 1;
                break;
            case 3:
                printf("Enter new account type: ");
                scanf("%9s", r.accountType);
                updated = 1;
                break;
            case 4:
                printf("Enter new deposit date (mm/dd/yyyy): ");
                scanf("%d/%d/%d", &r.deposit.month, &r.deposit.day, &r.deposit.year);
                updated = 1;
                break;
            case 5:
                printf("Enter new amount: $");
                scanf("%lf", &r.amount);
                updated = 1;
                break;
            case 6:
                printf("\nOperation cancelled. Keeping existing information.\n");
                break;
            default:
                printf("\nInvalid option. Keeping existing information.\n");
                break;
            }
        }

        saveAccountToFile(tmp, u, r);
    }

    fclose(pf);
    fclose(tmp);

    if (!recordFound)
    {
        discardTemporaryFile();
        stayOrReturn(0, updateAccount, u);
        return;
    }

    if (!updated)
    {
        discardTemporaryFile();
        stayOrReturn(0, updateAccount, u);
        return;
    }

    commitRecordChanges();
    success(u);
}

void checkAccountinformation(struct User u)
{
    char userName[100];
    struct Record r;
    int accountNumber;
    int found = 0;

    system("clear");
    printf("\t\t====== Account details =====\n");
    printf("\nEnter the account number: ");
    scanf("%d", &accountNumber);

    FILE *pf = openFile(RECORDS, "r");
    while (getAccountFromFile(pf, userName, &r))
    {
        assignRecordName(&r, userName);
        if (recordBelongsToUser(&r, &u) && r.accountNbr == accountNumber)
        {
            printf("\nAccount number:%d\nDeposit Date:%d/%d/%d \ncountry:%s \nPhone number:%d \nAmount deposited: $%.2f \nType Of Account:%s\n",
                   r.accountNbr,
                   r.deposit.day,
                   r.deposit.month,
                   r.deposit.year,
                   r.country,
                   r.phone,
                   r.amount,
                   r.accountType);
            found = 1;
            break;
        }
    }
    fclose(pf);

    if (!found)
    {
        stayOrReturn(0, checkAccountinformation, u);
    }
    else
    {
        stayOrReturn(1, checkAccountinformation, u);
    }
}

void makeTransaction(struct User u)
{
    char userName[100];
    struct Record r;
    int accountNumber;
    int accountLocated = 0;
    int transactionDone = 0;

    system("clear");
    printf("\t\t====== Transaction =====\n");
    printf("\nEnter the account number: ");
    scanf("%d", &accountNumber);

    FILE *pf = openFile(RECORDS, "r");
    FILE *tmp = openFile(TEMP_RECORDS, "w");

    while (getAccountFromFile(pf, userName, &r))
    {
        assignRecordName(&r, userName);
        if (!transactionDone && recordBelongsToUser(&r, &u) && r.accountNbr == accountNumber)
        {
            int option;
            double amount;
            accountLocated = 1;
            printf("\nSelect transaction type:\n");
            printf("\t1 - Deposit\n");
            printf("\t2 - Withdraw\n");
            if (!accountLocated)
            {
                stayOrReturn(0, makeTransaction, u);
            }
            else
            {
                stayOrReturn(0, makeTransaction, u);
            }

            printf("\nEnter your choice: ");
            scanf("%d", &option);
            printf("Enter the amount: $");
            scanf("%lf", &amount);

            if (amount < 0)
            {
                printf("\n✖ Amount must be positive.\n");
            }
            else if (option == 1)
            {
                r.amount += amount;
                transactionDone = 1;
            }
            else if (option == 2)
            {
                if (amount > r.amount)
                {
                    printf("\n✖ Insufficient balance.\n");
                }
                else
                {
                    r.amount -= amount;
                    transactionDone = 1;
                }
            }
            else
            {
                printf("\n✖ Invalid transaction type.\n");
            }
        }

        saveAccountToFile(tmp, u, r);
    }

    fclose(pf);
    fclose(tmp);

    if (!accountLocated || !transactionDone)
    {
        discardTemporaryFile();
        if (!accountLocated)
        {
            stayOrReturn(0, makeTransaction, u);
        }
        else
        {
            stayOrReturn(0, makeTransaction, u);
        }
        return;
    }

    commitRecordChanges();
    success(u);
}

void removeAccount(struct User u)
{
    char userName[100];
    struct Record r;
    int accountNumber;
    int removed = 0;

    system("clear");
    printf("\t\t====== Remove account =====\n");
    printf("\nEnter the account number to remove: ");
    scanf("%d", &accountNumber);

    FILE *pf = openFile(RECORDS, "r");
    FILE *tmp = openFile(TEMP_RECORDS, "w");

    while (getAccountFromFile(pf, userName, &r))
    {
        assignRecordName(&r, userName);
        if (!removed && recordBelongsToUser(&r, &u) && r.accountNbr == accountNumber)
        {
            removed = 1;
            continue;
        }

        saveAccountToFile(tmp, u, r);
    }

    fclose(pf);
    fclose(tmp);

    if (!removed)
    {
        discardTemporaryFile();
        stayOrReturn(0, removeAccount, u);
        return;
    }

    commitRecordChanges();
    success(u);
}

void transferOwner(struct User u)
{
    char userName[100];
    struct Record r;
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
        system("clear");
        printf("\n✖ New owner not found!!\n");
        stayOrReturn(0, transferOwner, u);
        return;
    }

    FILE *pf = openFile(RECORDS, "r");
    FILE *tmp = openFile(TEMP_RECORDS, "w");

    while (getAccountFromFile(pf, userName, &r))
    {
        assignRecordName(&r, userName);
        if (!transferred && recordBelongsToUser(&r, &u) && r.accountNbr == accountNumber)
        {
            r.userId = newOwner.id;
            assignRecordName(&r, newOwner.name);
            transferred = 1;
        }
        saveAccountToFile(tmp, newOwner, r);
    }

    fclose(pf);
    if (!transferred)
    {
        discardTemporaryFile();
        system("clear");
        printf("\n✖ Record not found!!\n");
        stayOrReturn(0, transferOwner, u);
        return;
    }

    commitRecordChanges();
    success(u);
}