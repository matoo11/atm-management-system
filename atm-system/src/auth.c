#include <ctype.h>
#include "header.h"

static int readNextUser(FILE *fp, struct User *user)
{
    return fscanf(fp, "%d %49s %49s", &user->id, user->name, user->password) == 3;
}

// Looks up a user by exact name. Returns 1 and fills `out` when found.
int findUserByName(const char *name, struct User *out)
{
    FILE *fp = openDataFile(USERS_FILE, "r");
    struct User user;

    while (readNextUser(fp, &user))
    {
        if (strcmp(user.name, name) == 0)
        {
            *out = user;
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

static int isValidUsername(const char *name)
{
    for (; *name; name++)
    {
        if (!isalnum((unsigned char)*name) && *name != '_' && *name != '-')
        {
            return 0;
        }
    }
    return 1;
}

// Returns 1 when the credentials match a stored user (and fills u), 0 otherwise.
int loginMenu(struct User *u)
{
    struct User stored;

    system("clear");
    printf("\n\n\n\t\t\t\t   Bank Management System\n");
    readToken("\n\t\t\t\t User Login: ", u->name, sizeof(u->name), "Username");
    readHiddenToken("\n\t\t\t\tEnter the password to login: ", u->password, sizeof(u->password), "Password");

    if (findUserByName(u->name, &stored) && strcmp(stored.password, u->password) == 0)
    {
        u->id = stored.id;
        return 1;
    }
    return 0;
}

void registerMenu(struct User *u)
{
    struct User temp;
    int maxId = -1;

    system("clear");
    printf("\n\n\n\t\t\t\t   Bank Management System\n\t\t\t\t\t New Registration\n");

    while (1)
    {
        int unique = 1;

        readToken("\n\t\t\t\tEnter a username: ", u->name, sizeof(u->name), "Username");
        if (!isValidUsername(u->name))
        {
            printf("✖ Username may only contain letters, digits, '_' or '-'.\n");
            continue;
        }

        FILE *fp = openDataFile(USERS_FILE, "r");
        maxId = -1;
        while (readNextUser(fp, &temp))
        {
            if (temp.id > maxId)
            {
                maxId = temp.id;
            }
            if (equalsIgnoreCase(temp.name, u->name))
            {
                unique = 0;
            }
        }
        fclose(fp);

        if (unique)
        {
            break;
        }
        printf("✖ Username \"%s\" already exists! Choose another one.\n", u->name);
    }

    while (1)
    {
        char confirm[50];
        readHiddenToken("\n\t\t\t\tEnter a password: ", u->password, sizeof(u->password), "Password");
        readHiddenToken("\t\t\t\tConfirm the password: ", confirm, sizeof(confirm), "Password");
        if (strcmp(u->password, confirm) == 0)
        {
            break;
        }
        printf("✖ Passwords do not match. Try again.\n");
    }

    u->id = maxId + 1;

    FILE *fp = openDataFile(USERS_FILE, "a");
    fprintf(fp, "%d %s %s\n", u->id, u->name, u->password);
    fclose(fp);

    printf("\n\t\t\t\t✔ Registration successful!\n");
}
