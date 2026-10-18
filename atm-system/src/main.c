#include "header.h"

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

static void displayMainMenu(const struct User *u, const char *message)
{
    system("clear");
    printf("\n\n\t\t======= ATM =======\n");
    printf("\n\t\tLogged in as: %s\n", u->name);
    printf("\n\t\t-->> Feel free to choose one of the options below <<--\n");
    printf("\n\t\t[1]- Create a new account\n");
    printf("\n\t\t[2]- Update account information\n");
    printf("\n\t\t[3]- Check accounts\n");
    printf("\n\t\t[4]- Check list of owned account\n");
    printf("\n\t\t[5]- Make Transaction\n");
    printf("\n\t\t[6]- Remove existing account\n");
    printf("\n\t\t[7]- Transfer ownership\n");
    printf("\n\t\t[8]- Exit\n");
    if (message != NULL)
    {
        printf("\n%s\n", message);
    }
}

void mainMenu(struct User u)
{
    const char *errorMessage = NULL;
    char input[32];
    int option;

    while (1)
    {
        displayMainMenu(&u, errorMessage);
        readLine("\n\t\tEnter your choice: ", input, sizeof(input));
        if (strlen(input) == 1 && input[0] >= '1' && input[0] <= '8')
        {
            option = input[0] - '0';
            break;
        }
        errorMessage = "✖ Insert a valid operation (1-8)!";
    }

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
        system("clear");
        exit(0);
    }
}

void initMenu(struct User *u)
{
    int option = 0;
    const char *errorMessage = NULL;

    while (1)
    {
        char choice[32];

        displayInitMenu(errorMessage);
        errorMessage = NULL;

        readLine("\n\t\tEnter your choice: ", choice, sizeof(choice));
        if (!tryParseMenuOption(choice, &option))
        {
            errorMessage = "✖ Insert a valid operation!";
            continue;
        }

        switch (option)
        {
        case 1:
            if (loginMenu(u))
            {
                return;
            }
            errorMessage = "✖ Wrong username or password!";
            break;
        case 2:
            registerMenu(u);
            return;
        case 3:
            system("clear");
            exit(0);
        }
    }
}

int main()
{
    struct User u;

    initMenu(&u);
    startNotificationListener(&u);
    mainMenu(u);
    return 0;
}
