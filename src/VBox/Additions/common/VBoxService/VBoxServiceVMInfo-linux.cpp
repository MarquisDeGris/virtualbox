/* $Id$ */
/** @file
 * VBoxService - Virtual Machine Information for the Host, Linux specifics.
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

/** @page pg_vgsvc_vminfo_lnx_ipv6  VBoxService - The IPv6 addresses of a Linux guest
 *
 * The kernel tells the IPv6 addresses of all network devices in the file
 * /proc/net/if_inet6, one address a line:
 *
 * @verbatim
fe800000000000000a0027fffe7bcbfd 02 40 20 80   enp0s3
   @endverbatim
 *
 * These are the address as 32 hexadecimal digits, the index of the device, the
 * length of the prefix, the scope of the address, its flags (the low eight of
 * them), all four hexadecimal, and the name of the device.
 *
 * What is in this file does not ask the kernel or the host for anything: it
 * takes the text of that file apart, so that it can be tried without a guest
 * (see testcase/tstVMInfoIfInet6.cpp).  vgsvcVMInfoWriteNetwork() makes the
 * properties of it.
 *
 *
 * @section sec_vgsvc_vminfo_lnx_ipv6_props     The properties
 *
 * Below the entry of a network device, "/VirtualBox/GuestInfo/Net/\<n\>":
 *      - "V6/Count": how many addresses follow.  It is not there for a device
 *        without an address to tell.
 *      - "V6/\<m\>/IP": the address, in the form of RFC 5952.
 *      - "V6/\<m\>/Prefix": the length of its prefix in bits.
 *
 * A device has an entry for each IPv4 address it has.  Its IPv6 addresses are
 * with the first of these entries only.  An address the kernel still checks
 * for a second owner on the link, or has found one for, is not told, and none
 * of the loopback device is.
 *
 * A device without an IPv4 address had no entry before there were these
 * properties.  It gets one, with "MAC", "Status", "Name" and the properties
 * above, if it has an address of a wider scope than its link.  These entries
 * come after all the others, in the order of the index of the device, so that
 * neither they nor the others change their number when the kernel tells its
 * addresses in another order, which it can do after each start.
 *
 *
 * @section sec_vgsvc_vminfo_lnx_ipv6_limits    The limits
 *
 * The host keeps a limited number of properties for a VM
 * (GUEST_PROP_MAX_PROPS, 256), for all who set properties together, and a
 * property which is one too many is refused.  A guest can have very many
 * network devices and addresses, with one device for each container for
 * example.  So what is told is limited:
 *      - VGSVC_VMINFO_IPV6_MAX_ADDRS (8) addresses of a device,
 *      - VGSVC_VMINFO_LNX_MAX_IPV6_TOTAL (16) addresses of all devices
 *        together, in the order of the entries,
 *      - VGSVC_VMINFO_LNX_MAX_IPV6_LINK (8) of these being addresses of the
 *        link only, so that those of the first devices do not take all the
 *        room from the addresses of later devices which reach further,
 *      - VGSVC_VMINFO_LNX_MAX_IPV6_ONLY (8) entries for devices without an IPv4
 *        address, and none for a device which has addresses of its link only,
 *      - VGSVC_VMINFO_LNX_MAX_DEVS (64) devices which are looked at for their
 *        IPv6 addresses at all,
 *      - VGSVC_VMINFO_LNX_IF_INET6_MAX (64K) of the file, which is more than a
 *        thousand addresses.
 *
 * With these the addresses take 48 properties at most (two for each address
 * and one for each device which has one) and the entries for devices without
 * an IPv4 address 24 more.  A guest with one network device and three
 * addresses takes seven.
 */


/*********************************************************************************************************************************
*   Header Files                                                                                                                 *
*********************************************************************************************************************************/
#include <iprt/string.h>
#include "VBoxServiceVMInfo-linux.h"


/*********************************************************************************************************************************
*   Defined Constants And Macros                                                                                                 *
*********************************************************************************************************************************/
/** @name The scope of an address in /proc/net/if_inet6 (the IPV6_ADDR_XXX of the kernel).
 * @{ */
#define VGSVC_IF_INET6_SCOPE_GLOBAL     0x00
#define VGSVC_IF_INET6_SCOPE_LINK       0x20
#define VGSVC_IF_INET6_SCOPE_SITE       0x40
/** @} */

