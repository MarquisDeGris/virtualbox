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
 *   ga-helper copy <source> <target> <offset in source> <offset in target> <bytes>
 *       Copies a part of one file to another with copy_file_range(), which a
 *       shared folder hands to the host as one request (SHFL_FN_COPY_FILE_PART).
 *       The two files exist already.  Tells how many bytes the kernel says it
 *       has copied.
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
    if (argc == 7 && !strcmp(argv[1], "copy"))
    {
        int fdSrc = open(argv[2], O_RDONLY | O_CLOEXEC);
        if (fdSrc < 0)
        {
            printf("open %s: %s\n", argv[2], strerror(errno));
            return 2;
        }
        int fdDst = open(argv[3], O_WRONLY | O_CLOEXEC);
        if (fdDst < 0)
        {
            printf("open %s: %s\n", argv[3], strerror(errno));
            return 2;
        }
        long long offSrc = atoll(argv[4]);
        long long offDst = atoll(argv[5]);
        long long cbLeft = atoll(argv[6]);
        long long cbDone = 0;
        while (cbLeft > 0)
        {
            long cb = syscall(SYS_copy_file_range, fdSrc, &offSrc, fdDst, &offDst, (size_t)cbLeft, 0);
            if (cb < 0)
            {
                printf("copy_file_range: %s (after %lld bytes)\n", strerror(errno), cbDone);
                return 3;
            }
            if (cb == 0)
                break;
            cbLeft -= cb;
            cbDone += cb;
        }
        close(fdDst);
        close(fdSrc);
        printf("copied %lld bytes\n", cbDone);
        return 0;
    }
    printf("usage: ga-helper ns <directory> | load <module file> <seconds>\n"
           "       | copy <source> <target> <offset in source> <offset in target> <bytes>\n");
    return 1;
}
