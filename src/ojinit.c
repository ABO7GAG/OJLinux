#define _GNU_SOURCE

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mount.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>

static void mount_fs(const char *source, const char *target,
                     const char *type)
{
    mount(source, target, type, 0, NULL);
}

int main(void)
{
    if (getpid() != 1) {
        fputs("OJinit must run as PID 1\n", stderr);
        return 1;
    }

    mount_fs("devtmpfs", "/dev", "devtmpfs");
    mount_fs("proc", "/proc", "proc");
    mount_fs("sysfs", "/sys", "sysfs");

    if (access("/dev/console", F_OK) == 0) {
        int console = open("/dev/console", O_RDWR);

        if (console >= 0) {
            if (dup2(console, STDIN_FILENO) < 0 ||
                dup2(console, STDOUT_FILENO) < 0 ||
                dup2(console, STDERR_FILENO) < 0) {
                perror("OJinit: console");
            }

            if (console > STDERR_FILENO)
                close(console);
        }
    }

    signal(SIGINT, SIG_IGN);
    signal(SIGQUIT, SIG_IGN);

    for (;;) {
        pid_t pid = fork();

        if (pid == 0) {
            execl("/bin/sh", "sh", (char *)NULL);
            perror("OJinit: cannot start shell");
            _exit(127);
        }

        if (pid < 0) {
            perror("OJinit: fork");
            sleep(1);
            continue;
        }

        while (waitpid(pid, NULL, 0) < 0) {
            if (errno == EINTR)
                continue;

            break;
        }

        fputs("OJinit: shell exited; restarting\n", stderr);
    }
}
