/* $Id$ */
/** @file
 * tstVMInfoIfInet6 - What VBoxService makes of /proc/net/if_inet6 of a Linux guest.
 */

/*
 * Copyright (C) 2026 popolupo
 *
 * This file is part of VirtualBox base platform packages, as
 * available from https://www.virtualbox.org.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, in version 3 of the
 * License.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <https://www.gnu.org/licenses>.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */


/*********************************************************************************************************************************
*   Header Files                                                                                                                 *
*********************************************************************************************************************************/
#include <iprt/errcore.h>
#include <iprt/file.h>
#include <iprt/string.h>
#include <iprt/test.h>
#include "../VBoxServiceVMInfo-linux.h"


/*********************************************************************************************************************************
*   Global Variables                                                                                                             *
*********************************************************************************************************************************/
/** A text as the kernel has it, with lines which are none in between and a
 *  last line which was cut off. */
static const char g_szSample[] =
    "fe800000000000000a0027fffe7bcbfd 02 40 20 80   enp0s3\n"           /* of the link */
    "20010700071200260a0027fffe7bcbfd 02 40 00 00   enp0s3\n"
    "00000000000000000000000000000001 01 80 10 80       lo\n"           /* of the machine: not told */
    "20010700071200261111222233334444 02 40 00 01   enp0s3\n"           /* for a time */
    "2001070007120026aaaabbbbccccdddd 02 40 00 20   enp0s3\n"           /* not for new connections */
    "20010700071200260000000000000005 02 40 00 40   enp0s3\n"           /* not sure of yet: not told */
    "20010700071200260000000000000006 02 40 00 88   enp0s3\n"           /* found a second time: not told */
    "20010700071200260000000000000001 02 40 00 80   enp0s3\n"
    "fd000000000000010000000000000010 03 40 00 80   enp0s8\n"
    "fe800000000000000000000000000001 03 40 20 80   enp0s8\n"
    "fe80000000000000d4a1b2fffec3d4e5 1a3 40 20 80 veth12ab34c\n"       /* of the link only */
    "fec00000000000000000000000000001 1b 40 40 80 sitedev0\n"           /* of the site */
    "fe800000000000000000000000000003 1c 40 20 80   links0\n"           /* two of the link */
    "fe800000000000000000000000000002 1c 40 20 80   links0\n"
    "20010db800000000000000000000000f 06 80 00 80 abcdefghijklmno\n"    /* the longest name there is */
    "20010db8000000000000000000000010 07 40 00 80 abcdefghijklmnop\n"   /* a longer one */
    "2001070007120026 02 40 00 80   baddev\n"
    "2001070007120026000000000000000g 02 40 00 80   baddev\n"
    "20010700071200260000000000000007 02 40 00   baddev\n"
    "20010700071200260000000000000008 02 81 00 80   baddev\n"
    "20010700071200260000000000000009 02 40 100 80   baddev\n"
    "2001070007120026000000000000000a 02 40 00 80   baddev extra\n"
    "2001070007120026000000000000000b 02 40 00 80\n"
    "\n"
    "2001070007120026000000000000000c02 40 00 80   baddev\n"
    "2001070007120026000000000000000d 123456789 40 00 80   baddev\n"
    "2001070007120026000000000000000e\t0a\t40\t00\t80\ttabdev\n"
    "2001070007120026000000000000000f 04 40 00 80   trail0  \n"
    "20010DB8000000000000000000000ABC 08 40 00 80   upper0\n"
    "20010db8000000000000000000000099 09 40 00 80   cutoff";


/**
 * Checks an address and the length of its prefix.
 */
static void tstCheckAddr(VBOXSERVICEVMINFOIPV6 const *pAddr, const char *pszExpect, unsigned cPrefixExpect, int iLine)
{
    char szAddr[64];
    RTStrPrintf(szAddr, sizeof(szAddr), "%RTnaipv6", &pAddr->Addr);
    if (strcmp(szAddr, pszExpect) != 0 || pAddr->cPrefix != cPrefixExpect)
        RTTestIFailed("line %d: %s/%u, expected %s/%u", iLine, szAddr, pAddr->cPrefix, pszExpect, cPrefixExpect);
}
#define CHECK_ADDR(a_pAddr, a_pszExpect, a_cPrefixExpect) tstCheckAddr(a_pAddr, a_pszExpect, a_cPrefixExpect, __LINE__)


