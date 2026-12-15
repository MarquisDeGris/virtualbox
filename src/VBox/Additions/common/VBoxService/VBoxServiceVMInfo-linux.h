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

#ifndef GA_INCLUDED_SRC_common_VBoxService_VBoxServiceVMInfo_linux_h
#define GA_INCLUDED_SRC_common_VBoxService_VBoxServiceVMInfo_linux_h
#ifndef RT_WITHOUT_PRAGMA_ONCE
# pragma once
#endif

#include <iprt/types.h>
#include <iprt/net.h>

RT_C_DECLS_BEGIN

/**
 * An IPv6 address of a network device of the guest, as the kernel tells it in
 * /proc/net/if_inet6.
 */
typedef struct VBOXSERVICEVMINFOIPV6
{
    /** The address. */
    RTNETADDRIPV6   Addr;
    /** The index the kernel has for the device. */
    uint32_t        iIf;
    /** The length of the prefix in bits. */
    uint8_t         cPrefix;
    /** The scope of the address as the kernel has it, zero for an address
     * which reaches everywhere. */
    uint8_t         uScope;
    /** The low eight flags of the address (the IFA_F_XXX of the kernel). */
    uint8_t         fFlags;
} VBOXSERVICEVMINFOIPV6;
/** Pointer to an IPv6 address of a network device of the guest. */
typedef VBOXSERVICEVMINFOIPV6 *PVBOXSERVICEVMINFOIPV6;

/** The most IPv6 addresses which are told of one network device. */
#define VGSVC_VMINFO_IPV6_MAX_ADDRS     8

extern bool     VGSvcVMInfoLnxIfInet6ParseLine(const char *pchLine, size_t cchLine, PVBOXSERVICEVMINFOIPV6 pAddr,
                                               char *pszDev, size_t cbDev);
extern uint32_t VGSvcVMInfoLnxIfInet6Collect(const char *pszText, const char *pszDev,
                                             PVBOXSERVICEVMINFOIPV6 paIPv6Addrs, uint32_t cMaxAddrs,
                                             uint32_t cMaxLinkAddrs, uint32_t *pcLinkAddrs);
extern bool     VGSvcVMInfoLnxIfInet6NextDev(const char *pszText, uint32_t *piIf, char *pszDev, size_t cbDev);

RT_C_DECLS_END

#endif /* !GA_INCLUDED_SRC_common_VBoxService_VBoxServiceVMInfo_linux_h */
