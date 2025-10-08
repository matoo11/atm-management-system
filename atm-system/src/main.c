#include "header.h"
#include <ctype.h>
#include <string.h>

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

static void displayInitMenu(const char *message)
{
    system("clear");
    printf("\n\n\t\t======= ATM =======\n");
    printf("\n\t\t-->> Feel free to login / register :\n");
    printf("\n\t\t[1]- login\n");
    printf("\n\t\t[2]- register\n");
    printf("\n\t\t[3]- exit\n");
    if (message != NULL)
    {
        printf("\n%s\n", message);
    }
}

static int tryParseMenuOption(const char *input, int *outOption)
{
    if (equalsIgnoreCase(input, "login"))
    {
        *outOption = 1;
        return 1;
    }
    if (equalsIgnoreCase(input, "register"))
    {
        *outOption = 2;
        return 1;
    }
    if (equalsIgnoreCase(input, "exit"))
    {
        *outOption = 3;
        return 1;
    }
    if (strlen(input) == 1 && input[0] >= '1' && input[0] <= '3')
    {
        *outOption = input[0] - '0';
        return 1;
    }
    return 0;
}
void mainMenu(struct User u)
{
    int option;
    system("clear");
    printf("\n\n\t\t======= ATM =======\n\n");
    printf("\n\t\t-->> Feel free to choose one of the options below <<--\n");
    printf("\n\t\t[1]- Create a new account\n");
    printf("\n\t\t[2]- Update account information\n");
    printf("\n\t\t[3]- Check accounts\n");
    printf("\n\t\t[4]- Check list of owned account\n");
    printf("\n\t\t[5]- Make Transaction\n");
    printf("\n\t\t[6]- Remove existing account\n");
    printf("\n\t\t[7]- Transfer ownership\n");
    printf("\n\t\t[8]- Exit\n");
    scanf("%d", &option);

    switch (option)
    {
    case 1:
        createNewAcc(u);
        break;
    case 2:
        updateAccount(u);
        break;
    case 3:
        checkAccountinformation(u);
        break;
    case 4:
        checkAllAccounts(u);
        break;
    case 5:
        makeTransaction(u);
        break;
    case 6:
        removeAccount(u);
        break;
    case 7:
        transferOwner(u);
        break;
    case 8:
        exit(1);
        break;
    default:
        printf("Invalid operation!\n");
    }
}

void initMenu(struct User *u)
{
    int option = 0;
    const char *errorMessage = NULL;

    while (1)
    {
        displayInitMenu(errorMessage);
        errorMessage = NULL;

        char choice[32] = {0};
        int status = scanf("%31s", choice);
        if (status != 1)
        {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF)
            {
            }
            errorMessage = "Insert a valid operation!";
            continue;
        }

        if (!tryParseMenuOption(choice, &option))
        {
            errorMessage = "Insert a valid operation!";
            continue;
        }
        switch (option)
        {
        case 1:
        {
            const char *storedPassword;
            loginMenu(u->name, u->password);
            storedPassword = getPassword(u);
            if (storedPassword != NULL && strcmp(u->password, storedPassword) == 0)
            {
                printf("\n\nPassword Match!");
            }
            else
            {
                printf("\nWrong password!! or User Name\n");
                exit(1);
            }
            return;
        }
        case 2:
            registerMenu(u);
            return;
        case 3:
            exit(1);
            break;
        default:
            errorMessage = "Insert a valid operation!";
        }
    }
}

int main()
{
    struct User u;

    initMenu(&u);
    mainMenu(u);
    return 0;
}
