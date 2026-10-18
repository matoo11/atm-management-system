#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "header.h"

// Each logged-in session owns a named pipe (FIFO) and a child process that
// blocks on it. When another session transfers an account to this user, it
// writes a message into the FIFO and the child prints it immediately.

static pid_t listenerPid = -1;
static pid_t ownerPid = -1;
static char fifoPath[128];

static void buildFifoPath(int userId, char *out, size_t size)
{
    snprintf(out, size, "/tmp/atm_notify_%d_%d.fifo", (int)getuid(), userId);
}

static void handleInterrupt(int sig)
{
    (void)sig;
    exit(0); // runs atexit handlers, which stop the listener
}

void stopNotificationListener(void)
{
    if (listenerPid <= 0 || getpid() != ownerPid)
    {
        return;
    }
    kill(listenerPid, SIGTERM);
    waitpid(listenerPid, NULL, 0);
    unlink(fifoPath);
    listenerPid = -1;
}

void startNotificationListener(const struct User *u)
{
    if (listenerPid > 0)
    {
        return;
    }

    buildFifoPath(u->id, fifoPath, sizeof(fifoPath));
    if (mkfifo(fifoPath, 0600) != 0 && errno != EEXIST)
    {
        return; // notifications are a bonus; the ATM still works without them
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0)
    {
        return;
    }

    if (pid == 0)
    {
        // child: die with the parent, then wait for messages forever
        prctl(PR_SET_PDEATHSIG, SIGTERM);
        if (getppid() == 1)
        {
            _exit(0);
        }
        while (1)
        {
            char message[256];
            int fd = open(fifoPath, O_RDONLY);
            if (fd < 0)
            {
                _exit(0);
            }
            ssize_t n;
            while ((n = read(fd, message, sizeof(message) - 1)) > 0)
            {
                message[n] = '\0';
                printf("\n\n\a🔔 %s\n", message);
                fflush(stdout);
            }
            close(fd);
        }
    }

    listenerPid = pid;
    ownerPid = getpid();
    atexit(stopNotificationListener);
    signal(SIGINT, handleInterrupt);
    signal(SIGTERM, handleInterrupt);
    signal(SIGHUP, handleInterrupt);
}

void notifyUser(const struct User *receiver, const char *message)
{
    char path[128];
    buildFifoPath(receiver->id, path, sizeof(path));

    // non-blocking: fails with ENXIO when the receiver is not logged in
    int fd = open(path, O_WRONLY | O_NONBLOCK);
    if (fd < 0)
    {
        return;
    }
    if (write(fd, message, strlen(message)) < 0)
    {
        perror("notify");
    }
    close(fd);
}