/** @name The flags of an address in /proc/net/if_inet6 (the IFA_F_XXX of the kernel).
 * @{ */
#define VGSVC_IF_INET6_F_TEMPORARY      0x01
#define VGSVC_IF_INET6_F_DADFAILED      0x08
#define VGSVC_IF_INET6_F_DEPRECATED     0x20
#define VGSVC_IF_INET6_F_TENTATIVE      0x40
/** @} */

/** The rank of the first address which is of the link only, see
 *  vgsvcVMInfoLnxIfInet6Rank(). */
#define VGSVC_IF_INET6_RANK_LINK        8


/**
 * The value of a hexadecimal digit.
 *
 * @returns The value, -1 if the character is no such digit.
 * @param   ch      The character.
 */
DECLINLINE(int) vgsvcVMInfoLnxHexDigit(char ch)
{
    if (ch >= '0' && ch <= '9')
        return ch - '0';
    if (ch >= 'a' && ch <= 'f')
        return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F')
        return ch - 'A' + 10;
    return -1;
}


/**
 * Skips the blanks between two parts of a line.
 *
 * @returns Where the next part begins.
 * @param   pchLine     The line.
 * @param   cchLine     Its length.
 * @param   off         Where to begin.
 */
DECLINLINE(size_t) vgsvcVMInfoLnxSkipBlanks(const char *pchLine, size_t cchLine, size_t off)
{
    while (off < cchLine && (pchLine[off] == ' ' || pchLine[off] == '\t'))
        off++;
    return off;
}


/**
 * Takes one line of /proc/net/if_inet6 apart.
 *
 * @returns true if the line is as @ref pg_vgsvc_vminfo_lnx_ipv6 tells, false
 *          if not, and then nothing is returned in @a pAddr and @a pszDev.
 * @param   pchLine     The line, without its end.
 * @param   cchLine     The length of the line.
 * @param   pAddr       Where to return the address.
 * @param   pszDev      Where to return the name of the device.
 * @param   cbDev       The size of that buffer.  A line with a name which
 *                      does not fit is not taken.
 */
bool VGSvcVMInfoLnxIfInet6ParseLine(const char *pchLine, size_t cchLine, PVBOXSERVICEVMINFOIPV6 pAddr,
                                    char *pszDev, size_t cbDev)
{
    /*
     * The address: 32 digits.
     */
    VBOXSERVICEVMINFOIPV6 Addr;
    if (cchLine < sizeof(Addr.Addr) * 2)
        return false;
    for (unsigned i = 0; i < sizeof(Addr.Addr); i++)
    {
        int const iHigh = vgsvcVMInfoLnxHexDigit(pchLine[i * 2]);
        int const iLow  = vgsvcVMInfoLnxHexDigit(pchLine[i * 2 + 1]);
        if (iHigh < 0 || iLow < 0)
            return false;
        Addr.Addr.au8[i] = (uint8_t)((iHigh << 4) | iLow);
    }
    size_t off = sizeof(Addr.Addr) * 2;

    /*
     * The index of the device, the length of the prefix, the scope and the
     * flags, each after at least one blank.
     */
    uint32_t au32Values[4];
    for (unsigned i = 0; i < RT_ELEMENTS(au32Values); i++)
    {
        size_t const offValue = vgsvcVMInfoLnxSkipBlanks(pchLine, cchLine, off);
        if (offValue == off)
            return false;
        off = offValue;

        uint32_t u32Value = 0;
        int      iDigit;
        while (off < cchLine && (iDigit = vgsvcVMInfoLnxHexDigit(pchLine[off])) >= 0)
        {
            if (off - offValue >= 8)
                return false;
            u32Value = (u32Value << 4) | (uint32_t)iDigit;
            off++;
        }
        if (off == offValue)
            return false;
        au32Values[i] = u32Value;
    }
    if (   au32Values[1] > 128
        || au32Values[2] > UINT8_MAX
        || au32Values[3] > UINT8_MAX)
        return false;
    Addr.iIf     = au32Values[0];
    Addr.cPrefix = (uint8_t)au32Values[1];
    Addr.uScope  = (uint8_t)au32Values[2];
    Addr.fFlags  = (uint8_t)au32Values[3];

    /*
     * The name of the device, and nothing but blanks after it.
     */
    size_t const offName = vgsvcVMInfoLnxSkipBlanks(pchLine, cchLine, off);
    if (offName == off)
        return false;
    off = offName;
    while (off < cchLine && pchLine[off] != ' ' && pchLine[off] != '\t')
        off++;
    size_t const cchName = off - offName;
    if (   !cchName
        || cchName >= cbDev
        || vgsvcVMInfoLnxSkipBlanks(pchLine, cchLine, off) != cchLine)
        return false;

    memcpy(pszDev, &pchLine[offName], cchName);
    pszDev[cchName] = '\0';
    *pAddr = Addr;
    return true;
}


