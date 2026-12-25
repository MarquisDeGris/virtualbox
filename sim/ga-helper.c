/*
 * Helper for the phase "ga" of the simulation (see run.sh and guest-init):
 * two things the busybox of the test guest cannot do by itself.
 *
 *   ga-helper ns <directory>
 *       Enters a new user namespace, which has no mapping for any id, and
 *       looks at the directory from there: lists it and asks for the
 *       attributes of every entry.  Exit code 0 when that went through.
 *
 *   ga-helper load <module file> <seconds>
 *       Loads a kernel module with finit_module() and then keeps running in
 *       user mode for the seconds given, on the processor it is on.  What the
 *       init function of the module left behind in this task (report 940 of
 *       upstream's tracker: the RCU read lock nesting) is there for the timer
 *       interrupt of the kernel to find while it runs.
 *
 * Built statically on the runner, nothing of VirtualBox is in it.
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

static int look(const char *pszDir)
{
    DIR *pDir = opendir(pszDir);
    if (!pDir)
    {
        printf("opendir %s: %s\n", pszDir, strerror(errno));
        return 2;
    }
    int            cEntries = 0;
    struct dirent *pEntry;
    while ((pEntry = readdir(pDir)) != NULL)
    {
        char        szPath[1024];
        struct stat St;
        if (!strcmp(pEntry->d_name, ".") || !strcmp(pEntry->d_name, ".."))
            continue;
        snprintf(szPath, sizeof(szPath), "%s/%s", pszDir, pEntry->d_name);
        if (stat(szPath, &St) != 0)
        {
            printf("stat %s: %s\n", szPath, strerror(errno));
            closedir(pDir);
            return 3;
        }
        cEntries++;
    }
    closedir(pDir);
    printf("%d entries\n", cEntries);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "ns"))
    {
        if (unshare(CLONE_NEWUSER) != 0)
        {
            printf("unshare: %s\n", strerror(errno));
            return 4;
        }
        return look(argv[2]);
    }
    if (argc == 4 && !strcmp(argv[1], "load"))
    {
        int fd = open(argv[2], O_RDONLY | O_CLOEXEC);
        if (fd < 0)
        {
            printf("open %s: %s\n", argv[2], strerror(errno));
            return 2;
        }
        if (syscall(SYS_finit_module, fd, "", 0) != 0)
        {
            printf("finit_module: %s\n", strerror(errno));
            return 3;
        }
        close(fd);
        /* The clock is read without a system call, so this stays in user mode. */
        struct timespec Now, End;
        clock_gettime(CLOCK_MONOTONIC, &End);
        End.tv_sec += atoi(argv[3]);
        do
            clock_gettime(CLOCK_MONOTONIC, &Now);
        while (Now.tv_sec < End.tv_sec || (Now.tv_sec == End.tv_sec && Now.tv_nsec < End.tv_nsec));
        printf("loaded\n");
        return 0;
    }
    printf("usage: ga-helper ns <directory> | load <module file> <seconds>\n");
    return 1;
}