static void tstParseLine(void)
{
    RTTestISub("One line");

    static const char     s_szLine[] = "fe800000000000000a0027fffe7bcbfd 02 40 20 80   enp0s3";
    VBOXSERVICEVMINFOIPV6 Addr;
    char                  szDev[16];
    RT_ZERO(Addr);
    szDev[0] = '\0';
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6ParseLine(s_szLine, sizeof(s_szLine) - 1, &Addr, szDev, sizeof(szDev)));
    CHECK_ADDR(&Addr, "fe80::a00:27ff:fe7b:cbfd", 64);
    RTTESTI_CHECK(Addr.iIf == 2);
    RTTESTI_CHECK(Addr.uScope == 0x20);
    RTTESTI_CHECK(Addr.fFlags == 0x80);
    RTTESTI_CHECK(!strcmp(szDev, "enp0s3"));

    /* Only as much of it as the length says. */
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6ParseLine(s_szLine, sizeof(s_szLine) - 2, &Addr, szDev, sizeof(szDev)));
    RTTESTI_CHECK(!strcmp(szDev, "enp0s"));
    RTTESTI_CHECK(!VGSvcVMInfoLnxIfInet6ParseLine(s_szLine, 31, &Addr, szDev, sizeof(szDev)));
    RTTESTI_CHECK(!VGSvcVMInfoLnxIfInet6ParseLine(s_szLine, 0, &Addr, szDev, sizeof(szDev)));

    /* A name which does not fit, and nothing is returned then. */
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6ParseLine(s_szLine, sizeof(s_szLine) - 1, &Addr, szDev, 7));
    RTTESTI_CHECK(!strcmp(szDev, "enp0s3"));
    RT_ZERO(Addr);
    strcpy(szDev, "untouched");
    RTTESTI_CHECK(!VGSvcVMInfoLnxIfInet6ParseLine(s_szLine, sizeof(s_szLine) - 1, &Addr, szDev, 6));
    RTTESTI_CHECK(!strcmp(szDev, "untouched"));
    RTTESTI_CHECK(Addr.iIf == 0 && Addr.cPrefix == 0 && Addr.uScope == 0 && Addr.fFlags == 0 && Addr.Addr.au8[0] == 0);

    /* An index of more than two digits, as a guest with many devices has. */
    static const char s_szLine2[] = "fe80000000000000d4a1b2fffec3d4e5 1a3 40 20 80 veth12ab34c";
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6ParseLine(s_szLine2, sizeof(s_szLine2) - 1, &Addr, szDev, sizeof(szDev)));
    RTTESTI_CHECK(Addr.iIf == 0x1a3);
    RTTESTI_CHECK(!strcmp(szDev, "veth12ab34c"));
}


