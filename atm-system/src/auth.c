#include <termios.h>
#include "header.h"

static const char *USERS = "./data/users.txt";

static FILE *openUsersFile(const char *mode)
{
    FILE *fp = fopen(USERS, mode);
    if (fp == NULL)
    {
        if (strchr(mode, 'r') != NULL)
        {
            FILE *creator = fopen(USERS, "w");
            if (creator != NULL)
            {
                fclose(creator);
                fp = fopen(USERS, mode);
            }
        }

        if (fp == NULL)
        {
            perror("fopen");
            exit(1);
        }
    }
    return fp;
}

static int readNextUser(FILE *fp, struct User *user)
{
    return fscanf(fp, "%d %49s %49s", &user->id, user->name, user->password) == 3;
}

void loginMenu(char a[50], char pass[50])
{
    struct termios oflags, nflags;

    system("clear");
    printf("\n\n\n\t\t\t\t   Bank Management System\n\t\t\t\t\t User Login:");
    scanf("%s", a);

    // disabling echo
    tcgetattr(fileno(stdin), &oflags);
    nflags = oflags;
    nflags.c_lflag &= ~ECHO;
    nflags.c_lflag |= ECHONL;

    if (tcsetattr(fileno(stdin), TCSANOW, &nflags) != 0)
    {
        perror("tcsetattr");
        return exit(1);
    }
    printf("\n\n\n\n\n\t\t\t\tEnter the password to login:");
    scanf("%s", pass);

    // restore terminal
    if (tcsetattr(fileno(stdin), TCSANOW, &oflags) != 0)
    {
        perror("tcsetattr");
        return exit(1);
    }
};

void registerMenu(struct User *u)
{
    int unique = 0;
    int maxId = -1;

    while (!unique)
    {
        FILE *fp = openUsersFile("r");

        system("clear");
        printf("\n\n\n\t\t\t\t   Bank Management System\n\t\t\t\t\t New Registration\n");
        printf("\n\n\t\t\t\tEnter a username: ");
        scanf("%49s", u->name);

        struct User temp;
        unique = 1;
        maxId = -1;
        while (readNextUser(fp, &temp))
        {
            if (temp.id > maxId)
            {
                maxId = temp.id;
            }
            if (strcmp(temp.name, u->name) == 0)
            {
                unique = 0;
            }
        }
        fclose(fp);

        if (!unique)
        {
            int option;
            printf("\n\n\t\t\t\tUsername already exists!\n");
            printf("\t\t\t\tEnter 1 to try again or 0 to exit: ");
            scanf("%d", &option);
            if (option == 0)
            {
                exit(1);
            }
        }
    }

    printf("\n\n\t\t\t\tEnter a password: ");
    scanf("%49s", u->password);

    u->id = maxId + 1;

    FILE *fp = openUsersFile("a");

    fprintf(fp, "%d %s %s\n", u->id, u->name, u->password);
    fclose(fp);

    system("clear");
    printf("\n\n\t\t\t\tRegistration successful!\n");
}

const char *getPassword(struct User *u)
{
    FILE *fp;
    static char password[50];
    struct User userChecker;

    fp = openUsersFile("r");

    while (readNextUser(fp, &userChecker))
    {
        if (strcmp(userChecker.name, u->name) == 0)
        {
            u->id = userChecker.id;
            strncpy(password, userChecker.password, sizeof(password) - 1);
            password[sizeof(password) - 1] = '\0';
            fclose(fp);
            return password;
        }
    }

    fclose(fp);
    return NULL;
}
