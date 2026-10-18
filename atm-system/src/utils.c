#include <ctype.h>
#include <errno.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#include "header.h"

// Opens a file inside ./data, creating the folder and an empty file when missing.
FILE *openDataFile(const char *path, const char *mode)
{
    FILE *fp = fopen(path, mode);
    if (fp == NULL && errno == ENOENT)
    {
        mkdir("./data", 0755);
        FILE *creator = fopen(path, "a");
        if (creator != NULL)
        {
            fclose(creator);
        }
        fp = fopen(path, mode);
    }
    if (fp == NULL)
    {
        perror(path);
        exit(1);
    }
    return fp;
}

int equalsIgnoreCase(const char *a, const char *b)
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

void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }
}

// Reads one full line, trimmed of surrounding whitespace. Exits on EOF.
void readLine(const char *prompt, char *buffer, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buffer, size, stdin) == NULL)
    {
        printf("\n");
        exit(0);
    }

    if (strchr(buffer, '\n') == NULL)
    {
        clearInputBuffer();
    }

    size_t start = 0;
    while (buffer[start] != '\0' && isspace((unsigned char)buffer[start]))
    {
        start++;
    }

    size_t end = strlen(buffer);
    while (end > start && isspace((unsigned char)buffer[end - 1]))
    {
        end--;
    }

    memmove(buffer, buffer + start, end - start);
    buffer[end - start] = '\0';
}

static int isValidToken(const char *s, size_t size, const char *what)
{
    if (*s == '\0')
    {
        printf("✖ %s cannot be empty.\n", what);
        return 0;
    }
    if (strlen(s) >= size - 1)
    {
        printf("✖ %s is too long (max %zu characters).\n", what, size - 2);
        return 0;
    }
    for (; *s; s++)
    {
        if (!isgraph((unsigned char)*s))
        {
            printf("✖ %s cannot contain spaces.\n", what);
            return 0;
        }
    }
    return 1;
}

// Reads a single non-empty word (no spaces), as required by the space-separated data files.
void readToken(const char *prompt, char *buffer, size_t size, const char *what)
{
    do
    {
        readLine(prompt, buffer, size);
    } while (!isValidToken(buffer, size, what));
}

// Same as readToken but with terminal echo disabled.
void readHiddenToken(const char *prompt, char *buffer, size_t size, const char *what)
{
    struct termios oflags, nflags;
    int restore = tcgetattr(fileno(stdin), &oflags) == 0;

    if (restore)
    {
        nflags = oflags;
        nflags.c_lflag &= ~ECHO;
        nflags.c_lflag |= ECHONL;
        tcsetattr(fileno(stdin), TCSANOW, &nflags);
    }

    readToken(prompt, buffer, size, what);

    if (restore)
    {
        tcsetattr(fileno(stdin), TCSANOW, &oflags);
    }
}

int readIntInRange(const char *prompt, int min, int max, const char *rangeMessage)
{
    char buffer[64];

    while (1)
    {
        char *endptr;
        long value;

        readLine(prompt, buffer, sizeof(buffer));
        if (buffer[0] == '\0')
        {
            continue;
        }

        errno = 0;
        value = strtol(buffer, &endptr, 10);
        if (endptr == buffer || *endptr != '\0' || errno == ERANGE)
        {
            printf("✖ Value must be a whole number.\n");
            continue;
        }

        if (value < min || value > max)
        {
            if (rangeMessage != NULL)
            {
                printf("%s\n", rangeMessage);
            }
            else
            {
                printf("✖ Value must be between %d and %d.\n", min, max);
            }
            continue;
        }

        return (int)value;
    }
}

double readPositiveDouble(const char *prompt)
{
    char buffer[64];

    while (1)
    {
        char *endptr;
        double value;

        readLine(prompt, buffer, sizeof(buffer));
        if (buffer[0] == '\0')
        {
            continue;
        }

        value = strtod(buffer, &endptr);
        if (endptr == buffer || *endptr != '\0' || value != value)
        {
            printf("✖ Value must be numeric.\n");
            continue;
        }

        if (value <= 0 || value > 1e12)
        {
            printf("✖ Value must be positive (and below 1,000,000,000,000).\n");
            continue;
        }

        return value;
    }
}