static void tstCollect(void)
{
    RTTestISub("The addresses of a device and their order");

    /* Those which reach everywhere first, the lower one first among equals,
       then the one for a time, the one not for new connections, the one of
       the link; two are not told at all. */
    VBOXSERVICEVMINFOIPV6 aIPv6Addrs[VGSVC_VMINFO_IPV6_MAX_ADDRS];
    uint32_t cLinkAddrs = 99;
    uint32_t cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "enp0s3", aIPv6Addrs, RT_ELEMENTS(aIPv6Addrs),
                                                       UINT32_MAX, &cLinkAddrs);
    RTTESTI_CHECK_MSG_RETV(cIPv6Addrs == 5 && cLinkAddrs == 1, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));
    CHECK_ADDR(&aIPv6Addrs[0], "2001:700:712:26::1", 64);
    CHECK_ADDR(&aIPv6Addrs[1], "2001:700:712:26:a00:27ff:fe7b:cbfd", 64);
    CHECK_ADDR(&aIPv6Addrs[2], "2001:700:712:26:1111:2222:3333:4444", 64);
    CHECK_ADDR(&aIPv6Addrs[3], "2001:700:712:26:aaaa:bbbb:cccc:dddd", 64);
    CHECK_ADDR(&aIPv6Addrs[4], "fe80::a00:27ff:fe7b:cbfd", 64);

    /* With room for fewer it is the first ones of that order, and nothing is
       written behind them. */
    RT_ZERO(aIPv6Addrs);
    cLinkAddrs = 99;
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "enp0s3", aIPv6Addrs, 2, UINT32_MAX, &cLinkAddrs);
    RTTESTI_CHECK_MSG_RETV(cIPv6Addrs == 2 && cLinkAddrs == 0, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));
    CHECK_ADDR(&aIPv6Addrs[0], "2001:700:712:26::1", 64);
    CHECK_ADDR(&aIPv6Addrs[1], "2001:700:712:26:a00:27ff:fe7b:cbfd", 64);
    RTTESTI_CHECK(aIPv6Addrs[2].Addr.au8[0] == 0 && aIPv6Addrs[2].cPrefix == 0);
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "enp0s3", aIPv6Addrs, 1, UINT32_MAX, &cLinkAddrs);
    RTTESTI_CHECK_MSG_RETV(cIPv6Addrs == 1, ("cIPv6Addrs=%u\n", cIPv6Addrs));
    CHECK_ADDR(&aIPv6Addrs[0], "2001:700:712:26::1", 64);
    cLinkAddrs = 99;
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6Collect(g_szSample, "enp0s3", aIPv6Addrs, 0, UINT32_MAX, &cLinkAddrs) == 0);
    RTTESTI_CHECK(cLinkAddrs == 0);

    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "enp0s8", aIPv6Addrs, RT_ELEMENTS(aIPv6Addrs),
                                              UINT32_MAX, &cLinkAddrs);
    RTTESTI_CHECK_MSG_RETV(cIPv6Addrs == 2 && cLinkAddrs == 1, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));
    CHECK_ADDR(&aIPv6Addrs[0], "fd00:0:0:1::10", 64);
    CHECK_ADDR(&aIPv6Addrs[1], "fe80::1", 64);

    /* With fewer addresses of the link than there is room for: these are the
       last ones of the order, and the ones which reach further all stay. */
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "enp0s3", aIPv6Addrs, RT_ELEMENTS(aIPv6Addrs), 0, &cLinkAddrs);
    RTTESTI_CHECK_MSG_RETV(cIPv6Addrs == 4 && cLinkAddrs == 0, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));
    CHECK_ADDR(&aIPv6Addrs[3], "2001:700:712:26:aaaa:bbbb:cccc:dddd", 64);
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "enp0s3", aIPv6Addrs, RT_ELEMENTS(aIPv6Addrs), 1, &cLinkAddrs);
    RTTESTI_CHECK_MSG(cIPv6Addrs == 5 && cLinkAddrs == 1, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));

    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "links0", aIPv6Addrs, RT_ELEMENTS(aIPv6Addrs),
                                              UINT32_MAX, &cLinkAddrs);
    RTTESTI_CHECK_MSG_RETV(cIPv6Addrs == 2 && cLinkAddrs == 2, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));
    CHECK_ADDR(&aIPv6Addrs[0], "fe80::2", 64);
    CHECK_ADDR(&aIPv6Addrs[1], "fe80::3", 64);
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "links0", aIPv6Addrs, RT_ELEMENTS(aIPv6Addrs), 1, &cLinkAddrs);
    RTTESTI_CHECK_MSG_RETV(cIPv6Addrs == 1 && cLinkAddrs == 1, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));
    CHECK_ADDR(&aIPv6Addrs[0], "fe80::2", 64);
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "links0", aIPv6Addrs, RT_ELEMENTS(aIPv6Addrs), 0, &cLinkAddrs);
    RTTESTI_CHECK_MSG(cIPv6Addrs == 0 && cLinkAddrs == 0, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "links0", aIPv6Addrs, 1, UINT32_MAX, &cLinkAddrs);
    RTTESTI_CHECK_MSG(cIPv6Addrs == 1 && cLinkAddrs == 1, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));

    /* Both limits together. */
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "enp0s3", aIPv6Addrs, 5, 0, &cLinkAddrs);
    RTTESTI_CHECK_MSG(cIPv6Addrs == 4 && cLinkAddrs == 0, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));
    cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, "links0", aIPv6Addrs, 1, 0, &cLinkAddrs);
    RTTESTI_CHECK_MSG(cIPv6Addrs == 0 && cLinkAddrs == 0, ("cIPv6Addrs=%u cLinkAddrs=%u\n", cIPv6Addrs, cLinkAddrs));

    static const struct
    {
        const char *pszDev;
        const char *pszAddr;    /**< NULL if the device has no address to tell. */
        unsigned    cPrefix;
    } s_aOthers[] =
    {
        { "veth12ab34c",        "fe80::d4a1:b2ff:fec3:d4e5",    64 },
        { "sitedev0",           "fec0::1",                      64 },
        { "abcdefghijklmno",    "2001:db8::f",                 128 },
        { "abcdefghijklmnop",   "2001:db8::10",                 64 },
        { "tabdev",             "2001:700:712:26::e",           64 },
        { "trail0",             "2001:700:712:26::f",           64 },
        { "upper0",             "2001:db8::abc",                64 },
        { "lo",                 NULL,                            0 },
        { "baddev",             NULL,                            0 },
        { "cutoff",             NULL,                            0 },
        { "enp0s",              NULL,                            0 },
        { "enp0s33",            NULL,                            0 },
        { "",                   NULL,                            0 },
    };
    for (unsigned i = 0; i < RT_ELEMENTS(s_aOthers); i++)
    {
        cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(g_szSample, s_aOthers[i].pszDev, aIPv6Addrs, RT_ELEMENTS(aIPv6Addrs),
                                                  UINT32_MAX, &cLinkAddrs);
        if (cIPv6Addrs != (s_aOthers[i].pszAddr ? 1U : 0U))
            RTTestIFailed("'%s': %u addresses", s_aOthers[i].pszDev, cIPv6Addrs);
        else if (cIPv6Addrs)
            CHECK_ADDR(&aIPv6Addrs[0], s_aOthers[i].pszAddr, s_aOthers[i].cPrefix);
    }
}


