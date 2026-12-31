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
 *   ga-helper ata <drive>
 *       For the phase "ahci": sends commands of the ATA command set to a SATA
 *       drive through the SCSI layer of the kernel (ATA PASS-THROUGH (16) with
 *       the bit which asks for the registers of the answer) and prints one
 *       line for each with what came back.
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
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <linux/fs.h>
#include <scsi/sg.h>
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

/*
 * One ATA command to a drive, and a line about its answer: the status of the
 * request, the registers the drive answered with (the kernel hands them back
 * as sense data, in one of two layouts), and what is in the data.
 */
static const char *g_pszAtaPrefix = "";

static void ataCmd(int fd, const char *pszWhat, unsigned char bCmd, int fExt, unsigned char bLbaLow, int fData)
{
    unsigned char abCdb[16], abSense[64], abData[512];
    struct sg_io_hdr Hdr;
    unsigned i, cbSense, fRegs = 0, bStatus = 0, bError = 0, uCount = 0, bDevice = 0;
    unsigned long long uLba = 0;
    const char *pszData = "none";

    memset(abCdb, 0, sizeof(abCdb));
    memset(abSense, 0, sizeof(abSense));
    memset(abData, 0xa5, sizeof(abData));
    memset(&Hdr, 0, sizeof(Hdr));
    abCdb[0]  = 0x85;                                   /* ATA PASS-THROUGH (16) */
    abCdb[1]  = ((fData ? 4 : 3) << 1) | (fExt ? 1 : 0);/* PIO data-in or no data; a 48 bit command or not */
    abCdb[2]  = 0x20 | (fData ? 0x0e : 0);              /* registers wanted; data from the drive, in sectors, as many as the count says */
    abCdb[6]  = fData ? 1 : 0;                          /* count */
    abCdb[8]  = bLbaLow;                                /* LBA, bits 7:0 */
    abCdb[13] = 0x40;                                   /* device: LBA */
    abCdb[14] = bCmd;
    Hdr.interface_id    = 'S';
    Hdr.cmd_len         = sizeof(abCdb);
    Hdr.cmdp            = abCdb;
    Hdr.mx_sb_len       = sizeof(abSense);
    Hdr.sbp             = abSense;
    Hdr.dxfer_direction = fData ? SG_DXFER_FROM_DEV : SG_DXFER_NONE;
    Hdr.dxfer_len       = fData ? sizeof(abData) : 0;
    Hdr.dxferp          = fData ? abData : NULL;
    Hdr.timeout         = 30000;                        /* ms */
    if (ioctl(fd, SG_IO, &Hdr) != 0)
    {
        printf("ATA %s%s: SG_IO: %s\n", g_pszAtaPrefix, pszWhat, strerror(errno));
        return;
    }
    cbSense = Hdr.sb_len_wr <= sizeof(abSense) ? Hdr.sb_len_wr : sizeof(abSense);
    if (cbSense >= 8 && (abSense[0] & 0x7e) == 0x72)
    {
        /* Sense data with descriptors: the one with the number 9 has the registers. */
        unsigned off = 8, cbAll = 8 + abSense[7];
        if (cbAll > cbSense)
            cbAll = cbSense;
        while (off + 2 <= cbAll)
        {
            const unsigned char *pb = &abSense[off];
            if (pb[0] == 0x09 && off + 14 <= cbAll)
            {
                bError  = pb[3];
                uCount  = pb[5] | (unsigned)pb[4] << 8;
                uLba    = pb[7] | (unsigned long long)pb[9] << 8 | (unsigned long long)pb[11] << 16
                        | (unsigned long long)pb[6] << 24 | (unsigned long long)pb[8] << 32
                        | (unsigned long long)pb[10] << 40;
                bDevice = pb[12];
                bStatus = pb[13];
                fRegs   = 1;
                break;
            }
            off += 2 + pb[1];
        }
    }
    else if (cbSense >= 12 && (abSense[0] & 0x7e) == 0x70)
    {
        /* Sense data of fixed layout: no upper halves of the registers in it. */
        bError  = abSense[3];
        bStatus = abSense[4];
        bDevice = abSense[5];
        uCount  = abSense[6];
        uLba    = abSense[9] | (unsigned long long)abSense[10] << 8 | (unsigned long long)abSense[11] << 16;
        fRegs   = 2;
    }
    /* A command with 28 bits of address has the bits 27:24 in the device register. */
    if (fRegs && !fExt)
        uLba |= (unsigned long long)(bDevice & 0x0f) << 24;
    if (fData)
    {
        unsigned cZero = 0, cFill = 0;
        for (i = 0; i < sizeof(abData); i++)
        {
            cZero += abData[i] == 0;
            cFill += abData[i] == 0xa5;
        }
        pszData = cFill == sizeof(abData) ? "untouched" : cZero == sizeof(abData) ? "zero" : "nonzero";
    }
    printf("ATA %s%s: sg=0x%02x host=0x%x driver=0x%x resid=%d registers=%s status=0x%02x error=0x%02x count=%u lba=%llu data=%s sense=",
           g_pszAtaPrefix, pszWhat, Hdr.status, Hdr.host_status, Hdr.driver_status, Hdr.resid,
           fRegs == 1 ? "full" : fRegs == 2 ? "short" : "none", bStatus, bError, uCount, uLba, pszData);
    for (i = 0; i < cbSense && i < 22; i++)
        printf("%02x", abSense[i]);
    printf("\n");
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
    if ((argc == 3 || argc == 4) && !strcmp(argv[1], "ata"))
    {
        unsigned long long cb = 0;
        int fd = open(argv[2], O_RDWR | O_CLOEXEC);
        if (fd < 0)
        {
            printf("ATA open %s: %s\n", argv[2], strerror(errno));
            return 2;
        }
        /* A second drive gets a prefix for the names in its lines. */
        if (argc == 4)
            g_pszAtaPrefix = argv[3];
        if (ioctl(fd, BLKGETSIZE64, &cb) != 0)
            cb = 0;
        printf("ATA %ssize: sectors=%llu\n", g_pszAtaPrefix, cb / 512);
        /* The first and the last one are the check on the check: a command
           every drive answers, before and after the three looked at. */
        ataCmd(fd, "identify",            0xec, 0, 0,    1);
        ataCmd(fd, "standby-immediate",   0xe0, 0, 0,    0);
        ataCmd(fd, "read-native-max-ext", 0x27, 1, 0,    0);
        ataCmd(fd, "read-native-max",     0xf8, 0, 0,    0);
        ataCmd(fd, "read-log-ext",        0x2f, 1, 0x04, 1);
        ataCmd(fd, "identify-after",      0xec, 0, 0,    1);
        close(fd);
        return 0;
    }
    printf("usage: ga-helper ns <directory> | load <module file> <seconds>\n"
           "       | copy <source> <target> <offset in source> <offset in target> <bytes>\n"
           "       | ata <drive> [<prefix for the names>]\n");
    return 1;
}