/**
 * How far down the list of its device an address goes.
 *
 * The addresses of a device are told in this order: those which reach
 * everywhere, those of the site, those of the link.  Among these an address
 * which is not to be used for new connections any more comes last, and one
 * which is only for a time after one which stays.
 *
 * @returns The rank, the lower the earlier; UINT32_MAX for an address which
 *          is not told at all.
 * @param   pAddr       The address.
 */
static uint32_t vgsvcVMInfoLnxIfInet6Rank(VBOXSERVICEVMINFOIPV6 const *pAddr)
{
    /* An address the kernel is not sure of yet, or has found a second time on
       the link, is none to tell. */
    if (pAddr->fFlags & (VGSVC_IF_INET6_F_TENTATIVE | VGSVC_IF_INET6_F_DADFAILED))
        return UINT32_MAX;

    uint32_t uRank;
    switch (pAddr->uScope)
    {
        case VGSVC_IF_INET6_SCOPE_GLOBAL:   uRank = 0; break;
        case VGSVC_IF_INET6_SCOPE_SITE:     uRank = 4; break;
        case VGSVC_IF_INET6_SCOPE_LINK:     uRank = VGSVC_IF_INET6_RANK_LINK; break;
        default: /* The machine itself (the loopback device), and what is no scope. */
            return UINT32_MAX;
    }
    if (pAddr->fFlags & VGSVC_IF_INET6_F_DEPRECATED)
        uRank += 2;
    if (pAddr->fFlags & VGSVC_IF_INET6_F_TEMPORARY)
        uRank += 1;
    return uRank;
}


/**
 * Gets the next line of the text.
 *
 * @returns The line, NULL at the end of the text.  A last line which does not
 *          end is not returned: the text may have been cut off within it.
 * @param   pszText     The text.
 * @param   poffText    Where the line begins; moved to the next line.
 * @param   pcchLine    Where to return the length of the line, without its
 *                      end.
 */
static const char *vgsvcVMInfoLnxNextLine(const char *pszText, size_t *poffText, size_t *pcchLine)
{
    const char * const pszLine = &pszText[*poffText];
    const char * const pszEnd  = strchr(pszLine, '\n');
    if (!pszEnd)
        return NULL;
    *pcchLine  = (size_t)(pszEnd - pszLine);
    *poffText += *pcchLine + 1;
    return pszLine;
}


/**
 * Collects the IPv6 addresses of one device which are to be told, in the
 * order in which they are told (see vgsvcVMInfoLnxIfInet6Rank()); among
 * addresses of one rank the lower one comes first, so that the order does not
 * depend on the order of the lines.
 *
 * @returns The number of addresses returned.  When the device has more than
 *          @a cMaxAddrs, the first ones of that order are returned.
 * @param   pszText         The content of /proc/net/if_inet6.
 * @param   pszDev          The name of the device.
 * @param   paIPv6Addrs     Where to return the addresses.
 * @param   cMaxAddrs       How many addresses fit in there.
 * @param   cMaxLinkAddrs   How many of the addresses returned may be ones of
 *                          the link.  These are the last ones of the order,
 *                          and those of them which are too many are left out.
 * @param   pcLinkAddrs     Where to return how many of the addresses returned
 *                          are ones of the link.
 */