static void tstNextDev(void)
{
    RTTestISub("Devices with an address of a wider scope than the link");

    /* In the order of the index of the devices, which is not the order of the
       lines, each device once; one with a name which does not fit is left
       out, and so are those with addresses of the link only. */
    static const struct
    {
        const char *pszDev;
        uint32_t    iIf;
    } s_aExpect[] =
    {
        { "enp0s3",             0x02 },
        { "enp0s8",             0x03 },
        { "trail0",             0x04 },
        { "abcdefghijklmno",    0x06 },
        { "upper0",             0x08 },
        { "tabdev",             0x0a },
        { "sitedev0",           0x1b },
    };
    uint32_t iIf = 0;
    char     szDev[16];
    for (unsigned i = 0; i < RT_ELEMENTS(s_aExpect); i++)
    {
        RTTESTI_CHECK_MSG_RETV(VGSvcVMInfoLnxIfInet6NextDev(g_szSample, &iIf, szDev, sizeof(szDev)), ("i=%u\n", i));
        RTTESTI_CHECK_MSG(!strcmp(szDev, s_aExpect[i].pszDev) && iIf == s_aExpect[i].iIf,
                          ("i=%u: '%s' with index %#x, expected '%s' with index %#x\n",
                           i, szDev, iIf, s_aExpect[i].pszDev, s_aExpect[i].iIf));
    }

    /* After the last one there is none, and nothing is returned then. */
    strcpy(szDev, "untouched");
    RTTESTI_CHECK(!VGSvcVMInfoLnxIfInet6NextDev(g_szSample, &iIf, szDev, sizeof(szDev)));
    RTTESTI_CHECK(!VGSvcVMInfoLnxIfInet6NextDev(g_szSample, &iIf, szDev, sizeof(szDev)));
    RTTESTI_CHECK(iIf == 0x1b);
    RTTESTI_CHECK(!strcmp(szDev, "untouched"));

    /* Going on after a device which is in the middle, or which is not there. */
    iIf = 0x06;
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6NextDev(g_szSample, &iIf, szDev, sizeof(szDev)));
    RTTESTI_CHECK(iIf == 0x08 && !strcmp(szDev, "upper0"));
    iIf = 0x10;
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6NextDev(g_szSample, &iIf, szDev, sizeof(szDev)));
    RTTESTI_CHECK(iIf == 0x1b && !strcmp(szDev, "sitedev0"));

    /* A buffer which is too small for a name leaves that device out. */
    char szSmall[7];
    iIf = 0;
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6NextDev(g_szSample, &iIf, szSmall, sizeof(szSmall)));
    RTTESTI_CHECK(iIf == 0x02 && !strcmp(szSmall, "enp0s3"));
    iIf = 0x04;
    RTTESTI_CHECK(VGSvcVMInfoLnxIfInet6NextDev(g_szSample, &iIf, szSmall, sizeof(szSmall)));
    RTTESTI_CHECK(iIf == 0x08 && !strcmp(szSmall, "upper0"));

    iIf = 0;
    RTTESTI_CHECK(!VGSvcVMInfoLnxIfInet6NextDev("", &iIf, szDev, sizeof(szDev)));
    RTTESTI_CHECK(iIf == 0);
}


/**
 * The file of the machine the test runs on: every line of it has to be one the
 * code understands, and every address in it is either found again for its
 * device or is one which is not told.
 */
static void tstThisMachine(void)
{
    RTTestISub("/proc/net/if_inet6 of this machine");

    RTFILE hFile;
    int rc = RTFileOpen(&hFile, "/proc/net/if_inet6", RTFILE_O_READ | RTFILE_O_OPEN | RTFILE_O_DENY_NONE);
    if (RT_FAILURE(rc))
    {
        RTTestIPrintf(RTTESTLVL_ALWAYS, "  the file cannot be opened (%Rrc): nothing to check\n", rc);
        return;
    }
    static char s_szText[_64K];
    size_t      cchText = 0;
    while (cchText < sizeof(s_szText) - 1)
    {
        size_t cbRead = 0;
        rc = RTFileRead(hFile, &s_szText[cchText], sizeof(s_szText) - 1 - cchText, &cbRead);
        if (RT_FAILURE(rc) || !cbRead)
            break;
        cchText += cbRead;
    }
    RTFileClose(hFile);
    RTTESTI_CHECK_RC_RETV(rc, VINF_SUCCESS);
    s_szText[cchText] = '\0';

    unsigned    cLines  = 0;
    unsigned    cTold   = 0;
    const char *pszLine = s_szText;
    const char *pszEnd;
    while ((pszEnd = strchr(pszLine, '\n')) != NULL)
    {
        size_t const          cchLine = (size_t)(pszEnd - pszLine);
        VBOXSERVICEVMINFOIPV6 Addr;
        char                  szDev[64];
        if (VGSvcVMInfoLnxIfInet6ParseLine(pszLine, cchLine, &Addr, szDev, sizeof(szDev)))
        {
            static VBOXSERVICEVMINFOIPV6 s_aIPv6Addrs[256];
            uint32_t       cLinkAddrs = 0;
            uint32_t const cIPv6Addrs = VGSvcVMInfoLnxIfInet6Collect(s_szText, szDev, s_aIPv6Addrs, RT_ELEMENTS(s_aIPv6Addrs),
                                                                     UINT32_MAX, &cLinkAddrs);
            bool fFound = false;
            for (uint32_t i = 0; i < cIPv6Addrs && !fFound; i++)
                fFound = memcmp(&s_aIPv6Addrs[i].Addr, &Addr.Addr, sizeof(Addr.Addr)) == 0;
            bool const fToTell = !(Addr.fFlags & (0x08 | 0x40))
                              && (Addr.uScope == 0x00 || Addr.uScope == 0x20 || Addr.uScope == 0x40);
            if (fFound != fToTell && cIPv6Addrs < RT_ELEMENTS(s_aIPv6Addrs))
                RTTestIFailed("found %d, to tell %d: '%.*s'", fFound, fToTell, (int)cchLine, pszLine);
            cTold += fFound;
            /* The addresses of the machine are not for every log: they are
               shown only when the level of the output is raised. */
            RTTestIPrintf(RTTESTLVL_DEBUG, "  %RTnaipv6/%u, scope %#x, flags %#x, device %s (index %#x)%s\n",
                          &Addr.Addr, Addr.cPrefix, Addr.uScope, Addr.fFlags, szDev, Addr.iIf, fFound ? "" : " (not told)");
        }
        else
            RTTestIFailed("a line which is not understood: '%.*s'", (int)cchLine, pszLine);
        cLines++;
        pszLine = pszEnd + 1;
    }
    RTTESTI_CHECK_MSG(*pszLine == '\0' || cchText >= sizeof(s_szText) - 1, ("the text does not end with the end of a line\n"));
    RTTestIPrintf(RTTESTLVL_ALWAYS, "  %u lines, %u addresses to tell\n", cLines, cTold);
}


int main()
{
    RTTEST      hTest;
    RTEXITCODE  rcExit = RTTestInitAndCreate("tstVMInfoIfInet6", &hTest);
    if (rcExit != RTEXITCODE_SUCCESS)
        return rcExit;
    RTTestBanner(hTest);

    tstParseLine();
    tstCollect();
    tstNextDev();
    tstThisMachine();

    return RTTestSummaryAndDestroy(hTest);
}