uint32_t VGSvcVMInfoLnxIfInet6Collect(const char *pszText, const char *pszDev,
                                      PVBOXSERVICEVMINFOIPV6 paIPv6Addrs, uint32_t cMaxAddrs,
                                      uint32_t cMaxLinkAddrs, uint32_t *pcLinkAddrs)
{
    uint32_t    cAddrs  = 0;
    size_t      offText = 0;
    size_t      cchLine;
    const char *pszLine;
    while ((pszLine = vgsvcVMInfoLnxNextLine(pszText, &offText, &cchLine)) != NULL)
    {
        VBOXSERVICEVMINFOIPV6 Addr;
        char                  szDev[64];
        if (   !VGSvcVMInfoLnxIfInet6ParseLine(pszLine, cchLine, &Addr, szDev, sizeof(szDev))
            || strcmp(szDev, pszDev) != 0)
            continue;
        uint32_t const uRank = vgsvcVMInfoLnxIfInet6Rank(&Addr);
        if (uRank == UINT32_MAX)
            continue;

        /* Its place among those which are there. */
        uint32_t iAt = 0;
        while (iAt < cAddrs)
        {
            uint32_t const uRankAt = vgsvcVMInfoLnxIfInet6Rank(&paIPv6Addrs[iAt]);
            if (   uRank < uRankAt
                || (   uRank == uRankAt
                    && memcmp(&Addr.Addr, &paIPv6Addrs[iAt].Addr, sizeof(Addr.Addr)) < 0))
                break;
            iAt++;
        }
        if (iAt >= cMaxAddrs)
            continue;

        /* The ones after it move down by one, and the last one out if there
           is no room for it. */
        if (cAddrs < cMaxAddrs)
            cAddrs++;
        for (uint32_t i = cAddrs - 1; i > iAt; i--)
            paIPv6Addrs[i] = paIPv6Addrs[i - 1];
        paIPv6Addrs[iAt] = Addr;
    }

    /* The addresses of the link are at the end.  Of these there may be fewer
       than there is room for. */
    uint32_t cLinkAddrs = 0;
    while (   cLinkAddrs < cAddrs
           && vgsvcVMInfoLnxIfInet6Rank(&paIPv6Addrs[cAddrs - 1 - cLinkAddrs]) >= VGSVC_IF_INET6_RANK_LINK)
        cLinkAddrs++;
    if (cLinkAddrs > cMaxLinkAddrs)
    {
        cAddrs    -= cLinkAddrs - cMaxLinkAddrs;
        cLinkAddrs = cMaxLinkAddrs;
    }
    *pcLinkAddrs = cLinkAddrs;
    return cAddrs;
}


/**
 * Gets the next device which has an IPv6 address of a wider scope than its
 * link, in the order of the index the kernel has for the devices.
 *
 * The order of the lines is of no use for this: the kernel tells the addresses
 * in the order of a table it keeps them in, which can be another one after
 * each start of the guest.
 *
 * @returns true if there is one, false if there is none after the last one.
 * @param   pszText     The content of /proc/net/if_inet6.
 * @param   piIf        The index of the device returned last, zero to get the
 *                      first one (the kernel has no device with that index).
 *                      The index of the device which is returned is put there;
 *                      it is left as it is when false is returned.
 * @param   pszDev      Where to return the name of the device.  It is left as
 *                      it is when false is returned.
 * @param   cbDev       The size of that buffer.  Devices with a name which
 *                      does not fit are left out.
 */
bool VGSvcVMInfoLnxIfInet6NextDev(const char *pszText, uint32_t *piIf, char *pszDev, size_t cbDev)
{
    uint32_t const  iIfLast = *piIf;
    uint32_t        iIfBest = UINT32_MAX;
    bool            fFound  = false;
    char            szBest[64];
    size_t          offText = 0;
    size_t          cchLine;
    const char     *pszLine;
    szBest[0] = '\0';
    while ((pszLine = vgsvcVMInfoLnxNextLine(pszText, &offText, &cchLine)) != NULL)
    {
        VBOXSERVICEVMINFOIPV6 Addr;
        char                  szDev[64];
        if (   VGSvcVMInfoLnxIfInet6ParseLine(pszLine, cchLine, &Addr, szDev, RT_MIN(sizeof(szDev), cbDev))
            && vgsvcVMInfoLnxIfInet6Rank(&Addr) < VGSVC_IF_INET6_RANK_LINK
            && Addr.iIf > iIfLast
            && (!fFound || Addr.iIf < iIfBest))
        {
            iIfBest = Addr.iIf;
            memcpy(szBest, szDev, strlen(szDev) + 1);
            fFound  = true;
        }
    }
    if (fFound)
    {
        *piIf = iIfBest;
        memcpy(pszDev, szBest, strlen(szBest) + 1);
    }
    return fFound;
}
