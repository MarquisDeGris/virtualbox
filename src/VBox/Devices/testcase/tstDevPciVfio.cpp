/* $Id$ */
/** @file
 * tstDevPciVfio - Testcase for the VFIO PCI passthrough device.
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

/** @page pg_tst_devpcivfio     tstDevPciVfio - Testcase for the VFIO PCI passthrough device
 *
 * Runs the real passthrough device (DevPciVfio.cpp) behind the real ICH9 PCI
 * bus (DevPciIch9.cpp) against a PCI device model served by a fake VFIO and
 * IOMMUFD kernel interface.  No hardware, no kernel support and no privileges
 * are required.
 *
 * See @ref pg_tst_devpcivfio_krnl and @ref pg_tst_devpcivfio_pdm for the two
 * halves of the environment.
 */


/*********************************************************************************************************************************
*   Header Files                                                                                                                 *
*********************************************************************************************************************************/
#include "../Bus/DevPciInternal.h" /* First, it has to get at the internals of the PCI devices. */
#include <VBox/msi.h>
#include <VBox/pci.h>
#include <VBox/vmm/pdmdev.h>
#include <VBox/vmm/vmapi.h>
#include <VBox/err.h>
#include <iprt/asm.h>
#include <iprt/assert.h>
#include <iprt/env.h>
#include <iprt/mem.h>
#include <iprt/rand.h>
#include <iprt/string.h>
#include <iprt/test.h>
#include <iprt/thread.h>
#include <iprt/time.h>

#include <errno.h>

#include "VBoxDD.h"
#include "../Bus/DevPciVfio.h"
#include "tstDevPciVfio.h"


/*********************************************************************************************************************************
*   Defined Constants And Macros                                                                                                 *
*********************************************************************************************************************************/
/** Amount of guest RAM. */
#define TST_RAM_SIZE            _4M
/** The PCI device number the passthrough device is plugged into on bus 0. */
#define TST_PCI_DEV_NO          5
/** The device and function number of function 0 of the passthrough device. */
#define TST_PCI_DEVFN           (TST_PCI_DEV_NO << 3)
/** Vendor ID of the device model. */
#define TST_VENDOR_ID           UINT16_C(0x1234)
/** Device ID of the device model. */
#define TST_DEVICE_ID           UINT16_C(0x5678)
/** Size of BAR0 of the default device model. */
#define TST_BAR0_SIZE           _64K
/** Where the tests map BAR0. */
#define TST_BAR0_ADDR           UINT32_C(0xf0000000)
/** Size of the I/O port BAR of device models which have one. */
#define TST_IOBAR_SIZE          0x100
/** The first I/O port the tests assign to an I/O port BAR. */
#define TST_IOBAR_PORT          UINT16_C(0xd000)
/** Config space offset of the MSI capability of the default device model. */
#define TST_MSI_CAP_OFF         0x50
/** Config space offset of the PCI Express capability of the default device model. */
#define TST_EXP_CAP_OFF         0x70
/** Config space offset of the MSI-X capability of the device models which have one. */
#define TST_MSIX_CAP_OFF        0xb0
/** Where the tests map the BAR holding the MSI-X table. */
#define TST_MSIX_BAR_ADDR       UINT32_C(0xf1000000)
/** The node of the first function of the device model. */
#define TST_VFIO_NODE           "/dev/vfio/devices/vfio0"


/**
 * Stores a 16-bit value in the config space of a device model.
 *
 * @param   pModel              The device model.
 * @param   offReg              The register offset.
 * @param   u16Value            The value.
 */
static void tstModelSetU16(PTSTVFIODEVCFG pModel, uint32_t offReg, uint16_t u16Value)
{
    pModel->abCfg[offReg]     = RT_LO_U8(u16Value);
    pModel->abCfg[offReg + 1] = RT_HI_U8(u16Value);
}


/**
 * Initializes a device model with the standard header.
 *
 * @param   pModel              The device model.
 * @param   pszNode             The VFIO device node.
 * @param   bClassBase          The base class.
 * @param   bClassSub           The sub class.
 */
static void tstModelInit(PTSTVFIODEVCFG pModel, const char *pszNode, uint8_t bClassBase, uint8_t bClassSub)
{
    RT_ZERO(*pModel);
    RTStrCopy(pModel->szNode, sizeof(pModel->szNode), pszNode);
    pModel->cbCfg = 256;
    tstModelSetU16(pModel, VBOX_PCI_VENDOR_ID, TST_VENDOR_ID);
    tstModelSetU16(pModel, VBOX_PCI_DEVICE_ID, TST_DEVICE_ID);
    tstModelSetU16(pModel, VBOX_PCI_SUBSYSTEM_VENDOR_ID, TST_VENDOR_ID);
    tstModelSetU16(pModel, VBOX_PCI_SUBSYSTEM_ID, 0x0001);
    pModel->abCfg[VBOX_PCI_REVISION_ID]   = 0x01;
    pModel->abCfg[VBOX_PCI_CLASS_SUB]     = bClassSub;
    pModel->abCfg[VBOX_PCI_CLASS_BASE]    = bClassBase;
    pModel->abCfg[VBOX_PCI_INTERRUPT_PIN] = 0x01;
    pModel->acIrqs[VFIO_PCI_ERR_IRQ_INDEX] = 1;
    pModel->acIrqs[VFIO_PCI_REQ_IRQ_INDEX] = 1;
}


/**
 * Adds a BAR to a device model.
 *
 * @param   pModel              The device model.
 * @param   iBar                The BAR number.
 * @param   cbBar               The size of the BAR.
 * @param   fType               PCI_ADDRESS_SPACE_XXX; this is what the low bits of the BAR register read as.
 */
static void tstModelSetBar(PTSTVFIODEVCFG pModel, uint32_t iBar, uint64_t cbBar, uint32_t fType)
{
    pModel->aRegions[iBar].cb     = cbBar;
    pModel->aRegions[iBar].fFlags = VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE;
    if (!(fType & PCI_ADDRESS_SPACE_IO))
        pModel->aRegions[iBar].fFlags |= VFIO_REGION_INFO_FLAG_MMAP;

    /*
     * The address the host has given it, which is what a device has in the
     * register when it gets opened.  An address of 4 GiB and more for a 64-bit
     * BAR, which leaves nothing in the register itself; the upper half is an
     * even number, so the register it is in is not taken for one of I/O ports
     * by who looks at the lowest bit only.
     */
    uint32_t u32Bar = fType;
    if (fType & PCI_ADDRESS_SPACE_IO)
        u32Bar |= UINT32_C(0xd000) + iBar * UINT32_C(0x100);
    else if ((fType & (RT_BIT_32(2) | RT_BIT_32(1))) == PCI_ADDRESS_SPACE_BAR64)
        pModel->abCfg[VBOX_PCI_BASE_ADDRESS_0 + (iBar + 1) * 4] = (uint8_t)(0x40 + iBar * 2);
    else
        u32Bar |= UINT32_C(0xe0000000) + iBar * UINT32_C(0x02000000);
    for (uint32_t i = 0; i < 4; i++)
        pModel->abCfg[VBOX_PCI_BASE_ADDRESS_0 + iBar * 4 + i] = (uint8_t)(u32Bar >> (i * 8));
}


/**
 * Takes the addresses out of the BAR registers of a device model, which is how
 * a reset of its bus leaves a device nothing sets up again.  What tells the
 * kind of a register stays.
 *
 * @param   pModel              The device model.
 */
static void tstModelLoseAddresses(PTSTVFIODEVCFG pModel)
{
    for (uint32_t iBar = 0; iBar < 6; iBar++)
    {
        uint32_t const off = VBOX_PCI_BASE_ADDRESS_0 + iBar * 4;
        if (!pModel->aRegions[iBar].cb)
            pModel->abCfg[off] = 0; /* No BAR, or the upper half of an address. */
        else
            pModel->abCfg[off] &= (pModel->abCfg[off] & PCI_ADDRESS_SPACE_IO) ? 0x3 : 0xf;
        pModel->abCfg[off + 1] = 0;
        pModel->abCfg[off + 2] = 0;
        pModel->abCfg[off + 3] = 0;
    }
}


/**
 * Appends a capability to the capability list of a device model.
 *
 * @param   pModel              The device model.
 * @param   offCap              Where to place the capability.
 * @param   bCapId              The capability ID.
 * @param   pvBody              What follows the ID and the next pointer.
 * @param   cbBody              Size of the body.
 */
static void tstModelAddCap(PTSTVFIODEVCFG pModel, uint8_t offCap, uint8_t bCapId, const void *pvBody, size_t cbBody)
{
    AssertRelease(offCap >= 0x40 && offCap + 2 + cbBody <= 256);

    uint8_t *pbLink = &pModel->abCfg[VBOX_PCI_CAPABILITY_LIST];
    while (*pbLink)
        pbLink = &pModel->abCfg[*pbLink + 1];
    *pbLink = offCap;

    pModel->abCfg[offCap]     = bCapId;
    pModel->abCfg[offCap + 1] = 0;
    memcpy(&pModel->abCfg[offCap + 2], pvBody, cbBody);
    pModel->abCfg[VBOX_PCI_STATUS] |= VBOX_PCI_STATUS_CAP_LIST;
}


/**
 * Stores a 32-bit value in the config space of a device model.
 *
 * @param   pModel              The device model.
 * @param   offReg              The register offset.
 * @param   u32Value            The value.
 */
static void tstModelSetU32(PTSTVFIODEVCFG pModel, uint32_t offReg, uint32_t u32Value)
{
    pModel->abCfg[offReg]     = RT_BYTE1(u32Value);
    pModel->abCfg[offReg + 1] = RT_BYTE2(u32Value);
    pModel->abCfg[offReg + 2] = RT_BYTE3(u32Value);
    pModel->abCfg[offReg + 3] = RT_BYTE4(u32Value);
}


/**
 * Adds an MSI capability.
 *
 * @param   pModel              The device model.
 * @param   offCap              Where to place the capability.
 * @param   cVectorsLog2        Number of vectors the device supports as a power of two.
 * @param   f64Bit              Whether the capability has a 64-bit message address.
 * @param   fMaskable           Whether the capability has per-vector masking.
 */
static void tstModelAddMsiCap(PTSTVFIODEVCFG pModel, uint8_t offCap, uint8_t cVectorsLog2, bool f64Bit, bool fMaskable)
{
    uint8_t abBody[22];
    RT_ZERO(abBody);
    uint16_t const fMsgCtrl = (uint16_t)(  (f64Bit    ? VBOX_PCI_MSI_FLAGS_64BIT   : 0)
                                         | (fMaskable ? VBOX_PCI_MSI_FLAGS_MASKBIT : 0)
                                         | (cVectorsLog2 << 1));
    abBody[0] = RT_LO_U8(fMsgCtrl);
    abBody[1] = RT_HI_U8(fMsgCtrl);
    size_t const cbBody = 2 /* control */ + 4 /* address */ + (f64Bit ? 4 : 0) + 2 /* data */
                        + (fMaskable ? 2 /* reserved */ + 4 /* mask */ + 4 /* pending */ : 0);
    tstModelAddCap(pModel, offCap, VBOX_PCI_CAP_ID_MSI, abBody, cbBody);
    pModel->acIrqs[VFIO_PCI_MSI_IRQ_INDEX] = RT_BIT_32(cVectorsLog2);
}


/**
 * Adds an MSI-X capability and marks the BAR holding the table as such.
 *
 * @param   pModel              The device model.
 * @param   offCap              Where to place the capability.
 * @param   cVectors            The table size.
 * @param   iBar                The BAR holding both the table and the pending bit array.
 * @param   offTable            Offset of the table in the BAR.
 * @param   offPba              Offset of the pending bit array in the BAR.
 */
static void tstModelAddMsixCap(PTSTVFIODEVCFG pModel, uint8_t offCap, uint16_t cVectors, uint8_t iBar,
                               uint32_t offTable, uint32_t offPba)
{
    uint16_t const fMsgCtrl = (uint16_t)(cVectors - 1);
    uint32_t const u32Table = offTable | iBar;
    uint32_t const u32Pba   = offPba   | iBar;
    uint8_t const  abBody[10] =
    {
        RT_LO_U8(fMsgCtrl), RT_HI_U8(fMsgCtrl),
        RT_BYTE1(u32Table), RT_BYTE2(u32Table), RT_BYTE3(u32Table), RT_BYTE4(u32Table),
        RT_BYTE1(u32Pba),   RT_BYTE2(u32Pba),   RT_BYTE3(u32Pba),   RT_BYTE4(u32Pba)
    };
    tstModelAddCap(pModel, offCap, VBOX_PCI_CAP_ID_MSIX, abBody, sizeof(abBody));
    pModel->acIrqs[VFIO_PCI_MSIX_IRQ_INDEX] = cVectors;
    pModel->aRegions[iBar].fMsixMappable    = true;
}


/**
 * Adds a version 2 PCI Express capability for an endpoint.
 *
 * @param   pModel              The device model.
 * @param   offCap              Where to place the capability.
 */
static void tstModelAddExpCap(PTSTVFIODEVCFG pModel, uint8_t offCap)
{
    uint8_t abBody[58];
    RT_ZERO(abBody);
    abBody[0] = 0x02; /* Capability version 2, PCI Express endpoint. */
    tstModelAddCap(pModel, offCap, VBOX_PCI_CAP_ID_EXP, abBody, sizeof(abBody));
}


/**
 * Initializes the default device model: a network controller like single
 * function device with one 32-bit memory BAR, INTx, MSI with four vectors and
 * a PCI Express capability.
 *
 * @param   pModel              The device model.
 */
static void tstModelInitDefault(PTSTVFIODEVCFG pModel)
{
    tstModelInit(pModel, TST_VFIO_NODE, VBOX_PCI_CLASS_NETWORK, 0x00 /* Ethernet */);
    tstModelSetBar(pModel, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    pModel->acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
    tstModelAddMsiCap(pModel, TST_MSI_CAP_OFF, 2 /*cVectorsLog2*/, true /*f64Bit*/, true /*fMaskable*/);
    tstModelAddExpCap(pModel, TST_EXP_CAP_OFF);
}


/**
 * Initializes a storage controller like device model without INTx and MSI,
 * with an MSI-X table and pending bit array in BAR2, which holds nothing else.
 *
 * @param   pModel              The device model.
 * @param   cVectors            The MSI-X table size.
 */
static void tstModelInitMsixDedicatedBar(PTSTVFIODEVCFG pModel, uint16_t cVectors)
{
    tstModelInit(pModel, TST_VFIO_NODE, 0x01 /* mass storage */, 0x08 /* non-volatile memory */);
    tstModelSetBar(pModel, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    tstModelSetBar(pModel, 2, _8K, PCI_ADDRESS_SPACE_MEM);
    tstModelAddExpCap(pModel, TST_EXP_CAP_OFF);
    tstModelAddMsixCap(pModel, TST_MSIX_CAP_OFF, cVectors, 2 /*iBar*/, 0 /*offTable*/, _4K /*offPba*/);
}


/** The main execution engine of the VMs set up by tstFixtureSetup(). */
static uint8_t  g_bTstExecEngine      = VM_EXEC_ENGINE_NATIVE_API;
/** Number of requests for mapping guest memory tstFixtureSetup() lets pass
 * before it makes one fail, UINT32_MAX for not making any fail. */
static uint32_t g_cTstFailIoasMapSkip = UINT32_MAX;
/** Whether tstFixtureSetup() and tstPortFixtureSetupEx() configure function 0 to expose the legacy VGA ranges. */
static bool     g_fTstExposeVga       = false;
/** Whether tstFixtureSetup() configures function 0 to trap all memory BAR accesses. */
static bool     g_fTstInterceptMmio   = false;
/** Whether tstFixtureSetup() configures function 0 not to be looked at for addresses in its BAR registers. */
static bool     g_fTstSkipHostAddressCheck = false;
/** How long tstFixtureSetup() and tstPortFixtureSetupEx() configure the passthrough
 * device to hold on to a device after an error the host reported of it (ErrorHoldMs),
 * in milliseconds.  It is 0 for most tests, which has the device let go of at once,
 * and UINT32_MAX for configuring nothing, which leaves it at the default. */
static uint32_t g_cMsTstErrorHold     = 0;
/** How long they configure it to hold on to a device which doesn't answer at most
 * (ErrorHoldMaxMs), in milliseconds; 0 for leaving it at the default. */
static uint32_t g_cMsTstErrorHoldMax  = 0;
/** The host address tstFixtureSetup() configures for function 0 instead of the
 * device node, NULL for configuring the device node. */
static const char *g_pszTstHostAddressFun0 = NULL;
/** Whether tstFixtureSetup() sets things up for the legacy interface: the fake
 * kernel has a container and a group only, and the device is told about the group. */
static bool     g_fTstLegacy          = false;
/** What tstFixtureSetup() and tstPortFixtureSetupEx() have the fake kernel tell of
 * the parameter allow_unsafe_interrupts of its module vfio_iommu_type1: -1 for no
 * such file, 0 for off, 1 for on, and more, see tstVfioKrnlSetUnsafeInterrupts(). */
static int      g_iTstUnsafeIrqsType1 = 0;
/** The same of its module iommufd. */
static int      g_iTstUnsafeIrqsIommufd = 0;
/** Whether tstFixtureSetup() and tstPortFixtureSetupEx() have the fake kernel be
 * a host without interrupt remapping for the functions. */
static bool     g_fTstNoIrqRemapping  = false;
/** Whether they have iommufd serve the container of the legacy interface of the
 * fake kernel whatever modules that has, see tstVfioKrnlSetContainerIommufd(). */
static bool     g_fTstContainerIommufd = false;
/** Whether they have the parameter of the module vfio_iommu_type1 of the fake
 * kernel go on while the VM is built, see
 * tstVfioKrnlSetUnsafeInterruptsOnAtSetContainer(). */
static bool     g_fTstUnsafeIrqsOnAtSetContainer = false;
/** Whether they have the parameter of the module iommufd of the fake kernel go
 * on at the moment a function is handed out, see
 * tstVfioKrnlSetUnsafeInterruptsOnAtHandOut(). */
static bool     g_fTstUnsafeIrqsOnAtHandOut = false;
/** What tstVfioKrnlGetStrayIoctlCount() gave when tstFixtureTeardown() had
 * destroyed the devices of the VM, before the fake kernel went. */
static uint32_t g_cTstStrayIoctlsAtTeardown = 0;
/** Whether tstFixtureSetup() configures the passthrough device to take a device
 * from a host which is set to hand out devices without interrupt remapping. */
static bool     g_fTstAllowUnsafeIrqs = false;


/** The device instance of the passthrough device of the VM set up by tstFixtureSetup(). */
static PPDMDEVINS g_pTstDevInsVfio    = NULL;


/**
 * Sets up the fake kernel with the given PCI functions and a VM with the ICH9
 * PCI bus and one passthrough device using these functions.
 *
 * tstFixtureTeardown() has to be called regardless of the result.
 *
 * @returns Status code of the passthrough device constructor or of its init complete
 *          callback, or of whatever failed before.
 * @param   paModels            The PCI functions, the first one becomes function 0.
 * @param   cModels             Number of PCI functions.
 * @param   papDevs             Where to return the fake kernel handles of the functions.
 * @param   pszVfioPathFun0     The device node to configure for function 0, NULL to use the one of the model.
 */
static int tstFixtureSetup(PCTSTVFIODEVCFG paModels, uint32_t cModels, PTSTVFIODEV *papDevs, const char *pszVfioPathFun0)
{
    int rc = tstVfioKrnlInit();
    RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
    if (RT_FAILURE(rc))
        return rc;
    tstVfioKrnlSetLegacy(g_fTstLegacy);
    tstVfioKrnlSetUnsafeInterrupts(g_iTstUnsafeIrqsType1, g_iTstUnsafeIrqsIommufd);
    tstVfioKrnlSetNoIrqRemapping(g_fTstNoIrqRemapping);
    tstVfioKrnlSetContainerIommufd(g_fTstContainerIommufd);
    tstVfioKrnlSetUnsafeInterruptsOnAtSetContainer(g_fTstUnsafeIrqsOnAtSetContainer);
    tstVfioKrnlSetUnsafeInterruptsOnAtHandOut(g_fTstUnsafeIrqsOnAtHandOut);
    if (g_cTstFailIoasMapSkip != UINT32_MAX)
        tstVfioKrnlFailIoctl(g_fTstLegacy ? VFIO_IOMMU_MAP_DMA : IOMMU_IOAS_MAP, g_cTstFailIoasMapSkip, ENOMEM);
    for (uint32_t i = 0; i < cModels; i++)
    {
        rc = tstVfioKrnlDevAdd(&paModels[i], &papDevs[i]);
        RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
        if (RT_FAILURE(rc))
            return rc;
    }

    rc = tstPdmInit(TST_RAM_SIZE);
    RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
    if (RT_FAILURE(rc))
        return rc;
    tstPdmSetExecutionEngine(g_bTstExecEngine);

    /* The root bus with an ECAM window for config space accesses. */
    PCFGMNODE pCfgInst = tstCfgNodeCreate(NULL, "0");
    PCFGMNODE pCfg     = tstCfgNodeCreate(pCfgInst, "Config");
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "IOAPIC", 1), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "McfgBase", TSTPDM_MCFG_BASE), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "McfgLength", TSTPDM_MCFG_SIZE), VINF_SUCCESS);
    rc = tstPdmDevCreate(&g_DevicePciIch9, 0 /*iInstance*/, pCfgInst, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pci: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_FAILURE(rc))
        return rc;

    /* The passthrough device. */
    pCfgInst = tstCfgNodeCreate(NULL, "0");
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIBusNo", 0), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIDeviceNo", TST_PCI_DEV_NO), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIFunctionNo", 0), VINF_SUCCESS);
    pCfg = tstCfgNodeCreate(pCfgInst, "Config");
    if (g_fTstLegacy)
        RTTESTI_CHECK_RC(tstCfgSetString(pCfg, "VfioGroupPath", TSTVFIO_GROUP_NODE), VINF_SUCCESS);
    if (g_fTstAllowUnsafeIrqs)
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "AllowUnsafeInterrupts", 1), VINF_SUCCESS);
    if (g_cMsTstErrorHold != UINT32_MAX)
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "ErrorHoldMs", g_cMsTstErrorHold), VINF_SUCCESS);
    if (g_cMsTstErrorHoldMax)
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "ErrorHoldMaxMs", g_cMsTstErrorHoldMax), VINF_SUCCESS);
    for (uint32_t i = 0; i < cModels; i++)
    {
        char szName[16];
        RTStrPrintf(szName, sizeof(szName), "Fun%u", i);
        PCFGMNODE pCfgFun = tstCfgNodeCreate(pCfg, szName);
        const char *pszVfioPath = i == 0 && pszVfioPathFun0 ? pszVfioPathFun0 : paModels[i].szNode;
        if (i == 0 && g_pszTstHostAddressFun0)
            RTTESTI_CHECK_RC(tstCfgSetString(pCfgFun, "HostAddress", g_pszTstHostAddressFun0), VINF_SUCCESS);
        else
            RTTESTI_CHECK_RC(tstCfgSetString(pCfgFun, "VfioPath", pszVfioPath), VINF_SUCCESS);
        if (i == 0 && g_fTstExposeVga)
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgFun, "ExposeVga", 1), VINF_SUCCESS);
        if (i == 0 && g_fTstInterceptMmio)
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgFun, "InterceptMmio", 1), VINF_SUCCESS);
        if (i == 0 && g_fTstSkipHostAddressCheck)
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgFun, "SkipHostAddressCheck", 1), VINF_SUCCESS);
    }
    rc = tstPdmDevCreate(&g_DevicePciVfio, 0 /*iInstance*/, pCfgInst, &g_pTstDevInsVfio);
    if (RT_SUCCESS(rc))
        rc = tstPdmInitComplete();
    return rc;
}


/**
 * Destroys the VM and the fake kernel, checking that the passthrough device
 * has released everything it took from the kernel.
 */
static void tstFixtureTeardown(void)
{
    tstPdmTerm();
    g_cTstStrayIoctlsAtTeardown = tstVfioKrnlGetStrayIoctlCount();
    RTTESTI_CHECK_MSG(tstPdmGetIrqsWhileDestroyingCount() == 0,
                      ("%u interrupt(s) raised while the devices of the VM were being destroyed\n",
                       tstPdmGetIrqsWhileDestroyingCount()));
    RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == 0,
                      ("%u file descriptor(s) still open after the VM is gone\n", tstVfioKrnlGetOpenFdCount()));
    RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == 0,
                      ("%RU64 bytes still mapped for DMA after the VM is gone\n", tstVfioKrnlGetDmaMappedBytes()));
    RTTESTI_CHECK_MSG(tstVfioKrnlGetMappingCount() == 0,
                      ("%u mapping(s) of device memory still there after the VM is gone\n", tstVfioKrnlGetMappingCount()));
    tstVfioKrnlTerm();
}


/**
 * Construction, config space, BAR mapping, DMA mapping and destruction.
 */
static void tstBasics(void)
{
    RTTestISub("Construct, config space, BAR, DMA map, destruct");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* The guest sees the identity of the physical device, and nothing in the neighbouring function. */
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_CLASS_BASE, 1) == VBOX_PCI_CLASS_NETWORK);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN + 1, VBOX_PCI_VENDOR_ID, 2) == UINT16_MAX);

        /* The device is open exactly once. */
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);

        /* All guest RAM is available to the device at guest physical addresses, and nothing else is. */
        uint32_t const offRamHoleEnd = TSTPDM_RAM_HOLE_START + TSTPDM_RAM_HOLE_SIZE;
        RTTESTI_CHECK(tstVfioKrnlIsIovaRangeMapped(0, TSTPDM_RAM_HOLE_START));
        RTTESTI_CHECK(tstVfioKrnlIsIovaRangeMapped(offRamHoleEnd, TST_RAM_SIZE - offRamHoleEnd));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == TST_RAM_SIZE - TSTPDM_RAM_HOLE_SIZE,
                          ("%RU64 bytes mapped for DMA\n", tstVfioKrnlGetDmaMappedBytes()));

        /* Size BAR0, assign an address and enable memory decoding. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, UINT32_MAX, 4);
        uint32_t u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, 4);
        RTTESTI_CHECK_MSG(u32 == ~(uint32_t)(TST_BAR0_SIZE - 1), ("BAR0 sizing returned %#RX32\n", u32));
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);

        /* The guest reads what the device has in BAR0 and the device gets what the guest writes. */
        uint32_t *pau32Bar0 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR0_REGION_INDEX);
        RTTESTI_CHECK(pau32Bar0 != NULL);
        if (pau32Bar0)
        {
            pau32Bar0[4] = UINT32_C(0xfeedface);
            u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + 16, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_C(0xfeedface), ("read %#RX32 from BAR0\n", u32));

            u32 = UINT32_C(0x12345678);
            RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + 32, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(pau32Bar0[8] == UINT32_C(0x12345678), ("device sees %#RX32 in BAR0\n", pau32Bar0[8]));
        }

        /* The guest can enable bus mastering, which reaches the device. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 2);
        RTTESTI_CHECK_MSG(u32 & VBOX_PCI_COMMAND_MASTER, ("command register %#RX32\n", u32));
        uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
        RTTESTI_CHECK(pbCfg != NULL);
        if (pbCfg)
            RTTESTI_CHECK_MSG(pbCfg[VBOX_PCI_COMMAND] & VBOX_PCI_COMMAND_MASTER,
                              ("command register of the device %#x\n", pbCfg[VBOX_PCI_COMMAND]));
    }
    tstFixtureTeardown();
}


/**
 * MSI: the guest enables it and an interrupt of the physical device reaches
 * the interrupt controller with the address and data the guest programmed.
 */
static void tstMsi(void)
{
    RTTestISub("MSI delivery");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* The capability is presented to the guest where the physical device has it. */
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_CAPABILITY_LIST, 1) == TST_MSI_CAP_OFF);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF, 1) == VBOX_PCI_CAP_ID_MSI);

        /* Nothing can be delivered while MSI is disabled. */
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 0);

        /* Program address and data, then enable MSI with a single vector. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4041, 2);
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2,
                          (fMsgCtrl & ~(uint32_t)VBOX_PCI_MSI_FLAGS_QSIZE) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1,
                          ("%u MSI vector(s) enabled on the device\n", tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX)));

        /* Let the device raise the interrupt. */
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(1, RT_MS_5SEC), ("the MSI did not arrive\n"));
        TSTPDMMSI Msi;
        if (tstPdmMsiGet(0, &Msi))
        {
            RTTESTI_CHECK_MSG(Msi.uAddr == UINT64_C(0xfee00000), ("address %#RX64\n", Msi.uAddr));
            RTTESTI_CHECK_MSG(Msi.uData == 0x4041, ("data %#RX32\n", Msi.uData));
            RTTESTI_CHECK_MSG(Msi.uBusDevFn == PCIBDF_MAKE(0, TST_PCI_DEVFN), ("sender %#RX16\n", Msi.uBusDevFn));
        }
    }
    tstFixtureTeardown();
}


/**
 * The device needs the guest memory to stay where it is, so it refuses to be
 * part of a VM using an execution engine where that isn't the case.
 */
static void tstExecEngine(void)
{
    RTTestISub("Execution engines without fixed guest memory");

    static const uint8_t s_abEngines[] = { VM_EXEC_ENGINE_HW_VIRT, VM_EXEC_ENGINE_IEM };
    for (uint32_t i = 0; i < RT_ELEMENTS(s_abEngines); i++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_bTstExecEngine = s_abEngines[i];
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_bTstExecEngine = VM_EXEC_ENGINE_NATIVE_API;
        RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("engine %u: the VM construction succeeded: %Rrc\n", s_abEngines[i], rc));
        RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("engine %u: no VM error was set\n", s_abEngines[i]));
        if (pDev)
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("engine %u: the device was opened\n", s_abEngines[i]));
        RTTESTI_CHECK(tstVfioKrnlGetDmaMappedBytes() == 0);
        tstFixtureTeardown();
    }
}


/**
 * The device gets all of the guest memory or the VM doesn't start: nothing is
 * left mapped when a part can't be mapped, and bus mastering can't be enabled
 * without the memory.
 */
static void tstDmaMapFailure(void)
{
    RTTestISub("Guest memory can't be made available to the device");

    /* The guest RAM of the VM is in two pieces, so there are two requests to fail. */
    for (uint32_t iFail = 0; iFail < 2; iFail++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_cTstFailIoasMapSkip = iFail;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_cTstFailIoasMapSkip = UINT32_MAX;
        RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("request %u failing: the VM construction succeeded: %Rrc\n", iFail, rc));
        RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("request %u failing: no VM error was set\n", iFail));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == 0,
                          ("request %u failing: %RU64 bytes left mapped for DMA\n", iFail, tstVfioKrnlGetDmaMappedBytes()));

        /*
         * Such a VM never runs.  If it did, the guest could not make the device do DMA:
         * the bus master bit does not stick and does not reach the device, and there is
         * no such thing as a part of the guest memory being mapped.
         */
        if (pDev && tstVfioKrnlDevGetOpenCount(pDev) == 1)
        {
            tstPdmPowerOn();
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            uint64_t const cbMapped = tstVfioKrnlGetDmaMappedBytes();
            RTTESTI_CHECK_MSG(cbMapped == 0, ("request %u failing: %RU64 bytes mapped for DMA\n", iFail, cbMapped));
            uint32_t const u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 2);
            RTTESTI_CHECK_MSG((u32 & (VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER)) == VBOX_PCI_COMMAND_MEMORY,
                              ("request %u failing: command register %#RX32\n", iFail, u32));
            uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
            RTTESTI_CHECK(pbCfg != NULL);
            if (pbCfg)
                RTTESTI_CHECK_MSG(!(pbCfg[VBOX_PCI_COMMAND] & VBOX_PCI_COMMAND_MASTER),
                                  ("request %u failing: command register of the device %#x\n", iFail, pbCfg[VBOX_PCI_COMMAND]));
        }
        else
            RTTestIFailed("request %u failing: the device is not there to check bus mastering", iFail);
        tstFixtureTeardown();
    }
}


/**
 * An I/O port BAR, and what the guest gets from a device which stops
 * answering: all ones when reading, and no errors.
 */
static void tstIoBarAndSilentDevice(void)
{
    RTTestISub("I/O port BAR, device which stops answering");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    tstModelSetBar(&Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* Assign the ports and enable I/O port decoding. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_1, TST_IOBAR_PORT, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_IO, 2);

        uint8_t *pbIoBar = (uint8_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR1_REGION_INDEX);
        RTTESTI_CHECK(pbIoBar != NULL);
        if (pbIoBar)
        {
            /* The guest reads what the device has at its ports and the device gets what the guest writes. */
            static const uint8_t s_abWritten[4] = { 0x44, 0x33, 0x22, 0x11 };
            pbIoBar[0x10] = 0x5a;
            uint32_t u32 = 0;
            RTTESTI_CHECK_RC(tstPdmIoPortRead(TST_IOBAR_PORT + 0x10, &u32, 1), VINF_SUCCESS);
            RTTESTI_CHECK_MSG((u32 & 0xff) == 0x5a, ("read %#RX32 from the port\n", u32));
            RTTESTI_CHECK_RC(tstPdmIoPortWrite(TST_IOBAR_PORT + 0x20, UINT32_C(0x11223344), 4), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(!memcmp(&pbIoBar[0x20], s_abWritten, sizeof(s_abWritten)),
                              ("the device sees %.4Rhxs at the port\n", &pbIoBar[0x20]));

            /* The device stops answering: that is nothing the guest gets an error for. */
            tstVfioKrnlDevSetGone(pDev, true);
            u32 = 0;
            RTTESTI_CHECK_RC(tstPdmIoPortRead(TST_IOBAR_PORT + 0x10, &u32, 2), VINF_SUCCESS);
            RTTESTI_CHECK_MSG((u32 & 0xffff) == 0xffff, ("read %#RX32 from the port of the silent device\n", u32));
            RTTESTI_CHECK_RC(tstPdmIoPortWrite(TST_IOBAR_PORT + 0x20, 0, 4), VINF_SUCCESS);
            for (uint32_t off = 0; off < 256; off += 4)
                tstPdmPciCfgRead(0, TST_PCI_DEVFN, off, 4);
            tstVfioKrnlDevSetGone(pDev, false);
            RTTESTI_CHECK_MSG(!memcmp(&pbIoBar[0x20], s_abWritten, sizeof(s_abWritten)),
                              ("the silent device got written to: %.4Rhxs\n", &pbIoBar[0x20]));
        }
    }
    tstFixtureTeardown();
}


/**
 * The legacy VGA ranges of a graphics device: I/O ports, video memory, and a
 * memory fill which doesn't end where the video memory ends.  And a kernel
 * which has no such ranges to give for the device.
 */
static void tstVga(void)
{
    RTTestISub("Legacy VGA ranges of a graphics device");

    TSTVFIODEVCFG Model;
    tstModelInit(&Model, TST_VFIO_NODE, VBOX_PCI_CLASS_DISPLAY, VBOX_PCI_SUB_DISPLAY_VGA);
    tstModelSetBar(&Model, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    Model.acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
    tstModelAddMsiCap(&Model, TST_MSI_CAP_OFF, 0 /*cVectorsLog2*/, true /*f64Bit*/, false /*fMaskable*/);
    tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);
    /* The region is bigger than what the legacy ranges need, so that it shows when something goes beyond them. */
    Model.aRegions[VFIO_PCI_VGA_REGION_INDEX].cb     = _1M;
    Model.aRegions[VFIO_PCI_VGA_REGION_INDEX].fFlags = VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE;

    PTSTVFIODEV pDev = NULL;
    g_fTstExposeVga = true;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    g_fTstExposeVga = false;
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        uint8_t *pbVga = (uint8_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_VGA_REGION_INDEX);
        RTTESTI_CHECK(pbVga != NULL);
        if (pbVga)
        {
            /* I/O ports: the port number is the offset into the VGA region. */
            pbVga[0x3c5] = 0xa5;
            uint32_t u32 = 0;
            RTTESTI_CHECK_RC(tstPdmIoPortRead(0x3c5, &u32, 1), VINF_SUCCESS);
            RTTESTI_CHECK_MSG((u32 & 0xff) == 0xa5, ("read %#RX32 from port 0x3c5\n", u32));
            RTTESTI_CHECK_RC(tstPdmIoPortWrite(0x3d4, 0x1234, 2), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(pbVga[0x3d4] == 0x34 && pbVga[0x3d5] == 0x12, ("the device sees %.2Rhxs at port 0x3d4\n", &pbVga[0x3d4]));

            /* Video memory: the guest physical address is the offset into the VGA region. */
            pbVga[0xb8000] = 0x41;
            uint8_t b = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(0xb8000, &b, 1), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(b == 0x41, ("read %#x from the video memory\n", b));
            static const uint8_t s_abWritten[4] = { 0x41, 0x0f, 0x42, 0x0f };
            RTTESTI_CHECK_RC(tstPdmPhysWrite(0xa0010, s_abWritten, sizeof(s_abWritten)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(!memcmp(&pbVga[0xa0010], s_abWritten, sizeof(s_abWritten)),
                              ("the device sees %.4Rhxs in the video memory\n", &pbVga[0xa0010]));

            /* A fill starting 16 bytes before the end of the video memory with 256 bytes to go ends with the video memory. */
            RTTESTI_CHECK_RC(tstPdmPhysFill(0xbfff0, UINT32_C(0xc3c2c1c0), 4, 64), VINF_SUCCESS);
            bool fFilled = true;
            for (uint32_t i = 0; i < 16; i++)
                if (pbVga[0xbfff0 + i] != 0xc0 + (i & 3))
                    fFilled = false;
            RTTESTI_CHECK_MSG(fFilled, ("the end of the video memory after the fill: %.16Rhxs\n", &pbVga[0xbfff0]));
            bool fBeyond = false;
            for (uint32_t i = 0; i < 256; i++)
                if (pbVga[0xc0000 + i] != 0)
                    fBeyond = true;
            RTTESTI_CHECK_MSG(!fBeyond, ("the fill went beyond the video memory: %.16Rhxs\n", &pbVga[0xc0000]));

            /* The device stops answering. */
            tstVfioKrnlDevSetGone(pDev, true);
            u32 = 0;
            RTTESTI_CHECK_RC(tstPdmIoPortRead(0x3c5, &u32, 1), VINF_SUCCESS);
            RTTESTI_CHECK_MSG((u32 & 0xff) == 0xff, ("read %#RX32 from port 0x3c5 of the silent device\n", u32));
            RTTESTI_CHECK_RC(tstPdmIoPortWrite(0x3d4, 0, 2), VINF_SUCCESS);
            b = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(0xb8000, &b, 1), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(b == 0xff, ("read %#x from the video memory of the silent device\n", b));
            RTTESTI_CHECK_RC(tstPdmPhysWrite(0xa0010, &b, 1), VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstPdmPhysFill(0xa0000, 0, 1, 16), VINF_SUCCESS);
            tstVfioKrnlDevSetGone(pDev, false);
        }
    }
    tstFixtureTeardown();

    /*
     * A kernel which has no legacy VGA ranges to give for the device refuses to
     * tell of the region: the VM doesn't start and says what is missing.
     */
    Model.aRegions[VFIO_PCI_VGA_REGION_INDEX].cb     = 0;
    Model.aRegions[VFIO_PCI_VGA_REGION_INDEX].fFlags = 0;
    pDev = NULL;
    g_fTstExposeVga = true;
    rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    g_fTstExposeVga = false;
    RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED, ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    RTTESTI_CHECK_MSG(strstr(tstPdmGetLastError(), "CONFIG_VFIO_PCI_VGA") != NULL, ("the message: %s\n", tstPdmGetLastError()));
    tstFixtureTeardown();

    /* Not asked for: such a device is passed through without them. */
    pDev = NULL;
    rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID);
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
    }
    tstFixtureTeardown();
}


/**
 * A device the host does not have set up, or not any more: none of its BAR
 * registers has an address, which is what a reset of its bus leaves where
 * nothing puts back what the device had.  A VM doesn't start with it and says
 * what gets the addresses back.  One address is enough for a device to be
 * taken, and a device without a BAR has none to lose.  A virtual function has
 * no addresses in its BAR registers and is taken, and so is a device the host
 * does not tell to be an ordinary function, and one the configuration says
 * not to look at.  With the legacy interface the device is known by its PCI
 * address, which is where sysfs has it then.
 */
static void tstLostAddresses(void)
{
    RTTestISub("A device which has lost its addresses on the host");

    for (unsigned iVariant = 0; iVariant < 12; iVariant++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        bool fTaken  = false;
        bool fLegacy = false;
        bool fSkip   = false;
        bool fHostAddress = false;
        switch (iVariant)
        {
            case 0: /* One memory BAR. */
                break;
            case 1: /* With an I/O port BAR and a 64-bit memory BAR. */
                tstModelSetBar(&Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
                tstModelSetBar(&Model, 2, _1M, PCI_ADDRESS_SPACE_MEM | PCI_ADDRESS_SPACE_BAR64 | PCI_ADDRESS_SPACE_MEM_PREFETCH);
                break;
            case 2: /* Nothing but I/O ports. */
                Model.aRegions[0].cb     = 0;
                Model.aRegions[0].fFlags = 0;
                tstModelSetBar(&Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
                break;
            case 3: /* The I/O port BAR has its address. */
                tstModelSetBar(&Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
                fTaken = true;
                break;
            case 4: /* The 64-bit memory BAR has an address of 4 GiB and more, all of which is in the next register. */
                tstModelSetBar(&Model, 2, _1M, PCI_ADDRESS_SPACE_MEM | PCI_ADDRESS_SPACE_BAR64 | PCI_ADDRESS_SPACE_MEM_PREFETCH);
                fTaken = true;
                break;
            case 5: /* The second of two memory BARs has one. */
                tstModelSetBar(&Model, 2, _8K, PCI_ADDRESS_SPACE_MEM);
                fTaken = true;
                break;
            case 6: /* A virtual function (SR-IOV) has none at any time. */
                Model.fVirtFn = true;
                fTaken = true;
                break;
            case 7: /* A device the host tells nothing of, going by the name of its node, is taken as it is. */
                RTStrCopy(Model.szNode, sizeof(Model.szNode), "/dev/vfio/devices/vfio_0");
                fTaken = true;
                break;
            case 8: /* No BAR at all. */
                Model.aRegions[0].cb     = 0;
                Model.aRegions[0].fFlags = 0;
                fTaken = true;
                break;
            case 9: /* The configuration says not to look. */
                fSkip  = true;
                fTaken = true;
                break;
            case 10: /* The legacy interface, by which the device has its PCI address for a name: configured by its address. */
                RTStrCopy(Model.szNode, sizeof(Model.szNode), "0000:0a:00.0");
                fLegacy      = true;
                fHostAddress = true;
                break;
            default: /* The same for a virtual function, configured with the address as its node. */
                RTStrCopy(Model.szNode, sizeof(Model.szNode), "0000:0a:00.0");
                Model.fVirtFn = true;
                fLegacy = true;
                fTaken  = true;
                break;
        }
        tstModelLoseAddresses(&Model);
        if (iVariant == 3)
            Model.abCfg[VBOX_PCI_BASE_ADDRESS_1 + 1] = 0xd0;
        else if (iVariant == 4)
            Model.abCfg[VBOX_PCI_BASE_ADDRESS_3] = 0x01;
        else if (iVariant == 5)
            Model.abCfg[VBOX_PCI_BASE_ADDRESS_2 + 3] = 0xe0;

        PTSTVFIODEV pDev = NULL;
        g_fTstLegacy               = fLegacy;
        g_fTstSkipHostAddressCheck = fSkip;
        g_pszTstHostAddressFun0    = fHostAddress ? "0000:0a:00.0" : NULL;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_fTstLegacy               = false;
        g_fTstSkipHostAddressCheck = false;
        g_pszTstHostAddressFun0    = NULL;
        if (fTaken)
        {
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("variant %u: pci-vfio: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
            if (RT_SUCCESS(rc))
            {
                tstPdmPowerOn();
                RTTESTI_CHECK_MSG(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID,
                                  ("variant %u\n", iVariant));
            }
        }
        else
        {
            RTTESTI_CHECK_MSG(rc == VERR_IO_NOT_READY, ("variant %u: pci-vfio: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(strstr(tstPdmGetLastError(), "/sys/bus/pci/rescan") != NULL,
                              ("variant %u: the message: %s\n", iVariant, tstPdmGetLastError()));
            /* It names the file to write to, in the place sysfs has the device at. */
            RTTESTI_CHECK_MSG(strstr(tstPdmGetLastError(), fLegacy ? "/sys/bus/pci/devices/0000:0a:00.0/remove"
                                                                   : "/sys/class/vfio-dev/vfio0/device/remove") != NULL,
                              ("variant %u: the message: %s\n", iVariant, tstPdmGetLastError()));
        }
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("variant %u: %u request(s) to the kernel which are out of bounds\n", iVariant,
                           tstVfioKrnlGetViolationCount()));
        tstFixtureTeardown();
    }
}


/**
 * A device with a quirk making a config space range readable for the guest:
 * the range is passed through where the device has nothing else, and a
 * capability located there stays what it is.
 */
static void tstQuirkConfigRange(void)
{
    RTTestISub("Device quirk for a config space range, with and without a capability in it");

    /* The range is 0x50 to 0x5f, read-only for the guest. */
    for (uint32_t iVariant = 0; iVariant < 2; iVariant++)
    {
        bool const    fCapInRange = iVariant == 1;
        TSTVFIODEVCFG Model;
        tstModelInit(&Model, TST_VFIO_NODE, VBOX_PCI_CLASS_DISPLAY, 0x80 /* other */);
        tstModelSetU16(&Model, VBOX_PCI_VENDOR_ID, 0x8086);
        tstModelSetU16(&Model, VBOX_PCI_DEVICE_ID, 0xe223);
        tstModelSetBar(&Model, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
        Model.acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
        uint8_t const offMsiCap = fCapInRange ? 0x50 : 0x60;
        tstModelAddMsiCap(&Model, offMsiCap, 0 /*cVectorsLog2*/, false /*f64Bit*/, false /*fMaskable*/);
        tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);
        if (!fCapInRange)
            Model.abCfg[0x52] = 0x77;

        PTSTVFIODEV pDev = NULL;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("variant %u: pci-vfio: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            tstPdmPowerOn();

            /* Reading through the config space works. */
            for (uint32_t off = 0; off < 256; off++)
                tstPdmPciCfgRead(0, TST_PCI_DEVFN, off, 1);

            uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
            RTTESTI_CHECK(pbCfg != NULL);
            if (!fCapInRange)
            {
                /* The guest reads what the device has there and can't change it. */
                uint32_t u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, 0x52, 1);
                RTTESTI_CHECK_MSG(u32 == 0x77, ("read %#RX32 from the range\n", u32));
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, 0x52, 0x11, 1);
                if (pbCfg)
                    RTTESTI_CHECK_MSG(pbCfg[0x52] == 0x77, ("the device has %#x in the range after a guest write\n", pbCfg[0x52]));
            }

            /* MSI works wherever the capability is. */
            RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, offMsiCap, 1) == VBOX_PCI_CAP_ID_MSI);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, offMsiCap + 4, UINT32_C(0xfee00000), 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, offMsiCap + 8, 0x4045, 2);
            uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, offMsiCap + 2, 2);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, offMsiCap + 2, fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1,
                              ("variant %u: %u MSI vector(s) enabled on the device\n", iVariant,
                               tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX)));
            uint32_t const cMsisBefore = tstPdmMsiGetCount();
            RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("variant %u: the MSI did not arrive\n", iVariant));
            TSTPDMMSI Msi;
            if (tstPdmMsiGet(cMsisBefore, &Msi))
                RTTESTI_CHECK_MSG(Msi.uData == 0x4045, ("variant %u: data %#RX32\n", iVariant, Msi.uData));
        }
        tstFixtureTeardown();
    }
}


/**
 * A memory BAR which VFIO allows to read and to map but not to write: the
 * guest can read it and what it writes is dropped.
 */
static void tstReadOnlyBar(void)
{
    RTTestISub("BAR which can't be written");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    tstModelSetBar(&Model, 2, _64K, PCI_ADDRESS_SPACE_MEM);
    Model.aRegions[2].fFlags &= ~(uint32_t)VFIO_REGION_INFO_FLAG_WRITE;
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_2, TST_MSIX_BAR_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);

        uint32_t *pau32Bar2 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR2_REGION_INDEX);
        RTTESTI_CHECK(pau32Bar2 != NULL);
        if (pau32Bar2)
        {
            pau32Bar2[1] = UINT32_C(0xcafe0001);
            uint32_t u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(TST_MSIX_BAR_ADDR + 4, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_C(0xcafe0001), ("read %#RX32 from the BAR\n", u32));

            u32 = UINT32_C(0x55aa55aa);
            RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_MSIX_BAR_ADDR + 8, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(pau32Bar2[2] == 0, ("the device sees %#RX32 in the BAR which can't be written\n", pau32Bar2[2]));
        }
    }
    tstFixtureTeardown();
}


/**
 * None of the file descriptors the device uses are handed on to processes
 * started by the VM process.
 */
static void tstFdsNotInherited(void)
{
    RTTestISub("File descriptors are not inherited by child processes");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* With MSI enabled the kernel has the eventfds of all four vectors. */
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | (2 << 4) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 4);

        RTTESTI_CHECK_MSG(tstVfioKrnlGetInheritableFdCount() == 0,
                          ("%u file descriptor(s) would be inherited\n", tstVfioKrnlGetInheritableFdCount()));
    }
    tstFixtureTeardown();
}


/**
 * The per function option for trapping all memory BAR accesses: the guest
 * gets no direct mapping and the BAR works all the same.
 */
static void tstInterceptMmio(void)
{
    RTTestISub("Memory BAR with all accesses trapped on request");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    g_fTstInterceptMmio = true;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    g_fTstInterceptMmio = false;
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);
        RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("the BAR is mapped into the guest\n"));

        uint32_t *pau32Bar0 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR0_REGION_INDEX);
        RTTESTI_CHECK(pau32Bar0 != NULL);
        if (pau32Bar0)
        {
            pau32Bar0[4] = UINT32_C(0xfeedface);
            uint32_t u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + 16, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_C(0xfeedface), ("read %#RX32 from BAR0\n", u32));

            u32 = UINT32_C(0x12345678);
            RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + 32, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(pau32Bar0[8] == UINT32_C(0x12345678), ("device sees %#RX32 in BAR0\n", pau32Bar0[8]));
        }
    }
    tstFixtureTeardown();
}


/**
 * Devices which must be refused: one without an IOMMU behind it, and one
 * which VFIO doesn't report as a PCI device.
 */
static void tstUnsuitableDevices(void)
{
    RTTestISub("Device without IOMMU, device which is not PCI");

    for (uint32_t iVariant = 0; iVariant < 2; iVariant++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        Model.fNoIommu = iVariant == 0;
        Model.fNotPci  = iVariant == 1;
        PTSTVFIODEV pDev = NULL;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("variant %u: the VM construction succeeded: %Rrc\n", iVariant, rc));
        RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("variant %u: no VM error was set\n", iVariant));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == 0,
                          ("variant %u: %RU64 bytes mapped for DMA\n", iVariant, tstVfioKrnlGetDmaMappedBytes()));
        tstFixtureTeardown();
    }
}


/**
 * A host which is set to hand out devices without interrupt remapping: no
 * device is taken from it, unless the configuration asks for it, and the same
 * goes for a host of which that cannot be told.  What tells is the parameter
 * of the kernel module which serves the interface in use, and with the legacy
 * interface the one of iommufd as well where the kernel has that module.
 *
 * This goes through every combination of the interface, of what the two
 * modules have for the parameter, of a host with and without interrupt
 * remapping, and of a device which is configured to go on and one which is
 * not.  The fake kernel does what the kernel does: without interrupt remapping
 * it refuses unless the parameter of the module in use is on when that module
 * looks.
 */
static void tstUnsafeInterrupts(void)
{
    RTTestISub("Host set to hand out devices without interrupt remapping");

    static const char s_szType1[]   = "/sys/module/vfio_iommu_type1/parameters/allow_unsafe_interrupts";
    static const char s_szIommufd[] = "/sys/module/iommufd/parameters/allow_unsafe_interrupts";

    for (unsigned iVariant = 0; iVariant < 2 * 2 * 2 * 3 * 3; iVariant++)
    {
        bool const fLegacy  = RT_BOOL(iVariant & 1);
        bool const fNoRemap = RT_BOOL(iVariant & 2);
        bool const fAllow   = RT_BOOL(iVariant & 4);
        int  const iType1   = (int)((iVariant >> 3) % 3) - 1; /* -1 for no such file, 0 for off, 1 for on */
        int  const iIommufd = (int)((iVariant >> 3) / 3) - 1;
        char szWhat[128];
        RTStrPrintf(szWhat, sizeof(szWhat), "variant %u (legacy=%d type1=%d iommufd=%d no-remapping=%d allow=%d)",
                    iVariant, fLegacy, iType1, iIommufd, fNoRemap, fAllow);

        /* Whether it is the module vfio_iommu_type1 which serves the interface, and so
           the one the kernel goes by. */
        bool const fType1 = fLegacy && iType1 != -1;

        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_fTstLegacy            = fLegacy;
        g_iTstUnsafeIrqsType1   = iType1;
        g_iTstUnsafeIrqsIommufd = iIommufd;
        g_fTstNoIrqRemapping    = fNoRemap;
        g_fTstAllowUnsafeIrqs   = fAllow;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_fTstLegacy            = false;
        g_iTstUnsafeIrqsType1   = 0;
        g_iTstUnsafeIrqsIommufd = 0;
        g_fTstNoIrqRemapping    = false;
        g_fTstAllowUnsafeIrqs   = false;
        if (!pDev)
        {
            RTTestIFailed("%s: no fake kernel: %Rrc", szWhat, rc);
            tstFixtureTeardown();
            break;
        }
        uint32_t const cUnsafe = tstVfioKrnlGetUnsafeHandOutCount();
        uint32_t const cOpened = tstVfioKrnlDevGetOpenTotal(pDev);

        /* Whatever the rest is: a device without interrupt remapping gets into a VM
           only where the configuration of the VM says so. */
        RTTESTI_CHECK_MSG(!cUnsafe || fAllow,
                          ("%s: a device without interrupt remapping was handed out %u time(s)\n", szWhat, cUnsafe));

        if (!fAllow && fType1 && iType1 != 0)
        {
            /* The parameter of the module vfio_iommu_type1 is on: the device model
               refuses and names the file, before the group gets its IOMMU. */
            RTTESTI_CHECK_MSG(rc == VERR_PERMISSION_DENIED, ("%s: %Rrc - %s\n", szWhat, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), s_szType1) != NULL,
                              ("%s: the VM error does not name the file: %s\n", szWhat, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(cOpened == 0, ("%s: the device was opened %u time(s)\n", szWhat, cOpened));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetIommuSetCount() == 0, ("%s: the group got its IOMMU\n", szWhat));
        }
        else if (fType1 && fNoRemap && iType1 != 1)
        {
            /* The device model goes on and the module vfio_iommu_type1 refuses the
               group, which is not told as the refusal of the device model. */
            RTTESTI_CHECK_MSG(RT_FAILURE(rc) && rc != VERR_PERMISSION_DENIED,
                              ("%s: %Rrc - %s\n", szWhat, rc, tstPdmGetLastError()));
        }
        else if (!fAllow && (fType1 ? iIommufd == 1 : iIommufd != 0))
        {
            /* The parameter of iommufd is on, or it cannot be told where it is iommufd
               which serves the interface: the device model refuses and names the file,
               before it asks the kernel for the device.  It looks at that parameter with
               the other module there as well, as the container may be one of iommufd. */
            RTTESTI_CHECK_MSG(rc == VERR_PERMISSION_DENIED, ("%s: %Rrc - %s\n", szWhat, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), s_szIommufd) != NULL,
                              ("%s: the VM error does not name the file: %s\n", szWhat, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(cOpened == 0, ("%s: the device was opened %u time(s)\n", szWhat, cOpened));
        }
        else if (!fType1 && fNoRemap && iIommufd != 1)
        {
            /* The device model goes on and iommufd refuses the device. */
            RTTESTI_CHECK_MSG(RT_FAILURE(rc) && rc != VERR_PERMISSION_DENIED,
                              ("%s: %Rrc - %s\n", szWhat, rc, tstPdmGetLastError()));
        }
        else
        {
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%s: %Rrc - %s\n", szWhat, rc, tstPdmGetLastError()));
            if (RT_SUCCESS(rc))
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 1, ("%s: the device is not open\n", szWhat));
            RTTESTI_CHECK_MSG(RT_BOOL(cUnsafe) == fNoRemap,
                              ("%s: handed out without interrupt remapping %u time(s)\n", szWhat, cUnsafe));
        }
        tstFixtureTeardown();
    }

    /*
     * A file which is there and cannot be opened, and one which has something
     * else than the kernel writes: the module is there, and what it is set to
     * cannot be told.  With the legacy interface and the module
     * vfio_iommu_type1 that is the file of that module, or the one of iommufd
     * with the other one off.
     */
    for (unsigned iVariant = 0; iVariant < 2 * 2 * 2 * 2; iVariant++)
    {
        bool const fLegacy    = RT_BOOL(iVariant & 1);
        bool const fAllow     = RT_BOOL(iVariant & 2);
        int  const iState     = iVariant & 4 ? 3 : 2;
        bool const fType1File = fLegacy && !(iVariant & 8);
        if (!fLegacy && (iVariant & 8))
            continue;

        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_fTstLegacy            = fLegacy;
        g_iTstUnsafeIrqsType1   = fType1File ? iState : 0;
        g_iTstUnsafeIrqsIommufd = fType1File ? 0 : iState;
        g_fTstAllowUnsafeIrqs   = fAllow;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_fTstLegacy            = false;
        g_iTstUnsafeIrqsType1   = 0;
        g_iTstUnsafeIrqsIommufd = 0;
        g_fTstAllowUnsafeIrqs   = false;
        if (!pDev)
        {
            RTTestIFailed("unreadable, variant %u: no fake kernel: %Rrc", iVariant, rc);
            tstFixtureTeardown();
            break;
        }
        if (!fAllow)
        {
            RTTESTI_CHECK_MSG(rc == VERR_PERMISSION_DENIED,
                              ("unreadable, variant %u: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), fType1File ? s_szType1 : s_szIommufd) != NULL,
                              ("unreadable, variant %u: the VM error does not name the file: %s\n",
                               iVariant, tstPdmGetLastError()));
            if (iState == 3)
                RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), "neither Y nor N") != NULL,
                                  ("unreadable, variant %u: not the message for a file with something else in it: %s\n",
                                   iVariant, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 0,
                              ("unreadable, variant %u: the device was opened\n", iVariant));
            if (fType1File)
                RTTESTI_CHECK_MSG(tstVfioKrnlGetIommuSetCount() == 0,
                                  ("unreadable, variant %u: the group got its IOMMU\n", iVariant));
        }
        else
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("unreadable, variant %u: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
        tstFixtureTeardown();
    }

    /*
     * A container of the legacy interface which iommufd serves on a kernel that
     * has the module vfio_iommu_type1 as well, which is what a container gives
     * that is not the kernel's own node for the interface, on a host without
     * interrupt remapping.  The parameter of the other module is off and tells
     * nothing: it is the one of iommufd which the kernel goes by, each time a
     * function is handed out.
     */
    for (unsigned iVariant = 0; iVariant < 2 * 2; iVariant++)
    {
        bool const fAllow = RT_BOOL(iVariant & 1);
        bool const fOn    = RT_BOOL(iVariant & 2);

        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_fTstLegacy            = true;
        g_fTstContainerIommufd  = true;
        g_fTstNoIrqRemapping    = true;
        g_iTstUnsafeIrqsIommufd = fOn ? 1 : 0;
        g_fTstAllowUnsafeIrqs   = fAllow;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_fTstLegacy            = false;
        g_fTstContainerIommufd  = false;
        g_fTstNoIrqRemapping    = false;
        g_iTstUnsafeIrqsIommufd = 0;
        g_fTstAllowUnsafeIrqs   = false;
        if (!pDev)
        {
            RTTestIFailed("container of iommufd, variant %u: no fake kernel: %Rrc", iVariant, rc);
            tstFixtureTeardown();
            break;
        }
        uint32_t const cUnsafe = tstVfioKrnlGetUnsafeHandOutCount();
        if (fOn && !fAllow)
        {
            RTTESTI_CHECK_MSG(rc == VERR_PERMISSION_DENIED,
                              ("container of iommufd, variant %u: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), s_szIommufd) != NULL,
                              ("container of iommufd, variant %u: the VM error does not name the file: %s\n",
                               iVariant, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 0,
                              ("container of iommufd, variant %u: the device was opened\n", iVariant));
            RTTESTI_CHECK_MSG(cUnsafe == 0,
                              ("container of iommufd, variant %u: handed out without interrupt remapping\n", iVariant));
        }
        else if (!fOn)
        {
            /* The kernel refuses, with whatever the configuration says. */
            RTTESTI_CHECK_MSG(RT_FAILURE(rc) && rc != VERR_PERMISSION_DENIED,
                              ("container of iommufd, variant %u: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(cUnsafe == 0,
                              ("container of iommufd, variant %u: handed out without interrupt remapping\n", iVariant));
        }
        else
        {
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc),
                              ("container of iommufd, variant %u: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(cUnsafe != 0,
                              ("container of iommufd, variant %u: not handed out without interrupt remapping\n", iVariant));
        }
        tstFixtureTeardown();
    }

    /*
     * The parameter of the module vfio_iommu_type1 goes on while the VM is
     * built, after the device model has looked at it and before the kernel
     * does, on a host without interrupt remapping.  The kernel gives the group
     * its IOMMU, the device model looks once more and refuses.
     */
    for (unsigned iVariant = 0; iVariant < 2; iVariant++)
    {
        bool const fAllow = RT_BOOL(iVariant & 1);

        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_fTstLegacy                     = true;
        g_fTstNoIrqRemapping             = true;
        g_fTstUnsafeIrqsOnAtSetContainer = true;
        g_fTstAllowUnsafeIrqs            = fAllow;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_fTstLegacy                     = false;
        g_fTstNoIrqRemapping             = false;
        g_fTstUnsafeIrqsOnAtSetContainer = false;
        g_fTstAllowUnsafeIrqs            = false;
        if (!pDev)
        {
            RTTestIFailed("parameter goes on meanwhile, variant %u: no fake kernel: %Rrc", iVariant, rc);
            tstFixtureTeardown();
            break;
        }
        uint32_t const cUnsafe = tstVfioKrnlGetUnsafeHandOutCount();
        if (!fAllow)
        {
            RTTESTI_CHECK_MSG(rc == VERR_PERMISSION_DENIED,
                              ("parameter goes on meanwhile: %Rrc - %s\n", rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), s_szType1) != NULL,
                              ("parameter goes on meanwhile: the VM error does not name the file: %s\n", tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetIommuSetCount() == 1, ("parameter goes on meanwhile: the group got no IOMMU\n"));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 0, ("parameter goes on meanwhile: the device was opened\n"));
            RTTESTI_CHECK_MSG(cUnsafe == 0, ("parameter goes on meanwhile: handed out without interrupt remapping\n"));
        }
        else
        {
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("parameter goes on meanwhile, allowed: %Rrc - %s\n", rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(cUnsafe != 0,
                              ("parameter goes on meanwhile, allowed: not handed out without interrupt remapping\n"));
        }
        tstFixtureTeardown();
    }

    /*
     * The same with the parameter of iommufd, which the kernel goes by each time
     * a function is bound or handed out: it goes on after the device model has
     * looked at it and before the kernel does.  The kernel hands the function
     * out, the device model looks once more and gives it back.  With the
     * IOMMUFD, and with the legacy interface on a kernel without the module
     * vfio_iommu_type1.
     */
    for (unsigned iVariant = 0; iVariant < 2 * 2; iVariant++)
    {
        bool const fLegacy = RT_BOOL(iVariant & 1);
        bool const fAllow  = RT_BOOL(iVariant & 2);

        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_fTstLegacy                = fLegacy;
        g_iTstUnsafeIrqsType1       = fLegacy ? -1 : 0;
        g_fTstNoIrqRemapping        = true;
        g_fTstUnsafeIrqsOnAtHandOut = true;
        g_fTstAllowUnsafeIrqs       = fAllow;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_fTstLegacy                = false;
        g_iTstUnsafeIrqsType1       = 0;
        g_fTstNoIrqRemapping        = false;
        g_fTstUnsafeIrqsOnAtHandOut = false;
        g_fTstAllowUnsafeIrqs       = false;
        if (!pDev)
        {
            RTTestIFailed("late parameter of iommufd, variant %u: no fake kernel: %Rrc", iVariant, rc);
            tstFixtureTeardown();
            break;
        }
        if (!fAllow)
        {
            RTTESTI_CHECK_MSG(rc == VERR_PERMISSION_DENIED,
                              ("late parameter of iommufd, variant %u: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), s_szIommufd) != NULL,
                              ("late parameter of iommufd, variant %u: the VM error does not name the file: %s\n",
                               iVariant, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0,
                              ("late parameter of iommufd, variant %u: the device is still open\n", iVariant));
            /* The kernel did hand it out, once, and without interrupt remapping. */
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 1,
                              ("late parameter of iommufd, variant %u: the device was opened %u times\n",
                               iVariant, tstVfioKrnlDevGetOpenTotal(pDev)));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetUnsafeHandOutCount() == 1,
                              ("late parameter of iommufd, variant %u: handed out without interrupt remapping %u times\n",
                               iVariant, tstVfioKrnlGetUnsafeHandOutCount()));
        }
        else
        {
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc),
                              ("late parameter of iommufd, variant %u: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetUnsafeHandOutCount() != 0,
                              ("late parameter of iommufd, variant %u: not handed out without interrupt remapping\n",
                               iVariant));
        }
        tstFixtureTeardown();
    }
}


/**
 * The host address of a function ends up in paths, so only a PCI address is
 * accepted for it.
 */
static void tstHostAddress(void)
{
    RTTestISub("Host address which is not a PCI address");

    static const char * const s_apszAddresses[] =
    {
        "",
        "0000:0a:00",
        "0000:0a:00.8",
        "0000:0a:00.1x",
        "000g:0a:00.1",
        "0000-0a-00.1",
        "../../../../tmp",
        "0000:0a:00.1/../../../../../tmp",
        "/dev/vfio/devices/vfio0"
    };
    for (uint32_t i = 0; i < RT_ELEMENTS(s_apszAddresses); i++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_pszTstHostAddressFun0 = s_apszAddresses[i];
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_pszTstHostAddressFun0 = NULL;
        RTTESTI_CHECK_MSG(rc == VERR_INVALID_PARAMETER, ("'%s': %Rrc - %s\n", s_apszAddresses[i], rc, tstPdmGetLastError()));
        if (pDev)
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("'%s': the device was opened\n", s_apszAddresses[i]));
        tstFixtureTeardown();
    }
}


/** Number of times the device stopped decoding memory while the guest still had
 * BAR0 mapped, counted by tstCmdRegOrderHook(). */
static uint32_t g_cTstDecodeOffWhileMapped = 0;

/**
 * @callback_method_impl{FNTSTVFIOCFGWRITE, Checks the state of the guest
 *      mapping of BAR0 whenever the command register of the device is written.}
 */
static DECLCALLBACK(void) tstCmdRegOrderHook(PTSTVFIODEV pDev, uint32_t offReg, size_t cb, void *pvUser)
{
    RT_NOREF(pvUser);
    if (   offReg <= VBOX_PCI_COMMAND
        && offReg + cb > VBOX_PCI_COMMAND)
    {
        uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
        if (   pbCfg
            && !(pbCfg[VBOX_PCI_COMMAND] & VBOX_PCI_COMMAND_MEMORY)
            && tstPdmIsMmio2Mapped(TST_BAR0_ADDR))
            g_cTstDecodeOffWhileMapped++;
    }
}


/**
 * The host kernel makes the mapping of a BAR unusable while the device doesn't
 * decode memory, so the guest has to have lost its mapping by the time the
 * device is told to stop decoding.
 */
static void tstCmdRegOrder(void)
{
    RTTestISub("Guest mappings are gone before the device stops decoding");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        g_cTstDecodeOffWhileMapped = 0;
        tstVfioKrnlSetCfgWriteHook(tstCmdRegOrderHook, NULL);

        /* Enable and disable memory decoding with a word write. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);
        RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 0, 2);
        RTTESTI_CHECK(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
        RTTESTI_CHECK_MSG(g_cTstDecodeOffWhileMapped == 0,
                          ("word write: the device stopped decoding %u time(s) with the BAR mapped\n", g_cTstDecodeOffWhileMapped));

        /* The same with a byte write, and with other bits changing along. */
        g_cTstDecodeOffWhileMapped = 0;
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 1);
        RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MASTER, 1);
        RTTESTI_CHECK(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
        RTTESTI_CHECK_MSG(g_cTstDecodeOffWhileMapped == 0,
                          ("byte write: the device stopped decoding %u time(s) with the BAR mapped\n", g_cTstDecodeOffWhileMapped));

        /* A reset of the VM with the BAR mapped. */
        g_cTstDecodeOffWhileMapped = 0;
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
        RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
        tstPdmReset();
        RTTESTI_CHECK(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
        RTTESTI_CHECK_MSG(g_cTstDecodeOffWhileMapped == 0,
                          ("reset: the device stopped decoding %u time(s) with the BAR mapped\n", g_cTstDecodeOffWhileMapped));

        tstVfioKrnlSetCfgWriteHook(NULL, NULL);
    }
    tstFixtureTeardown();
}


/**
 * A device with two functions which can't be reset on their own, like many
 * graphics cards: a reset of the VM resets the bus they are on.  If that isn't
 * possible either the functions are left disabled.
 */
static void tstResetFallback(void)
{
    RTTestISub("Reset of functions which can't be reset on their own");

    for (uint32_t iVariant = 0; iVariant < 2; iVariant++)
    {
        bool const    fBusResetWorks = iVariant == 0;
        uint16_t const fCmdActive    = VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER;
        TSTVFIODEVCFG aModels[2];
        tstModelInit(&aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
        tstModelInit(&aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
        tstModelSetU16(&aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
        for (uint32_t i = 0; i < RT_ELEMENTS(aModels); i++)
        {
            tstModelSetBar(&aModels[i], 0, _64K, PCI_ADDRESS_SPACE_MEM);
            aModels[i].acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
            tstModelAddExpCap(&aModels[i], TST_EXP_CAP_OFF);
            aModels[i].fNoFunctionReset = true;
            aModels[i].fNoBusReset      = !fBusResetWorks;
        }

        PTSTVFIODEV apDevs[2] = { NULL, NULL };
        int rc = tstFixtureSetup(aModels, RT_ELEMENTS(aModels), apDevs, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("variant %u: pci-vfio: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            tstPdmPowerOn();

            /* The guest sets both functions up. */
            for (uint8_t i = 0; i < RT_ELEMENTS(aModels); i++)
            {
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN + i, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR + i * _1M, 4);
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN + i, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
                RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR + i * _1M));
            }

            tstPdmReset();

            for (uint8_t i = 0; i < RT_ELEMENTS(aModels); i++)
            {
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetResetCount(apDevs[i]) == 0,
                                  ("variant %u, function %u: %u function reset(s)\n", iVariant, i,
                                   tstVfioKrnlDevGetResetCount(apDevs[i])));
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetBusResetCount(apDevs[i]) == (fBusResetWorks ? 1U : 0U),
                                  ("variant %u, function %u: %u bus reset(s)\n", iVariant, i,
                                   tstVfioKrnlDevGetBusResetCount(apDevs[i])));

                /* Reset or not, the function keeps quiet until the guest sets it up again. */
                uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(apDevs[i], VFIO_PCI_CONFIG_REGION_INDEX);
                RTTESTI_CHECK(pbCfg != NULL);
                if (pbCfg)
                    RTTESTI_CHECK_MSG(!(pbCfg[VBOX_PCI_COMMAND] & fCmdActive),
                                      ("variant %u, function %u: command register of the device %#x\n", iVariant, i,
                                       pbCfg[VBOX_PCI_COMMAND]));
                uint32_t const u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN + i, VBOX_PCI_COMMAND, 2);
                RTTESTI_CHECK_MSG(!(u32 & fCmdActive), ("variant %u, function %u: command register %#RX32\n", iVariant, i, u32));
                RTTESTI_CHECK(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR + i * _1M));
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetIrqCount(apDevs[i], VFIO_PCI_INTX_IRQ_INDEX) == 1,
                                  ("variant %u, function %u: INTx is not set up after the reset\n", iVariant, i));
            }

            /* Which works. */
            for (uint8_t i = 0; i < RT_ELEMENTS(aModels); i++)
            {
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN + i, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR + i * _1M, 4);
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN + i, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);
                RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR + i * _1M));
            }
        }
        tstFixtureTeardown();
    }
}


/**
 * Accesses to the trapped part of a memory BAR work without the mapping of the
 * BAR, which the host kernel takes away at times.
 */
static void tstTrappedAccessMappingGone(void)
{
    RTTestISub("Trapped BAR accesses don't need the mapping of the BAR");

    /* MSI-X table and pending bits in the BAR: their pages are trapped, the rest is mapped. */
    uint16_t const cVectors = 8;
    uint32_t const offTable = _8K;
    uint32_t const offPba   = _8K + _4K;
    uint32_t const offReg   = offTable + 0x100;
    TSTVFIODEVCFG Model;
    tstModelInit(&Model, TST_VFIO_NODE, 0x01 /* mass storage */, 0x08 /* non-volatile memory */);
    tstModelSetBar(&Model, 0, _16K, PCI_ADDRESS_SPACE_MEM);
    tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);
    tstModelAddMsixCap(&Model, TST_MSIX_CAP_OFF, cVectors, 0 /*iBar*/, offTable, offPba);

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);

        uint8_t *pbBar0 = (uint8_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR0_REGION_INDEX);
        RTTESTI_CHECK(pbBar0 != NULL);
        if (pbBar0)
        {
            static const uint8_t s_abDevice[4]  = { 0x22, 0x22, 0x22, 0x22 };
            static const uint8_t s_abWritten[4] = { 0x33, 0x33, 0x33, 0x33 };
            memcpy(&pbBar0[offReg], s_abDevice, sizeof(s_abDevice));

            tstVfioKrnlDevProtectMappings(pDev, true);

            /* A device register in the page of the MSI-X table. */
            uint32_t u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offReg, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_C(0x22222222), ("read %#RX32 from the register behind the table\n", u32));
            RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + offReg + 4, s_abWritten, sizeof(s_abWritten)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(!memcmp(&pbBar0[offReg + 4], s_abWritten, sizeof(s_abWritten)),
                              ("the device sees %.4Rhxs in the register behind the table\n", &pbBar0[offReg + 4]));

            /* The MSI-X table of the guest. */
            u32 = UINT32_C(0xfee00000);
            RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + offTable, &u32, sizeof(u32)), VINF_SUCCESS);
            u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offTable, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_C(0xfee00000), ("read %#RX32 from the MSI-X table\n", u32));

            tstVfioKrnlDevProtectMappings(pDev, false);
        }
    }
    tstFixtureTeardown();
}


/**
 * A device node which does not exist fails the VM construction cleanly.
 */
static void tstUnknownNode(void)
{
    RTTestISub("Unknown device node");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, "/dev/vfio/devices/vfio99");
    RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("the constructor succeeded: %Rrc\n", rc));
    RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("no VM error was set\n"));
    if (pDev)
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
    tstFixtureTeardown();
}


/**
 * MSI: the guest can ask for any number of vectors, the device only ever gets
 * as many as it has.
 */
static void tstMsiVectorCount(void)
{
    RTTestISub("MSI vector count");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        uint32_t const cDevVectors = Model.acIrqs[VFIO_PCI_MSI_IRQ_INDEX];
        uint32_t const fMsgCtrl    =   tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2)
                                     & ~(uint32_t)(VBOX_PCI_MSI_FLAGS_QSIZE | VBOX_PCI_MSI_FLAGS_ENABLE);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4040, 2);

        /* Go through all encodings of the Multiple Message Enable field, including the reserved ones. */
        for (uint32_t uMme = 0; uMme < 8; uMme++)
        {
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl, 2);
            uint32_t cEnabled = tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX);
            RTTESTI_CHECK_MSG(cEnabled == 0, ("uMme=%u: %u vector(s) enabled after disabling MSI\n", uMme, cEnabled));

            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | (uMme << 4) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
            uint32_t const cExpected = RT_MIN(RT_BIT_32(uMme), cDevVectors);
            cEnabled = tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX);
            RTTESTI_CHECK_MSG(cEnabled == cExpected, ("uMme=%u: %u vector(s) enabled, expected %u\n", uMme, cEnabled, cExpected));
        }

        /* Interrupts still arrive. */
        uint32_t const cMsisBefore = tstPdmMsiGetCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("the MSI did not arrive\n"));
    }
    tstFixtureTeardown();
}


/**
 * MSI-X: a device with more vectors than MSI allows, table and PBA in a BAR
 * of their own.  Every vector reaches the interrupt controller with the
 * address and data the guest has put into the table.
 */
static void tstMsixDedicatedBar(void)
{
    RTTestISub("MSI-X, 64 vectors, dedicated BAR");

    static const uint16_t s_aidxVectors[] = { 0, 1, 31, 32, 33, 40, 63 };
    uint16_t const        cVectors        = 64;

    TSTVFIODEVCFG Model;
    tstModelInitMsixDedicatedBar(&Model, cVectors);

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* The capability is presented to the guest with the table size of the device. */
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF, 1) == VBOX_PCI_CAP_ID_MSIX);
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, 2);
        RTTESTI_CHECK_MSG((fMsgCtrl & 0x7ff) == (uint32_t)cVectors - 1, ("message control %#RX32\n", fMsgCtrl));

        /* Map the BAR with the table and fill in all entries, unmasked. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0 + 2 * 4, TST_MSIX_BAR_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);
        for (uint32_t i = 0; i < cVectors; i++)
        {
            uint32_t const au32Entry[4] = { UINT32_C(0xfee00000), 0, UINT32_C(0x4000) + i, 0 };
            for (uint32_t j = 0; j < RT_ELEMENTS(au32Entry); j++)
                RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_MSIX_BAR_ADDR + i * 16 + j * 4, &au32Entry[j], 4), VINF_SUCCESS);
        }

        /* Enable MSI-X. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, fMsgCtrl | RT_BIT_32(15), 2);
        uint32_t const cEnabled = tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSIX_IRQ_INDEX);
        RTTESTI_CHECK_MSG(cEnabled == cVectors, ("%u vector(s) enabled on the device\n", cEnabled));

        /* Raise a few of them, on both sides of the MSI vector limit. */
        for (uint32_t i = 0; i < RT_ELEMENTS(s_aidxVectors); i++)
        {
            uint32_t const cMsisBefore = tstPdmMsiGetCount();
            rc = tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSIX_IRQ_INDEX, s_aidxVectors[i]);
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("vector %u: trigger failed with %Rrc\n", s_aidxVectors[i], rc));
            if (RT_FAILURE(rc))
                continue;
            RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("vector %u did not arrive\n", s_aidxVectors[i]));
            TSTPDMMSI Msi;
            if (tstPdmMsiGet(cMsisBefore, &Msi))
            {
                RTTESTI_CHECK_MSG(Msi.uAddr == UINT64_C(0xfee00000), ("vector %u: address %#RX64\n", s_aidxVectors[i], Msi.uAddr));
                RTTESTI_CHECK_MSG(Msi.uData == UINT32_C(0x4000) + s_aidxVectors[i],
                                  ("vector %u: data %#RX32\n", s_aidxVectors[i], Msi.uData));
            }
        }
    }
    tstFixtureTeardown();
}


/**
 * Writes an MSI-X table entry the way a guest does, with four 32-bit accesses.
 *
 * @param   GCPhysTable         Where the table is mapped.
 * @param   idxVector           The entry to write.
 * @param   uData               The message data.
 * @param   fMasked             Whether the vector is masked.
 */
static void tstGuestWriteMsixEntry(RTGCPHYS GCPhysTable, uint32_t idxVector, uint32_t uData, bool fMasked)
{
    uint32_t const au32Entry[4] = { UINT32_C(0xfee00000), 0, uData, fMasked ? UINT32_C(1) : UINT32_C(0) };
    for (uint32_t i = 0; i < RT_ELEMENTS(au32Entry); i++)
        RTTESTI_CHECK_RC(tstPdmPhysWrite(GCPhysTable + idxVector * 16 + i * 4, &au32Entry[i], sizeof(uint32_t)), VINF_SUCCESS);
}


/**
 * Lets the device raise an MSI-X interrupt and checks that it arrives with the
 * expected message data.
 *
 * @param   pDev                The PCI function of the fake kernel.
 * @param   idxVector           The vector to raise.
 * @param   uDataExpected       The message data expected.
 */
static void tstMsixTriggerAndCheck(PTSTVFIODEV pDev, uint32_t idxVector, uint32_t uDataExpected)
{
    uint32_t const cMsisBefore = tstPdmMsiGetCount();
    int rc = tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSIX_IRQ_INDEX, idxVector);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("vector %u: trigger failed with %Rrc\n", idxVector, rc));
    if (RT_FAILURE(rc))
        return;
    RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("vector %u did not arrive\n", idxVector));
    TSTPDMMSI Msi;
    if (tstPdmMsiGet(cMsisBefore, &Msi))
    {
        RTTESTI_CHECK_MSG(Msi.uAddr == UINT64_C(0xfee00000), ("vector %u: address %#RX64\n", idxVector, Msi.uAddr));
        RTTESTI_CHECK_MSG(Msi.uData == uDataExpected, ("vector %u: data %#RX32, expected %#RX32\n", idxVector, Msi.uData, uDataExpected));
    }
    else
        RTTestIFailed("vector %u: the interrupt is not among those which are kept for a look, %u came so far\n",
                      idxVector, tstPdmMsiGetCount());
}


/**
 * Lets the device raise an MSI-X interrupt which must not reach the guest now.
 *
 * @param   pDev                The PCI function of the fake kernel.
 * @param   idxVector           The vector to raise.
 */
static void tstMsixTriggerAndCheckHeldBack(PTSTVFIODEV pDev, uint32_t idxVector)
{
    uint32_t const cMsisBefore = tstPdmMsiGetCount();
    RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSIX_IRQ_INDEX, idxVector), VINF_SUCCESS);
    RTTESTI_CHECK_MSG(!tstPdmMsiWait(cMsisBefore + 1, 250 /*ms*/), ("vector %u was delivered although it is masked\n", idxVector));
}


/**
 * MSI-X with the table and the pending bit array inside a BAR which also holds
 * device registers, as most devices have it:
 *      - The guest sees the BAR with the size and the layout of the device.
 *      - The table the guest writes is not the one of the physical device.
 *      - Interrupts arrive with what the guest has put into its table.
 *      - Device registers next to the table and elsewhere in the BAR work.
 *      - Masked vectors are held back, show up in the pending bit array and
 *        get delivered when unmasked; same for the function mask.
 */
static void tstMsixSharedBar(void)
{
    RTTestISub("MSI-X, table and PBA inside a BAR with device registers");

    uint16_t const cVectors = 8;
    uint32_t const cbBar    = _16K;
    uint32_t const offTable = _8K;
    uint32_t const offPba   = _8K + _4K;

    TSTVFIODEVCFG Model;
    tstModelInit(&Model, TST_VFIO_NODE, 0x01 /* mass storage */, 0x08 /* non-volatile memory */);
    tstModelSetBar(&Model, 0, cbBar, PCI_ADDRESS_SPACE_MEM);
    tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);
    tstModelAddMsixCap(&Model, TST_MSIX_CAP_OFF, cVectors, 0 /*iBar*/, offTable, offPba);

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* What the physical device has in its table and next to it. */
        uint8_t *pbBar0 = (uint8_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR0_REGION_INDEX);
        if (!pbBar0)
        {
            RTTestIFailed("no access to BAR0 of the device model");
            tstFixtureTeardown();
            return;
        }
        memset(&pbBar0[offTable], 0xa5, cVectors * 16);
        *(uint32_t *)&pbBar0[0x10]             = UINT32_C(0x11111111);
        *(uint32_t *)&pbBar0[offTable + 0x100] = UINT32_C(0x22222222);

        /* The capability and the BAR look like on the physical device. */
        uint32_t u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 4, 4);
        RTTESTI_CHECK_MSG(u32 == offTable, ("table offset/BIR %#RX32\n", u32));
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 8, 4);
        RTTESTI_CHECK_MSG(u32 == offPba, ("PBA offset/BIR %#RX32\n", u32));
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, UINT32_MAX, 4);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, 4);
        RTTESTI_CHECK_MSG(u32 == ~(cbBar - 1), ("BAR0 sizing returned %#RX32\n", u32));
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);

        /* Device registers: far away from the table and in the same page as the table. */
        u32 = 0;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + 0x10, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0x11111111), ("read %#RX32 from the register at 0x10\n", u32));
        u32 = 0;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offTable + 0x100, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0x22222222), ("read %#RX32 from the register behind the table\n", u32));
        u32 = UINT32_C(0x33333333);
        RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + offTable + 0x104, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(*(uint32_t *)&pbBar0[offTable + 0x104] == UINT32_C(0x33333333),
                          ("the device sees %#RX32 in the register behind the table\n", *(uint32_t *)&pbBar0[offTable + 0x104]));

        /*
         * Right behind the table and the pending bits: the first byte there belongs to the
         * device, and an access reaching across the end is split between the two.
         */
        uint32_t const offTableEnd = offTable + cVectors * 16;
        uint32_t const offPbaEnd   = offPba + 8;
        pbBar0[offTableEnd]     = 0x55;
        pbBar0[offTableEnd + 1] = 0x66;
        pbBar0[offPbaEnd]       = 0x77;
        pbBar0[offPbaEnd + 1]   = 0x88;
        uint8_t bEdge = 0;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offTableEnd, &bEdge, sizeof(bEdge)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(bEdge == 0x55, ("read %#x from the byte behind the table\n", bEdge));
        u32 = UINT32_MAX;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offTableEnd - 2, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0x66550000), ("read %#RX32 across the end of the table\n", u32));
        bEdge = 0;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offPbaEnd, &bEdge, sizeof(bEdge)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(bEdge == 0x77, ("read %#x from the byte behind the pending bits\n", bEdge));
        u32 = UINT32_MAX;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offPbaEnd - 2, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0x88770000), ("read %#RX32 across the end of the pending bits\n", u32));
        static const uint8_t s_abAcross[4] = { 0xff, 0xff, 0xee, 0xdd };
        RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + offTableEnd - 2, s_abAcross, sizeof(s_abAcross)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(   pbBar0[offTableEnd - 2] == 0xa5 && pbBar0[offTableEnd - 1] == 0xa5
                          && pbBar0[offTableEnd]     == 0xee && pbBar0[offTableEnd + 1] == 0xdd,
                          ("the device has %.4Rhxs around the end of the table after a write across it\n",
                           &pbBar0[offTableEnd - 2]));
        RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + offPbaEnd - 2, s_abAcross, sizeof(s_abAcross)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(pbBar0[offPbaEnd] == 0xee && pbBar0[offPbaEnd + 1] == 0xdd,
                          ("the device has %.2Rhxs behind the pending bits after a write across their end\n", &pbBar0[offPbaEnd]));

        /* All vectors start out masked.  Fill in the table, leaving vector 2 masked. */
        u32 = 0;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offTable + 12, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u32 == 1, ("vector control of entry 0 is %#RX32 initially\n", u32));
        for (uint32_t i = 0; i < cVectors; i++)
            tstGuestWriteMsixEntry(TST_BAR0_ADDR + offTable, i, UINT32_C(0x4000) + i, i == 2 /*fMasked*/);

        /* The guest reads back what it wrote, and the table of the physical device is untouched. */
        u32 = 0;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offTable + 3 * 16 + 8, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0x4003), ("read %#RX32 as message data of entry 3\n", u32));
        bool fTouched = false;
        for (uint32_t off = 0; off < (uint32_t)cVectors * 16; off++)
            fTouched |= pbBar0[offTable + off] != 0xa5;
        RTTESTI_CHECK_MSG(!fTouched, ("the guest wrote to the MSI-X table of the physical device\n"));

        /* Enable MSI-X; unmasked vectors arrive with the guest's message. */
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSIX_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSIX_IRQ_INDEX) == cVectors);
        tstMsixTriggerAndCheck(pDev, 0, UINT32_C(0x4000));
        tstMsixTriggerAndCheck(pDev, 7, UINT32_C(0x4007));

        /* The masked vector is held back, shows up as pending and gets delivered when the guest unmasks it. */
        uint64_t u64Pba = UINT64_MAX;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offPba, &u64Pba, sizeof(u64Pba)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u64Pba == 0, ("pending bits %#RX64 before anything is pending\n", u64Pba));
        tstMsixTriggerAndCheckHeldBack(pDev, 2);
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offPba, &u64Pba, sizeof(u64Pba)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u64Pba == RT_BIT_64(2), ("pending bits %#RX64 with vector 2 pending\n", u64Pba));
        uint32_t cMsisBefore = tstPdmMsiGetCount();
        u32 = 0;
        RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + offTable + 2 * 16 + 12, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("vector 2 was not delivered when unmasked\n"));
        TSTPDMMSI Msi;
        if (tstPdmMsiGet(cMsisBefore, &Msi))
            RTTESTI_CHECK_MSG(Msi.uData == UINT32_C(0x4002), ("vector 2: data %#RX32\n", Msi.uData));
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offPba, &u64Pba, sizeof(u64Pba)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u64Pba == 0, ("pending bits %#RX64 after the delivery\n", u64Pba));

        /* Same with the function mask. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2,
                          fMsgCtrl | VBOX_PCI_MSIX_FLAGS_ENABLE | VBOX_PCI_MSIX_FLAGS_FUNCMASK, 2);
        tstMsixTriggerAndCheckHeldBack(pDev, 5);
        cMsisBefore = tstPdmMsiGetCount();
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSIX_FLAGS_ENABLE, 2);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("vector 5 was not delivered when the function got unmasked\n"));
        if (tstPdmMsiGet(cMsisBefore, &Msi))
            RTTESTI_CHECK_MSG(Msi.uData == UINT32_C(0x4005), ("vector 5: data %#RX32\n", Msi.uData));

        /* The guest can't change the pending bits. */
        u64Pba = UINT64_MAX;
        RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + offPba, &u64Pba, sizeof(u64Pba)), VINF_SUCCESS);
        u64Pba = UINT64_MAX;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + offPba, &u64Pba, sizeof(u64Pba)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u64Pba == 0, ("pending bits %#RX64 after the guest wrote to them\n", u64Pba));
    }
    tstFixtureTeardown();
}


/**
 * Capabilities chained from high to low offsets: the guest sees them in the
 * order the device has them.
 */
static void tstCapsDescending(void)
{
    RTTestISub("Capability list from high to low offsets");

    TSTVFIODEVCFG Model;
    tstModelInit(&Model, TST_VFIO_NODE, VBOX_PCI_CLASS_NETWORK, 0x00 /* Ethernet */);
    tstModelSetBar(&Model, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    Model.acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
    tstModelAddExpCap(&Model, 0xb0);
    tstModelAddMsiCap(&Model, TST_MSI_CAP_OFF, 0 /*cVectorsLog2*/, true /*f64Bit*/, false /*fMaskable*/);

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_CAPABILITY_LIST, 1) == 0xb0);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, 0xb0, 1) == VBOX_PCI_CAP_ID_EXP);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, 0xb1, 1) == TST_MSI_CAP_OFF);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF, 1) == VBOX_PCI_CAP_ID_MSI);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 1, 1) == 0);
    }
    tstFixtureTeardown();
}


/**
 * A capability list which loops fails the VM construction instead of hanging it.
 */
static void tstCapsLoop(void)
{
    RTTestISub("Capability list which loops");

    static const uint8_t s_abPmBody[6] = { 0x03, 0x00, 0x00, 0x00, 0x00, 0x00 };
    TSTVFIODEVCFG Model;
    tstModelInit(&Model, TST_VFIO_NODE, VBOX_PCI_CLASS_NETWORK, 0x00 /* Ethernet */);
    tstModelSetBar(&Model, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    Model.acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
    tstModelAddCap(&Model, 0x40, 0x01 /* power management */, s_abPmBody, sizeof(s_abPmBody));
    tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);
    Model.abCfg[TST_EXP_CAP_OFF + 1] = 0x40; /* back to the first one */

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("the constructor succeeded: %Rrc\n", rc));
    RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("no VM error was set\n"));
    tstFixtureTeardown();
}


/**
 * An extended capability list which loops fails the VM construction instead
 * of hanging it.
 */
static void tstExtCapsLoop(void)
{
    RTTestISub("Extended capability list which loops");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    Model.cbCfg = 4096;
    tstModelSetU32(&Model, 0x100, UINT32_C(0x0001) | RT_BIT_32(16) | (UINT32_C(0x140) << 20)); /* advanced error reporting */
    tstModelSetU32(&Model, 0x140, UINT32_C(0x0003) | RT_BIT_32(16) | (UINT32_C(0x100) << 20)); /* device serial number */

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("the constructor succeeded: %Rrc\n", rc));
    RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("no VM error was set\n"));
    tstFixtureTeardown();
}


/**
 * The smallest MSI capability there is, 32-bit address and no masking, with
 * another capability right behind it: the guest gets MSI with that layout and
 * the neighbour stays what it is.
 */
static void tstMsiSmallLayout(void)
{
    RTTestISub("32-bit MSI without masking, followed by another capability");

    uint8_t const        offVendorCap      = TST_MSI_CAP_OFF + 12;
    static const uint8_t s_abVendorBody[6] = { 8 /* length */, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5 };
    TSTVFIODEVCFG Model;
    tstModelInit(&Model, TST_VFIO_NODE, VBOX_PCI_CLASS_NETWORK, 0x00 /* Ethernet */);
    tstModelSetBar(&Model, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    Model.acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
    tstModelAddMsiCap(&Model, TST_MSI_CAP_OFF, 0 /*cVectorsLog2*/, false /*f64Bit*/, false /*fMaskable*/);
    tstModelAddCap(&Model, offVendorCap, 0x09 /* vendor specific */, s_abVendorBody, sizeof(s_abVendorBody));
    tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* The guest sees the layout of the device. */
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
        RTTESTI_CHECK_MSG(!(fMsgCtrl & (VBOX_PCI_MSI_FLAGS_64BIT | VBOX_PCI_MSI_FLAGS_MASKBIT | VBOX_PCI_MSI_FLAGS_ENABLE)),
                          ("message control %#RX32\n", fMsgCtrl));
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 1, 1) == offVendorCap);

        /* The vendor capability behind it is the one of the device. */
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, offVendorCap, 1) == 0x09);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, offVendorCap + 1, 1) == TST_EXP_CAP_OFF);
        uint32_t u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, offVendorCap + 4, 4);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0xa5a4a3a2), ("read %#RX32 from the vendor capability\n", u32));

        /* Reading through the whole config space with every access width works. */
        for (uint32_t off = 0; off < 256; off++)
        {
            tstPdmPciCfgRead(0, TST_PCI_DEVFN, off, 1);
            if (!(off & 1))
                tstPdmPciCfgRead(0, TST_PCI_DEVFN, off, 2);
            if (!(off & 3))
                tstPdmPciCfgRead(0, TST_PCI_DEVFN, off, 4);
        }

        /* MSI works with this layout: address at +4, data at +8. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4, UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8, 0x4043, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1);
        uint32_t const cMsisBefore = tstPdmMsiGetCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("the MSI did not arrive\n"));
        TSTPDMMSI Msi;
        if (tstPdmMsiGet(cMsisBefore, &Msi))
        {
            RTTESTI_CHECK_MSG(Msi.uAddr == UINT64_C(0xfee00000), ("address %#RX64\n", Msi.uAddr));
            RTTESTI_CHECK_MSG(Msi.uData == 0x4043, ("data %#RX32\n", Msi.uData));
        }

        /* None of this has changed the vendor capability of the device. */
        uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
        RTTESTI_CHECK(pbCfg != NULL);
        if (pbCfg)
            RTTESTI_CHECK_MSG(!memcmp(&pbCfg[offVendorCap + 2], s_abVendorBody, sizeof(s_abVendorBody)),
                              ("the vendor capability of the device was changed: %.6Rhxs\n", &pbCfg[offVendorCap + 2]));
    }
    tstFixtureTeardown();
}


/**
 * MSI with per-vector masking and several vectors: the vector number ends up
 * in the message data, masked vectors are held back, show up in the pending
 * bits and get delivered when unmasked.
 */
static void tstMsiMasking(void)
{
    RTTestISub("MSI with several vectors and per-vector masking");

    /* The default model has a 64-bit MSI capability with masking: mask bits at +16, pending bits at +20. */
    uint32_t const offMask    = TST_MSI_CAP_OFF + 16;
    uint32_t const offPending = TST_MSI_CAP_OFF + 20;
    TSTVFIODEVCFG  Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* The guest is offered the four vectors of the device. */
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
        RTTESTI_CHECK_MSG(   (fMsgCtrl & (VBOX_PCI_MSI_FLAGS_QMASK | VBOX_PCI_MSI_FLAGS_QSIZE | VBOX_PCI_MSI_FLAGS_ENABLE))
                          == (2 << 1), ("message control %#RX32\n", fMsgCtrl));

        /* Program the message, mask vector 1 and enable MSI with all four vectors. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4040, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, offMask, RT_BIT_32(1), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | (2 << 4) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 4);

        /* Unmasked vectors arrive with the vector number in the low bits of the message data. */
        static const uint8_t s_aidxVectors[] = { 0, 3, 2 };
        TSTPDMMSI Msi;
        for (uint32_t i = 0; i < RT_ELEMENTS(s_aidxVectors); i++)
        {
            uint32_t const cMsisBefore = tstPdmMsiGetCount();
            RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, s_aidxVectors[i]), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("vector %u did not arrive\n", s_aidxVectors[i]));
            if (tstPdmMsiGet(cMsisBefore, &Msi))
                RTTESTI_CHECK_MSG(Msi.uData == UINT32_C(0x4040) + s_aidxVectors[i],
                                  ("vector %u: data %#RX32\n", s_aidxVectors[i], Msi.uData));
        }

        /* The masked one is held back and shows up as pending, which the guest can't change. */
        uint32_t cMsisBefore = tstPdmMsiGetCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 1), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(!tstPdmMsiWait(cMsisBefore + 1, 250 /*ms*/), ("vector 1 was delivered although it is masked\n"));
        uint32_t u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, offPending, 4);
        RTTESTI_CHECK_MSG(u32 == RT_BIT_32(1), ("pending bits %#RX32 with vector 1 pending\n", u32));
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, offPending, 0, 4);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, offPending, 4);
        RTTESTI_CHECK_MSG(u32 == RT_BIT_32(1), ("pending bits %#RX32 after the guest wrote to them\n", u32));

        /* Unmasking delivers it. */
        cMsisBefore = tstPdmMsiGetCount();
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, offMask, 0, 4);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("vector 1 was not delivered when unmasked\n"));
        if (tstPdmMsiGet(cMsisBefore, &Msi))
            RTTESTI_CHECK_MSG(Msi.uData == UINT32_C(0x4041), ("vector 1: data %#RX32\n", Msi.uData));
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, offPending, 4);
        RTTESTI_CHECK_MSG(u32 == 0, ("pending bits %#RX32 after the delivery\n", u32));

        /* There are only mask bits for the vectors the device has. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, offMask, UINT32_MAX, 4);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, offMask, 4);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0xf), ("mask bits %#RX32\n", u32));
    }
    tstFixtureTeardown();
}


/**
 * Config space writes of every width do what they should to the registers
 * they cover, also when they cover several registers or only a part of one.
 */
static void tstCfgWriteWidths(void)
{
    RTTestISub("Config space writes of all widths");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* A dword write covering the command and the status register enables memory decoding. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 4);
        uint32_t u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 2);
        RTTESTI_CHECK_MSG(u32 & VBOX_PCI_COMMAND_MEMORY, ("command register %#RX32\n", u32));
        uint32_t *pau32Bar0 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR0_REGION_INDEX);
        RTTESTI_CHECK(pau32Bar0 != NULL);
        if (pau32Bar0)
        {
            pau32Bar0[0] = UINT32_C(0x88888888);
            u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_C(0x88888888), ("read %#RX32 from BAR0\n", u32));
        }

        /* A byte write to the upper half of the command register disables INTx and leaves the lower half alone. */
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND + 1, VBOX_PCI_COMMAND_INTX_DISABLE >> 8, 1);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 2);
        RTTESTI_CHECK_MSG(   (u32 & (VBOX_PCI_COMMAND_INTX_DISABLE | VBOX_PCI_COMMAND_MEMORY))
                          == (VBOX_PCI_COMMAND_INTX_DISABLE | VBOX_PCI_COMMAND_MEMORY), ("command register %#RX32\n", u32));
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 0);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND + 1, 0, 1);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1);

        /* A byte write to the lower half of the MSI message control register enables MSI. */
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, (fMsgCtrl & 0xff) | VBOX_PCI_MSI_FLAGS_ENABLE, 1);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
        RTTESTI_CHECK_MSG(u32 == (fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE), ("message control %#RX32\n", u32));
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 0);

        /* A dword write covering the capability header and the message control register disables MSI
           again and changes nothing else. */
        uint32_t const u32CapHdr = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF, UINT32_MAX & ~((uint32_t)VBOX_PCI_MSI_FLAGS_ENABLE << 16), 4);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF, 4);
        RTTESTI_CHECK_MSG(   (u32 & UINT32_C(0xffff)) == (u32CapHdr & UINT32_C(0xffff))
                          && !(u32 & ((uint32_t)VBOX_PCI_MSI_FLAGS_ENABLE << 16))
                          && ((u32 >> 16) & (VBOX_PCI_MSI_FLAGS_QMASK | VBOX_PCI_MSI_FLAGS_64BIT | VBOX_PCI_MSI_FLAGS_MASKBIT))
                             == (fMsgCtrl & (VBOX_PCI_MSI_FLAGS_QMASK | VBOX_PCI_MSI_FLAGS_64BIT | VBOX_PCI_MSI_FLAGS_MASKBIT)),
                          ("capability header and message control %#RX32, was %#RX32\n", u32, u32CapHdr));
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 0);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1);

        /* A dword write covering the message data and the reserved word behind it sets the message data. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, UINT32_C(0xffff4044), 4);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 4);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0x4044), ("message data and reserved word %#RX32\n", u32));

        /* The interrupt line register can be written on its own and together with its read-only neighbours. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_INTERRUPT_LINE, 0x0b, 1);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_INTERRUPT_LINE, 1) == 0x0b);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_INTERRUPT_LINE, UINT32_C(0xffffff05), 4);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_INTERRUPT_LINE, 2);
        RTTESTI_CHECK_MSG(u32 == UINT32_C(0x0105), ("interrupt line and pin %#RX32\n", u32));
    }
    tstFixtureTeardown();
}


/**
 * A device with two functions: both show up with their own identity and each
 * BAR belongs to the function which has it.
 */
static void tstMultiFunction(void)
{
    RTTestISub("Two functions, each with a memory BAR");

    uint32_t const    acbBar0[2]      = { _64K, _16K };
    uint32_t const    aGCPhysBar0[2]  = { TST_BAR0_ADDR, TST_BAR0_ADDR + _1M };
    uint32_t const    au32Pattern[2]  = { UINT32_C(0xf00d0000), UINT32_C(0xf00d0001) };
    TSTVFIODEVCFG     aModels[2];
    tstModelInit(&aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
    tstModelInit(&aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
    tstModelSetU16(&aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
    for (uint32_t i = 0; i < RT_ELEMENTS(aModels); i++)
    {
        tstModelSetBar(&aModels[i], 0, acbBar0[i], PCI_ADDRESS_SPACE_MEM);
        tstModelAddExpCap(&aModels[i], TST_EXP_CAP_OFF);
    }

    PTSTVFIODEV apDevs[2] = { NULL, NULL };
    int rc = tstFixtureSetup(aModels, RT_ELEMENTS(aModels), apDevs, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* Both functions are there and function 0 tells the guest to look for more. */
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN,     VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN + 1, VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID + 1);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN,     VBOX_PCI_HEADER_TYPE, 1) & 0x80);

        for (uint8_t i = 0; i < RT_ELEMENTS(aModels); i++)
        {
            /* The BAR has the size it has on this function ... */
            uint8_t const uDevFn = TST_PCI_DEVFN + i;
            tstPdmPciCfgWrite(0, uDevFn, VBOX_PCI_BASE_ADDRESS_0, UINT32_MAX, 4);
            uint32_t u32 = tstPdmPciCfgRead(0, uDevFn, VBOX_PCI_BASE_ADDRESS_0, 4);
            RTTESTI_CHECK_MSG(u32 == ~(acbBar0[i] - 1), ("function %u: BAR0 sizing returned %#RX32\n", i, u32));
            tstPdmPciCfgWrite(0, uDevFn, VBOX_PCI_BASE_ADDRESS_0, aGCPhysBar0[i], 4);
            tstPdmPciCfgWrite(0, uDevFn, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);

            /* ... and shows the memory of this function. */
            uint32_t *pau32Bar0 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(apDevs[i], VFIO_PCI_BAR0_REGION_INDEX);
            RTTESTI_CHECK(pau32Bar0 != NULL);
            if (pau32Bar0)
            {
                pau32Bar0[1] = au32Pattern[i];
                u32 = 0;
                RTTESTI_CHECK_RC(tstPdmPhysRead(aGCPhysBar0[i] + 4, &u32, sizeof(u32)), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(u32 == au32Pattern[i], ("function %u: read %#RX32 from BAR0\n", i, u32));
            }
        }
    }
    tstFixtureTeardown();
}


/**
 * A BAR which VFIO does not allow to map, a small one at that: the guest
 * reaches the device registers nevertheless, and nothing behind the BAR.
 */
static void tstUnmappableBar(void)
{
    RTTestISub("BAR which can't be mapped");

    uint32_t const cbBar1     = 256;
    uint32_t const GCPhysBar1 = TST_BAR0_ADDR + _1M;
    TSTVFIODEVCFG  Model;
    tstModelInitDefault(&Model);
    tstModelSetBar(&Model, 1, cbBar1, PCI_ADDRESS_SPACE_MEM);
    Model.aRegions[1].fFlags &= ~(uint32_t)VFIO_REGION_INFO_FLAG_MMAP;

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0 + 4, GCPhysBar1, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);

        /* The test maps a whole page of the model, of which the first 256 bytes are the BAR. */
        uint32_t *pau32Bar1 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR1_REGION_INDEX);
        RTTESTI_CHECK(pau32Bar1 != NULL);
        if (pau32Bar1)
        {
            /* Reads and writes reach the device with the width the guest uses. */
            pau32Bar1[4] = UINT32_C(0x44444444);
            uint32_t u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(GCPhysBar1 + 16, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_C(0x44444444), ("read %#RX32 from BAR1\n", u32));
            u32 = UINT32_C(0x55555555);
            RTTESTI_CHECK_RC(tstPdmPhysWrite(GCPhysBar1 + 32, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(pau32Bar1[8] == UINT32_C(0x55555555), ("the device sees %#RX32 in BAR1\n", pau32Bar1[8]));
            uint8_t b = 0x66;
            RTTESTI_CHECK_RC(tstPdmPhysWrite(GCPhysBar1 + 37, &b, sizeof(b)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(pau32Bar1[9] == UINT32_C(0x00006600), ("the device sees %#RX32 after a byte write\n", pau32Bar1[9]));

            /* The guest sees a page, but there is nothing behind the BAR and nothing it could change there. */
            pau32Bar1[cbBar1 / 4] = UINT32_C(0x77777777);
            u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(GCPhysBar1 + cbBar1, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_MAX, ("read %#RX32 from behind BAR1\n", u32));
            u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysWrite(GCPhysBar1 + cbBar1, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(pau32Bar1[cbBar1 / 4] == UINT32_C(0x77777777),
                              ("a guest write behind BAR1 changed the device memory to %#RX32\n", pau32Bar1[cbBar1 / 4]));
        }
    }
    tstFixtureTeardown();
}


/**
 * Reset with MSI enabled: the device gets reset, MSI is off afterwards on both
 * sides and works again when the guest enables it anew.
 */
static void tstResetMsi(void)
{
    RTTestISub("Reset with MSI enabled");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        uint32_t const fMsgCtrl =   tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2)
                                  & ~(uint32_t)(VBOX_PCI_MSI_FLAGS_QSIZE | VBOX_PCI_MSI_FLAGS_ENABLE);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1);

        uint32_t const cResetsBefore = tstVfioKrnlDevGetResetCount(pDev);
        tstPdmReset();
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetResetCount(pDev) == cResetsBefore + 1,
                          ("%u device reset(s)\n", tstVfioKrnlDevGetResetCount(pDev) - cResetsBefore));

        /* The guest sees MSI disabled and the device does not have it set up any more. */
        RTTESTI_CHECK(!(tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2) & VBOX_PCI_MSI_FLAGS_ENABLE));
        uint32_t const cEnabled = tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX);
        RTTESTI_CHECK_MSG(cEnabled == 0, ("%u MSI vector(s) enabled on the device after the reset\n", cEnabled));

        /* Enabling it again works and interrupts arrive. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4042, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1);
        uint32_t const cMsisBefore = tstPdmMsiGetCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("the MSI did not arrive\n"));
    }
    tstFixtureTeardown();
}


/**
 * Reset with MSI-X enabled: MSI-X is off afterwards on both sides and all
 * vectors are masked.
 */
static void tstResetMsix(void)
{
    RTTestISub("Reset with MSI-X enabled");

    uint16_t const cVectors = 8;
    TSTVFIODEVCFG  Model;
    tstModelInitMsixDedicatedBar(&Model, cVectors);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* Map the table, unmask vector 0 and enable MSI-X. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0 + 2 * 4, TST_MSIX_BAR_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);
        uint32_t u32 = 0;
        RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_MSIX_BAR_ADDR + 12, &u32, sizeof(u32)), VINF_SUCCESS);
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSIX_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSIX_IRQ_INDEX) == cVectors);

        tstPdmReset();

        /* The guest sees MSI-X disabled with the table size intact, and the device does not have it set up any more. */
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, 2);
        RTTESTI_CHECK_MSG(u32 == (uint32_t)cVectors - 1, ("message control %#RX32 after the reset\n", u32));
        uint32_t const cEnabled = tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSIX_IRQ_INDEX);
        RTTESTI_CHECK_MSG(cEnabled == 0, ("%u MSI-X vector(s) enabled on the device after the reset\n", cEnabled));

        /* The vector unmasked before the reset is masked again; map the table where the tests want it to look. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 0, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0 + 2 * 4, TST_MSIX_BAR_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);
        u32 = 0;
        RTTESTI_CHECK_RC(tstPdmPhysRead(TST_MSIX_BAR_ADDR + 12, &u32, sizeof(u32)), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(u32 & RT_BIT_32(0), ("vector control of entry 0 is %#RX32 after the reset\n", u32));
    }
    tstFixtureTeardown();
}


/**
 * A device which has the MSI and the MSI-X capability twice, which it must not:
 * the guest gets each of them once and they work.
 */
static void tstDuplicateCaps(void)
{
    RTTestISub("MSI and MSI-X capability more than once");

    uint16_t const cVectors = 8;
    TSTVFIODEVCFG  Model;
    tstModelInit(&Model, TST_VFIO_NODE, 0x01 /* mass storage */, 0x08 /* non-volatile memory */);
    tstModelSetBar(&Model, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    tstModelSetBar(&Model, 2, _8K, PCI_ADDRESS_SPACE_MEM);
    Model.acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
    tstModelAddMsiCap(&Model, 0x50, 0 /*cVectorsLog2*/, false /*f64Bit*/, false /*fMaskable*/);
    tstModelAddMsiCap(&Model, 0x60, 0 /*cVectorsLog2*/, false /*f64Bit*/, false /*fMaskable*/);
    tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);
    tstModelAddMsixCap(&Model, 0xb0, cVectors, 2 /*iBar*/, 0 /*offTable*/, _4K /*offPba*/);
    tstModelAddMsixCap(&Model, 0xc0, cVectors, 2 /*iBar*/, 0 /*offTable*/, _4K /*offPba*/);

    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* Walk the capability list the guest gets to see. */
        uint32_t cMsi   = 0;
        uint32_t cMsix  = 0;
        uint32_t cOther = 0;
        uint32_t offCap = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_CAPABILITY_LIST, 1);
        for (uint32_t cLeft = 48; offCap >= 0x40 && cLeft > 0; cLeft--)
        {
            uint32_t const bCapId = tstPdmPciCfgRead(0, TST_PCI_DEVFN, offCap, 1);
            if (bCapId == VBOX_PCI_CAP_ID_MSI)
            {
                cMsi++;
                RTTESTI_CHECK_MSG(offCap == 0x50, ("the MSI capability is at %#RX32\n", offCap));
            }
            else if (bCapId == VBOX_PCI_CAP_ID_MSIX)
            {
                cMsix++;
                RTTESTI_CHECK_MSG(offCap == 0xb0, ("the MSI-X capability is at %#RX32\n", offCap));
            }
            else
                cOther++;
            offCap = tstPdmPciCfgRead(0, TST_PCI_DEVFN, offCap + 1, 1);
        }
        RTTESTI_CHECK_MSG(cMsi == 1 && cMsix == 1 && cOther == 1,
                          ("the guest sees %u MSI, %u MSI-X and %u other capabilities\n", cMsi, cMsix, cOther));

        /* MSI-X works. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_2, TST_MSIX_BAR_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY, 2);
        tstGuestWriteMsixEntry(TST_MSIX_BAR_ADDR, 3, UINT32_C(0x4003), false /*fMasked*/);
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, 0xb0 + 2, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, 0xb0 + 2, fMsgCtrl | VBOX_PCI_MSIX_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSIX_IRQ_INDEX) == cVectors);
        tstMsixTriggerAndCheck(pDev, 3, UINT32_C(0x4003));

        /* So does MSI when MSI-X is off again. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, 0xb0 + 2, fMsgCtrl & ~(uint32_t)VBOX_PCI_MSIX_FLAGS_ENABLE, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, 0x50 + 4, UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, 0x50 + 8, 0x4046, 2);
        uint32_t const fMsiCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, 0x50 + 2, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, 0x50 + 2, fMsiCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1);
        uint32_t const cMsisBefore = tstPdmMsiGetCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("the MSI did not arrive\n"));
        TSTPDMMSI Msi;
        if (tstPdmMsiGet(cMsisBefore, &Msi))
            RTTESTI_CHECK_MSG(Msi.uData == 0x4046, ("data %#RX32\n", Msi.uData));
    }
    tstFixtureTeardown();
}


/**
 * Legacy interface: construction, guest memory, a BAR, MSI, a reset, and
 * nothing being left for child processes.
 */
static void tstLegacyBasics(void)
{
    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        /* The guest RAM is mapped through the container. */
        RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == TST_RAM_SIZE - TSTPDM_RAM_HOLE_SIZE,
                          ("%RU64 bytes mapped for DMA\n", tstVfioKrnlGetDmaMappedBytes()));
        RTTESTI_CHECK(tstVfioKrnlIsIovaRangeMapped(0, TSTPDM_RAM_HOLE_START));
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);
        tstPdmPowerOn();

        /* The BAR. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
        uint32_t *pau32Bar0 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR0_REGION_INDEX);
        RTTESTI_CHECK(pau32Bar0 != NULL);
        if (pau32Bar0)
        {
            pau32Bar0[4] = UINT32_C(0xfeedface);
            uint32_t u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + 16, &u32, sizeof(u32)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(u32 == UINT32_C(0xfeedface), ("read %#RX32 from BAR0\n", u32));
        }
        uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
        RTTESTI_CHECK(pbCfg != NULL);
        if (pbCfg)
            RTTESTI_CHECK_MSG(pbCfg[VBOX_PCI_COMMAND] & VBOX_PCI_COMMAND_MASTER,
                              ("command register of the device %#x\n", pbCfg[VBOX_PCI_COMMAND]));

        /* MSI. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4047, 2);
        uint32_t const fMsgCtrl =   tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2)
                                  & ~(uint32_t)(VBOX_PCI_MSI_FLAGS_QSIZE | VBOX_PCI_MSI_FLAGS_ENABLE);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1);
        uint32_t const cMsisBefore = tstPdmMsiGetCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("the MSI did not arrive\n"));
        TSTPDMMSI Msi;
        if (tstPdmMsiGet(cMsisBefore, &Msi))
            RTTESTI_CHECK_MSG(Msi.uData == 0x4047, ("data %#RX32\n", Msi.uData));

        /* Container, group, device and the eventfd are not for child processes. */
        RTTESTI_CHECK_MSG(tstVfioKrnlGetInheritableFdCount() == 0,
                          ("%u file descriptor(s) would be inherited\n", tstVfioKrnlGetInheritableFdCount()));

        /* A reset. */
        uint32_t const cResetsBefore = tstVfioKrnlDevGetResetCount(pDev);
        tstPdmReset();
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetResetCount(pDev) == cResetsBefore + 1,
                          ("%u device reset(s)\n", tstVfioKrnlDevGetResetCount(pDev) - cResetsBefore));
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 0);
        RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == TST_RAM_SIZE - TSTPDM_RAM_HOLE_SIZE,
                          ("%RU64 bytes mapped for DMA after the reset\n", tstVfioKrnlGetDmaMappedBytes()));
    }
    tstFixtureTeardown();
}


/**
 * Legacy interface: a part of the guest memory can't be mapped, so the VM
 * doesn't start and nothing stays mapped.
 */
static void tstLegacyDmaMapFailure(void)
{
    for (uint32_t iFail = 0; iFail < 2; iFail++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_cTstFailIoasMapSkip = iFail;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_cTstFailIoasMapSkip = UINT32_MAX;
        RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("request %u failing: the VM construction succeeded: %Rrc\n", iFail, rc));
        RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("request %u failing: no VM error was set\n", iFail));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == 0,
                          ("request %u failing: %RU64 bytes left mapped for DMA\n", iFail, tstVfioKrnlGetDmaMappedBytes()));
        tstFixtureTeardown();
    }
}


/**
 * Legacy interface: two functions which can't be reset on their own get reset
 * through their bus, with the group showing that they are ours.
 */
static void tstLegacyBusReset(void)
{
    TSTVFIODEVCFG aModels[2];
    tstModelInit(&aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
    tstModelInit(&aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
    tstModelSetU16(&aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
    for (uint32_t i = 0; i < RT_ELEMENTS(aModels); i++)
    {
        tstModelSetBar(&aModels[i], 0, _64K, PCI_ADDRESS_SPACE_MEM);
        aModels[i].acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
        tstModelAddExpCap(&aModels[i], TST_EXP_CAP_OFF);
        aModels[i].fNoFunctionReset = true;
    }

    PTSTVFIODEV apDevs[2] = { NULL, NULL };
    int rc = tstFixtureSetup(aModels, RT_ELEMENTS(aModels), apDevs, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN + 1, VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID + 1);
        tstPdmReset();
        for (uint32_t i = 0; i < RT_ELEMENTS(aModels); i++)
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetBusResetCount(apDevs[i]) == 1,
                              ("function %u: %u bus reset(s)\n", i, tstVfioKrnlDevGetBusResetCount(apDevs[i])));
    }
    tstFixtureTeardown();
}


/**
 * The legacy VFIO interface with a container and a group, which is what gets
 * used on a host without IOMMUFD: things work the same way.
 */
static void tstLegacy(void)
{
    RTTestISub("Legacy interface with container and group");

    g_fTstLegacy = true;
    tstLegacyBasics();
    tstLegacyDmaMapFailure();
    tstLegacyBusReset();
    g_fTstLegacy = false;
}


/**
 * Waits for the device to have let go of a function of the fake kernel and to
 * have asked for the rest to be done on an EMT.
 *
 * @returns true if the function is no longer open, false if the time is up.
 * @param   pDev                The PCI function of the fake kernel.
 * @param   cReqsBefore         What tstPdmGetRequestCount() returned before the host started taking the function back.
 * @param   cMsTimeout          How long to wait at most.
 */
static bool tstWaitForRelease(PTSTVFIODEV pDev, uint32_t cReqsBefore, RTMSINTERVAL cMsTimeout)
{
    uint64_t const msStart = RTTimeMilliTS();
    while (   tstVfioKrnlDevGetOpenCount(pDev) != 0
           || tstPdmGetRequestCount() == cReqsBefore)
    {
        if (RTTimeMilliTS() - msStart >= cMsTimeout)
            return false;
        RTThreadSleep(1);
    }
    return true;
}


/**
 * Checks what the guest gets from a function the device has let go of: it
 * looks like there is nothing in the slot, and nothing the guest does changes
 * that or reaches the host.
 *
 * @param   pDev                The PCI function of the fake kernel.
 * @param   uDevFn              The device and function number of the function.
 * @param   GCPhysBar0          Where the guest had BAR0 mapped.
 * @param   pszWhat             What happened to the function, for messages.
 */
static void tstCheckFunctionIsGone(PTSTVFIODEV pDev, uint8_t uDevFn, RTGCPHYS GCPhysBar0, const char *pszWhat)
{
    /* The config space reads as all ones and ignores writes. */
    uint32_t u32 = tstPdmPciCfgRead(0, uDevFn, VBOX_PCI_VENDOR_ID, 2);
    RTTESTI_CHECK_MSG(u32 == UINT32_C(0xffff), ("%s: vendor ID %#RX32\n", pszWhat, u32));
    u32 = tstPdmPciCfgRead(0, uDevFn, VBOX_PCI_BASE_ADDRESS_0, 4);
    RTTESTI_CHECK_MSG(u32 == UINT32_MAX, ("%s: BAR0 reads %#RX32\n", pszWhat, u32));
    u32 = tstPdmPciCfgRead(0, uDevFn, VBOX_PCI_COMMAND, 1);
    RTTESTI_CHECK_MSG(u32 == UINT32_C(0xff), ("%s: the command register reads %#RX32\n", pszWhat, u32));

    /* The BARs are not mapped any more and the guest can't get them mapped again. */
    RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(GCPhysBar0), ("%s: BAR0 is mapped into the guest\n", pszWhat));
    tstPdmPciCfgWrite(0, uDevFn, VBOX_PCI_BASE_ADDRESS_0, (uint32_t)GCPhysBar0, 4);
    tstPdmPciCfgWrite(0, uDevFn, VBOX_PCI_COMMAND,
                      VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
    RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(GCPhysBar0), ("%s: the guest got BAR0 mapped again\n", pszWhat));
    u32 = 0;
    RTTESTI_CHECK_RC(tstPdmPhysRead(GCPhysBar0 + 16, &u32, sizeof(u32)), VINF_SUCCESS);

    /* A reset of the VM leaves it alone. */
    uint32_t const cResetsBefore    = tstVfioKrnlDevGetResetCount(pDev);
    uint32_t const cBusResetsBefore = tstVfioKrnlDevGetBusResetCount(pDev);
    tstPdmReset();
    RTTESTI_CHECK_MSG(   tstVfioKrnlDevGetResetCount(pDev)    == cResetsBefore
                      && tstVfioKrnlDevGetBusResetCount(pDev) == cBusResetsBefore,
                      ("%s: the function was reset\n", pszWhat));
    u32 = tstPdmPciCfgRead(0, uDevFn, VBOX_PCI_VENDOR_ID, 2);
    RTTESTI_CHECK_MSG(u32 == UINT32_C(0xffff), ("%s: vendor ID %#RX32 after a reset\n", pszWhat, u32));
    RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
}


/**
 * What tstRemovalWhileReadingHook() goes by and reports.
 */
typedef struct TSTREMOVALWHILEREADING
{
    /** The thread which plays the guest. */
    RTNATIVETHREAD  hNativeThread;
    /** What tstPdmGetRequestCount() returned before the read. */
    uint32_t        cReqsBefore;
    /** Whether the plug was pulled. */
    bool            fPulled;
    /** Whether the device has let go of the function in time. */
    bool            fReleased;
} TSTREMOVALWHILEREADING;


/**
 * @callback_method_impl{FNTSTVFIOCFGREAD, Pulls the plug of the function when
 *      the guest is about to get its status register read from the device\, and
 *      waits until the device has let go of the function: the read which is
 *      under way finds the stand-in of the device then.}
 */
static DECLCALLBACK(void) tstRemovalWhileReadingHook(PTSTVFIODEV pDev, uint32_t offReg, size_t cb, void *pvUser)
{
    TSTREMOVALWHILEREADING *pState = (TSTREMOVALWHILEREADING *)pvUser;
    RT_NOREF(cb);
    if (   offReg == VBOX_PCI_STATUS
        && !pState->fPulled
        && RTThreadNativeSelf() == pState->hNativeThread)
    {
        pState->fPulled = true;
        tstVfioKrnlDevRemove(pDev);
        pState->fReleased = tstWaitForRelease(pDev, pState->cReqsBefore, RT_MS_5SEC);
    }
}


/**
 * The host takes the device back while the VM runs, like when its plug is
 * pulled: the device is let go of, what the guest had mapped of it stays
 * harmless until the guest mappings are gone, and from then on the guest finds
 * nothing where the function was.
 */
static void tstRemoval(void)
{
    RTTestISub("The host takes the device back while the VM runs");

    /*
     * One function with a memory and an I/O port BAR, MSI enabled.
     */
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        tstModelSetBar(&Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
        PTSTVFIODEV pDev = NULL;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            tstPdmPowerOn();
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_1, TST_IOBAR_PORT, 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND,
                              VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            uint32_t const fMsgCtrl =   tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2)
                                      & ~(uint32_t)(VBOX_PCI_MSI_FLAGS_QSIZE | VBOX_PCI_MSI_FLAGS_ENABLE);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
            RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1);
            RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
            uint64_t const cbMapped = tstVfioKrnlGetDmaMappedBytes();

            /* The plug gets pulled.  What is left for an EMT to do is held back for now. */
            uint32_t const cReqsBefore = tstPdmGetRequestCount();
            tstPdmSetRequestProcessing(false /*fAutomatic*/);
            tstVfioKrnlDevRemove(pDev);
            RTTESTI_CHECK_MSG(tstWaitForRelease(pDev, cReqsBefore, RT_MS_5SEC), ("the device has not let go of the function\n"));

            /*
             * The guest still has the BAR mapped.  What it finds there is memory which does
             * no harm: this works although the fake kernel has made the mappings of the
             * removed function unusable.
             */
            RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
            uint32_t u32 = UINT32_C(0x5a5a5a5a);
            RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_BAR0_ADDR + 64, &u32, sizeof(u32)), VINF_SUCCESS);
            u32 = 0;
            RTTESTI_CHECK_RC(tstPdmPhysRead(TST_BAR0_ADDR + 64, &u32, sizeof(u32)), VINF_SUCCESS);
            u32 = UINT32_MAX;
            RTTESTI_CHECK_RC(tstPdmIoPortRead(TST_IOBAR_PORT + 0x10, &u32, 2), VINF_SUCCESS);
            RTTESTI_CHECK_MSG((u32 & 0xffff) == 0xffff, ("read %#RX32 from a port of the removed function\n", u32));
            RTTESTI_CHECK_RC(tstPdmIoPortWrite(TST_IOBAR_PORT + 0x10, 0, 2), VINF_SUCCESS);

            /*
             * The function is still there for the guest, and what the guest reads of its
             * config space is answered from what is kept of it: there is only the stand-in
             * of the device to ask, which has no answer, and nobody asks it.
             */
            uint32_t const cStrayBefore = tstVfioKrnlGetStrayAccessCount();
            u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 4);
            RTTESTI_CHECK_MSG(u32 == RT_MAKE_U32(TST_VENDOR_ID, TST_DEVICE_ID), ("the IDs of the removed function read %#RX32\n", u32));
            for (uint32_t offReg = 0; offReg < 256; offReg += 4)
                tstPdmPciCfgRead(0, TST_PCI_DEVFN, offReg, 4);
            u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_STATUS, 2);
            RTTESTI_CHECK_MSG(u32 & VBOX_PCI_STATUS_CAP_LIST, ("the status register of the removed function reads %#RX32\n", u32));
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_CACHE_LINE_SIZE, 0x10, 1);
            RTTESTI_CHECK_MSG(tstVfioKrnlGetStrayAccessCount() == cStrayBefore,
                              ("%u access(es) to what stands in for the removed function\n",
                               tstVfioKrnlGetStrayAccessCount() - cStrayBefore));

            /* An EMT gets around to it: the guest mappings go away. */
            tstPdmProcessRequests();
            tstPdmSetRequestProcessing(true /*fAutomatic*/);
            tstCheckFunctionIsGone(pDev, TST_PCI_DEVFN, TST_BAR0_ADDR, "removed function");

            /* No interrupt from it, and the guest memory stays mapped for whatever else uses it. */
            uint32_t const cMsisBefore = tstPdmMsiGetCount();
            RTTESTI_CHECK(RT_FAILURE(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0)));
            RTTESTI_CHECK_MSG(!tstPdmMsiWait(cMsisBefore + 1, 50 /*ms*/), ("an MSI of the removed function arrived\n"));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == cbMapped,
                              ("%RU64 bytes mapped for DMA, was %RU64\n", tstVfioKrnlGetDmaMappedBytes(), cbMapped));
        }
        tstFixtureTeardown();
    }

    /*
     * Two functions: one is taken back, the other one goes on working until it is taken back too.
     */
    {
        TSTVFIODEVCFG aModels[2];
        tstModelInitDefault(&aModels[0]);
        tstModelInit(&aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
        tstModelSetU16(&aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
        tstModelSetBar(&aModels[1], 0, _16K, PCI_ADDRESS_SPACE_MEM);
        tstModelAddExpCap(&aModels[1], TST_EXP_CAP_OFF);

        PTSTVFIODEV apDevs[2] = { NULL, NULL };
        int rc = tstFixtureSetup(aModels, RT_ELEMENTS(aModels), apDevs, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            tstPdmPowerOn();
            for (uint8_t i = 0; i < RT_ELEMENTS(aModels); i++)
            {
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN + i, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR + i * _1M, 4);
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN + i, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            }

            uint32_t cReqsBefore = tstPdmGetRequestCount();
            tstVfioKrnlDevRemove(apDevs[1]);
            RTTESTI_CHECK_MSG(tstWaitForRelease(apDevs[1], cReqsBefore, RT_MS_5SEC), ("the device has not let go of function 1\n"));
            tstCheckFunctionIsGone(apDevs[1], TST_PCI_DEVFN + 1, TST_BAR0_ADDR + _1M, "function 1");

            /* Function 0 is still there and its interrupts arrive. */
            RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(apDevs[0]) == 1);
            RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4048, 2);
            uint32_t const fMsgCtrl =   tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2)
                                      & ~(uint32_t)(VBOX_PCI_MSI_FLAGS_QSIZE | VBOX_PCI_MSI_FLAGS_ENABLE);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
            uint32_t const cMsisBefore = tstPdmMsiGetCount();
            RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(apDevs[0], VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("the MSI of function 0 did not arrive\n"));

            cReqsBefore = tstPdmGetRequestCount();
            tstVfioKrnlDevRemove(apDevs[0]);
            RTTESTI_CHECK_MSG(tstWaitForRelease(apDevs[0], cReqsBefore, RT_MS_5SEC), ("the device has not let go of function 0\n"));
            tstCheckFunctionIsGone(apDevs[0], TST_PCI_DEVFN, TST_BAR0_ADDR, "function 0");
        }
        tstFixtureTeardown();
    }

    /*
     * The plug gets pulled while the guest reads from the config space.  The read
     * which is under way finds the stand-in where the device was, and is answered
     * from what is kept of the function like the ones which follow it.
     */
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            tstPdmPowerOn();
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
            uint32_t const u32Before = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 4);
            RTTESTI_CHECK_MSG((u32Before >> 16) & VBOX_PCI_STATUS_CAP_LIST, ("command and status read %#RX32\n", u32Before));

            /* Command and status are read in one go; the device is asked for the status only. */
            TSTREMOVALWHILEREADING State;
            State.hNativeThread = RTThreadNativeSelf();
            State.cReqsBefore   = tstPdmGetRequestCount();
            State.fPulled       = false;
            State.fReleased     = false;
            uint32_t const cStrayBefore = tstVfioKrnlGetStrayAccessCount();
            tstPdmSetRequestProcessing(false /*fAutomatic*/);
            tstVfioKrnlSetCfgReadHook(tstRemovalWhileReadingHook, &State);
            uint32_t const u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 4);
            tstVfioKrnlSetCfgReadHook(NULL, NULL);
            RTTESTI_CHECK_MSG(State.fPulled, ("the device was not asked for the status register\n"));
            RTTESTI_CHECK_MSG(State.fReleased, ("the device has not let go of the function\n"));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetStrayAccessCount() == cStrayBefore + 1,
                              ("%u access(es) to what stands in for the function, expected the one which was under way\n",
                               tstVfioKrnlGetStrayAccessCount() - cStrayBefore));
            RTTESTI_CHECK_MSG(   (u32 & 0xffff) == (u32Before & 0xffff)
                              && ((u32 >> 16) & VBOX_PCI_STATUS_CAP_LIST),
                              ("command and status read %#RX32 while the plug got pulled, %#RX32 before\n", u32, u32Before));

            /* The same read again gets the same, and this time nobody is asked. */
            uint32_t const u32Again = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 4);
            RTTESTI_CHECK_MSG(u32Again == u32, ("command and status read %#RX32, then %#RX32\n", u32, u32Again));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetStrayAccessCount() == cStrayBefore + 1,
                              ("%u access(es) to what stands in for the function\n",
                               tstVfioKrnlGetStrayAccessCount() - cStrayBefore));

            /* An EMT gets around to it. */
            tstPdmProcessRequests();
            tstPdmSetRequestProcessing(true /*fAutomatic*/);
            tstCheckFunctionIsGone(pDev, TST_PCI_DEVFN, TST_BAR0_ADDR, "function removed while it was read");
        }
        tstFixtureTeardown();
    }
}


/**
 * What tstRemovalWhileWritingHook() goes by and reports.
 */
typedef struct TSTREMOVALWHILEWRITING
{
    /** The thread which plays the guest. */
    RTNATIVETHREAD  hNativeThread;
    /** The register at the write to which the plug is pulled. */
    uint32_t        offReg;
    /** What tstPdmGetRequestCount() returned before the write. */
    uint32_t        cReqsBefore;
    /** Whether the plug was pulled. */
    bool            fPulled;
    /** Whether the device has let go of the function in time. */
    bool            fReleased;
    /** Whether there was another EMT for what is left to do for the function. */
    bool            fOtherEmt;
    /** Whether that EMT got done with it while the write was under way. */
    bool            fDoneWhileWriting;
    /** The thread which plays that EMT. */
    RTTHREAD        hThreadEmt;
    /** Set by that thread when it is done. */
    bool volatile   fDone;
} TSTREMOVALWHILEWRITING;


/**
 * @callback_method_impl{FNRTTHREAD, Plays an EMT which gets around to what the
 *      device has asked to be done on one.}
 */
static DECLCALLBACK(int) tstRemovalWhileWritingThread(RTTHREAD hThreadSelf, void *pvUser)
{
    TSTREMOVALWHILEWRITING *pState = (TSTREMOVALWHILEWRITING *)pvUser;
    RT_NOREF(hThreadSelf);
    tstPdmProcessRequests();
    ASMAtomicWriteBool(&pState->fDone, true);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNTSTVFIOCFGWRITE, Pulls the plug of the function when
 *      a write of the guest to its config space has reached the device and the
 *      EMT is not done with it\, waits until the device has let go of the
 *      function\, and has another EMT get around to what is left to do for the
 *      function.  That EMT is to wait for the write.}
 */
static DECLCALLBACK(void) tstRemovalWhileWritingHook(PTSTVFIODEV pDev, uint32_t offReg, size_t cb, void *pvUser)
{
    TSTREMOVALWHILEWRITING *pState = (TSTREMOVALWHILEWRITING *)pvUser;
    RT_NOREF(cb);
    if (   offReg == pState->offReg
        && !pState->fPulled
        && RTThreadNativeSelf() == pState->hNativeThread)
    {
        pState->fPulled = true;
        tstVfioKrnlDevRemove(pDev);
        pState->fReleased = tstWaitForRelease(pDev, pState->cReqsBefore, RT_MS_5SEC);
        if (pState->fReleased)
        {
            int rc = RTThreadCreate(&pState->hThreadEmt, tstRemovalWhileWritingThread, pState, 0 /*cbStack*/,
                                    RTTHREADTYPE_DEFAULT, RTTHREADFLAGS_WAITABLE, "tstEmt");
            pState->fOtherEmt = RT_SUCCESS(rc);
            if (RT_SUCCESS(rc))
            {
                /* Half a second for it to show that it does not wait. */
                for (uint32_t i = 0; i < 50 && !ASMAtomicReadBool(&pState->fDone); i++)
                    RTThreadSleep(10);
                pState->fDoneWhileWriting = ASMAtomicReadBool(&pState->fDone);
            }
        }
    }
}


/**
 * The host takes the device back while an EMT is in the middle of a write of
 * the guest to the config space of the function.  What is left to do for the
 * function on an EMT changes the command register and with it the guest
 * mappings of the BARs, and so can the write.  The two are not to happen at
 * the same time: what is left to do waits for the write, like another access
 * of the guest to the config space does.
 */
static void tstRemovalWhileWriting(void)
{
    RTTestISub("The host takes the device back while the guest writes to its config space");

    /*
     * The write which is under way is the guest enabling the decoding of memory,
     * which gets the BAR mapped, and then one to a register which is passed
     * through to the device, with the BAR mapped before.  The device has taken
     * the write when the plug is pulled; what the EMT does after that is under
     * way.
     */
    for (uint32_t iVariant = 0; iVariant < 2; iVariant++)
    {
        bool const    fCommand = iVariant == 0;
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            tstPdmPowerOn();
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
            if (!fCommand)
            {
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
                RTTESTI_CHECK(tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
            }

            TSTREMOVALWHILEWRITING State;
            State.hNativeThread     = RTThreadNativeSelf();
            State.offReg            = fCommand ? VBOX_PCI_COMMAND : VBOX_PCI_CACHE_LINE_SIZE;
            State.cReqsBefore       = tstPdmGetRequestCount();
            State.fPulled           = false;
            State.fReleased         = false;
            State.fOtherEmt         = false;
            State.fDoneWhileWriting = false;
            State.hThreadEmt        = NIL_RTTHREAD;
            State.fDone             = false;
            tstPdmSetRequestProcessing(false /*fAutomatic*/);
            tstVfioKrnlSetCfgWriteHook(tstRemovalWhileWritingHook, &State);
            if (fCommand)
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            else
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_CACHE_LINE_SIZE, 0x10, 1);
            tstVfioKrnlSetCfgWriteHook(NULL, NULL);
            RTTESTI_CHECK_MSG(State.fPulled, ("variant %u: the write did not get to the device\n", iVariant));
            RTTESTI_CHECK_MSG(State.fReleased, ("variant %u: the device has not let go of the function\n", iVariant));
            RTTESTI_CHECK_MSG(State.fOtherEmt, ("variant %u: no thread for the other EMT\n", iVariant));
            RTTESTI_CHECK_MSG(!State.fDoneWhileWriting,
                              ("variant %u: what is left to do on an EMT was done while another EMT was in the write\n", iVariant));

            /* The write is done, the other EMT gets its turn. */
            if (State.fOtherEmt)
            {
                RTTESTI_CHECK_RC(RTThreadWait(State.hThreadEmt, RT_MS_30SEC, NULL), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(ASMAtomicReadBool(&State.fDone), ("variant %u: the other EMT did not get done\n", iVariant));
            }

            /* Whichever EMT comes by next finds nothing left to do, and the function is gone for the guest. */
            tstPdmProcessRequests();
            tstPdmSetRequestProcessing(true /*fAutomatic*/);
            tstCheckFunctionIsGone(pDev, TST_PCI_DEVFN, TST_BAR0_ADDR,
                                   fCommand ? "function removed while it was enabled" : "function removed while it was written to");
            RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
        }
        tstFixtureTeardown();
    }
}


/**
 * The host takes the device back before the VM got powered on, and the host
 * reports an error of the device it can't recover from: the device is let go
 * of in both cases.
 */
static void tstRemovalOtherCases(void)
{
    RTTestISub("Device taken back before power on, device error");

    for (uint32_t iVariant = 0; iVariant < 2; iVariant++)
    {
        const char * const pszWhat = iVariant == 0 ? "removed before power on" : "function with an error";
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%s: pci-vfio: %Rrc - %s\n", pszWhat, rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            uint32_t const cReqsBefore = tstPdmGetRequestCount();
            if (iVariant == 0)
            {
                /* The VM isn't running yet, which is no reason to keep the host waiting. */
                tstVfioKrnlDevRemove(pDev);
                RTTESTI_CHECK_MSG(tstWaitForRelease(pDev, cReqsBefore, RT_MS_5SEC), ("%s: the device has not let go of the function\n", pszWhat));
                tstPdmPowerOn();
            }
            else
            {
                tstPdmPowerOn();
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
                tstVfioKrnlDevSignalError(pDev);
                RTTESTI_CHECK_MSG(tstWaitForRelease(pDev, cReqsBefore, RT_MS_5SEC), ("%s: the device has not let go of the function\n", pszWhat));
            }
            tstCheckFunctionIsGone(pDev, TST_PCI_DEVFN, TST_BAR0_ADDR, pszWhat);
        }
        tstFixtureTeardown();
    }
}


/**
 * @callback_method_impl{FNRTTHREAD, Pulls the plug of a function after a short
 *      while which is different every time.}
 */
static DECLCALLBACK(int) tstRemovalUnderLoadThread(RTTHREAD hThreadSelf, void *pvUser)
{
    RT_NOREF(hThreadSelf);
    uint32_t const cSpins = RTRandU32Ex(0, 20000);
    for (uint32_t i = 0; i < cSpins; i++)
        ASMNopPause();
    if (RTRandU32Ex(0, 3) == 0)
        RTThreadSleep(RTRandU32Ex(0, 2));
    tstVfioKrnlDevRemove((PTSTVFIODEV)pvUser);
    return VINF_SUCCESS;
}


/**
 * The plug gets pulled while the guest is busy with the device: accessing the
 * config space and the BARs, switching interrupts on and off, resetting.  Done
 * many times as it is a matter of timing where it hits.
 */
static void tstRemovalUnderLoad(void)
{
    RTTestISub("The host takes the device back while the guest is busy with it");

    /* MSI-X table and pending bits in BAR0, so there are trapped and directly mapped parts. */
    uint16_t const cVectors = 8;
    uint32_t const offTable = _8K;
    uint32_t const offPba   = _8K + _4K;
    uint32_t const cErrorsBefore = RTTestIErrorCount();
    for (uint32_t iRound = 0; iRound < 150 && RTTestIErrorCount() == cErrorsBefore; iRound++)
    {
        TSTVFIODEVCFG Model;
        tstModelInit(&Model, TST_VFIO_NODE, 0x01 /* mass storage */, 0x08 /* non-volatile memory */);
        tstModelSetBar(&Model, 0, _16K, PCI_ADDRESS_SPACE_MEM);
        tstModelSetBar(&Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
        Model.acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
        tstModelAddMsiCap(&Model, TST_MSI_CAP_OFF, 0 /*cVectorsLog2*/, true /*f64Bit*/, false /*fMaskable*/);
        tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);
        tstModelAddMsixCap(&Model, TST_MSIX_CAP_OFF, cVectors, 0 /*iBar*/, offTable, offPba);

        PTSTVFIODEV pDev = NULL;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("round %u: pci-vfio: %Rrc - %s\n", iRound, rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            tstPdmPowerOn();
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_1, TST_IOBAR_PORT, 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND,
                              VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            uint32_t const fMsiCtrl  = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
            uint32_t const fMsixCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, 2);

            uint32_t const cReqsBefore = tstPdmGetRequestCount();
            RTTHREAD       hThread     = NIL_RTTHREAD;
            rc = RTThreadCreate(&hThread, tstRemovalUnderLoadThread, pDev, 0 /*cbStack*/, RTTHREADTYPE_DEFAULT,
                                RTTHREADFLAGS_WAITABLE, "tstPull");
            RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
            if (RT_SUCCESS(rc))
            {
                /* Keep the guest busy until the function is let go of, and a little longer. */
                uint64_t const msStart = RTTimeMilliTS();
                uint32_t       cAfter  = 0;
                for (uint32_t iOp = 0; cAfter < 64 && RTTimeMilliTS() - msStart < RT_MS_5SEC; iOp++)
                {
                    uint32_t u32 = iOp;
                    switch (iOp % 12)
                    {
                        case 0:  tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsiCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);    break;
                        case 1:  tstPdmPhysRead(TST_BAR0_ADDR + 0x100, &u32, sizeof(u32));                                           break;
                        case 2:  tstPdmPhysWrite(TST_BAR0_ADDR + offTable + 0x100, &u32, sizeof(u32));                               break;
                        case 3:  tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsiCtrl, 2);                               break;
                        case 4:  tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, fMsixCtrl | VBOX_PCI_MSIX_FLAGS_ENABLE, 2); break;
                        case 5:  tstPdmPhysWrite(TST_BAR0_ADDR + offTable + 12, &u32, sizeof(u32));                                  break;
                        case 6:  tstPdmIoPortRead(TST_IOBAR_PORT + 4, &u32, 2);                                                      break;
                        case 7:  tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSIX_CAP_OFF + 2, fMsixCtrl, 2);                             break;
                        case 8:  tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MASTER, 2);                   break;
                        case 9:  tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND,
                                                   VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);     break;
                        case 10: tstPdmPciCfgRead(0, TST_PCI_DEVFN, iOp & 0xfc, 4);                                                  break;
                        default:
                            if ((iOp % 96) == 95)
                                tstPdmReset();
                            break;
                    }
                    if (tstVfioKrnlDevGetOpenCount(pDev) == 0)
                        cAfter++;
                }
                RTTESTI_CHECK_RC(RTThreadWait(hThread, RT_MS_30SEC, NULL), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(tstWaitForRelease(pDev, cReqsBefore, RT_MS_5SEC), ("round %u: the device has not let go of the function\n", iRound));
                uint32_t const idVendor = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2);
                RTTESTI_CHECK_MSG(idVendor == UINT32_C(0xffff), ("round %u: vendor ID %#RX32\n", iRound, idVendor));
                RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("round %u: BAR0 is mapped into the guest\n", iRound));
            }
        }
        tstFixtureTeardown();
    }
}


/**
 * The state of a device of the host can't be saved: saving the state of the VM
 * and teleporting it are refused, and so is loading a saved state into a VM
 * which has the device.
 */
static void tstSavedState(void)
{
    RTTestISub("Saved state is refused");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* Saving and teleporting: refused, with something to tell the user. */
        for (unsigned fLive = 0; fLive < 2; fLive++)
        {
            rc = tstPdmSaveStatePrep(RT_BOOL(fLive));
            RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED, ("fLive=%u: %Rrc\n", fLive, rc));
            RTTESTI_CHECK_MSG(!strcmp(tstPdmGetLastRuntimeErrorId(), "PciVfioNoSavedState"),
                              ("fLive=%u: runtime error '%s'\n", fLive, tstPdmGetLastRuntimeErrorId()));
            RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("fLive=%u: no message\n", fLive));
        }

        /* Loading: the saved state doesn't go with the configuration of the VM. */
        rc = tstPdmLoadStatePrep();
        RTTESTI_CHECK_MSG(rc == VERR_SSM_LOAD_CONFIG_MISMATCH, ("loading: %Rrc\n", rc));
        RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("loading: no message\n"));

        /* None of this has done anything to the device. */
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID);
    }
    tstFixtureTeardown();
}


/*
 *
 * Random device models and random guest accesses.
 *
 */

/** Where tstFuzz() makes the guest map a memory BAR: 32 MiB apart, above the RAM and the ECAM window. */
#define TST_FUZZ_MEM_ADDR(a_iBar)   (UINT32_C(0xe8000000) + (a_iBar) * UINT32_C(0x02000000))
/** Where tstFuzz() makes the guest map an I/O port BAR. */
#define TST_FUZZ_IO_PORT(a_iBar)    (UINT32_C(0xd000) + (a_iBar) * UINT32_C(0x100))

/**
 * What tstFuzzGuestOp() gets to know about a device model made up by
 * tstFuzzModelInit().
 */
typedef struct TSTFUZZINFO
{
    /** Whether the device is configured to expose the legacy VGA ranges. */
    bool        fExposeVga;
    /** Offsets into the BARs where something starts or ends. */
    uint32_t    aaoffEdges[6][8];
    /** Number of such offsets per BAR. */
    uint32_t    acEdges[6];
} TSTFUZZINFO;
/** Pointer to the information about a made up device model. */
typedef TSTFUZZINFO *PTSTFUZZINFO;
/** Pointer to const information about a made up device model. */
typedef const TSTFUZZINFO *PCTSTFUZZINFO;

/** The random number generator of tstFuzz(). */
static RTRAND g_hTstRand = NIL_RTRAND;
/** Whether the host took the device of the current model of tstFuzz() back or reported an error of it. */
static bool   g_fTstFuzzRemoved = false;


/** Returns a random number in a range, both ends included. */
DECLINLINE(uint32_t) tstRnd(uint32_t uFirst, uint32_t uLast)
{
    return RTRandAdvU32Ex(g_hTstRand, uFirst, uLast);
}


/** Returns true in the given percentage of calls. */
DECLINLINE(bool) tstRndChance(uint32_t uPercent)
{
    return RTRandAdvU32Ex(g_hTstRand, 0, 99) < uPercent;
}


/** Returns a random value which tends to be at the edge of something. */
static uint32_t tstRndValue(void)
{
    switch (tstRnd(0, 5))
    {
        case 0:  return 0;
        case 1:  return UINT32_MAX;
        case 2:  return RT_BIT_32(tstRnd(0, 31));
        case 3:  return tstRnd(0, 0xff);
        default: return RTRandAdvU32(g_hTstRand);
    }
}


/**
 * Notes down an offset into a BAR where something starts or ends.
 *
 * @param   pInfo               The information about the device model.
 * @param   iBar                The BAR, ignored if there is no such BAR.
 * @param   off                 The offset.
 */
static void tstFuzzAddEdge(PTSTFUZZINFO pInfo, uint32_t iBar, uint32_t off)
{
    if (   iBar < RT_ELEMENTS(pInfo->acEdges)
        && pInfo->acEdges[iBar] < RT_ELEMENTS(pInfo->aaoffEdges[iBar]))
        pInfo->aaoffEdges[iBar][pInfo->acEdges[iBar]++] = off;
}


/**
 * Makes up a device model: mostly something a real device could look like,
 * with a part of it being off limits now and then.
 *
 * @param   pModel              The device model to fill in.
 * @param   pInfo               Where to return what the guest side of the test wants to know about it.
 */
static void tstFuzzModelInit(PTSTVFIODEVCFG pModel, PTSTFUZZINFO pInfo)
{
    RT_ZERO(*pInfo);
    static const uint8_t s_abClasses[] = { 0x01, 0x02, 0x03, 0x04, 0x0c };
    uint8_t const bClass = s_abClasses[tstRnd(0, RT_ELEMENTS(s_abClasses) - 1)];
    tstModelInit(pModel, TST_VFIO_NODE, bClass, bClass == 0x03 && tstRndChance(70) ? 0x00 : (uint8_t)tstRnd(0, 0x80));
    if (tstRndChance(30))
        pModel->cbCfg = 4096;
    if (tstRndChance(5))
    {
        /* The device there is a quirk for. */
        tstModelSetU16(pModel, VBOX_PCI_VENDOR_ID, 0x8086);
        tstModelSetU16(pModel, VBOX_PCI_DEVICE_ID, 0xe223);
    }
    if (tstRndChance(25))
        for (uint32_t off = 0x40; off < 0x100; off++)
            pModel->abCfg[off] = (uint8_t)tstRnd(0, 255);

    /*
     * The BARs, and what VFIO has to say about them.
     */
    for (uint32_t iBar = 0; iBar < 6; iBar++)
    {
        static const uint32_t s_acbMem[] = { 0x100, 0x1000, 0x2000, 0x4000, 0x10000, 0x100000, 0x1800, 0x10 };
        static const uint32_t s_acbIo[]  = { 0x8, 0x20, 0x100, 0x3 };
        uint32_t const uKind = tstRnd(0, 9);
        if (uKind < 5)
            continue;
        if (uKind < 8)
        {
            bool const f64Bit = iBar < 5 && tstRndChance(30);
            tstModelSetBar(pModel, iBar, s_acbMem[tstRnd(0, RT_ELEMENTS(s_acbMem) - 1)],
                             (uint32_t)PCI_ADDRESS_SPACE_MEM
                           | (f64Bit            ? (uint32_t)PCI_ADDRESS_SPACE_BAR64        : 0)
                           | (tstRndChance(30)  ? (uint32_t)PCI_ADDRESS_SPACE_MEM_PREFETCH : 0));
            pModel->aRegions[iBar].fMsixMappable = tstRndChance(30);
            if (f64Bit)
                iBar++;
        }
        else
            tstModelSetBar(pModel, iBar, s_acbIo[tstRnd(0, RT_ELEMENTS(s_acbIo) - 1)], PCI_ADDRESS_SPACE_IO);
    }
    for (uint32_t iBar = 0; iBar < 6; iBar++)
        if (pModel->aRegions[iBar].cb)
        {
            tstFuzzAddEdge(pInfo, iBar, 0);
            tstFuzzAddEdge(pInfo, iBar, (uint32_t)pModel->aRegions[iBar].cb);
            if (tstRndChance(15))
                pModel->aRegions[iBar].fFlags &= ~RT_BIT_32(tstRnd(0, 2)); /* read, write or mmap */
        }

    if (tstRndChance(15))
    {
        static const uint32_t s_acbRom[] = { _64K, _32K, 0x1800, _1M };
        pModel->aRegions[VFIO_PCI_ROM_REGION_INDEX].cb     = s_acbRom[tstRnd(0, RT_ELEMENTS(s_acbRom) - 1)];
        pModel->aRegions[VFIO_PCI_ROM_REGION_INDEX].fFlags = VFIO_REGION_INFO_FLAG_READ;
    }

    bool fExposeVga = false;
    if (bClass == 0x03 && tstRndChance(50))
    {
        fExposeVga = tstRndChance(80);
        pModel->aRegions[VFIO_PCI_VGA_REGION_INDEX].cb     = 0xc0000;
        pModel->aRegions[VFIO_PCI_VGA_REGION_INDEX].fFlags = VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE;
    }
    else
        fExposeVga = tstRndChance(3); /* Asked for without the device having them. */

    /*
     * The interrupts.  What VFIO reports doesn't always go with the capabilities.
     */
    pModel->acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = tstRndChance(85) ? 1 : tstRnd(0, 3);
    if (!pModel->acIrqs[VFIO_PCI_INTX_IRQ_INDEX])
        pModel->abCfg[VBOX_PCI_INTERRUPT_PIN] = 0;

    /*
     * The standard capabilities.
     */
    uint8_t  aoffCaps[8];
    uint32_t cCaps     = 0;
    uint32_t offNext   = 0x40;
    uint32_t const cCapsWanted = tstRnd(0, 6);
    while (cCaps < cCapsWanted)
    {
        uint8_t abBody[64];
        size_t  cbBody = 0;
        uint8_t bCapId;
        RT_ZERO(abBody);
        switch (tstRnd(0, 6))
        {
            case 0:
            case 1:
            {
                bCapId = VBOX_PCI_CAP_ID_MSI;
                bool const     f64Bit    = tstRndChance(60);
                bool const     fMaskable = tstRndChance(50);
                uint32_t const cLog2     = tstRndChance(90) ? tstRnd(0, 5) : tstRnd(6, 7); /* 6 and 7 are reserved */
                uint16_t const fCtrl     = (uint16_t)(  (f64Bit    ? VBOX_PCI_MSI_FLAGS_64BIT   : 0)
                                                      | (fMaskable ? VBOX_PCI_MSI_FLAGS_MASKBIT : 0)
                                                      | (cLog2 << 1));
                abBody[0] = RT_LO_U8(fCtrl);
                abBody[1] = RT_HI_U8(fCtrl);
                cbBody = 2 + 4 + (f64Bit ? 4 : 0) + 2 + (fMaskable ? 2 + 4 + 4 : 0);
                pModel->acIrqs[VFIO_PCI_MSI_IRQ_INDEX] = tstRndChance(85) ? RT_BIT_32(RT_MIN(cLog2, 5)) : tstRnd(0, 200);
                break;
            }

            case 2:
            case 3:
            {
                bCapId = VBOX_PCI_CAP_ID_MSIX;
                uint32_t const cVectors = tstRndChance(80) ? tstRnd(1, 64) : tstRnd(1, 2048);
                uint32_t       iBarTbl;
                uint32_t       iBarPba;
                uint32_t       offTbl;
                uint32_t       offPba;
                if (tstRndChance(70))
                {
                    /* The way devices have it: table and pending bits inside a memory BAR which is big
                       enough for them, behind each other or in pages of their own. */
                    uint32_t const cbTbl = cVectors * 16;
                    uint32_t const cbPba = RT_ALIGN_32(cVectors, 64) / 8;
                    iBarTbl = iBarPba = tstRnd(0, 5);
                    for (uint32_t iBar = 0; iBar < 6; iBar++)
                        if (   pModel->aRegions[iBar].cb
                            && !(pModel->abCfg[VBOX_PCI_BASE_ADDRESS_0 + iBar * 4] & PCI_ADDRESS_SPACE_IO))
                        {
                            iBarTbl = iBarPba = iBar;
                            break;
                        }
                    offTbl = tstRnd(0, 3) * 0x1000;
                    offPba = tstRndChance(50) ? offTbl + RT_ALIGN_32(cbTbl, 8) : offTbl + RT_ALIGN_32(cbTbl, 0x1000);
                    uint32_t const cbNeeded = RT_ALIGN_32(offPba + cbPba, 0x1000) + (tstRndChance(50) ? 0x1000 : 0);
                    if (   pModel->aRegions[iBarTbl].cb < cbNeeded
                        || (pModel->abCfg[VBOX_PCI_BASE_ADDRESS_0 + iBarTbl * 4] & PCI_ADDRESS_SPACE_IO))
                    {
                        uint32_t cbBar = _4K;
                        while (cbBar < cbNeeded)
                            cbBar *= 2;
                        tstModelSetBar(pModel, iBarTbl, cbBar, PCI_ADDRESS_SPACE_MEM);
                        tstFuzzAddEdge(pInfo, iBarTbl, cbBar);
                    }
                    pModel->aRegions[iBarTbl].fMsixMappable = tstRndChance(85); /* VFIO has to agree, and mostly does. */
                }
                else
                {
                    iBarTbl = tstRndChance(90) ? tstRnd(0, 5) : tstRnd(6, 7);
                    iBarPba = tstRndChance(80) ? iBarTbl : tstRnd(0, 7);
                    offTbl  = tstRndChance(80) ? tstRnd(0, 16) * 0x1000 : tstRndValue() & ~UINT32_C(7);
                    offPba  = tstRndChance(80)
                            ? offTbl + RT_ALIGN_32(cVectors * 16, tstRndChance(50) ? 0x1000 : 8)
                            : tstRndValue() & ~UINT32_C(7);
                }
                uint16_t const fCtrl    = (uint16_t)(cVectors - 1);
                uint32_t const u32Tbl   = offTbl | iBarTbl;
                uint32_t const u32Pba   = offPba | iBarPba;
                abBody[0] = RT_LO_U8(fCtrl);
                abBody[1] = RT_HI_U8(fCtrl);
                abBody[2] = RT_BYTE1(u32Tbl);
                abBody[3] = RT_BYTE2(u32Tbl);
                abBody[4] = RT_BYTE3(u32Tbl);
                abBody[5] = RT_BYTE4(u32Tbl);
                abBody[6] = RT_BYTE1(u32Pba);
                abBody[7] = RT_BYTE2(u32Pba);
                abBody[8] = RT_BYTE3(u32Pba);
                abBody[9] = RT_BYTE4(u32Pba);
                cbBody = 10;
                pModel->acIrqs[VFIO_PCI_MSIX_IRQ_INDEX] = tstRndChance(85) ? cVectors : tstRnd(0, 4096);
                tstFuzzAddEdge(pInfo, iBarTbl, offTbl);
                tstFuzzAddEdge(pInfo, iBarTbl, offTbl + cVectors * 16);
                tstFuzzAddEdge(pInfo, iBarPba, offPba);
                tstFuzzAddEdge(pInfo, iBarPba, offPba + RT_ALIGN_32(cVectors, 64) / 8);
                break;
            }

            case 4:
                bCapId    = VBOX_PCI_CAP_ID_EXP;
                abBody[0] = (uint8_t)(tstRndChance(85) ? tstRnd(1, 2) : tstRnd(0, 15)); /* the version */
                cbBody    = tstRndChance(80) ? 58 : 18;
                break;

            case 5:
            {
                bCapId = VBOX_PCI_CAP_ID_VNDR;
                uint32_t const cbCap = tstRnd(3, 40);
                abBody[0] = (uint8_t)(tstRndChance(80) ? cbCap : tstRnd(0, 255)); /* the length */
                for (uint32_t i = 1; i < cbCap - 2; i++)
                    abBody[i] = (uint8_t)tstRnd(0, 255);
                cbBody = cbCap - 2;
                break;
            }

            default:
                bCapId = (uint8_t)tstRnd(0, 0x20);
                cbBody = tstRnd(0, 20);
                for (uint32_t i = 0; i < cbBody; i++)
                    abBody[i] = (uint8_t)tstRnd(0, 255);
                break;
        }

        /* Most of the time capabilities follow each other, now and then they end up anywhere. */
        uint32_t const offCap = tstRndChance(85) ? offNext : tstRnd(0x40, 0xfc) & ~UINT32_C(3);
        if (offCap + 2 + cbBody > 256)
            break;
        pModel->abCfg[offCap]     = bCapId;
        pModel->abCfg[offCap + 1] = 0;
        memcpy(&pModel->abCfg[offCap + 2], abBody, cbBody);
        aoffCaps[cCaps++] = (uint8_t)offCap;
        offNext = RT_ALIGN_32(offCap + 2 + (uint32_t)cbBody, 4);
        if (offNext > 0xfc)
            break;
    }
    if (cCaps)
    {
        /* Link them: in the order they were made up, the other way around or mixed up. */
        uint32_t const uOrder = tstRnd(0, 9);
        if (uOrder >= 7)
            for (uint32_t i = 0; i < cCaps / 2; i++)
            {
                uint32_t const iOther = uOrder == 7 ? cCaps - 1 - i : tstRnd(0, cCaps - 1);
                uint8_t const  offTmp = aoffCaps[i];
                aoffCaps[i]      = aoffCaps[iOther];
                aoffCaps[iOther] = offTmp;
            }
        pModel->abCfg[VBOX_PCI_CAPABILITY_LIST] = aoffCaps[0];
        for (uint32_t i = 0; i + 1 < cCaps; i++)
            pModel->abCfg[aoffCaps[i] + 1] = aoffCaps[i + 1];
        pModel->abCfg[VBOX_PCI_STATUS] |= VBOX_PCI_STATUS_CAP_LIST;

        /* A list which isn't one: looping, pointing into the middle of something or to nowhere. */
        if (tstRndChance(12))
        {
            uint8_t * const pbLink = tstRndChance(15)
                                   ? &pModel->abCfg[VBOX_PCI_CAPABILITY_LIST]
                                   : &pModel->abCfg[aoffCaps[tstRnd(0, cCaps - 1)] + 1];
            switch (tstRnd(0, 4))
            {
                case 0:  *pbLink = aoffCaps[tstRnd(0, cCaps - 1)];                       break;
                case 1:  *pbLink = (uint8_t)(aoffCaps[tstRnd(0, cCaps - 1)] + tstRnd(1, 3)); break;
                case 2:  *pbLink = (uint8_t)tstRnd(1, 0x3f);                             break;
                case 3:  *pbLink = 0xff;                                                 break;
                default: *pbLink = (uint8_t)tstRnd(0, 255);                              break;
            }
        }
    }
    else if (tstRndChance(5))
        pModel->abCfg[VBOX_PCI_STATUS] |= VBOX_PCI_STATUS_CAP_LIST; /* Says so and has none. */

    /*
     * The extended capabilities.
     */
    if (   pModel->cbCfg == 4096
        && tstRndChance(80))
    {
        uint32_t       off        = 0x100;
        uint32_t const cExtWanted = tstRnd(1, 8);
        for (uint32_t i = 0; i < cExtWanted; i++)
        {
            uint32_t offNextExt = i + 1 < cExtWanted ? off + tstRnd(1, 16) * 4 : 0;
            if (offNextExt > 0xffc)
                offNextExt = 0;
            if (tstRndChance(8))
                offNextExt = tstRndChance(50) ? 0x100 : tstRnd(0, 0xfff); /* looping or pointing to nowhere */
            tstModelSetU32(pModel, off, tstRnd(1, 0x30) | (tstRnd(1, 3) << 16) | (offNextExt << 20));
            if (off + 8 <= 4096)
                tstModelSetU32(pModel, off + 4, RTRandAdvU32(g_hTstRand));
            if (   offNextExt < 0x100
                || offNextExt > 0xffc
                || (offNextExt & 3))
                break;
            off = offNextExt;
        }
    }

    /*
     * Properties which make the device unusable or awkward.
     */
    pModel->acIrqs[VFIO_PCI_ERR_IRQ_INDEX] = tstRndChance(90) ? 1 : 0;
    pModel->acIrqs[VFIO_PCI_REQ_IRQ_INDEX] = tstRndChance(90) ? 1 : 0;
    pModel->fNoIommu         = tstRndChance(2);
    pModel->fNotPci          = tstRndChance(2);
    pModel->fNoFunctionReset = tstRndChance(20);
    pModel->fNoBusReset      = tstRndChance(30);
    pInfo->fExposeVga        = fExposeVga;
}


/**
 * Lets the guest do one random thing to the device.
 *
 * @param   pModel              The device model.
 * @param   pDev                The PCI function of the fake kernel.
 * @param   pInfo               What is known about the device model.
 */
static void tstFuzzGuestOp(PCTSTVFIODEVCFG pModel, PTSTVFIODEV pDev, PCTSTFUZZINFO pInfo)
{
    static const uint8_t s_acbAccess[] = { 1, 2, 4 };
    uint32_t const       uOp           = tstRnd(0, 99);
    if (uOp < 40)
    {
        /* A config space write. */
        unsigned const cb  = s_acbAccess[tstRnd(0, RT_ELEMENTS(s_acbAccess) - 1)];
        uint32_t       off;
        uint32_t       u32 = tstRndValue();
        switch (tstRnd(0, 9))
        {
            case 0:
            case 1:
            case 2:
                /* The command register, often turning on what makes the device do things. */
                off = VBOX_PCI_COMMAND;
                if (tstRndChance(70))
                    u32 = tstRnd(0, 7) | (tstRndChance(20) ? VBOX_PCI_COMMAND_INTX_DISABLE : 0);
                break;

            case 3:
            case 4:
            {
                /* A BAR: sizing it, disabling it or giving it the address reserved for it here. */
                uint32_t const iBar = tstRnd(0, 5);
                off = VBOX_PCI_BASE_ADDRESS_0 + iBar * 4;
                if (tstRndChance(85))
                    u32 = tstRndChance(20)                                ? UINT32_MAX
                        : tstRndChance(15)                                ? UINT32_C(0)
                        : (pModel->abCfg[off] & PCI_ADDRESS_SPACE_IO)     ? TST_FUZZ_IO_PORT(iBar)
                        :                                                   TST_FUZZ_MEM_ADDR(iBar);
                break;
            }

            case 5:
            case 6:
            case 7:
                /* Where the capabilities are. */
                off = tstRnd(0x34, 0xff);
                break;

            default:
                off = tstRnd(0, pModel->cbCfg - 1);
                break;
        }
        if (tstRndChance(90))
            off &= ~(uint32_t)(cb - 1);
        if (off + cb <= 4096)
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, off, u32, cb);
    }
    else if (uOp < 60)
    {
        /* A config space read. */
        unsigned const cb  = s_acbAccess[tstRnd(0, RT_ELEMENTS(s_acbAccess) - 1)];
        uint32_t       off = tstRnd(0, tstRndChance(50) ? 0xff : 4095);
        if (tstRndChance(90))
            off &= ~(uint32_t)(cb - 1);
        if (off + cb <= 4096)
            tstPdmPciCfgRead(0, TST_PCI_DEVFN, off, cb);
    }
    else if (uOp < 82)
    {
        /*
         * An access to where a BAR might be mapped: around where something starts or
         * ends in it, around page boundaries or just anywhere.
         */
        uint32_t const iBar   = tstRnd(0, 5);
        uint64_t const cbBar  = RT_MAX(pModel->aRegions[iBar].cb, 16);
        bool const     fEdge  = pInfo->acEdges[iBar] && tstRndChance(45);
        uint32_t const offBar = fEdge
                              ? pInfo->aaoffEdges[iBar][tstRnd(0, pInfo->acEdges[iBar] - 1)] + tstRnd(0, 16) - 8
                              : tstRndChance(50)
                              ? (uint32_t)(tstRnd(0, 16) * 0x1000 + tstRnd(0, 0x40) - 0x20) % (uint32_t)cbBar
                              : tstRnd(0, (uint32_t)cbBar - 1);
        if (pModel->abCfg[VBOX_PCI_BASE_ADDRESS_0 + iBar * 4] & PCI_ADDRESS_SPACE_IO)
        {
            unsigned const cb  = s_acbAccess[tstRnd(0, RT_ELEMENTS(s_acbAccess) - 1)];
            uint32_t       u32 = 0;
            if (tstRndChance(50))
                tstPdmIoPortRead((RTIOPORT)(TST_FUZZ_IO_PORT(iBar) + (offBar & 0xff)), &u32, cb);
            else
                tstPdmIoPortWrite((RTIOPORT)(TST_FUZZ_IO_PORT(iBar) + (offBar & 0xff)), tstRndValue(), cb);
        }
        else
        {
            static const uint8_t s_acbMmio[] = { 1, 2, 4, 8 };
            unsigned const cb = s_acbMmio[tstRnd(0, RT_ELEMENTS(s_acbMmio) - 1)];
            uint64_t       u64 = RT_MAKE_U64(tstRndValue(), tstRndValue());
            RTGCPHYS const GCPhys = TST_FUZZ_MEM_ADDR(iBar)
                                  + (tstRndChance(fEdge ? 40 : 90) ? (offBar & ~(uint32_t)(cb - 1)) : offBar);
            if (tstRndChance(50))
                tstPdmPhysRead(GCPhys, &u64, cb);
            else
                tstPdmPhysWrite(GCPhys, &u64, cb);
        }
    }
    else if (uOp < 90)
    {
        /* The device raises an interrupt.  Which fails if it isn't set up, and that is fine. */
        uint32_t const uIrqIndex = tstRnd(VFIO_PCI_INTX_IRQ_INDEX, VFIO_PCI_MSIX_IRQ_INDEX);
        if (pModel->acIrqs[uIrqIndex])
            tstVfioKrnlDevTriggerIrq(pDev, uIrqIndex, tstRnd(0, RT_MIN(pModel->acIrqs[uIrqIndex], 2048) - 1));
    }
    else if (uOp < 93)
    {
        if (pInfo->fExposeVga)
        {
            /* The legacy VGA ranges. */
            uint64_t u64 = RT_MAKE_U64(tstRndValue(), tstRndValue());
            uint32_t u32 = 0;
            switch (tstRnd(0, 4))
            {
                case 0:  tstPdmIoPortRead((RTIOPORT)tstRnd(0x3b0, 0x3df), &u32, 1);                            break;
                case 1:  tstPdmIoPortWrite((RTIOPORT)tstRnd(0x3b0, 0x3df), tstRndValue(), 1);                  break;
                case 2:  tstPdmPhysRead(tstRnd(0xa0000, 0xbfff8), &u64, 4);                                    break;
                case 3:  tstPdmPhysWrite(tstRnd(0xa0000, 0xbfff8), &u64, 4);                                   break;
                default: tstPdmPhysFill(tstRnd(0xa0000, 0xbffff), tstRndValue(), 1U << tstRnd(0, 2), tstRnd(0, 0x10000)); break;
            }
        }
    }
    else if (uOp < 96)
        tstPdmReset();
    else if (uOp == 99 && tstRndChance(30))
    {
        /* The host takes the device back for good or reports an error of it.  Whatever comes after
           this races with the device letting go of it. */
        if (tstRndChance(60))
            tstVfioKrnlDevRemove(pDev);
        else
            tstVfioKrnlDevSignalError(pDev);
        g_fTstFuzzRemoved = true;
    }
    else if (!g_fTstFuzzRemoved)
    {
        /* The device stops answering for a while. */
        tstVfioKrnlDevSetGone(pDev, true);
        for (uint32_t i = 0, cOps = tstRnd(1, 8); i < cOps; i++)
        {
            uint32_t u32 = 0;
            tstPdmPciCfgRead(0, TST_PCI_DEVFN, tstRnd(0, 0xff) & ~UINT32_C(3), 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, tstRnd(0, 0xff) & ~UINT32_C(3), tstRndValue(), 4);
            tstPdmPhysRead(TST_FUZZ_MEM_ADDR(tstRnd(0, 5)) + (tstRnd(0, 0xfff) & ~UINT32_C(3)), &u32, 4);
        }
        tstVfioKrnlDevSetGone(pDev, false);
    }
}


/**
 * Random device models with random guest accesses.
 *
 * Whatever the device looks like, the VM is either constructed or not, with
 * nothing left behind in the latter case, and whatever the guest does, the
 * VM process survives it and the host kernel sees no request it would refuse
 * for being out of bounds.  This is of most use with the sanitizers.
 *
 * The number of models and the seed can be set with the environment variables
 * TSTDEVPCIVFIO_FUZZ_MODELS and TSTDEVPCIVFIO_FUZZ_SEED, the seed of a model
 * which fails is given in the output.
 */
static void tstFuzz(void)
{
    RTTestISub("Random device models and guest accesses");

    uint32_t    cModels = 150;
    uint32_t    uSeed   = UINT32_C(0x20261111);
    const char *psz     = RTEnvGet("TSTDEVPCIVFIO_FUZZ_MODELS");
    if (psz)
        cModels = RTStrToUInt32(psz);
    psz = RTEnvGet("TSTDEVPCIVFIO_FUZZ_SEED");
    if (psz)
        uSeed = RTStrToUInt32(psz);

    int rc = RTRandAdvCreateParkMiller(&g_hTstRand);
    RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
    if (RT_FAILURE(rc))
        return;

    uint32_t cConstructed = 0;
    for (uint32_t iModel = 0; iModel < cModels; iModel++)
    {
        uint32_t const uModelSeed    = uSeed + iModel;
        uint32_t const cErrorsBefore = RTTestIErrorCount();
        RTRandAdvSeed(g_hTstRand, uModelSeed);
        g_fTstFuzzRemoved = false;

        static TSTVFIODEVCFG s_Model; /* Too big for the stack. */
        TSTFUZZINFO Info;
        tstFuzzModelInit(&s_Model, &Info);
        PTSTVFIODEV pDev = NULL;
        g_fTstExposeVga     = Info.fExposeVga;
        g_fTstInterceptMmio = tstRndChance(10);
        g_fTstLegacy        = tstRndChance(10);
        rc = tstFixtureSetup(&s_Model, 1, &pDev, NULL);
        g_fTstExposeVga     = false;
        g_fTstInterceptMmio = false;
        g_fTstLegacy        = false;
        if (RT_SUCCESS(rc))
        {
            cConstructed++;
            uint64_t const cbMapped = tstVfioKrnlGetDmaMappedBytes();
            RTTESTI_CHECK_MSG(cbMapped == TST_RAM_SIZE - TSTPDM_RAM_HOLE_SIZE, ("%RU64 bytes mapped for DMA\n", cbMapped));
            tstPdmPowerOn();

            /* Most guests start out with setting the device up the way a firmware does it. */
            if (tstRndChance(80))
            {
                for (uint32_t iBar = 0; iBar < 6; iBar++)
                    tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0 + iBar * 4,
                                        (s_Model.abCfg[VBOX_PCI_BASE_ADDRESS_0 + iBar * 4] & PCI_ADDRESS_SPACE_IO)
                                      ? TST_FUZZ_IO_PORT(iBar) : TST_FUZZ_MEM_ADDR(iBar), 4);
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND,
                                  VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            }

            for (uint32_t iOp = 0, cOps = tstRnd(20, 400); iOp < cOps; iOp++)
                tstFuzzGuestOp(&s_Model, pDev, &Info);

            /* The guest never changes what is mapped for DMA, and the identity of the device stays what it is. */
            RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == cbMapped,
                              ("%RU64 bytes mapped for DMA, was %RU64\n", tstVfioKrnlGetDmaMappedBytes(), cbMapped));
            uint32_t const idVendor = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2);
            RTTESTI_CHECK_MSG(   idVendor == RT_MAKE_U16(s_Model.abCfg[VBOX_PCI_VENDOR_ID], s_Model.abCfg[VBOX_PCI_VENDOR_ID + 1])
                              || (g_fTstFuzzRemoved && idVendor == UINT32_C(0xffff)),
                              ("vendor ID %#RX32\n", idVendor));
        }
        else
            RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == 0,
                              ("%RU64 bytes mapped for DMA with the VM construction having failed\n",
                               tstVfioKrnlGetDmaMappedBytes()));

        /* Nothing the host kernel would refuse for being out of bounds. */
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
        tstFixtureTeardown();

        if (RTTestIErrorCount() != cErrorsBefore)
        {
            RTTestIFailureDetails("the model with seed %#RX32 failed (construction: %Rrc); "
                                  "run with TSTDEVPCIVFIO_FUZZ_SEED=%u TSTDEVPCIVFIO_FUZZ_MODELS=1 to get it again\n",
                                  uModelSeed, rc, uModelSeed);
            break;
        }
    }
    RTTestIPrintf(RTTESTLVL_ALWAYS, "%u device model(s) starting with seed %#RX32, %u of them made it into a VM\n",
                  cModels, uSeed, cConstructed);

    RTRandAdvDestroy(g_hTstRand);
    g_hTstRand = NIL_RTRAND;
}


/*
 *
 * The PCI express root port with a hot-plug capable slot.
 *
 */

/** The device number of the root port on the root bus. */
#define TSTPORT_DEV_NO          24
/** The device and function number of the root port. */
#define TSTPORT_DEVFN           (TSTPORT_DEV_NO << 3)
/** The bus number the guest gives to the secondary bus of the root port. */
#define TSTPORT_SEC_BUS         1
/** Config space offset of the MSI capability of the root port. */
#define TSTPORT_MSI_CAP         0x80
/** Config space offset of the PCI express capability of the root port. */
#define TSTPORT_EXP_CAP         0xa0
/** Size of the PCI express capability of the root port. */
#define TSTPORT_EXP_CAP_SIZE    0x3c
/** @name Registers of the PCI express capability, as config space offsets of the root port.
 * @{ */
#define TSTPORT_EXP_FLAGS       (TSTPORT_EXP_CAP + 0x02)
#define TSTPORT_LNKCAP          (TSTPORT_EXP_CAP + 0x0c)
#define TSTPORT_LNKCTL          (TSTPORT_EXP_CAP + 0x10)
#define TSTPORT_LNKSTA          (TSTPORT_EXP_CAP + 0x12)
#define TSTPORT_SLTCAP          (TSTPORT_EXP_CAP + 0x14)
#define TSTPORT_SLTCTL          (TSTPORT_EXP_CAP + 0x18)
#define TSTPORT_SLTSTA          (TSTPORT_EXP_CAP + 0x1a)
/** @} */
/** Slot control of an empty slot after a reset: no power, both indicators off. */
#define TSTPORT_SLTCTL_EMPTY    UINT16_C(0x07c0)
/** Slot control of an occupied slot after a reset: power and power indicator on, attention indicator off. */
#define TSTPORT_SLTCTL_OCCUPIED UINT16_C(0x01c0)
/** What a guest adds to the slot control to get told about everything the slot does. */
#define TSTPORT_SLTCTL_ENABLES  (  VBOX_PCI_EXP_SLTCTL_ATNB | VBOX_PCI_EXP_SLTCTL_PRSD | VBOX_PCI_EXP_SLTCTL_CMDC \
                                 | VBOX_PCI_EXP_SLTCTL_HPIE | VBOX_PCI_EXP_SLTCTL_LLCHG)
/** What a guest adds to the slot control which goes by the attention button of the slot and does
 * not ask for being told when the presence of a device changes. */
#define TSTPORT_SLTCTL_ENABLES_BUTTON (  VBOX_PCI_EXP_SLTCTL_ATNB | VBOX_PCI_EXP_SLTCTL_CMDC | VBOX_PCI_EXP_SLTCTL_HPIE \
                                       | VBOX_PCI_EXP_SLTCTL_LLCHG)
/** The secondary bus reset bit of the bridge control register of the root port. */
#define TSTPORT_BRIDGE_CTL_BUS_RESET UINT16_C(0x0040)
/** The message address the guest gives the root port for its interrupt. */
#define TSTPORT_MSI_ADDR        UINT32_C(0xfee01000)
/** The message data the guest gives the root port for its interrupt. */
#define TSTPORT_MSI_DATA        UINT16_C(0x0051)

/**
 * The registers of the PCI express capability of a root port with a hot-plug
 * capable slot and the bits in them the guest can do something about.
 */
static const struct
{
    /** Offset into the capability. */
    uint8_t     off;
    /** Size of the register in bytes. */
    uint8_t     cb;
    /** Bits the guest can set and clear. */
    uint32_t    fRw;
    /** Bits the guest clears by writing a one, none of which ever gets set but those of the slot status. */
    uint32_t    fRw1c;
    /** Read-only bits which go with what happens to the slot. */
    uint32_t    fDynamic;
} g_aTstPortRegs[] =
{
    { 0x00, 2, 0,      0,                    0 }, /* Capability ID, next capability. */
    { 0x02, 2, 0,      0,                    0 }, /* PCI express capabilities. */
    { 0x04, 4, 0,      0,                    0 }, /* Device capabilities. */
    { 0x08, 2, 0x78ff, 0,                    0 }, /* Device control. */
    { 0x0a, 2, 0,      0x000f,               0 }, /* Device status. */
    { 0x0c, 4, 0,      0,                    0 }, /* Link capabilities. */
    { 0x10, 2, 0x0cd3, 0,                    0 }, /* Link control. */
    { 0x12, 2, 0,      0xc000,               VBOX_PCI_EXP_LNKSTA_DL_ACT }, /* Link status. */
    { 0x14, 4, 0,      0,                    0 }, /* Slot capabilities. */
    { 0x18, 2, 0x17fb, 0,                    0 }, /* Slot control. */
    { 0x1a, 2, 0,      0x011f,               VBOX_PCI_EXP_SLTSTA_PRES }, /* Slot status. */
    { 0x1c, 2, 0x000f, 0,                    0 }, /* Root control. */
    { 0x1e, 2, 0,      0,                    0 }, /* Root capabilities. */
    { 0x20, 4, 0,      UINT32_C(0x00010000), 0 }, /* Root status. */
    { 0x24, 4, 0,      0,                    0 }, /* Device capabilities 2. */
    { 0x28, 2, 0,      0,                    0 }, /* Device control 2. */
    { 0x2a, 2, 0,      0,                    0 }, /* Device status 2. */
    { 0x2c, 4, 0,      0,                    0 }, /* Link capabilities 2. */
    { 0x30, 2, 0xffbf, 0,                    0 }, /* Link control 2. */
    { 0x32, 2, 0,      0,                    0 }, /* Link status 2. */
    { 0x34, 4, 0,      0,                    0 }, /* Slot capabilities 2. */
    { 0x38, 2, 0,      0,                    0 }, /* Slot control 2. */
    { 0x3a, 2, 0,      0,                    0 }  /* Slot status 2. */
};

/** What the tests playing the device in the hot-plug capable slot got told about the link. */
static struct
{
    /** Number of calls. */
    uint32_t    cCalls;
    /** Number of calls which came without the PCI lock being held. */
    uint32_t    cCallsUnlocked;
    /** The state of the link according to the last call, down before the first one. */
    bool        fLinkUp;
    /** The device instance the last call came with. */
    PPDMDEVINS  pDevIns;
} g_TstPortLink;


/** @callback_method_impl{FNDEVPCIHPSLOTLINK} */
static DECLCALLBACK(void) tstPortLinkChanged(PPDMDEVINS pDevIns, bool fLinkUp)
{
    g_TstPortLink.cCalls++;
    if (!tstPdmPciLockIsOwner())
        g_TstPortLink.cCallsUnlocked++;
    g_TstPortLink.fLinkUp = fLinkUp;
    g_TstPortLink.pDevIns = pDevIns;
}


/** How long tstPortFixtureSetupEx() configures the passthrough device to give the guest for
 * letting go of it when the host wants it back, in milliseconds; 0 for leaving it at the default. */
static uint32_t g_cMsTstGuestRelease = 0;


/**
 * Gets the interface the passthrough device has for whoever manages the VM,
 * the way that one gets it.
 *
 * @returns The interface, NULL if the device has none (test failure reported).
 * @param   pDevIns             The device instance of the passthrough device.
 */
static PPDMIPCIPASSTHROUGHPORT tstDevGetPort(PPDMDEVINS pDevIns)
{
    PPDMIPCIPASSTHROUGHPORT pPort = NULL;
    PPDMIBASE               pBase = NULL;
    int rc = tstPdmQueryDeviceLun(pDevIns->pReg->szName, pDevIns->iInstance, 0 /*iLun*/, &pBase);
    if (RT_SUCCESS(rc))
        pPort = PDMIBASE_QUERY_INTERFACE(pBase, PDMIPCIPASSTHROUGHPORT);
    if (!pPort)
        RTTestIFailed("the passthrough device has no interface for the management\n");
    return pPort;
}


/** Takes the device out of its slot the way the management does it. */
static int tstDevSlotDetach(PPDMDEVINS pDevIns, RTMSINTERVAL cMsWait, bool fForce)
{
    PPDMIPCIPASSTHROUGHPORT pPort = tstDevGetPort(pDevIns);
    return pPort ? pPort->pfnDetach(pPort, cMsWait, fForce) : VERR_PDM_MISSING_INTERFACE;
}


/** Puts the device into its slot the way the management does it. */
static int tstDevSlotAttach(PPDMDEVINS pDevIns)
{
    PPDMIPCIPASSTHROUGHPORT pPort = tstDevGetPort(pDevIns);
    return pPort ? pPort->pfnAttach(pPort) : VERR_PDM_MISSING_INTERFACE;
}


/**
 * The values of a layout as the interface for the management tells them.
 */
typedef struct TSTLAYOUTVALUES
{
    /** Number of values. */
    uint32_t            cValues;
    /** Number of values the interface was to tell before the caller had enough, 0 for all. */
    uint32_t            cStopAt;
    /** The values. */
    struct
    {
        /** The name. */
        char            szName[32];
        /** The value. */
        uint64_t        u64Value;
    }                   aValues[64];
} TSTLAYOUTVALUES;


/**
 * @callback_method_impl{FNPDMPCIPASSTHROUGHLAYOUTVALUE, Takes note of a value of a layout.}
 */
static DECLCALLBACK(int) tstDevLayoutValue(void *pvUser, const char *pszName, uint64_t u64Value)
{
    TSTLAYOUTVALUES *pValues = (TSTLAYOUTVALUES *)pvUser;
    if (pValues->cValues >= RT_ELEMENTS(pValues->aValues))
        return VERR_BUFFER_OVERFLOW;
    RTStrCopy(pValues->aValues[pValues->cValues].szName, sizeof(pValues->aValues[0].szName), pszName);
    pValues->aValues[pValues->cValues].u64Value = u64Value;
    pValues->cValues++;
    return pValues->cValues == pValues->cStopAt ? VERR_CANCELLED : VINF_SUCCESS;
}


/**
 * Looks up a value of a layout.
 *
 * @returns The value, the default if the layout has no value by that name.
 * @param   pValues             The values.
 * @param   pszName             The name.
 * @param   u64Default          The default.
 * @param   pcFound             Counts the values which were found.
 */
static uint64_t tstLayoutValueGet(TSTLAYOUTVALUES const *pValues, const char *pszName, uint64_t u64Default, uint32_t *pcFound)
{
    for (uint32_t i = 0; i < pValues->cValues; i++)
        if (!strcmp(pValues->aValues[i].szName, pszName))
        {
            *pcFound += 1;
            return pValues->aValues[i].u64Value;
        }
    return u64Default;
}


/**
 * Queries the layout of a function the way the management does it, and puts
 * the values where they belong in the structure the device and the tests work
 * with.  What is not told has the value the device takes for it if the
 * configuration doesn't have it.
 *
 * @returns VBox status code.
 * @param   pDevIns             The device instance of the passthrough device.
 * @param   iFun                The function.
 * @param   pLayout             Where to return the layout.
 */
static int tstDevQueryLayout(PPDMDEVINS pDevIns, uint32_t iFun, PPCIVFIOFUNLAYOUT pLayout)
{
    RT_ZERO(*pLayout);
    PPDMIPCIPASSTHROUGHPORT pPort = tstDevGetPort(pDevIns);
    if (!pPort)
        return VERR_PDM_MISSING_INTERFACE;
    static TSTLAYOUTVALUES s_Values; /* Too big for the stack next to the device models. */
    RT_ZERO(s_Values);
    int rc = pPort->pfnQueryLayout(pPort, iFun, tstDevLayoutValue, &s_Values);
    if (RT_FAILURE(rc))
        return rc;

    uint32_t cFound = 0;
    pLayout->cbPciCfg = (uint32_t)tstLayoutValueGet(&s_Values, "ConfigSpaceSize", 256, &cFound);
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pLayout->aBars); iBar++)
    {
        char szName[32];
        RTStrPrintf(szName, sizeof(szName), "Bar%uSize", iBar);
        pLayout->aBars[iBar].cb            = tstLayoutValueGet(&s_Values, szName, 0, &cFound);
        RTStrPrintf(szName, sizeof(szName), "Bar%uIoPorts", iBar);
        pLayout->aBars[iBar].fIoPorts      = tstLayoutValueGet(&s_Values, szName, 0, &cFound) != 0;
        RTStrPrintf(szName, sizeof(szName), "Bar%u64Bit", iBar);
        pLayout->aBars[iBar].f64Bit        = tstLayoutValueGet(&s_Values, szName, 0, &cFound) != 0;
        RTStrPrintf(szName, sizeof(szName), "Bar%uPrefetchable", iBar);
        pLayout->aBars[iBar].fPrefetchable = tstLayoutValueGet(&s_Values, szName, 0, &cFound) != 0;
        RTStrPrintf(szName, sizeof(szName), "Bar%uMappable", iBar);
        pLayout->aBars[iBar].fMappable     = tstLayoutValueGet(&s_Values, szName, 0, &cFound) != 0;
    }
    pLayout->cbRom           = tstLayoutValueGet(&s_Values, "RomSize", 0, &cFound);
    pLayout->fVga            = tstLayoutValueGet(&s_Values, "Vga", 0, &cFound) != 0;
    pLayout->fMsix           = tstLayoutValueGet(&s_Values, "Msix", 0, &cFound) != 0;
    pLayout->iBarMsix        = (uint8_t)tstLayoutValueGet(&s_Values, "MsixBar", UINT8_MAX, &cFound);
    pLayout->acIrqVectors[0] = (uint32_t)tstLayoutValueGet(&s_Values, "IntxVectors", 0, &cFound);
    pLayout->acIrqVectors[1] = (uint32_t)tstLayoutValueGet(&s_Values, "MsiVectors", 0, &cFound);
    pLayout->acIrqVectors[2] = (uint32_t)tstLayoutValueGet(&s_Values, "MsixVectors", 0, &cFound);
    pLayout->offMsixTbl      = (uint32_t)tstLayoutValueGet(&s_Values, "MsixTableOffset", 0, &cFound);
    pLayout->offMsixPba      = (uint32_t)tstLayoutValueGet(&s_Values, "MsixPbaOffset", 0, &cFound);
    if (cFound != s_Values.cValues)
        RTTestIFailed("the layout of function %u has %u value(s), %u of them under names which are known\n",
                      iFun, s_Values.cValues, cFound);
    return VINF_SUCCESS;
}


/** The values tstPortFixtureSetupEx() puts into the configuration of function 0 as its layout just as
 * they are, NULL for none.  This is what the management does with what the interface tells it. */
static TSTLAYOUTVALUES const *g_pTstLayoutValues = NULL;
/** The layouts tstPortFixtureSetupEx() puts into the configuration of the functions, NULL for none. */
static PCPCIVFIOFUNLAYOUT g_paTstLayouts = NULL;
/** The functions which are not there when tstPortFixtureSetupEx() creates the VM, a bit for each. */
static uint32_t g_fTstDevicesAbsent = 0;


/**
 * Puts the layout of a function into its configuration.
 *
 * @param   pCfgFun             The configuration node of the function.
 * @param   pLayout             The layout.
 */
static void tstCfgAddLayout(PCFGMNODE pCfgFun, PCPCIVFIOFUNLAYOUT pLayout)
{
    PCFGMNODE pCfgLayout = tstCfgNodeCreate(pCfgFun, "Layout");
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "ConfigSpaceSize", pLayout->cbPciCfg), VINF_SUCCESS);
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pLayout->aBars); iBar++)
        if (pLayout->aBars[iBar].cb)
        {
            char szName[32];
            RTStrPrintf(szName, sizeof(szName), "Bar%uSize", iBar);
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, szName, pLayout->aBars[iBar].cb), VINF_SUCCESS);
            RTStrPrintf(szName, sizeof(szName), "Bar%uIoPorts", iBar);
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, szName, pLayout->aBars[iBar].fIoPorts), VINF_SUCCESS);
            RTStrPrintf(szName, sizeof(szName), "Bar%u64Bit", iBar);
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, szName, pLayout->aBars[iBar].f64Bit), VINF_SUCCESS);
            RTStrPrintf(szName, sizeof(szName), "Bar%uPrefetchable", iBar);
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, szName, pLayout->aBars[iBar].fPrefetchable), VINF_SUCCESS);
            RTStrPrintf(szName, sizeof(szName), "Bar%uMappable", iBar);
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, szName, pLayout->aBars[iBar].fMappable), VINF_SUCCESS);
        }
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "RomSize", pLayout->cbRom), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "Vga", pLayout->fVga), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "Msix", pLayout->fMsix), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "MsixBar", pLayout->iBarMsix), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "IntxVectors", pLayout->acIrqVectors[0]), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "MsiVectors", pLayout->acIrqVectors[1]), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "MsixVectors", pLayout->acIrqVectors[2]), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "MsixTableOffset", pLayout->offMsixTbl), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, "MsixPbaOffset", pLayout->offMsixPba), VINF_SUCCESS);
}


/**
 * Sets up a VM with the ICH9 PCI bus and a bridge on it, a PCI express root
 * port usually, and optionally the fake kernel with PCI functions and a
 * passthrough device for them behind the bridge.
 *
 * Completing the VM construction is left to the caller.  tstFixtureTeardown()
 * has to be called regardless of the result.
 *
 * @returns Status code of the constructor which failed, or of whatever failed before.
 * @param   pszPortType         The "ExpressPortType" of the bridge, NULL for a bridge which is not PCI express.
 * @param   fHotPlug            Whether the bridge is configured to have a hot-plug capable slot.
 * @param   paModels            The PCI functions to put behind the bridge, the first one becomes function 0.
 * @param   cModels             Number of PCI functions, 0 for nothing behind the bridge.
 * @param   papDevs             Where to return the fake kernel handles of the functions.
 * @param   ppDevInsPort        Where to return the device instance of the bridge.
 * @param   ppDevInsDev         Where to return the device instance of the passthrough device, optional.
 */
static int tstPortFixtureSetupEx(const char *pszPortType, bool fHotPlug, PCTSTVFIODEVCFG paModels, uint32_t cModels,
                                 PTSTVFIODEV *papDevs, PPDMDEVINS *ppDevInsPort, PPDMDEVINS *ppDevInsDev)
{
    RT_ZERO(g_TstPortLink);
    *ppDevInsPort = NULL;
    if (ppDevInsDev)
        *ppDevInsDev = NULL;

    int rc = tstVfioKrnlInit();
    RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
    if (RT_FAILURE(rc))
        return rc;
    tstVfioKrnlSetLegacy(g_fTstLegacy);
    tstVfioKrnlSetUnsafeInterrupts(g_iTstUnsafeIrqsType1, g_iTstUnsafeIrqsIommufd);
    tstVfioKrnlSetNoIrqRemapping(g_fTstNoIrqRemapping);
    tstVfioKrnlSetContainerIommufd(g_fTstContainerIommufd);
    tstVfioKrnlSetUnsafeInterruptsOnAtSetContainer(g_fTstUnsafeIrqsOnAtSetContainer);
    tstVfioKrnlSetUnsafeInterruptsOnAtHandOut(g_fTstUnsafeIrqsOnAtHandOut);
    for (uint32_t i = 0; i < cModels; i++)
    {
        rc = tstVfioKrnlDevAdd(&paModels[i], &papDevs[i]);
        RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
        if (RT_FAILURE(rc))
            return rc;
        if (g_fTstDevicesAbsent & RT_BIT_32(i))
            tstVfioKrnlDevSetGone(papDevs[i], true);
    }

    rc = tstPdmInit(TST_RAM_SIZE);
    RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
    if (RT_FAILURE(rc))
        return rc;

    /* The root bus with an ECAM window for config space accesses. */
    PCFGMNODE pCfgInst = tstCfgNodeCreate(NULL, "0");
    PCFGMNODE pCfg     = tstCfgNodeCreate(pCfgInst, "Config");
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "IOAPIC", 1), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "McfgBase", TSTPDM_MCFG_BASE), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "McfgLength", TSTPDM_MCFG_SIZE), VINF_SUCCESS);
    rc = tstPdmDevCreate(&g_DevicePciIch9, 0 /*iInstance*/, pCfgInst, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pci: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_FAILURE(rc))
        return rc;

    /* The bridge. */
    pCfgInst = tstCfgNodeCreate(NULL, "0");
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIBusNo", 0), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIDeviceNo", TSTPORT_DEV_NO), VINF_SUCCESS);
    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIFunctionNo", 0), VINF_SUCCESS);
    pCfg = tstCfgNodeCreate(pCfgInst, "Config");
    if (pszPortType)
    {
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "ExpressEnabled", 1), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstCfgSetString(pCfg, "ExpressPortType", pszPortType), VINF_SUCCESS);
    }
    if (fHotPlug)
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "HotPlug", 1), VINF_SUCCESS);
    rc = tstPdmDevCreate(&g_DevicePciIch9Bridge, 0 /*iInstance*/, pCfgInst, ppDevInsPort);
    if (RT_FAILURE(rc))
        return rc;

    /* The passthrough device: the one thing on the secondary bus, which is the second PCI bus of the VM. */
    if (cModels)
    {
        pCfgInst = tstCfgNodeCreate(NULL, "0");
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIBusNo", 1), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIDeviceNo", 0), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIFunctionNo", 0), VINF_SUCCESS);
        pCfg = tstCfgNodeCreate(pCfgInst, "Config");
        if (g_cMsTstGuestRelease)
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "GuestReleaseTimeoutMs", g_cMsTstGuestRelease), VINF_SUCCESS);
        if (g_cMsTstErrorHold != UINT32_MAX)
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "ErrorHoldMs", g_cMsTstErrorHold), VINF_SUCCESS);
        if (g_cMsTstErrorHoldMax)
            RTTESTI_CHECK_RC(tstCfgSetInteger(pCfg, "ErrorHoldMaxMs", g_cMsTstErrorHoldMax), VINF_SUCCESS);
        if (g_fTstLegacy)
            RTTESTI_CHECK_RC(tstCfgSetString(pCfg, "VfioGroupPath", TSTVFIO_GROUP_NODE), VINF_SUCCESS);
        for (uint32_t i = 0; i < cModels; i++)
        {
            char szName[16];
            RTStrPrintf(szName, sizeof(szName), "Fun%u", i);
            PCFGMNODE pCfgFun = tstCfgNodeCreate(pCfg, szName);
            RTTESTI_CHECK_RC(tstCfgSetString(pCfgFun, "VfioPath", paModels[i].szNode), VINF_SUCCESS);
            if (i == 0 && g_fTstExposeVga)
                RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgFun, "ExposeVga", 1), VINF_SUCCESS);
            if (g_paTstLayouts)
                tstCfgAddLayout(pCfgFun, &g_paTstLayouts[i]);
            else if (g_pTstLayoutValues && i == 0)
            {
                PCFGMNODE pCfgLayout = tstCfgNodeCreate(pCfgFun, "Layout");
                for (uint32_t iValue = 0; iValue < g_pTstLayoutValues->cValues; iValue++)
                    RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgLayout, g_pTstLayoutValues->aValues[iValue].szName,
                                                      g_pTstLayoutValues->aValues[iValue].u64Value), VINF_SUCCESS);
            }
        }
        rc = tstPdmDevCreate(&g_DevicePciVfio, 0 /*iInstance*/, pCfgInst, ppDevInsDev);
    }
    return rc;
}


/** tstPortFixtureSetupEx() with one PCI function behind the bridge or with none. */
static int tstPortFixtureSetup(const char *pszPortType, bool fHotPlug, PCTSTVFIODEVCFG pModel, PTSTVFIODEV *ppDev,
                               PPDMDEVINS *ppDevInsPort, PPDMDEVINS *ppDevInsDev)
{
    return tstPortFixtureSetupEx(pszPortType, fHotPlug, pModel, pModel ? 1 : 0, ppDev, ppDevInsPort, ppDevInsDev);
}


/** Reads from the config space of the root port like the guest does. */
static uint32_t tstPortCfgRead(uint32_t offReg, unsigned cb)
{
    return tstPdmPciCfgRead(0, TSTPORT_DEVFN, offReg, cb);
}


/** Writes to the config space of the root port like the guest does. */
static void tstPortCfgWrite(uint32_t offReg, uint32_t u32Value, unsigned cb)
{
    tstPdmPciCfgWrite(0, TSTPORT_DEVFN, offReg, u32Value, cb);
}


/**
 * Writes to the config space of the root port the way a reset of the VM and
 * loading a saved state do it: straight to the port, without the PCI lock being
 * held.
 */
static void tstPortCfgWriteDirect(PPDMDEVINS pDevInsPort, uint32_t offReg, uint32_t u32Value, unsigned cb)
{
    PPDMPCIDEV const pPciDev  = pDevInsPort->apPciDevs[0];
    VBOXSTRICTRC     rcStrict = VERR_INTERNAL_ERROR;
    if (pPciDev->Int.s.pfnConfigWrite)
        rcStrict = pPciDev->Int.s.pfnConfigWrite(pDevInsPort, pPciDev, offReg, cb, u32Value);
    RTTESTI_CHECK_MSG(rcStrict == VINF_SUCCESS, ("%Rrc\n", VBOXSTRICTRC_VAL(rcStrict)));
}


/** Gives the root port its bus numbers, which is what a firmware does first. */
static void tstPortGuestSetBusNumbers(void)
{
    tstPortCfgWrite(VBOX_PCI_PRIMARY_BUS, 0, 1);
    tstPortCfgWrite(VBOX_PCI_SECONDARY_BUS, TSTPORT_SEC_BUS, 1);
    tstPortCfgWrite(VBOX_PCI_SUBORDINATE_BUS, TSTPORT_SEC_BUS, 1);
}


/** Sets up and enables MSI of the root port, which is what a guest does to get interrupts from it. */
static void tstPortGuestEnableMsi(void)
{
    tstPortCfgWrite(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO, TSTPORT_MSI_ADDR, 4);
    tstPortCfgWrite(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_ADDRESS_HI, 0, 4);
    tstPortCfgWrite(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_DATA_64, TSTPORT_MSI_DATA, 2);
    tstPortCfgWrite(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL,
                    tstPortCfgRead(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, 2) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
}


/**
 * Checks what the guest and the device in the slot see of the hot-plug capable
 * slot, and how many interrupts the root port has sent so far.
 *
 * @param   uLine               The line of the caller.
 * @param   uSltStaExpected     The expected slot status.
 * @param   fLinkUpExpected     Whether the link is expected to be up.
 * @param   cLinkCallsExpected  How often the device in the slot is expected to have been told about the link.
 * @param   cMsisExpected       The expected number of interrupts.
 */
static void tstPortCheck(unsigned uLine, uint16_t uSltStaExpected, bool fLinkUpExpected, uint32_t cLinkCallsExpected,
                         uint32_t cMsisExpected)
{
    uint32_t const uSltSta = tstPortCfgRead(TSTPORT_SLTSTA, 2);
    if (uSltSta != uSltStaExpected)
        RTTestIFailed("line %u: slot status %#RX32, expected %#RX16\n", uLine, uSltSta, uSltStaExpected);

    bool const fLinkUp = RT_BOOL(tstPortCfgRead(TSTPORT_LNKSTA, 2) & VBOX_PCI_EXP_LNKSTA_DL_ACT);
    if (fLinkUp != fLinkUpExpected)
        RTTestIFailed("line %u: the guest sees the link %s\n", uLine, fLinkUp ? "up" : "down");
    if (g_TstPortLink.cCalls != cLinkCallsExpected)
        RTTestIFailed("line %u: the device in the slot was told %u time(s) about the link, expected %u\n",
                      uLine, g_TstPortLink.cCalls, cLinkCallsExpected);
    else if (g_TstPortLink.fLinkUp != fLinkUpExpected)
        RTTestIFailed("line %u: the device in the slot was told that the link is %s\n",
                      uLine, g_TstPortLink.fLinkUp ? "up" : "down");
    if (g_TstPortLink.cCallsUnlocked)
        RTTestIFailed("line %u: the device in the slot was told %u time(s) about the link without the PCI lock being held\n",
                      uLine, g_TstPortLink.cCallsUnlocked);

    uint32_t const cMsis = tstPdmMsiGetCount();
    if (cMsis != cMsisExpected)
        RTTestIFailed("line %u: %u interrupt(s) from the root port, expected %u\n", uLine, cMsis, cMsisExpected);
    else if (cMsis)
    {
        TSTPDMMSI Msi;
        if (   !tstPdmMsiGet(cMsis - 1, &Msi)
            || Msi.uBusDevFn != PCIBDF_MAKE(0, TSTPORT_DEVFN)
            || Msi.uAddr != TSTPORT_MSI_ADDR
            || Msi.uData != TSTPORT_MSI_DATA)
            RTTestIFailed("line %u: the last interrupt is not what the guest asked for: sender %#RX16 address %#RX64 data %#RX32\n",
                          uLine, Msi.uBusDevFn, Msi.uAddr, Msi.uData);
    }
}


/**
 * The bridge without and with a hot-plug capable slot: what it tells the guest
 * about itself and what the guest can change of that.
 */
static void tstPortRegisters(void)
{
    RTTestISub("Root port: registers of the hot-plug slot");

    /*
     * Not asked for: the port is what it always was.
     */
    PPDMDEVINS pDevInsPort = NULL;
    int rc = tstPortFixtureSetup("RootCmplxRootPort", false /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pcibridge: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
        tstPdmPowerOn();
        RTTESTI_CHECK(tstPortCfgRead(VBOX_PCI_CAPABILITY_LIST, 1) == TSTPORT_EXP_CAP);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_EXP_CAP, 2) == VBOX_PCI_CAP_ID_EXP);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_MSI_CAP, 4) == 0);
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_EXP_FLAGS, 2) & VBOX_PCI_EXP_FLAGS_SLOT));
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_LNKCAP, 4) & VBOX_PCI_EXP_LNKCAP_DLLA));
        RTTESTI_CHECK_MSG(tstPortCfgRead(TSTPORT_SLTCAP, 4) == (75 << 7), ("%#RX32\n", tstPortCfgRead(TSTPORT_SLTCAP, 4)));
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 4) == 0);
    }
    tstFixtureTeardown();

    /*
     * Asked for with a bridge which can't have it.
     */
    static const char * const s_apszPortTypes[] = { NULL, "ExpressSwDownstream", "RootCmplxIntEp" };
    for (unsigned i = 0; i < RT_ELEMENTS(s_apszPortTypes); i++)
    {
        rc = tstPortFixtureSetup(s_apszPortTypes[i], true /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
        RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED, ("variant %u: %Rrc\n", i, rc));
        RTTESTI_CHECK_MSG(strstr(tstPdmGetLastError(), "HotPlug") != NULL, ("variant %u: '%s'\n", i, tstPdmGetLastError()));
        tstFixtureTeardown();
    }

    /*
     * A root port with a hot-plug capable slot.
     */
    rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pcibridge with hot-plug: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
        tstPdmPowerOn();
        tstPortGuestSetBusNumbers();

        /* The capabilities: MSI, then PCI express.  MSI is the only interrupt the port has. */
        RTTESTI_CHECK(tstPortCfgRead(VBOX_PCI_STATUS, 2) & VBOX_PCI_STATUS_CAP_LIST);
        RTTESTI_CHECK(tstPortCfgRead(VBOX_PCI_CAPABILITY_LIST, 1) == TSTPORT_MSI_CAP);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_MSI_CAP, 2) == (VBOX_PCI_CAP_ID_MSI | (TSTPORT_EXP_CAP << 8)));
        RTTESTI_CHECK(   (tstPortCfgRead(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, 2) & (VBOX_PCI_MSI_FLAGS_64BIT | VBOX_PCI_MSI_FLAGS_ENABLE))
                      == VBOX_PCI_MSI_FLAGS_64BIT);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_EXP_CAP, 2) == VBOX_PCI_CAP_ID_EXP);
        RTTESTI_CHECK(tstPortCfgRead(VBOX_PCI_INTERRUPT_PIN, 1) == 0);

        /* A root port with a slot the guest can do native hot-plug with, the slot numbers start at one. */
        uint32_t u32 = tstPortCfgRead(TSTPORT_EXP_FLAGS, 2);
        RTTESTI_CHECK_MSG(u32 == (2 | (VBOX_PCI_EXP_TYPE_ROOT_PORT << 4) | VBOX_PCI_EXP_FLAGS_SLOT), ("%#RX32\n", u32));
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_LNKCAP, 4) & VBOX_PCI_EXP_LNKCAP_DLLA);
        u32 = tstPortCfgRead(TSTPORT_SLTCAP, 4);
        RTTESTI_CHECK_MSG(u32 == (  VBOX_PCI_EXP_SLTCAP_ATNB | VBOX_PCI_EXP_SLTCAP_PWRC | VBOX_PCI_EXP_SLTCAP_ATNI
                                  | VBOX_PCI_EXP_SLTCAP_PWRI | VBOX_PCI_EXP_SLTCAP_HPS  | VBOX_PCI_EXP_SLTCAP_HPC
                                  | (75 << 7) | (1 << 19)),
                          ("slot capabilities %#RX32\n", u32));

        /* Nothing was configured to be behind the port: the slot is empty and has no power. */
        RTTESTI_CHECK_MSG(tstPortCfgRead(TSTPORT_SLTCTL, 2) == TSTPORT_SLTCTL_EMPTY, ("%#RX32\n", tstPortCfgRead(TSTPORT_SLTCTL, 2)));
        tstPortCheck(__LINE__, 0 /*uSltSta*/, false /*fLinkUp*/, 0 /*cLinkCalls*/, 0 /*cMsis*/);
        RTTESTI_CHECK(!devpciR3HotPlugSlotIsLinkUp(pDevInsPort));

        /*
         * What the guest can change: ones into everything, then zeros.  The slot
         * status is written after the slot control, which takes the command
         * completed event away the first time and leaves it there the second time.
         */
        uint32_t au32Initial[RT_ELEMENTS(g_aTstPortRegs)];
        for (unsigned i = 0; i < RT_ELEMENTS(g_aTstPortRegs); i++)
            au32Initial[i] = tstPortCfgRead(TSTPORT_EXP_CAP + g_aTstPortRegs[i].off, g_aTstPortRegs[i].cb);
        for (unsigned iPass = 0; iPass < 2; iPass++)
        {
            for (unsigned i = 0; i < RT_ELEMENTS(g_aTstPortRegs); i++)
                tstPortCfgWrite(TSTPORT_EXP_CAP + g_aTstPortRegs[i].off, iPass == 0 ? UINT32_MAX : 0, g_aTstPortRegs[i].cb);
            for (unsigned i = 0; i < RT_ELEMENTS(g_aTstPortRegs); i++)
            {
                uint32_t u32Expected = (au32Initial[i] & ~g_aTstPortRegs[i].fRw) | (iPass == 0 ? g_aTstPortRegs[i].fRw : 0);
                if (iPass == 1 && g_aTstPortRegs[i].off == 0x1a)
                    u32Expected |= VBOX_PCI_EXP_SLTSTA_CMDC;
                u32 = tstPortCfgRead(TSTPORT_EXP_CAP + g_aTstPortRegs[i].off, g_aTstPortRegs[i].cb);
                RTTESTI_CHECK_MSG(u32 == u32Expected,
                                  ("pass %u, register %#x: %#RX32, expected %#RX32\n", iPass, g_aTstPortRegs[i].off, u32, u32Expected));
            }
        }
        RTTESTI_CHECK(tstPdmMsiGetCount() == 0);

        /* An event goes away by writing a one to it. */
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) == 0);

        /* A byte of the slot control is a command as well, and a byte of the status does for the event. */
        tstPortCfgWrite(TSTPORT_SLTCTL + 1, TSTPORT_SLTCTL_EMPTY >> 8, 1);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 2) == (TSTPORT_SLTCTL_EMPTY & 0xff00));
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) == VBOX_PCI_EXP_SLTSTA_CMDC);
        tstPortCfgWrite(TSTPORT_SLTSTA + 1, 0xff, 1);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) == VBOX_PCI_EXP_SLTSTA_CMDC);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 1);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) == 0);

        /* Control and status in one go: the event of before is gone, the one of this command is there. */
        tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY, 2);
        tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | ((uint32_t)VBOX_PCI_EXP_SLTSTA_CMDC << 16), 4);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 4) == (TSTPORT_SLTCTL_EMPTY | ((uint32_t)VBOX_PCI_EXP_SLTSTA_CMDC << 16)));
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);

        /* Accesses which are not aligned: across the start and across the end of the capability. */
        tstPortCfgWrite(TSTPORT_EXP_CAP + TSTPORT_EXP_CAP_SIZE - 2, UINT32_MAX, 4);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_EXP_CAP + TSTPORT_EXP_CAP_SIZE - 2, 2) == 0);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_EXP_CAP + TSTPORT_EXP_CAP_SIZE, 2) == 0xffff);
        tstPortCfgWrite(TSTPORT_EXP_CAP - 2, UINT32_C(0x5aa5c33c), 4);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_EXP_CAP - 2, 2) == 0xc33c);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_EXP_CAP, 2) == VBOX_PCI_CAP_ID_EXP);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) == 0);

        /* The rest of the config space works like before. */
        tstPortCfgWrite(VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
        RTTESTI_CHECK(   (tstPortCfgRead(VBOX_PCI_COMMAND, 2) & (VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER))
                      == (VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER));
        RTTESTI_CHECK(tstPortCfgRead(VBOX_PCI_SECONDARY_BUS, 1) == TSTPORT_SEC_BUS);
        RTTESTI_CHECK(tstPortCfgRead(VBOX_PCI_VENDOR_ID, 2) == 0x8086);
        RTTESTI_CHECK(tstPdmMsiGetCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * A device being put into the hot-plug capable slot and taken out of it, the
 * attention button, the guest switching the power and disabling the link: what
 * the guest sees, when it is interrupted and what the device gets told.
 */
static void tstPortSlotEvents(void)
{
    RTTestISub("Root port: slot events and interrupts");

    PPDMDEVINS pDevInsPort = NULL;
    int rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pcibridge with hot-plug: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        /* The test is the device which comes and goes, there can only be one. */
        RTTESTI_CHECK_RC(devpciR3HotPlugSlotRegisterClient(pDevInsPort, pDevInsPort, tstPortLinkChanged, false /*fPresent*/),
                         VINF_SUCCESS);
        RTTESTI_CHECK_RC(devpciR3HotPlugSlotRegisterClient(pDevInsPort, pDevInsPort, tstPortLinkChanged, false /*fPresent*/),
                         VERR_ALREADY_EXISTS);
        RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
        tstPdmPowerOn();
        tstPortGuestSetBusNumbers();

        uint32_t cMsis  = 0;
        uint32_t cCalls = 0;
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 2) == TSTPORT_SLTCTL_EMPTY);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);

        /* The guest gets ready: MSI, then the slot.  Writing the slot control is a command,
           and the guest asked to be told when one is done. */
        uint16_t const uSltCtlOff = TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES;
        uint16_t const uSltCtlOn  = TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES;
        tstPortGuestEnableMsi();
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOff, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_CMDC, false, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);

        /* A device is put into the slot: present, but without power there is no link.  The attention
           button is pressed along with it, which is one interrupt with the presence having changed. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, cMsis);

        /* One more event while the guest has not dealt with all of the first: no further interrupt,
           not before the guest has cleared everything. */
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD, false, cCalls, cMsis);
        devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, false, cCalls, cMsis);
        devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);

        /* The guest switches the power on: the link comes up, the device is told.  Command completed and
           the link state change are one interrupt. */
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, true, ++cCalls, ++cMsis);
        RTTESTI_CHECK(g_TstPortLink.pDevIns == pDevInsPort);
        RTTESTI_CHECK(devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, cCalls, cMsis);

        /* The guest disables the link and enables it again. */
        uint16_t const uLnkCtl = (uint16_t)tstPortCfgRead(TSTPORT_LNKCTL, 2);
        tstPortCfgWrite(TSTPORT_LNKCTL, uLnkCtl | VBOX_PCI_EXP_LNKCTL_DISABLE, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_LLCHG, false, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        tstPortCfgWrite(TSTPORT_LNKCTL, uLnkCtl, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_LLCHG, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_LLCHG, 2);

        /* The guest resets the secondary bus: there is no link while it holds the reset, which is
           what resets the device in the slot.  The other bits of the register do nothing to the link. */
        uint16_t const uBrCtl = (uint16_t)tstPortCfgRead(VBOX_PCI_BRIDGE_CONTROL, 2);
        RTTESTI_CHECK(!(uBrCtl & TSTPORT_BRIDGE_CTL_BUS_RESET));
        tstPortCfgWrite(VBOX_PCI_BRIDGE_CONTROL, uBrCtl | TSTPORT_BRIDGE_CTL_BUS_RESET, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_LLCHG, false, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        tstPortCfgWrite(VBOX_PCI_BRIDGE_CONTROL, uBrCtl, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_LLCHG, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        tstPortCfgWrite(VBOX_PCI_BRIDGE_CONTROL, (uint16_t)~TSTPORT_BRIDGE_CTL_BUS_RESET, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, cCalls, cMsis);
        tstPortCfgWrite(VBOX_PCI_BRIDGE_CONTROL, uBrCtl, 2);

        /* The same done by who writes to the port without the PCI lock, like loading a saved state
           does: the device is told with the lock held nevertheless, see tstPortCheck(). */
        tstPortCfgWriteDirect(pDevInsPort, VBOX_PCI_BRIDGE_CONTROL, uBrCtl | TSTPORT_BRIDGE_CTL_BUS_RESET, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_LLCHG, false, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        tstPortCfgWriteDirect(pDevInsPort, VBOX_PCI_BRIDGE_CONTROL, uBrCtl, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_LLCHG, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_LLCHG, 2);

        /* With the hot-plug interrupt disabled the events wait, and they are reported when it gets enabled. */
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn & ~VBOX_PCI_EXP_SLTCTL_HPIE, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC, true, cCalls, cMsis);
        devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_ATNB, true, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_ATNB, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_ATNB, 2);

        /* An event the guest has not enabled is noted down without an interrupt. */
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn & ~VBOX_PCI_EXP_SLTCTL_ATNB, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);
        devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_ATNB, true, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);

        /* Without MSI enabled there is no interrupt, the events are reported when it gets enabled. */
        uint16_t const fMsgCtrl = (uint16_t)tstPortCfgRead(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, 2);
        RTTESTI_CHECK(fMsgCtrl & VBOX_PCI_MSI_FLAGS_ENABLE);
        tstPortCfgWrite(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, fMsgCtrl & ~VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_ATNB, true, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, fMsgCtrl, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_ATNB, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);

        /* The device is gone all of a sudden, and another one is there with the power still on. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, false, ++cCalls, ++cMsis);
        RTTESTI_CHECK(!devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);

        /* The orderly way: the guest switches the power off, then the device is taken out. */
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOff, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, false, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRSD, false, cCalls, ++cMsis);

        /* A reset of the VM: no events, no interrupts enabled, the empty slot is without power. */
        tstPdmReset();
        tstPortGuestSetBusNumbers();
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 2) == TSTPORT_SLTCTL_EMPTY);
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, 2) & VBOX_PCI_MSI_FLAGS_ENABLE));
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);

        /* A device put in while the guest doesn't listen is found by looking, and a reset
           switches the power on for it. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, cMsis);
        tstPdmReset();
        tstPortGuestSetBusNumbers();
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 2) == TSTPORT_SLTCTL_OCCUPIED);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, ++cCalls, cMsis);

        /* A reset of the VM ends a reset of the secondary bus which the guest has not ended. */
        tstPortCfgWrite(VBOX_PCI_BRIDGE_CONTROL, TSTPORT_BRIDGE_CTL_BUS_RESET, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_LLCHG, false, ++cCalls, cMsis);
        tstPdmReset();
        tstPortGuestSetBusNumbers();
        RTTESTI_CHECK(!(tstPortCfgRead(VBOX_PCI_BRIDGE_CONTROL, 2) & TSTPORT_BRIDGE_CTL_BUS_RESET));
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, ++cCalls, cMsis);
    }
    tstFixtureTeardown();
}


/**
 * A device is put into the hot-plug capable slot of a guest which goes by the
 * attention button of the slot: it has the power of the empty slot off and does
 * not ask for being told when the presence of a device changes, so it is the
 * button and the link which tell it.
 */
static void tstPortSlotInsert(void)
{
    RTTestISub("Root port: a device is put into the slot of a guest going by the attention button");

    PPDMDEVINS pDevInsPort = NULL;
    int rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pcibridge with hot-plug: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(devpciR3HotPlugSlotRegisterClient(pDevInsPort, pDevInsPort, tstPortLinkChanged, false /*fPresent*/),
                         VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
        tstPdmPowerOn();
        tstPortGuestSetBusNumbers();

        /* The guest gets ready. */
        uint32_t       cMsis      = 0;
        uint32_t       cCalls     = 0;
        uint16_t const uSltCtlOff = TSTPORT_SLTCTL_EMPTY    | TSTPORT_SLTCTL_ENABLES_BUTTON;
        uint16_t const uSltCtlOn  = TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES_BUTTON;
        tstPortGuestEnableMsi();
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOff, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_CMDC, false, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);

        /* A device is put into the slot, which has no power: the button is pressed, the guest is interrupted. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, 2);

        /* The guest switches the power on and has the device. */
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);

        /* The device is taken out from under the guest and another one is put in with the power
           still on: the link tells the guest both times, the button is not pressed. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, false, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);

        /* A device which is taken out of a slot without power goes unnoticed by this guest, which is
           fine: nothing is left for it to do.  The next one which is put in does not. */
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOff, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, false, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRSD, false, cCalls, cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, ++cMsis);
    }
    tstFixtureTeardown();
}


/**
 * A passthrough device behind a root port with a hot-plug capable slot, as
 * configured when the VM starts: the slot has power, and the guest reaches the
 * device only while the link is up.
 */
static void tstPortDevice(void)
{
    RTTestISub("Root port: device in the hot-plug slot");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, &Model, &pDev, &pDevInsPort, &pDevInsDev);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
        tstPdmPowerOn();
        tstPortGuestSetBusNumbers();

        /* The device finds the port it is behind, the port itself is behind none. */
        RTTESTI_CHECK(devpciR3HotPlugSlotFind(pDevInsDev, pDevInsDev->apPciDevs[0]) == pDevInsPort);
        RTTESTI_CHECK(devpciR3HotPlugSlotFind(pDevInsPort, pDevInsPort->apPciDevs[0]) == NULL);

        /* Occupied and with power from the start. */
        RTTESTI_CHECK_MSG(tstPortCfgRead(TSTPORT_SLTCTL, 2) == TSTPORT_SLTCTL_OCCUPIED, ("%#RX32\n", tstPortCfgRead(TSTPORT_SLTCTL, 2)));
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) == VBOX_PCI_EXP_SLTSTA_PRES);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_LNKSTA, 2) & VBOX_PCI_EXP_LNKSTA_DL_ACT);
        RTTESTI_CHECK(devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID);
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID);

        /* The guest switches the power off or disables the link: nothing is there, nothing gets through. */
        uint32_t const uCmdBefore = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND, 2);
        uint16_t const uLnkCtl    = (uint16_t)tstPortCfgRead(TSTPORT_LNKCTL, 2);
        for (unsigned iVariant = 0; iVariant < 2; iVariant++)
        {
            if (iVariant == 0)
                tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY, 2);
            else
                tstPortCfgWrite(TSTPORT_LNKCTL, uLnkCtl | VBOX_PCI_EXP_LNKCTL_DISABLE, 2);
            RTTESTI_CHECK_MSG(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_LNKSTA, 2) & VBOX_PCI_EXP_LNKSTA_DL_ACT), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == 0xffff, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 4) == UINT32_MAX, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, 0x100, 4) == UINT32_MAX, ("variant %u\n", iVariant));
            tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND, uCmdBefore ^ VBOX_PCI_COMMAND_MEMORY, 2);

            if (iVariant == 0)
                tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED, 2);
            else
                tstPortCfgWrite(TSTPORT_LNKCTL, uLnkCtl, 2);
            RTTESTI_CHECK_MSG(tstPortCfgRead(TSTPORT_LNKSTA, 2) & VBOX_PCI_EXP_LNKSTA_DL_ACT, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND, 2) == uCmdBefore,
                              ("variant %u: command %#RX32, was %#RX32\n", iVariant,
                               tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND, 2), uCmdBefore));
        }

        /* A reset of the VM with the power off: on again. */
        tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY, 2);
        RTTESTI_CHECK(!devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        tstPdmReset();
        tstPortGuestSetBusNumbers();
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 2) == TSTPORT_SLTCTL_OCCUPIED);
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) == VBOX_PCI_EXP_SLTSTA_PRES);
        RTTESTI_CHECK(devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID);

        /* The guest did not ask for interrupts and got none. */
        RTTESTI_CHECK(tstPdmMsiGetCount() == 0);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);
    }
    tstFixtureTeardown();

    /*
     * The device in the slot comes and goes, so it has the bus of the slot to
     * itself: with anything else there, here a bridge to a third bus, the VM is
     * not built.
     */
    pDev = NULL;
    rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, &Model, &pDev, &pDevInsPort, &pDevInsDev);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        PCFGMNODE pCfgInst = tstCfgNodeCreate(NULL, "1");
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIBusNo", 1), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIDeviceNo", 3), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstCfgSetInteger(pCfgInst, "PCIFunctionNo", 0), VINF_SUCCESS);
        tstCfgNodeCreate(pCfgInst, "Config");
        rc = tstPdmDevCreate(&g_DevicePciIch9Bridge, 1 /*iInstance*/, pCfgInst, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pcibridge on the bus of the slot: %Rrc - %s\n", rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            rc = tstPdmInitComplete();
            RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED, ("%Rrc - %s\n", rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("no message\n"));
        }
    }
    tstFixtureTeardown();
}


/**
 * Puts a 16-bit value into the config space of the root port the way loading a
 * saved state does it.
 *
 * @param   pDevInsPort         The device instance of the root port.
 * @param   offReg              The config space offset.
 * @param   u16Value            The value.
 */
static void tstPortLoadU16(PPDMDEVINS pDevInsPort, uint32_t offReg, uint16_t u16Value)
{
    pDevInsPort->apPciDevs[0]->abConfig[offReg]     = RT_LO_U8(u16Value);
    pDevInsPort->apPciDevs[0]->abConfig[offReg + 1] = RT_HI_U8(u16Value);
}


/**
 * Puts the config space of a root port into the place the way loading a saved
 * state does it: as the guest left it with interrupts set up and nothing left
 * to be dealt with.
 *
 * @param   pDevInsPort         The device instance of the root port.
 * @param   fOccupied           Whether the state was saved with a device in the slot and the power on.
 */
static void tstPortLoadState(PPDMDEVINS pDevInsPort, bool fOccupied)
{
    uint8_t * const pbCfg = &pDevInsPort->apPciDevs[0]->abConfig[0];
    tstPortLoadU16(pDevInsPort, TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO,     RT_LO_U16(TSTPORT_MSI_ADDR));
    tstPortLoadU16(pDevInsPort, TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO + 2, RT_HI_U16(TSTPORT_MSI_ADDR));
    tstPortLoadU16(pDevInsPort, TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_DATA_64, TSTPORT_MSI_DATA);
    pbCfg[TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL] |= VBOX_PCI_MSI_FLAGS_ENABLE;
    tstPortLoadU16(pDevInsPort, TSTPORT_SLTCTL, (fOccupied ? TSTPORT_SLTCTL_OCCUPIED : TSTPORT_SLTCTL_EMPTY) | TSTPORT_SLTCTL_ENABLES);
    tstPortLoadU16(pDevInsPort, TSTPORT_SLTSTA, fOccupied ? VBOX_PCI_EXP_SLTSTA_PRES : 0);
    if (fOccupied)
        pbCfg[TSTPORT_LNKSTA + 1] |= (uint8_t)(VBOX_PCI_EXP_LNKSTA_DL_ACT >> 8);
    else
        pbCfg[TSTPORT_LNKSTA + 1] &= (uint8_t)~(VBOX_PCI_EXP_LNKSTA_DL_ACT >> 8);
}


/**
 * Loading a saved state into a VM with a root port with a hot-plug capable
 * slot: the guest is told what happened to the slot since the state was saved,
 * and a state which doesn't go with the port is refused.
 */
static void tstPortSavedState(void)
{
    RTTestISub("Root port: hot-plug slot and saved state");

    /*
     * Two rounds: the state was saved with an empty slot and is loaded with a
     * device in it, and the other way around.
     */
    for (unsigned iVariant = 0; iVariant < 2; iVariant++)
    {
        bool const fPresentNow = iVariant == 0;
        PPDMDEVINS pDevInsPort = NULL;
        int rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pcibridge with hot-plug: %Rrc - %s\n", rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            RTTESTI_CHECK_RC(devpciR3HotPlugSlotRegisterClient(pDevInsPort, pDevInsPort, tstPortLinkChanged, fPresentNow),
                             VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
            tstPdmPowerOn();

            /* Before anything is loaded, the slot is what it is when a VM starts. */
            uint32_t cCalls = fPresentNow ? 1 : 0;
            tstPortCheck(__LINE__, fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0, fPresentNow, cCalls, 0);

            /* Loading went wrong before it got to the port: nothing happens. */
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VERR_SSM_INTEGRITY_CRC), VINF_SUCCESS);
            tstPortCheck(__LINE__, fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0, fPresentNow, cCalls, 0);

            /* The state of a port which had no hot-plug capable slot, or of another kind of slot. */
            uint8_t * const pbCfg = &pDevInsPort->apPciDevs[0]->abConfig[0];
            uint8_t const   bSaved0 = pbCfg[TSTPORT_SLTCAP];
            pbCfg[TSTPORT_SLTCAP] &= ~VBOX_PCI_EXP_SLTCAP_HPC;
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VERR_SSM_LOAD_CONFIG_MISMATCH);
            RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("no message\n"));
            pbCfg[TSTPORT_SLTCAP] = bSaved0 | VBOX_PCI_EXP_SLTCAP_MRL;
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VERR_SSM_LOAD_CONFIG_MISMATCH);
            pbCfg[TSTPORT_SLTCAP] = bSaved0;
            uint8_t const   bSaved1 = pbCfg[TSTPORT_EXP_FLAGS + 1];
            pbCfg[TSTPORT_EXP_FLAGS + 1] &= (uint8_t)~(VBOX_PCI_EXP_FLAGS_SLOT >> 8);
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VERR_SSM_LOAD_CONFIG_MISMATCH);
            pbCfg[TSTPORT_EXP_FLAGS + 1] = bSaved1;
            tstPortCheck(__LINE__, fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0, fPresentNow, cCalls, 0);

            /* The state of the same port, with the slot the other way around. */
            tstPortLoadState(pDevInsPort, !fPresentNow);
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
            if (fPresentNow)
            {
                /* A device was put in: present, the power is off like the guest left it, which the device is told.
                   The attention button is pressed for it like for any device put into a slot without power. */
                RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 2) == (TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES));
                tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, false, ++cCalls, 1);
            }
            else
            {
                /* The device was taken out: not present, the link is down.  The device in the slot,
                   which there is none, was not told as the link was down for it all along. */
                RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 2) == (TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES));
                tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG, false, cCalls, 1);
            }

            /* The state as it is now loaded once more: nothing new, no interrupt. */
            tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG | VBOX_PCI_EXP_SLTSTA_ATNB, 2);
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
            tstPortCheck(__LINE__, fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0, false, cCalls, 1);

            /* An event the guest has not dealt with when the state was saved does not interrupt it
               a second time, the next one does. */
            devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
            tstPortCheck(__LINE__, (fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0) | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, 2);
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
            tstPortCheck(__LINE__, (fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0) | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, 2);
            tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);
            devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
            tstPortCheck(__LINE__, (fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0) | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, 3);

            /* What counts is the state which is loaded, not what the VM it is loaded into has seen:
               a state with such an event in a VM without, and a state without in a VM with it. */
            tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);
            tstPortLoadU16(pDevInsPort, TSTPORT_SLTSTA, (fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0) | VBOX_PCI_EXP_SLTSTA_ATNB);
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
            tstPortCheck(__LINE__, (fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0) | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, 3);
            tstPortLoadU16(pDevInsPort, TSTPORT_SLTSTA, fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0);
            RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
            devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
            tstPortCheck(__LINE__, (fPresentNow ? VBOX_PCI_EXP_SLTSTA_PRES : 0) | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, 4);
        }
        tstFixtureTeardown();
    }

    /*
     * A port without a hot-plug capable slot has nothing to refuse: its guest can
     * write to these places of the config space, and whatever it wrote there has
     * to load again.
     */
    PPDMDEVINS pDevInsPort = NULL;
    int rc = tstPortFixtureSetup("RootCmplxRootPort", false /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pcibridge without hot-plug: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
        tstPdmPowerOn();
        RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);

        uint8_t * const pbCfg = &pDevInsPort->apPciDevs[0]->abConfig[0];
        pbCfg[TSTPORT_EXP_FLAGS + 1] |= (uint8_t)(VBOX_PCI_EXP_FLAGS_SLOT >> 8);
        pbCfg[TSTPORT_SLTCAP]        |= VBOX_PCI_EXP_SLTCAP_HPC;
        RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
    }
    tstFixtureTeardown();
}


/**
 * A device is taken out of the hot-plug capable slot and one is put in before
 * the guest has taken note of the first going, as it is with a VM which is
 * paused meanwhile: the guest finds the slot empty first, and the device which
 * is in it when it has cleared what it was told.
 */
static void tstPortSlotGoneAndBack(void)
{
    RTTestISub("Root port: a device goes and one comes before the guest has taken note");

    PPDMDEVINS pDevInsPort = NULL;
    int rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ich9pcibridge with hot-plug: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(devpciR3HotPlugSlotRegisterClient(pDevInsPort, pDevInsPort, tstPortLinkChanged, true /*fPresent*/),
                         VINF_SUCCESS);
        /* Before the VM construction is complete nobody is told anything about the slot.  A press
           of the button then is none which was dropped for a device not shown. */
        RTTESTI_CHECK(devpciR3HotPlugSlotPressAttentionButton(pDevInsPort));
        RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
        tstPdmPowerOn();
        tstPortGuestSetBusNumbers();

        /* The VM starts with a device in the slot, and the guest gets ready. */
        uint32_t       cMsis      = 0;
        uint32_t       cCalls     = 1;
        uint16_t const uSltCtlOff = TSTPORT_SLTCTL_EMPTY    | TSTPORT_SLTCTL_ENABLES;
        uint16_t const uSltCtlOn  = TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES;
        uint16_t const fGone      = VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG;
        uint16_t const fThere     = VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_LLCHG;
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, cCalls, cMsis);
        tstPortGuestEnableMsi();
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);
        RTTESTI_CHECK(tstPdmTimersGetSetCount() == 0);

        /* The device is taken out and one is put in, with the power on all along.  The guest is
           told of the first, and the slot is empty for it until it has cleared all it was told
           and its time after that is up: there is no link, nothing is told to the device, and
           there is no further interrupt.  The time does not start before the guest has taken note. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, fGone, false, cCalls, cMsis);
        RTTESTI_CHECK(!devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, fGone, false, cCalls, cMsis);
        /* A press of the attention button is about a device the guest knows of: it is dropped,
           and who pressed is told so. */
        RTTESTI_CHECK(!devpciR3HotPlugSlotPressAttentionButton(pDevInsPort));
        tstPortCheck(__LINE__, fGone, false, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRSD, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 0);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD, 2);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        RTTESTI_CHECK(!devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        RTTESTI_CHECK(!devpciR3HotPlugSlotPressAttentionButton(pDevInsPort));
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, fThere, true, ++cCalls, ++cMsis);
        RTTESTI_CHECK(devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 0);

        /* The same after the attention button was pressed for the device which goes, as taking a
           device out by force does it.  The press goes with the device, so that the guest does
           not take it for one about the device which comes.  With the press gone nothing is left
           of what the guest was interrupted for, so the device going interrupts it again. */
        RTTESTI_CHECK(devpciR3HotPlugSlotPressAttentionButton(pDevInsPort));
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_ATNB, true, cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, fGone, false, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone | VBOX_PCI_EXP_SLTSTA_ATNB, 2);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, fThere, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);

        /* A device which goes before the guest was told of it was never there for the guest:
           one which goes before the guest has taken note of the last one going ... */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 0);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, fThere, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);

        /* ... and one which goes while the time of the guest runs.  The slot is empty when it is up. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);
        RTTESTI_CHECK(tstPdmTimersGetSetCount() == 1);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, fThere, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);

        /* A guest which keeps writing to the port does not wait without end: its time is started
           anew for a number of times, and the time which runs then is the one it has. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        uint32_t const cArmsBusy = tstPdmTimersGetArmCount();
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);
        for (unsigned i = 0; i < DEVPCIHPSLOT_SETTLE_ARMS_MAX * 2; i++)
            tstPortCfgWrite(TSTPORT_SLTSTA, 0, 2);
        RTTESTI_CHECK_MSG(tstPdmTimersGetArmCount() == cArmsBusy + DEVPCIHPSLOT_SETTLE_ARMS_MAX,
                          ("the timer was set %u time(s)\n", tstPdmTimersGetArmCount() - cArmsBusy));
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, fThere, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);

        /* A guest which switches the power of the empty slot off when it has taken note gets the
           device like any which is put into a slot without power: with the button.  Each of its
           writes to the port starts its time anew. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        uint32_t const cArmsBefore = tstPdmTimersGetArmCount();
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);
        RTTESTI_CHECK(tstPdmTimersGetArmCount() == cArmsBefore + 1);
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOff, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_CMDC, false, cCalls, ++cMsis);
        RTTESTI_CHECK(tstPdmTimersGetArmCount() == cArmsBefore + 2);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);
        RTTESTI_CHECK(tstPdmTimersGetArmCount() == cArmsBefore + 3);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, false, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_PRSD | VBOX_PCI_EXP_SLTSTA_ATNB, 2);
        RTTESTI_CHECK(tstPdmTimersGetArmCount() == cArmsBefore + 3);
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);

        /* A guest which stops listening has taken note by that, and finds the device when its
           time is up like one which has cleared what it was told: one which disables the
           interrupt of the slot ... */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn & ~VBOX_PCI_EXP_SLTCTL_HPIE, 2);
        tstPortCheck(__LINE__, fGone | VBOX_PCI_EXP_SLTSTA_CMDC, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, fThere | VBOX_PCI_EXP_SLTSTA_CMDC, true, ++cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, fThere | VBOX_PCI_EXP_SLTSTA_CMDC, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone | VBOX_PCI_EXP_SLTSTA_CMDC, 2);

        /* ... and one which disables MSI of the port. */
        uint16_t const fMsgCtrl = (uint16_t)tstPortCfgRead(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, 2);
        RTTESTI_CHECK(fMsgCtrl & VBOX_PCI_MSI_FLAGS_ENABLE);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCfgWrite(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, fMsgCtrl & ~VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        tstPortCheck(__LINE__, fGone, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, fThere, true, ++cCalls, cMsis);
        tstPortCfgWrite(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, fMsgCtrl, 2);
        tstPortCheck(__LINE__, fThere, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);

        /* A guest which goes by the attention button and the link did not ask for being told when
           the presence of a device changes: it has taken note when it has cleared what the link did. */
        tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES_BUTTON, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, fGone, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 0);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRSD, false, cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, fThere, true, ++cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);

        /* A reset of the VM shows what is there, to a guest which starts anew: before the guest
           has taken note ... */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCheck(__LINE__, fGone, false, cCalls, cMsis);
        tstPdmReset();
        tstPortGuestSetBusNumbers();
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTCTL, 2) == TSTPORT_SLTCTL_OCCUPIED);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, ++cCalls, cMsis);
        /* The reset takes the interrupts of the port from the guest before it gets to the slot,
           which is a guest having taken note.  The time which started by that changes nothing
           when it is up. */
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, cCalls, cMsis);

        /* ... and while its time runs, which changes nothing any more when it is up either. */
        tstPortGuestEnableMsi();
        tstPortCfgWrite(TSTPORT_SLTCTL, uSltCtlOn, 2);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_CMDC, true, cCalls, ++cMsis);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, ++cMsis);
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);
        tstPdmReset();
        tstPortGuestSetBusNumbers();
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, ++cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, VBOX_PCI_EXP_SLTSTA_PRES, true, cCalls, cMsis);

        /* A state which was saved while the guest had not taken note loads as that: the slot is
           empty for the guest, without a further interrupt, until it has and its time is up. */
        tstPortLoadState(pDevInsPort, true /*fOccupied*/);
        tstPortLoadU16(pDevInsPort, TSTPORT_SLTSTA, fGone);
        pDevInsPort->apPciDevs[0]->abConfig[TSTPORT_LNKSTA + 1] &= (uint8_t)~(VBOX_PCI_EXP_LNKSTA_DL_ACT >> 8);
        RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
        tstPortCheck(__LINE__, fGone, false, ++cCalls, cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 0);
        tstPortCfgWrite(TSTPORT_SLTSTA, fGone, 2);
        tstPortCheck(__LINE__, 0, false, cCalls, cMsis);

        /* The time of the guest is not part of a saved state.  One which was saved while it ran
           is the state of an empty slot the guest knows of, and the device is there at once. */
        RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
        tstPortCheck(__LINE__, fThere, true, ++cCalls, ++cMsis);
        RTTESTI_CHECK(tstPdmTimersFire() == 1);
        tstPortCheck(__LINE__, fThere, true, cCalls, cMsis);

        /* Who presses the button is told of a press which was dropped for a device not shown, and
           of nothing else: a press with the slot empty is one for the guest, and after the VM is
           powered off, when nobody is told anything, there is no point in pressing again, also
           not with a device in the slot which the guest was not told of. */
        devpciR3HotPlugSlotSetPresence(pDevInsPort, false);
        RTTESTI_CHECK(devpciR3HotPlugSlotPressAttentionButton(pDevInsPort));
        devpciR3HotPlugSlotSetPresence(pDevInsPort, true);
        RTTESTI_CHECK(!devpciR3HotPlugSlotPressAttentionButton(pDevInsPort));
        tstPdmPowerOff();
        RTTESTI_CHECK(devpciR3HotPlugSlotPressAttentionButton(pDevInsPort));
    }
    tstFixtureTeardown();
}


/**
 * Checks whether the guest of the root port was told that the device in the slot
 * went, or that the link to it changed, and has not taken note of it: it gets
 * interrupts for the slot, it asked for the event, and the event is in the
 * slot status still.  A device which is put in then is not there for the guest.
 *
 * @returns true if there is such news the guest has not taken note of, false if not.
 * @param   uSltSta             The slot status.
 */
static bool tstPortGuestHasNotTakenNote(uint32_t uSltSta)
{
    uint32_t const uSltCtl = tstPortCfgRead(TSTPORT_SLTCTL, 2);
    return (tstPortCfgRead(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, 2) & VBOX_PCI_MSI_FLAGS_ENABLE)
        && (uSltCtl & VBOX_PCI_EXP_SLTCTL_HPIE)
        && (   (uSltSta & uSltCtl & VBOX_PCI_EXP_SLTSTA_PRSD)
            || (   (uSltSta & VBOX_PCI_EXP_SLTSTA_LLCHG)
                && (uSltCtl & VBOX_PCI_EXP_SLTCTL_LLCHG)));
}


/**
 * Checks what has to hold for a root port with a hot-plug capable slot
 * whatever the guest and the device in the slot do.
 *
 * @returns true if all is well, false if not (test failure reported).
 * @param   pDevInsPort         The device instance of the root port.
 * @param   pabInitial          The PCI express capability as it was before anything was done to it.
 * @param   fPresent            Whether there is a device in the slot.
 * @param   fBusNumbersSet      Whether the secondary bus of the port has its number.
 */
static bool tstPortFuzzCheck(PPDMDEVINS pDevInsPort, uint8_t const *pabInitial, bool fPresent, bool fBusNumbersSet)
{
    uint32_t const cErrorsBefore = RTTestIErrorCount();

    /* Nothing changes which the guest has no business changing, and no event shows up which there is none of. */
    for (unsigned i = 0; i < RT_ELEMENTS(g_aTstPortRegs); i++)
    {
        uint32_t u32Initial = 0;
        for (unsigned iByte = 0; iByte < g_aTstPortRegs[i].cb; iByte++)
            u32Initial |= (uint32_t)pabInitial[g_aTstPortRegs[i].off + iByte] << (iByte * 8);
        uint32_t const u32      = tstPortCfgRead(TSTPORT_EXP_CAP + g_aTstPortRegs[i].off, g_aTstPortRegs[i].cb);
        uint32_t const fIgnore  = g_aTstPortRegs[i].fRw | g_aTstPortRegs[i].fDynamic
                                | (g_aTstPortRegs[i].off == 0x1a ? g_aTstPortRegs[i].fRw1c : 0);
        if ((u32 ^ u32Initial) & ~fIgnore)
            RTTestIFailed("register %#x of the PCI express capability is %#RX32, was %#RX32\n",
                          g_aTstPortRegs[i].off, u32, u32Initial);
    }
    uint32_t const uSltSta = tstPortCfgRead(TSTPORT_SLTSTA, 2);
    RTTESTI_CHECK_MSG(!(uSltSta & (VBOX_PCI_EXP_SLTSTA_PWRF | VBOX_PCI_EXP_SLTSTA_MRLS)), ("slot status %#RX32\n", uSltSta));

    /* Presence, link and what the device in the slot knows about it go together.  A device which
       goes is gone for the guest at once.  One which comes is there for it at once as well, unless
       the guest was told that the last one went, or that the link changed, and has not taken note
       of it: then it is there some time after the guest has, which the timer of the port tells. */
    uint32_t const uSltCtl    = tstPortCfgRead(TSTPORT_SLTCTL, 2);
    bool const     fShown     = RT_BOOL(uSltSta & VBOX_PCI_EXP_SLTSTA_PRES);
    bool const     fUnnoticed = tstPortGuestHasNotTakenNote(uSltSta);
    RTTESTI_CHECK_MSG(fShown ? fPresent : (!fPresent || fUnnoticed || tstPdmTimersGetSetCount() > 0),
                      ("slot status %#RX32, slot control %#RX32, fPresent=%d, %u timer(s) set\n",
                       uSltSta, uSltCtl, fPresent, tstPdmTimersGetSetCount()));
    bool const fLinkUp =    fShown
                         && !(uSltCtl & VBOX_PCI_EXP_SLTCTL_PWRC)
                         && !(tstPortCfgRead(TSTPORT_LNKCTL, 2) & VBOX_PCI_EXP_LNKCTL_DISABLE)
                         && !(tstPortCfgRead(VBOX_PCI_BRIDGE_CONTROL, 2) & TSTPORT_BRIDGE_CTL_BUS_RESET);
    RTTESTI_CHECK_MSG(RT_BOOL(tstPortCfgRead(TSTPORT_LNKSTA, 2) & VBOX_PCI_EXP_LNKSTA_DL_ACT) == fLinkUp,
                      ("link status %#RX32, expected the link to be %s\n", tstPortCfgRead(TSTPORT_LNKSTA, 2), fLinkUp ? "up" : "down"));
    RTTESTI_CHECK_MSG(g_TstPortLink.fLinkUp == fLinkUp, ("the device in the slot was told last that the link is %s\n",
                                                         g_TstPortLink.fLinkUp ? "up" : "down"));
    RTTESTI_CHECK_MSG(g_TstPortLink.cCallsUnlocked == 0, ("the device in the slot was told %u time(s) without the PCI lock being held\n",
                                                          g_TstPortLink.cCallsUnlocked));
    RTTESTI_CHECK(devpciR3HotPlugSlotIsLinkUp(pDevInsPort) == fLinkUp);

    /* There is nothing behind the port which could answer, with the link up or down. */
    if (fBusNumbersSet)
    {
        uint32_t const idVendor = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2);
        RTTESTI_CHECK_MSG(idVendor == UINT32_C(0xffff), ("vendor ID %#RX32 with the link %s\n", idVendor, fLinkUp ? "up" : "down"));
    }

    return RTTestIErrorCount() == cErrorsBefore;
}


/**
 * Random guest accesses to a root port with a hot-plug capable slot and to the
 * device behind it, mixed with a device coming and going, the attention button,
 * resets of the VM and saved states being loaded.
 *
 * The number of operations follows TSTDEVPCIVFIO_FUZZ_MODELS, the seed is
 * TSTDEVPCIVFIO_FUZZ_SEED.
 */
static void tstPortFuzz(void)
{
    RTTestISub("Root port: random guest accesses and slot events");

    uint32_t    cOps  = 150 * 200;
    uint32_t    uSeed = UINT32_C(0x20261112);
    const char *psz   = RTEnvGet("TSTDEVPCIVFIO_FUZZ_MODELS");
    if (psz)
        cOps = RT_MIN(RTStrToUInt32(psz), 10000) * 200;
    psz = RTEnvGet("TSTDEVPCIVFIO_FUZZ_SEED");
    if (psz)
        uSeed = RTStrToUInt32(psz);

    int rc = RTRandAdvCreateParkMiller(&g_hTstRand);
    RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
    if (RT_FAILURE(rc))
        return;
    RTRandAdvSeed(g_hTstRand, uSeed);

    /* Nothing is configured to be behind the port, the test is the device which comes and goes. */
    PPDMDEVINS pDevInsPort = NULL;
    rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        bool fPresent = tstRndChance(50);
        RTTESTI_CHECK_RC(devpciR3HotPlugSlotRegisterClient(pDevInsPort, pDevInsPort, tstPortLinkChanged, fPresent), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstPdmInitComplete(), VINF_SUCCESS);
        tstPdmPowerOn();
        tstPortGuestSetBusNumbers();

        uint8_t abInitial[TSTPORT_EXP_CAP_SIZE];
        for (unsigned off = 0; off < sizeof(abInitial); off++)
            abInitial[off] = (uint8_t)tstPortCfgRead(TSTPORT_EXP_CAP + off, 1);

        bool fBusNumbersSet = true;
        for (uint32_t iOp = 0; iOp < cOps; iOp++)
        {
            /* What decides about interrupts, before the operation. */
            uint32_t const cErrorsBefore = RTTestIErrorCount();
            uint32_t const cMsisBefore   = tstPdmMsiGetCount();
            bool const     fCanIrqBefore =    (tstPortCfgRead(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, 2) & VBOX_PCI_MSI_FLAGS_ENABLE)
                                           && (tstPortCfgRead(TSTPORT_SLTCTL, 2) & VBOX_PCI_EXP_SLTCTL_HPIE);
            bool           fMsiMaskWrite = false;

            uint32_t const uOp = tstRnd(0, 99);
            if (uOp < 50)
            {
                /* The guest writes to the port: mostly at and around the PCI express capability,
                   also to the MSI capability and anywhere else, aligned or not.  The bus numbers
                   are left alone, the checks need the secondary bus to be reachable. */
                static const unsigned s_acb[] = { 1, 2, 4 };
                unsigned const cb  = s_acb[tstRnd(0, 2)];
                uint32_t       off;
                uint32_t const uWhere = tstRnd(0, 9);
                if (uWhere < 6)
                    off = tstRnd(TSTPORT_EXP_CAP - 4, TSTPORT_EXP_CAP + TSTPORT_EXP_CAP_SIZE + 3);
                else if (uWhere < 8)
                    off = tstRnd(TSTPORT_MSI_CAP - 2, TSTPORT_MSI_CAP + VBOX_MSI_CAP_SIZE_64 + 1);
                else
                    off = tstRnd(0, 0x100 - cb);
                if (tstRndChance(80))
                    off &= ~(uint32_t)(cb - 1);
                if (   off + cb > VBOX_PCI_PRIMARY_BUS
                    && off <= VBOX_PCI_SUBORDINATE_BUS)
                    continue;
                fMsiMaskWrite =    off + cb > TSTPORT_MSI_CAP + VBOX_MSI_CAP_MASK_BITS_64
                                && off < TSTPORT_MSI_CAP + VBOX_MSI_CAP_PENDING_BITS_64;
                tstPortCfgWrite(off, tstRndValue(), cb);
            }
            else if (uOp < 58)
                /* The guest does what guests do to get interrupts. */
                switch (tstRnd(0, 2))
                {
                    case 0:
                        tstPortGuestEnableMsi();
                        break;
                    case 1:
                        tstPortCfgWrite(TSTPORT_SLTCTL, tstPortCfgRead(TSTPORT_SLTCTL, 2) | TSTPORT_SLTCTL_ENABLES, 2);
                        break;
                    default:
                        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
                        break;
                }
            else if (uOp < 66)
                /* The guest switches the power of the slot. */
                tstPortCfgWrite(TSTPORT_SLTCTL, tstPortCfgRead(TSTPORT_SLTCTL, 2) ^ VBOX_PCI_EXP_SLTCTL_PWRC, 2);
            else if (uOp < 72)
            {
                /* The guest accesses what is behind the port, which is nothing. */
                static const unsigned s_acb[] = { 1, 2, 4 };
                unsigned const cb  = s_acb[tstRnd(0, 2)];
                uint32_t const off = tstRnd(0, 0x1000 - cb) & ~(uint32_t)(cb - 1);
                if (tstRndChance(50))
                    tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, off, cb);
                else
                    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, off, tstRndValue(), cb);
            }
            else if (uOp < 76)
                /* The time the port gives the guest before it shows a device is up, if it runs. */
                tstPdmTimersFire();
            else if (uOp < 88)
            {
                /* The device comes or goes. */
                fPresent = tstRndChance(50);
                devpciR3HotPlugSlotSetPresence(pDevInsPort, fPresent);
            }
            else if (uOp < 94)
                devpciR3HotPlugSlotPressAttentionButton(pDevInsPort);
            else if (uOp < 97)
                /* A saved state which is what is there already, so nothing changes. */
                RTTESTI_CHECK_RC(tstPdmLoadStateDone(VINF_SUCCESS), VINF_SUCCESS);
            else
            {
                /* A reset of the VM, usually followed by the guest setting the port up again. */
                tstPdmReset();
                fBusNumbersSet = tstRndChance(90);
                if (fBusNumbersSet)
                    tstPortGuestSetBusNumbers();
            }

            /* No interrupt unless the guest has asked for it, before or by what it just did, and one
               at most.  What MSI does when the guest clears mask bits is none of the port's business:
               there are pending bits for more interrupts than the port has, and the guest can set them. */
            bool const fCanIrqAfter =    (tstPortCfgRead(TSTPORT_MSI_CAP + VBOX_MSI_CAP_MESSAGE_CONTROL, 2) & VBOX_PCI_MSI_FLAGS_ENABLE)
                                      && (tstPortCfgRead(TSTPORT_SLTCTL, 2) & VBOX_PCI_EXP_SLTCTL_HPIE);
            uint32_t const cMsis = tstPdmMsiGetCount();
            if (!fMsiMaskWrite)
            {
                RTTESTI_CHECK_MSG(cMsis == cMsisBefore || fCanIrqBefore || fCanIrqAfter,
                                  ("%u interrupt(s) the guest has not asked for\n", cMsis - cMsisBefore));
                RTTESTI_CHECK_MSG(cMsis - cMsisBefore <= 1, ("%u interrupts for one operation\n", cMsis - cMsisBefore));
            }

            if (   !tstPortFuzzCheck(pDevInsPort, abInitial, fPresent, fBusNumbersSet)
                || RTTestIErrorCount() != cErrorsBefore)
            {
                RTTestIFailureDetails("operation %u (kind %u) with seed %#RX32 failed; run with TSTDEVPCIVFIO_FUZZ_SEED=%u to get it again\n",
                                      iOp, uOp, uSeed, uSeed);
                break;
            }
        }
        RTTestIPrintf(RTTESTLVL_ALWAYS, "%u operation(s) with seed %#RX32, %u interrupt(s)\n", cOps, uSeed, tstPdmMsiGetCount());
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
    }
    tstFixtureTeardown();

    RTRandAdvDestroy(g_hTstRand);
    g_hTstRand = NIL_RTRAND;
}


/*
 *
 * The passthrough device in the hot-plug capable slot of a root port.
 *
 */

/**
 * Sets up a VM with a passthrough device in the hot-plug capable slot of a root
 * port, powers it on and has the guest get the port ready for native hot-plug:
 * bus numbers, MSI and all slot events.
 *
 * tstFixtureTeardown() has to be called regardless of the result.
 *
 * @returns VBox status code, failures are reported.
 * @param   paModels            The PCI functions of the device, the first one becomes function 0.
 * @param   cModels             Number of PCI functions.
 * @param   papDevs             Where to return the fake kernel handles of the functions.
 * @param   ppDevInsPort        Where to return the device instance of the root port.
 * @param   ppDevInsDev         Where to return the device instance of the passthrough device.
 */
static int tstSlotFixtureSetup(PCTSTVFIODEVCFG paModels, uint32_t cModels, PTSTVFIODEV *papDevs,
                               PPDMDEVINS *ppDevInsPort, PPDMDEVINS *ppDevInsDev)
{
    int rc = tstPortFixtureSetupEx("RootCmplxRootPort", true /*fHotPlug*/, paModels, cModels, papDevs, ppDevInsPort, ppDevInsDev);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        rc = tstPdmInitComplete();
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    }
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        tstPortGuestSetBusNumbers();
        tstPortGuestEnableMsi();
        tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES, 2);
        tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC, 2);
    }
    return rc;
}


/**
 * Does to function 0 of the device in the slot what a guest does to use it:
 * BAR0 gets an address, memory decoding and bus mastering get enabled.
 */
static void tstSlotGuestEnableDevice(void)
{
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
}


/**
 * Checks whether the guest reaches function 0 of the device in the slot: its
 * config space and what it has in BAR0.
 *
 * @returns true if the guest reaches the device, false if not.
 * @param   pDev                The PCI function of the fake kernel.
 */
static bool tstSlotGuestReachesDevice(PTSTVFIODEV pDev)
{
    if (tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) != TST_VENDOR_ID)
        return false;
    uint32_t *pau32Bar0 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR0_REGION_INDEX);
    if (!pau32Bar0)
        return false;
    pau32Bar0[5] = UINT32_C(0xc001d00d);
    uint32_t u32 = 0;
    int rc = tstPdmPhysRead(TST_BAR0_ADDR + 20, &u32, sizeof(u32));
    return RT_SUCCESS(rc) && u32 == UINT32_C(0xc001d00d);
}


/**
 * Plays a guest which lets go of the device in the slot when it is asked to:
 * waits for the attention button and switches the slot off.
 *
 * @returns true if the button was pressed in time, false if not.
 * @param   cMsTimeout          How long to wait for the button.
 */
static bool tstSlotGuestLetGoWhenAsked(RTMSINTERVAL cMsTimeout)
{
    uint64_t const msStart = RTTimeMilliTS();
    while (!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_ATNB))
    {
        if (RTTimeMilliTS() - msStart >= cMsTimeout)
            return false;
        RTThreadSleep(1);
    }
    tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);
    tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
    return true;
}


/**
 * Waits for the device to have let go of a function of the fake kernel.
 *
 * @returns true if the function is no longer open, false if the time is up.
 * @param   pDev                The PCI function of the fake kernel.
 * @param   cMsTimeout          How long to wait at most.
 */
static bool tstSlotWaitForRelease(PTSTVFIODEV pDev, RTMSINTERVAL cMsTimeout)
{
    uint64_t const msStart = RTTimeMilliTS();
    while (tstVfioKrnlDevGetOpenCount(pDev) != 0)
    {
        if (RTTimeMilliTS() - msStart >= cMsTimeout)
            return false;
        RTThreadSleep(1);
    }
    return true;
}


/**
 * Waits for the slot to tell of no card any more, after the device has let go
 * of what was in it on a thread of its own.
 *
 * That thread lets go of the functions first and tells the port then, so that
 * nothing of the device can be reached by the time the guest hears of an
 * empty slot.  For a moment the host has the device and the slot still tells
 * of a card.
 *
 * @returns true if the slot tells of no card, false if the time is up.
 * @param   cMsTimeout          How long to wait at most.
 */
static bool tstSlotWaitForEmpty(RTMSINTERVAL cMsTimeout)
{
    uint64_t const msStart = RTTimeMilliTS();
    while (tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES)
    {
        if (RTTimeMilliTS() - msStart >= cMsTimeout)
            return false;
        RTThreadSleep(1);
    }
    return true;
}


/**
 * Checks that the slot is empty for the guest and that it was told so.
 *
 * @param   uLine               The line of the caller.
 * @param   pDevInsPort         The device instance of the root port.
 */
static void tstSlotCheckEmpty(unsigned uLine, PPDMDEVINS pDevInsPort)
{
    /* The first access of the guest has what the device left for an EMT to do done as well. */
    uint32_t const uSltSta = tstPortCfgRead(TSTPORT_SLTSTA, 2);
    if (   (uSltSta & VBOX_PCI_EXP_SLTSTA_PRES)
        || !(uSltSta & VBOX_PCI_EXP_SLTSTA_PRSD))
        RTTestIFailed("line %u: slot status %#RX32\n", uLine, uSltSta);
    if (   (tstPortCfgRead(TSTPORT_LNKSTA, 2) & VBOX_PCI_EXP_LNKSTA_DL_ACT)
        || devpciR3HotPlugSlotIsLinkUp(pDevInsPort))
        RTTestIFailed("line %u: the link is up\n", uLine);
    if (tstPdmIsMmio2Mapped(TST_BAR0_ADDR))
        RTTestIFailed("line %u: BAR0 is mapped into the guest\n", uLine);

    /* The guest switches the slot on to have a look. */
    tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES, 2);
    for (uint8_t uDevFn = 0; uDevFn < 2; uDevFn++)
    {
        uint32_t const idVendor = tstPdmPciCfgRead(TSTPORT_SEC_BUS, uDevFn, VBOX_PCI_VENDOR_ID, 2);
        if (idVendor != UINT32_C(0xffff))
            RTTestIFailed("line %u: function %u has vendor ID %#RX32\n", uLine, uDevFn, idVendor);
    }
    if (tstVfioKrnlGetViolationCount() != 0)
        RTTestIFailed("line %u: %u request(s) to the kernel which are out of bounds\n", uLine, tstVfioKrnlGetViolationCount());
}


/**
 * The guest switches the slot with the device off and on, and disables the link:
 * the device is disabled and reset, the guest reaches it only while the link
 * is up, and has to set it up again afterwards.
 */
static void tstSlotPower(void)
{
    RTTestISub("Hot-plug slot: the guest switches the slot off and on");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        /* The device is what is in the slot, from the start and with the link up. */
        RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) == VBOX_PCI_EXP_SLTSTA_PRES);
        RTTESTI_CHECK(devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
        uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
        RTTESTI_CHECK(pbCfg != NULL);
        uint16_t const uLnkCtl = (uint16_t)tstPortCfgRead(TSTPORT_LNKCTL, 2);

        for (unsigned iVariant = 0; iVariant < 2 && pbCfg; iVariant++)
        {
            RTTESTI_CHECK_MSG(pbCfg[VBOX_PCI_COMMAND] & VBOX_PCI_COMMAND_MASTER, ("variant %u\n", iVariant));

            /* Link down: the device is disabled and reset, the guest doesn't get at it. */
            uint32_t const cResetsBefore = tstVfioKrnlDevGetResetCount(pDev);
            if (iVariant == 0)
                tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
            else
                tstPortCfgWrite(TSTPORT_LNKCTL, uLnkCtl | VBOX_PCI_EXP_LNKCTL_DISABLE, 2);
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetResetCount(pDev) == cResetsBefore + 1,
                              ("variant %u: %u reset(s)\n", iVariant, tstVfioKrnlDevGetResetCount(pDev) - cResetsBefore));
            RTTESTI_CHECK_MSG(!(pbCfg[VBOX_PCI_COMMAND] & (VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER)),
                              ("variant %u: command register of the device %#x\n", iVariant, pbCfg[VBOX_PCI_COMMAND]));
            RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(!tstSlotGuestReachesDevice(pDev), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 1, ("variant %u\n", iVariant));

            /* Link up: the device is there as it is after a reset, and works once the guest has set it up. */
            if (iVariant == 0)
                tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES, 2);
            else
                tstPortCfgWrite(TSTPORT_LNKCTL, uLnkCtl, 2);
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(!(  tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND, 2)
                                & (VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER)), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetResetCount(pDev) == cResetsBefore + 1, ("variant %u\n", iVariant));
            tstSlotGuestEnableDevice();
            RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(pDev), ("variant %u\n", iVariant));
        }
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/** Arguments and result of tstSlotDetachThread(). */
typedef struct TSTSLOTDETACH
{
    /** The device instance of the passthrough device. */
    PPDMDEVINS      pDevIns;
    /** How long to wait for the guest. */
    RTMSINTERVAL    cMsWait;
    /** Whether to take the device away if the guest didn't let go of it. */
    bool            fForce;
    /** The result. */
    int             rc;
} TSTSLOTDETACH;


/**
 * Thread detaching the device from the slot, while the thread of the test plays
 * the guest.
 */
static DECLCALLBACK(int) tstSlotDetachThread(RTTHREAD hThreadSelf, void *pvUser)
{
    TSTSLOTDETACH *pArgs = (TSTSLOTDETACH *)pvUser;
    RT_NOREF(hThreadSelf);
    pArgs->rc = tstDevSlotDetach(pArgs->pDevIns, pArgs->cMsWait, pArgs->fForce);
    return VINF_SUCCESS;
}


/**
 * The device is detached from the slot on request: the guest is asked to let go
 * of it and does, or doesn't, or has done so already.
 */
static void tstSlotDetach(void)
{
    RTTestISub("Hot-plug slot: the device is detached");

    /*
     * A device which is not in a hot-plug capable slot stays where it is.
     */
    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        RTTESTI_CHECK_RC(tstDevSlotDetach(g_pTstDevInsVfio, 0 /*cMsWait*/, true /*fForce*/), VERR_NOT_SUPPORTED);
        RTTESTI_CHECK_RC(tstDevSlotAttach(g_pTstDevInsVfio), VERR_NOT_SUPPORTED);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);
        RTTESTI_CHECK(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID);
    }
    tstFixtureTeardown();

    /*
     * In the slot.
     */
    for (unsigned iVariant = 0; iVariant < 4; iVariant++)
    {
        PPDMDEVINS pDevInsPort = NULL;
        PPDMDEVINS pDevInsDev  = NULL;
        pDev = NULL;
        rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        if (RT_SUCCESS(rc))
        {
            tstSlotGuestEnableDevice();
            RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(pDev), ("variant %u\n", iVariant));
            uint32_t const cResetsBefore = tstVfioKrnlDevGetResetCount(pDev);

            switch (iVariant)
            {
                case 0:
                {
                    /* The guest lets go of the device when it is asked to. */
                    TSTSLOTDETACH Args     = { pDevInsDev, RT_MS_30SEC, false /*fForce*/, VERR_INTERNAL_ERROR };
                    RTTHREAD      hThread  = NIL_RTTHREAD;
                    rc = RTThreadCreate(&hThread, tstSlotDetachThread, &Args, 0 /*cbStack*/, RTTHREADTYPE_DEFAULT,
                                        RTTHREADFLAGS_WAITABLE, "tstDetach");
                    RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
                    if (RT_SUCCESS(rc))
                    {
                        RTTESTI_CHECK_MSG(tstSlotGuestLetGoWhenAsked(RT_MS_5SEC), ("the guest was not asked\n"));
                        RTTESTI_CHECK_RC(RTThreadWait(hThread, RT_MS_30SEC, NULL), VINF_SUCCESS);
                        RTTESTI_CHECK_RC(Args.rc, VINF_SUCCESS);
                    }
                    /* The device was reset when the guest switched the slot off, unless the thread
                       which detaches it was faster: that one goes by the link, which is down before
                       the device is told, and a device which is out of service is not reset. */
                    RTTESTI_CHECK(tstVfioKrnlDevGetResetCount(pDev) - cResetsBefore <= 1);
                    break;
                }

                case 1:
                    /* The guest doesn't react: the device stays. */
                    RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 200 /*cMsWait*/, false /*fForce*/), VERR_TIMEOUT);
                    RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_ATNB);
                    RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);
                    RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));

                    /* Once more right away: the button isn't pressed again, the guest would take that
                       for the request being taken back. */
                    tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);
                    RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 50 /*cMsWait*/, false /*fForce*/), VERR_TIMEOUT);
                    RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_ATNB));
                    RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);

                    /* The one who asks insists: the device goes. */
                    RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 50 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
                    RTTESTI_CHECK(tstVfioKrnlDevGetResetCount(pDev) == cResetsBefore);
                    break;

                case 2:
                    /* The guest has the slot switched off: nobody to ask. */
                    tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
                    tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
                    RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, false /*fForce*/), VINF_SUCCESS);
                    RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_ATNB));
                    break;

                default:
                    /* Detached the hard way, and detached once more. */
                    RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
                    RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, false /*fForce*/), VINF_SUCCESS);
                    break;
            }

            /* Whichever way: the device is let go of and the slot is empty. */
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("variant %u: the device is still open\n", iVariant));
            tstSlotCheckEmpty(__LINE__, pDevInsPort);
        }
        tstFixtureTeardown();
    }
}


/**
 * The host wants a device back which is in the slot: the guest is asked first
 * if there is a point, and the whole device goes, not only the function the
 * host asked for.
 */
static void tstSlotHostRequest(void)
{
    RTTestISub("Hot-plug slot: the host wants the device back");

    for (unsigned iVariant = 0; iVariant < 6; iVariant++)
    {
        TSTVFIODEVCFG aModels[2];
        tstModelInit(&aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
        tstModelInit(&aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
        tstModelSetU16(&aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
        for (uint32_t i = 0; i < RT_ELEMENTS(aModels); i++)
        {
            tstModelSetBar(&aModels[i], 0, _64K, PCI_ADDRESS_SPACE_MEM);
            tstModelAddExpCap(&aModels[i], TST_EXP_CAP_OFF);
        }

        PTSTVFIODEV apDevs[2]   = { NULL, NULL };
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        g_cMsTstGuestRelease = iVariant == 1 ? 300 : RT_MS_1MIN;
        int rc = tstSlotFixtureSetup(aModels, RT_ELEMENTS(aModels), apDevs, &pDevInsPort, &pDevInsDev);
        g_cMsTstGuestRelease = 0;
        if (RT_SUCCESS(rc))
        {
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 1, VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID + 1, ("variant %u\n", iVariant));
            tstSlotGuestEnableDevice();

            /* The guest has dealt with all there was about the slot, so that it gets an interrupt
               for what comes next. */
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            uint32_t const cMsisBefore = tstPdmMsiGetCount();

            uint64_t const msStart = RTTimeMilliTS();
            bool           fAsked  = false;
            switch (iVariant)
            {
                case 0:
                    /* The device is there and the guest uses it: the guest is asked and lets go. */
                    tstVfioKrnlDevRequest(apDevs[1]);
                    fAsked = tstSlotGuestLetGoWhenAsked(RT_MS_5SEC);
                    RTTESTI_CHECK_MSG(fAsked, ("the guest was not asked\n"));
                    break;

                case 1:
                    /* The same with a guest which doesn't react: its time is up after 300 ms. */
                    tstVfioKrnlDevRequest(apDevs[1]);
                    break;

                case 2:
                    /* The guest has the slot switched off: nobody to ask. */
                    tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
                    tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_CMDC | VBOX_PCI_EXP_SLTSTA_LLCHG, 2);
                    tstVfioKrnlDevRequest(apDevs[1]);
                    break;

                case 3:
                    /* The device was unplugged: no point in asking or waiting. */
                    tstVfioKrnlDevRemove(apDevs[1]);
                    break;

                case 4:
                    /* The same, with the host still answering for what it knows of the device
                       by itself, the IDs: the device doesn't answer, and that is what tells. */
                    tstVfioKrnlDevSetSilent(apDevs[1], true);
                    tstVfioKrnlDevRequest(apDevs[1]);
                    break;

                default:
                    /* The host reports an error of the device. */
                    tstVfioKrnlDevSignalError(apDevs[1]);
                    break;
            }

            /* Both functions are let go of, in the time it takes. */
            bool const fReleased =    tstSlotWaitForRelease(apDevs[1], RT_MS_10SEC)
                                   && tstSlotWaitForRelease(apDevs[0], RT_MS_10SEC);
            uint64_t const cMsElapsed = RTTimeMilliTS() - msStart;
            RTTESTI_CHECK_MSG(fReleased, ("variant %u: function 0 is open %u time(s), function 1 %u time(s)\n", iVariant,
                                          tstVfioKrnlDevGetOpenCount(apDevs[0]), tstVfioKrnlDevGetOpenCount(apDevs[1])));
            if (iVariant == 1)
                RTTESTI_CHECK_MSG(cMsElapsed >= 300, ("the guest got %RU64 ms only\n", cMsElapsed));
            RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("the slot tells of a card after the host got the device\n"));

            /* The guest was asked where there was a point, which shows by the interrupts it got.
               The button goes with the device: a guest which finds it pressed with the slot
               empty, or with the next device in it, would take it for something about that. */
            static const uint8_t s_acMsis[6] =
            {
                2,      /* The button, and the slot being switched off, with which the device going comes. */
                2,      /* The button, and the device going, which is news of its own for a guest which did nothing. */
                2,      /* The slot being switched off, and the device going after the guest has dealt with that. */
                1, 1, 1 /* The device going. */
            };
            bool const     fButton = RT_BOOL(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_ATNB);
            uint32_t const cMsis   = tstPdmMsiGetCount() - cMsisBefore;
            RTTESTI_CHECK_MSG(!fButton && cMsis == s_acMsis[iVariant],
                              ("variant %u: fButton=%d fAsked=%d, %u interrupt(s)\n", iVariant, fButton, fAsked, cMsis));

            tstSlotCheckEmpty(__LINE__, pDevInsPort);
        }
        tstFixtureTeardown();
    }
}


/**
 * The host takes a device from a VM which is powered off and not destroyed
 * yet, or reports an error of it.  There is no guest to ask or to tell any
 * more, and the interrupt controllers which telling it takes are destroyed
 * before the passthrough device is, whose destructor is what ends the thread
 * which does the telling.  The host gets its device without anybody being
 * waited for, what the port has for the guest stays as it was, and nothing is
 * asked of an EMT, which serves no request made while the VM is destroyed.
 */
static void tstSlotPowerOffHostRequest(void)
{
    RTTestISub("Hot-plug slot: the host takes the device from a VM which is powered off");

    for (unsigned iVariant = 0; iVariant < 3; iVariant++)
    {
        TSTVFIODEVCFG aModels[2];
        tstModelInit(&aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
        tstModelInit(&aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
        tstModelSetU16(&aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
        for (uint32_t i = 0; i < RT_ELEMENTS(aModels); i++)
        {
            tstModelSetBar(&aModels[i], 0, _64K, PCI_ADDRESS_SPACE_MEM);
            tstModelAddExpCap(&aModels[i], TST_EXP_CAP_OFF);
        }

        PTSTVFIODEV apDevs[2]   = { NULL, NULL };
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        g_cMsTstGuestRelease = RT_MS_1MIN;
        int rc = tstSlotFixtureSetup(aModels, RT_ELEMENTS(aModels), apDevs, &pDevInsPort, &pDevInsDev);
        g_cMsTstGuestRelease = 0;
        if (RT_SUCCESS(rc))
        {
            tstSlotGuestEnableDevice();

            /* The guest has every event of the slot enabled, with MSI, see tstSlotFixtureSetup(). */
            tstPdmPowerOff();
            uint32_t const uSltStaOff = tstPortCfgRead(TSTPORT_SLTSTA, 2);
            uint32_t const cMsisOff   = tstPdmMsiGetCount();
            uint32_t const cReqsOff   = tstPdmGetRequestCount();
            RTTESTI_CHECK_MSG(uSltStaOff & VBOX_PCI_EXP_SLTSTA_PRES, ("variant %u: slot status %#x\n", iVariant, uSltStaOff));

            switch (iVariant)
            {
                case 0:
                    /* The device is unplugged. */
                    tstVfioKrnlDevRemove(apDevs[1]);
                    break;

                case 1:
                    /* The host wants it back, and the device answers and has its link: a guest
                       would be asked and given a minute. */
                    tstVfioKrnlDevRequest(apDevs[1]);
                    break;

                default:
                    /* The host reports an error of the device. */
                    tstVfioKrnlDevSignalError(apDevs[1]);
                    break;
            }

            /* Nobody is waited for: ten seconds are for a slow machine, not for a guest. */
            bool const fReleased =    tstSlotWaitForRelease(apDevs[1], RT_MS_10SEC)
                                   && tstSlotWaitForRelease(apDevs[0], RT_MS_10SEC);
            RTTESTI_CHECK_MSG(fReleased, ("variant %u: function 0 is open %u time(s), function 1 %u time(s)\n", iVariant,
                                          tstVfioKrnlDevGetOpenCount(apDevs[0]), tstVfioKrnlDevGetOpenCount(apDevs[1])));

            /* The thread which let go of the functions tells the port right after that. */
            RTThreadSleep(200);
            uint32_t const uSltStaNow = tstPortCfgRead(TSTPORT_SLTSTA, 2);
            RTTESTI_CHECK_MSG(uSltStaNow == uSltStaOff,
                              ("variant %u: slot status %#x, was %#x when the VM was powered off\n", iVariant, uSltStaNow, uSltStaOff));
            RTTESTI_CHECK_MSG(tstPdmMsiGetCount() == cMsisOff,
                              ("variant %u: %u MSI(s), were %u when the VM was powered off\n", iVariant, tstPdmMsiGetCount(), cMsisOff));
            RTTESTI_CHECK_MSG(tstPdmGetRequestCount() == cReqsOff,
                              ("variant %u: %u request(s) for an EMT, were %u when the VM was powered off\n", iVariant,
                               tstPdmGetRequestCount(), cReqsOff));
        }
        tstFixtureTeardown();
    }
}


/**
 * The destructor waits for the thread of the device which still holds on to a
 * device, for as long as that takes, and nothing of the device instance is
 * taken away under that thread.  Here that is two seconds, twenty times what
 * the destructor of the testcase waits for before it says in the log that it
 * is waiting and waits again.
 */
static void tstDestructWaitsForWatcher(void)
{
    RTTestISub("The VM is destroyed while a device is held on to for long");

    TSTVFIODEVCFG Model;
    tstModelInit(&Model, "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
    tstModelSetBar(&Model, 0, _64K, PCI_ADDRESS_SPACE_MEM);
    tstModelAddExpCap(&Model, TST_EXP_CAP_OFF);

    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    g_cMsTstErrorHold = 2 * RT_MS_1SEC;
    int rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_cMsTstErrorHold = 0;
    uint64_t msError = 0;
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        msError = RTTimeMilliTS();
        tstVfioKrnlDevSignalError(pDev);
        RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("the slot tells of a card after the error\n"));
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) != 0, ("the device is not held on to\n"));
    }
    tstFixtureTeardown();
    if (RT_SUCCESS(rc))
    {
        uint64_t const cMsHeld = RTTimeMilliTS() - msError;
        RTTESTI_CHECK_MSG(cMsHeld >= 2 * RT_MS_1SEC,
                          ("the VM was gone %RU64 ms after the error, the device was held on to for less than its time\n", cMsHeld));
        RTTESTI_CHECK_MSG(cMsHeld < 15 * RT_MS_1SEC, ("destroying the VM took %RU64 ms\n", cMsHeld));
    }
}


/**
 * Does to function 0 of the device in the slot what a guest does to get MSI
 * from it, has the device raise an interrupt and checks that it arrives.
 *
 * @param   uLine               The line of the caller.
 * @param   pDev                The PCI function of the fake kernel.
 */
static void tstSlotCheckMsi(unsigned uLine, PTSTVFIODEV pDev)
{
    uint32_t const cMsisBefore = tstPdmMsiGetCount();
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 8,  0, 4);
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 12, 0x4041, 2);
    uint32_t const fMsgCtrl = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2, 2);
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2,
                      (fMsgCtrl & ~(uint32_t)VBOX_PCI_MSI_FLAGS_QSIZE) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);

    int rc = tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0);
    TSTPDMMSI Msi;
    RT_ZERO(Msi);
    if (   RT_FAILURE(rc)
        || !tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC)
        || !tstPdmMsiGet(cMsisBefore, &Msi)
        || Msi.uAddr != UINT64_C(0xfee00000)
        || Msi.uData != 0x4041)
        RTTestIFailed("line %u: the interrupt of the device did not arrive as the guest set it up (%Rrc, address %#RX64, data %#RX32)\n",
                      uLine, rc, Msi.uAddr, Msi.uData);
}


/**
 * Has the guest switch the slot on, find the device which was put into it in
 * the state after a reset, set it up and use it.
 *
 * @param   uLine               The line of the caller.
 * @param   pDevInsPort         The device instance of the root port.
 * @param   pDev                The PCI function of the fake kernel which is function 0 of the device.
 */
static void tstSlotCheckDeviceArrived(unsigned uLine, PPDMDEVINS pDevInsPort, PTSTVFIODEV pDev)
{
    /* A device which was put in before the guest had taken note of the last one going is not
       there for the guest yet, see tstPortSlotGoneAndBack(): it takes note here, and the time
       the port gives it after that is up. */
    uint32_t uSltSta = tstPortCfgRead(TSTPORT_SLTSTA, 2);
    if (!(uSltSta & VBOX_PCI_EXP_SLTSTA_PRES))
    {
        /* Only then: a guest which has nothing left to take note of gets the device at once. */
        if (!tstPortGuestHasNotTakenNote(uSltSta))
            RTTestIFailed("line %u: slot status %#RX32: the device is not there for a guest which has nothing to take note of\n",
                          uLine, uSltSta);
        if (devpciR3HotPlugSlotIsLinkUp(pDevInsPort))
            RTTestIFailed("line %u: slot status %#RX32 with the link up\n", uLine, uSltSta);
        tstPortCfgWrite(TSTPORT_SLTSTA, uSltSta, 2);
        uint32_t const cTimersSet = tstPdmTimersFire();
        if (cTimersSet != 1)
            RTTestIFailed("line %u: %u timer(s) set after the guest has taken note\n", uLine, cTimersSet);
        uSltSta = tstPortCfgRead(TSTPORT_SLTSTA, 2);
    }
    if ((uSltSta & (VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD)) != (VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD))
        RTTestIFailed("line %u: slot status %#RX32\n", uLine, uSltSta);
    if (tstVfioKrnlDevGetOpenCount(pDev) != 1)
        RTTestIFailed("line %u: the device is open %u time(s)\n", uLine, tstVfioKrnlDevGetOpenCount(pDev));

    tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES, 2);
    tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
    if (!devpciR3HotPlugSlotIsLinkUp(pDevInsPort))
        RTTestIFailed("line %u: the link is down\n", uLine);

    uint32_t const idVendor = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2);
    uint32_t const uCmd     = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND, 2);
    if (   idVendor != TST_VENDOR_ID
        || (uCmd & (VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER))
        || tstPdmIsMmio2Mapped(TST_BAR0_ADDR))
        RTTestIFailed("line %u: vendor ID %#RX32, command %#RX32, BAR0 %s\n", uLine, idVendor, uCmd,
                      tstPdmIsMmio2Mapped(TST_BAR0_ADDR) ? "mapped" : "not mapped");

    tstSlotGuestEnableDevice();
    if (!tstSlotGuestReachesDevice(pDev))
        RTTestIFailed("line %u: the guest doesn't reach the device\n", uLine);
}


/**
 * A device is put into the empty slot while the VM runs: the same one again
 * and again, one which isn't there, and one of another kind.
 */
static void tstSlotAttach(void)
{
    RTTestISub("Hot-plug slot: a device is put into the slot");

    /* With IOMMUFD and with the legacy interface, where the group stays with the VM. */
    for (unsigned iVariant = 0; iVariant < 2; iVariant++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev        = NULL;
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        g_fTstLegacy = iVariant == 1;
        int rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        g_fTstLegacy = false;
        if (RT_SUCCESS(rc))
        {
            tstSlotGuestEnableDevice();
            RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(pDev), ("variant %u\n", iVariant));
            uint32_t const cFdsOccupied = tstVfioKrnlGetOpenFdCount();
            uint64_t const cbDmaMapped  = tstVfioKrnlGetDmaMappedBytes();

            /* There is a device in the slot. */
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_ALREADY_EXISTS);
            RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(pDev), ("variant %u\n", iVariant));

            for (unsigned iRound = 0; iRound < 3; iRound++)
            {
                /* Out: from under the guest in the first round, with the slot switched off afterwards. */
                if (iRound > 0)
                    tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
                RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("variant %u, round %u\n", iVariant, iRound));
                RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == cbDmaMapped,
                                  ("variant %u, round %u: %RU64 bytes mapped for DMA\n", iVariant, iRound, tstVfioKrnlGetDmaMappedBytes()));

                /* In the last round the device comes back before an EMT got around to what was
                   left for it to do about the old one; in the others the guest has a look first. */
                if (iRound < 2)
                {
                    RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES), ("variant %u, round %u\n", iVariant, iRound));
                    tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
                }

                /* A device which isn't there: nothing is put in, nothing is left behind. */
                if (iRound == 1)
                {
                    tstVfioKrnlDevSetGone(pDev, true);
                    rc = tstDevSlotAttach(pDevInsDev);
                    RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("variant %u: %Rrc\n", iVariant, rc));
                    RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("variant %u\n", iVariant));
                    RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES), ("variant %u\n", iVariant));
                    tstVfioKrnlDevSetGone(pDev, false);
                }

                /* In. */
                RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsOccupied,
                                  ("variant %u, round %u: %u file descriptors open, were %u\n", iVariant, iRound,
                                   tstVfioKrnlGetOpenFdCount(), cFdsOccupied));
                tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
                tstSlotCheckMsi(__LINE__, pDev);
                RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == cbDmaMapped, ("variant %u, round %u\n", iVariant, iRound));
            }

            /*
             * Another kind of device where this one was: refused, and nothing is left behind.
             */
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            for (unsigned iKind = 0; iKind < 3; iKind++)
            {
                static TSTVFIODEVCFG s_Other; /* Too big for the stack next to the other one. */
                tstModelInitDefault(&s_Other);
                if (iKind == 0)
                    tstModelSetBar(&s_Other, 0, TST_BAR0_SIZE * 2, PCI_ADDRESS_SPACE_MEM);  /* BAR0 has another size. */
                else if (iKind == 1)
                    tstModelSetBar(&s_Other, 2, _4K, PCI_ADDRESS_SPACE_MEM);                /* One BAR more. */
                else
                    s_Other.acIrqs[VFIO_PCI_MSI_IRQ_INDEX] = 1;                             /* Fewer interrupts. */
                RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Other), VINF_SUCCESS);
                rc = tstDevSlotAttach(pDevInsDev);
                RTTESTI_CHECK_MSG(rc == VERR_MISMATCH, ("variant %u, kind %u: %Rrc\n", iVariant, iKind, rc));
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("variant %u, kind %u\n", iVariant, iKind));
                RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & (VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD)),
                                  ("variant %u, kind %u\n", iVariant, iKind));
            }
            RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &Model), VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);

            /*
             * The device gets unplugged and plugged in again.
             */
            tstVfioKrnlDevRemove(pDev);
            RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_10SEC), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("variant %u\n", iVariant));
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &Model), VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
            tstSlotCheckMsi(__LINE__, pDev);
            RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsOccupied, ("variant %u\n", iVariant));

            /* Once more: the device which was put in is watched like the one the VM started with,
               also by a watcher which has seen the one before go. */
            tstVfioKrnlDevRemove(pDev);
            RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_10SEC), ("variant %u: the second unplugging went unnoticed\n", iVariant));
            RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("variant %u\n", iVariant));

            RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                              ("variant %u: %u request(s) to the kernel which are out of bounds\n", iVariant, tstVfioKrnlGetViolationCount()));
        }
        tstFixtureTeardown();
    }

    /*
     * A device with MSI-X: one which has the table somewhere else is another kind
     * of device, although its BARs and the number of its interrupts are the same.
     */
    {
        static TSTVFIODEVCFG s_ModelMsix; /* Too big for the stack. */
        static TSTVFIODEVCFG s_OtherMsix;
        tstModelInitMsixDedicatedBar(&s_ModelMsix, 8 /*cVectors*/);
        tstModelInit(&s_OtherMsix, TST_VFIO_NODE, 0x01 /* mass storage */, 0x08 /* non-volatile memory */);
        tstModelSetBar(&s_OtherMsix, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
        tstModelSetBar(&s_OtherMsix, 2, _8K, PCI_ADDRESS_SPACE_MEM);
        tstModelAddExpCap(&s_OtherMsix, TST_EXP_CAP_OFF);
        tstModelAddMsixCap(&s_OtherMsix, TST_MSIX_CAP_OFF, 8 /*cVectors*/, 2 /*iBar*/, _4K /*offTable*/, 0 /*offPba*/);

        PTSTVFIODEV pDev        = NULL;
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        int rc = tstSlotFixtureSetup(&s_ModelMsix, 1, &pDev, &pDevInsPort, &pDevInsDev);
        if (RT_SUCCESS(rc))
        {
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);

            RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_OtherMsix), VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_MISMATCH);
            RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
            RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));

            RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_ModelMsix), VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
            RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
        }
        tstFixtureTeardown();
    }

    /*
     * A device with two functions.
     */
    TSTVFIODEVCFG aModels[2];
    tstModelInit(&aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
    tstModelInit(&aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
    tstModelSetU16(&aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
    for (uint32_t i = 0; i < RT_ELEMENTS(aModels); i++)
    {
        tstModelSetBar(&aModels[i], 0, _64K, PCI_ADDRESS_SPACE_MEM);
        tstModelAddExpCap(&aModels[i], TST_EXP_CAP_OFF);
    }
    PTSTVFIODEV apDevs[2]   = { NULL, NULL };
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(aModels, RT_ELEMENTS(aModels), apDevs, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(apDevs[0]) == 0 && tstVfioKrnlDevGetOpenCount(apDevs[1]) == 0);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);

        /* The second function isn't there: neither is put in. */
        tstVfioKrnlDevSetGone(apDevs[1], true);
        rc = tstDevSlotAttach(pDevInsDev);
        RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("%Rrc\n", rc));
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(apDevs[0]) == 0 && tstVfioKrnlDevGetOpenCount(apDevs[1]) == 0);
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));
        tstVfioKrnlDevSetGone(apDevs[1], false);

        /* Both are there: both are put in. */
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(apDevs[1]) == 1);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, apDevs[0]);
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 1, VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID + 1);
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_HEADER_TYPE, 1) & 0x80);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * The VM is started without the device, built from the layout a VM which was
 * started with the device has told, and gets the device later.
 */
static void tstSlotStartEmpty(void)
{
    RTTestISub("Hot-plug slot: the VM starts without the device");

    static TSTVFIODEVCFG s_Model; /* Too big for the stack. */
    PCIVFIOFUNLAYOUT     Layout;
    for (unsigned iVariant = 0; iVariant < 3; iVariant++)
    {
        /* The device: a memory BAR with MSI and INTx, MSI-X with the table and the pending bits in
           a BAR of their own, an I/O port BAR and a prefetchable 64-bit memory BAR. */
        if (iVariant == 1)
            tstModelInitMsixDedicatedBar(&s_Model, 8 /*cVectors*/);
        else
            tstModelInitDefault(&s_Model);
        if (iVariant == 2)
        {
            tstModelSetBar(&s_Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
            tstModelSetBar(&s_Model, 2, _1M, PCI_ADDRESS_SPACE_MEM | PCI_ADDRESS_SPACE_BAR64 | PCI_ADDRESS_SPACE_MEM_PREFETCH);
        }

        /*
         * A VM which is started with the device tells what it is built from.
         */
        RT_ZERO(Layout);
        PTSTVFIODEV pDev        = NULL;
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        if (RT_SUCCESS(rc))
        {
            RTTESTI_CHECK_RC(tstDevQueryLayout(pDevInsDev, 0, &Layout), VINF_SUCCESS);
            PCIVFIOFUNLAYOUT Layout1;
            RTTESTI_CHECK_RC(tstDevQueryLayout(pDevInsDev, 1, &Layout1), VERR_NOT_FOUND);
            RTTESTI_CHECK_MSG(Layout.cbPciCfg == s_Model.cbCfg, ("variant %u: %u\n", iVariant, Layout.cbPciCfg));
            RTTESTI_CHECK_MSG(   Layout.aBars[0].cb == TST_BAR0_SIZE
                              && !Layout.aBars[0].fIoPorts
                              && !Layout.aBars[0].f64Bit
                              && Layout.aBars[0].fMappable, ("variant %u\n", iVariant));
            if (iVariant == 0)
                RTTESTI_CHECK(   Layout.acIrqVectors[0] == 1 && Layout.acIrqVectors[1] == 4 && Layout.acIrqVectors[2] == 0
                              && !Layout.fMsix && Layout.aBars[1].cb == 0);
            else if (iVariant == 1)
                RTTESTI_CHECK(   Layout.fMsix && Layout.iBarMsix == 2 && Layout.acIrqVectors[2] == 8
                              && Layout.offMsixTbl == 0 && Layout.offMsixPba == _4K && Layout.aBars[2].cb == _8K);
            else
                RTTESTI_CHECK(   Layout.aBars[1].cb == TST_IOBAR_SIZE && Layout.aBars[1].fIoPorts
                              && Layout.aBars[2].cb == _1M && Layout.aBars[2].f64Bit && Layout.aBars[2].fPrefetchable
                              && Layout.aBars[3].cb == 0);
        }
        tstFixtureTeardown();
        if (RT_FAILURE(rc))
            continue;

        /*
         * A VM with this in its configuration starts without the device.
         */
        g_paTstLayouts      = &Layout;
        g_fTstDevicesAbsent = RT_BIT_32(0);
        rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        g_paTstLayouts      = NULL;
        g_fTstDevicesAbsent = 0;
        if (RT_SUCCESS(rc))
        {
            /* The slot is empty, the guest memory is ready for a device. */
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(!devpciR3HotPlugSlotIsLinkUp(pDevInsPort), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == 0xffff, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetDmaMappedBytes() == TST_RAM_SIZE - TSTPDM_RAM_HOLE_SIZE,
                              ("variant %u: %RU64 bytes mapped for DMA\n", iVariant, tstVfioKrnlGetDmaMappedBytes()));
            uint32_t const cFdsEmpty = tstVfioKrnlGetOpenFdCount();

            /* Nothing to take out, a reset of the VM changes nothing, and the device still isn't there. */
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, false /*fForce*/), VINF_SUCCESS);
            tstPdmReset();
            tstPortGuestSetBusNumbers();
            tstPortGuestEnableMsi();
            tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES, 2);
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES), ("variant %u\n", iVariant));
            rc = tstDevSlotAttach(pDevInsDev);
            RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("variant %u: %Rrc\n", iVariant, rc));
            RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsEmpty, ("variant %u\n", iVariant));

            /* It gets plugged in and put into the slot: the guest finds and uses it. */
            tstVfioKrnlDevSetGone(pDev, false);
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
            if (iVariant == 0)
                tstSlotCheckMsi(__LINE__, pDev);
            else if (iVariant == 1)
            {
                /* The MSI-X table is the one of the guest: all vectors start out masked. */
                tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_BASE_ADDRESS_2, TST_MSIX_BAR_ADDR, 4);
                uint32_t u32 = 0;
                RTTESTI_CHECK_RC(tstPdmPhysRead(TST_MSIX_BAR_ADDR + 12, &u32, sizeof(u32)), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(u32 == 1, ("vector control of MSI-X table entry 0 is %#RX32\n", u32));
                u32 = UINT32_C(0x00004711);
                RTTESTI_CHECK_RC(tstPdmPhysWrite(TST_MSIX_BAR_ADDR + 8, &u32, sizeof(u32)), VINF_SUCCESS);
                u32 = 0;
                RTTESTI_CHECK_RC(tstPdmPhysRead(TST_MSIX_BAR_ADDR + 8, &u32, sizeof(u32)), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(u32 == UINT32_C(0x00004711), ("message data of MSI-X table entry 0 is %#RX32\n", u32));
            }
            else
            {
                /* The I/O port BAR. */
                uint8_t *pbIo = (uint8_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_BAR1_REGION_INDEX);
                RTTESTI_CHECK(pbIo != NULL);
                if (pbIo)
                {
                    pbIo[3] = 0x5a;
                    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_BASE_ADDRESS_1, TST_IOBAR_PORT, 4);
                    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND,
                                      VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
                    uint32_t u32 = 0;
                    RTTESTI_CHECK_RC(tstPdmIoPortRead(TST_IOBAR_PORT + 3, &u32, 1), VINF_SUCCESS);
                    RTTESTI_CHECK_MSG((uint8_t)u32 == 0x5a, ("read %#RX32 from the I/O port BAR\n", u32));
                }
            }

            /* Out and in once more. */
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsEmpty, ("variant %u\n", iVariant));
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);

            RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                              ("variant %u: %u request(s) to the kernel which are out of bounds\n", iVariant, tstVfioKrnlGetViolationCount()));
        }
        tstFixtureTeardown();
    }

    /*
     * What doesn't work.  The layout is the one of the last device above.
     */
    for (unsigned iVariant = 0; iVariant < 8; iVariant++)
    {
        TSTVFIODEVCFG    aModels[2];
        aModels[0] = s_Model;
        aModels[1] = s_Model;
        RTStrCopy(aModels[1].szNode, sizeof(aModels[1].szNode), "/dev/vfio/devices/vfio1");
        PCIVFIOFUNLAYOUT aLayouts[2] = { Layout, Layout };
        uint32_t         cModels     = 1;
        bool             fHotPlug    = true;
        int              rcExpected  = VERR_INVALID_PARAMETER;
        g_fTstDevicesAbsent = RT_BIT_32(0);
        switch (iVariant)
        {
            case 0: /* The slot isn't a hot-plug capable one. */
                fHotPlug   = false;
                rcExpected = VERR_NOT_SUPPORTED;
                break;
            case 1: /* Two functions, one of them is there. */
                cModels    = 2;
                g_fTstDevicesAbsent = RT_BIT_32(1);
                rcExpected = VERR_NOT_SUPPORTED;
                break;
            case 2: /* A BAR size which isn't one. */
                aLayouts[0].aBars[0].cb = TST_BAR0_SIZE + _4K;
                break;
            case 3: /* A 64-bit BAR with another BAR where its upper half is. */
                aLayouts[0].aBars[2].cb     = _1M;
                aLayouts[0].aBars[2].f64Bit = true;
                aLayouts[0].aBars[3].cb     = _4K;
                break;
            case 4: /* More interrupts than there can be. */
                aLayouts[0].acIrqVectors[1] = 4096;
                break;
            case 5: /* An MSI-X table which isn't inside its BAR. */
                aLayouts[0].fMsix           = true;
                aLayouts[0].iBarMsix        = 0;
                aLayouts[0].acIrqVectors[2] = 8;
                aLayouts[0].offMsixTbl      = TST_BAR0_SIZE - 8;
                aLayouts[0].offMsixPba      = 0;
                break;
            case 6: /* A config space of a size there is none of. */
                aLayouts[0].cbPciCfg = 512;
                break;
            default: /* A ROM of a size there is none of. */
                aLayouts[0].cbRom = _4K + 512;
                break;
        }
        g_paTstLayouts = aLayouts;
        PTSTVFIODEV apDevs[2]   = { NULL, NULL };
        PPDMDEVINS  pDevInsPort = NULL;
        int rc = tstPortFixtureSetupEx("RootCmplxRootPort", fHotPlug, aModels, cModels, apDevs, &pDevInsPort, NULL);
        g_paTstLayouts      = NULL;
        g_fTstDevicesAbsent = 0;
        RTTESTI_CHECK_MSG(rc == rcExpected, ("variant %u: %Rrc, expected %Rrc\n", iVariant, rc, rcExpected));
        RTTESTI_CHECK_MSG(*tstPdmGetLastError() != '\0', ("variant %u: no message\n", iVariant));
        tstFixtureTeardown();
    }

    /*
     * A VM which was started without the device takes no device of another kind.
     */
    static TSTVFIODEVCFG s_Other;
    s_Other = s_Model;
    tstModelSetBar(&s_Other, 0, TST_BAR0_SIZE * 2, PCI_ADDRESS_SPACE_MEM);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    g_paTstLayouts      = &Layout;
    g_fTstDevicesAbsent = RT_BIT_32(0);
    int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_paTstLayouts      = NULL;
    g_fTstDevicesAbsent = 0;
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Other), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_MISMATCH);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));
        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Model), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
    }
    tstFixtureTeardown();
}


/**
 * A host which is set to hand out devices without interrupt remapping, and the
 * hot-plug capable slot with the IOMMUFD, where the kernel looks each time a
 * function is opened: no device is put into the slot while the host is set
 * like that or while that cannot be told, be it when the VM starts or while
 * the VM runs, and the slot takes the device when the host is no longer set
 * like that.
 */
static void tstSlotUnsafeInterrupts(void)
{
    RTTestISub("Hot-plug slot: host set to hand out devices without interrupt remapping");

    static TSTVFIODEVCFG s_Model; /* Too big for the stack. */
    tstModelInitDefault(&s_Model);

    /*
     * The VM runs with the device and the device is taken out.  Then the host
     * gets the parameter set: the device is not put in until that is off again.
     */
    PCIVFIOFUNLAYOUT Layout;
    RT_ZERO(Layout);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstDevQueryLayout(pDevInsDev, 0, &Layout), VINF_SUCCESS);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        uint32_t const cFdsEmpty = tstVfioKrnlGetOpenFdCount();
        uint32_t const cOpened   = tstVfioKrnlDevGetOpenTotal(pDev);

        /* The fake kernel is a host without interrupt remapping from here on, which
           hands the device out without it if it is asked to. */
        tstVfioKrnlSetNoIrqRemapping(true);
        tstVfioKrnlSetUnsafeInterrupts(0, 1);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_PERMISSION_DENIED);
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == cOpened, ("the device was opened\n"));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetUnsafeHandOutCount() == 0, ("a device without interrupt remapping was handed out\n"));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsEmpty,
                          ("%u file descriptors, %u with the slot empty\n", tstVfioKrnlGetOpenFdCount(), cFdsEmpty));
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == 0xffff);

        /* Nor while it cannot be told what the host is set to. */
        tstVfioKrnlSetNoIrqRemapping(false);
        tstVfioKrnlSetUnsafeInterrupts(0, -1);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_PERMISSION_DENIED);
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == cOpened, ("the device was opened\n"));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsEmpty,
                          ("%u file descriptors, %u with the slot empty\n", tstVfioKrnlGetOpenFdCount(), cFdsEmpty));
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));

        tstVfioKrnlSetUnsafeInterrupts(0, 0);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
    if (RT_FAILURE(rc))
        return;

    /*
     * A VM which is started on a host without interrupt remapping which has the
     * parameter set, with what it was built from for the device in its
     * configuration: it starts with the slot empty, as it does without the
     * device, and the device is not opened.
     */
    pDev = NULL;
    g_paTstLayouts          = &Layout;
    g_iTstUnsafeIrqsIommufd = 1;
    g_fTstNoIrqRemapping    = true;
    rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_paTstLayouts          = NULL;
    g_iTstUnsafeIrqsIommufd = 0;
    g_fTstNoIrqRemapping    = false;
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 0, ("the device was opened\n"));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetUnsafeHandOutCount() == 0, ("a device without interrupt remapping was handed out\n"));
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));
        RTTESTI_CHECK(!devpciR3HotPlugSlotIsLinkUp(pDevInsPort));
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == 0xffff);
        uint32_t const cFdsEmpty = tstVfioKrnlGetOpenFdCount();

        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_PERMISSION_DENIED);
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 0, ("the device was opened\n"));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetUnsafeHandOutCount() == 0, ("a device without interrupt remapping was handed out\n"));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsEmpty,
                          ("%u file descriptors, %u with the slot empty\n", tstVfioKrnlGetOpenFdCount(), cFdsEmpty));

        /* The parameter is switched off on that host: the device model goes on, the
           kernel refuses, and the slot stays empty. */
        tstVfioKrnlSetUnsafeInterrupts(0, 0);
        int const rcAttach = tstDevSlotAttach(pDevInsDev);
        RTTESTI_CHECK_MSG(RT_FAILURE(rcAttach) && rcAttach != VERR_PERMISSION_DENIED, ("%Rrc\n", rcAttach));
        RTTESTI_CHECK(tstVfioKrnlGetUnsafeHandOutCount() == 0);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsEmpty,
                          ("%u file descriptors, %u with the slot empty\n", tstVfioKrnlGetOpenFdCount(), cFdsEmpty));
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));

        /* A host with interrupt remapping which is not set like that: the device is put
           in, and the guest finds and uses it. */
        tstVfioKrnlSetNoIrqRemapping(false);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        tstSlotCheckMsi(__LINE__, pDev);
        RTTESTI_CHECK(tstVfioKrnlGetUnsafeHandOutCount() == 0);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();

    /*
     * A configuration like that, on a host with the parameter set, behind a port
     * which has no hot-plug capable slot: that VM cannot start without the
     * device, and it says that the device was not taken, which is another thing
     * than a device which isn't there.
     */
    pDev = NULL;
    g_paTstLayouts          = &Layout;
    g_iTstUnsafeIrqsIommufd = 1;
    rc = tstPortFixtureSetupEx("RootCmplxRootPort", false /*fHotPlug*/, &s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_paTstLayouts          = NULL;
    g_iTstUnsafeIrqsIommufd = 0;
    RTTESTI_CHECK_MSG(rc == VERR_PERMISSION_DENIED, ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), "is not taken from this host") != NULL,
                      ("the VM error is: %s\n", tstPdmGetLastError()));
    if (pDev)
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 0, ("the device was opened\n"));
    tstFixtureTeardown();

    /*
     * The parameter goes on after the device model has looked at it and before
     * the kernel does, on a host without interrupt remapping: the kernel hands
     * the device out, the device model looks once more and gives it back.  The
     * slot stays empty, and the function has nothing of the device left when
     * the VM goes: no request is made on the file which keeps its place.
     *
     * What the VM does as it goes is measured against a VM whose device was
     * refused before the kernel was asked for it.
     */
    uint32_t cStrayRefusedBefore = 0;
    for (unsigned iVariant = 0; iVariant < 2; iVariant++)
    {
        bool const fLate = iVariant == 1;

        pDev = NULL;
        rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        if (RT_FAILURE(rc))
        {
            tstFixtureTeardown();
            break;
        }
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
        uint32_t const cFdsEmpty = tstVfioKrnlGetOpenFdCount();
        uint32_t const cOpened   = tstVfioKrnlDevGetOpenTotal(pDev);

        tstVfioKrnlSetNoIrqRemapping(true);
        if (fLate)
            tstVfioKrnlSetUnsafeInterruptsOnAtHandOut(true);
        else
            tstVfioKrnlSetUnsafeInterrupts(0, 1);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_PERMISSION_DENIED);
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == cOpened + (fLate ? 1 : 0),
                          ("variant %u: the device was opened %u times\n",
                           iVariant, tstVfioKrnlDevGetOpenTotal(pDev) - cOpened));
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("variant %u: the device is still open\n", iVariant));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsEmpty,
                          ("variant %u: %u file descriptors, %u with the slot empty\n",
                           iVariant, tstVfioKrnlGetOpenFdCount(), cFdsEmpty));
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == 0xffff);

        uint32_t const cStrayBefore = tstVfioKrnlGetStrayIoctlCount();
        tstFixtureTeardown();
        uint32_t const cStray = g_cTstStrayIoctlsAtTeardown - cStrayBefore;
        if (!fLate)
            cStrayRefusedBefore = cStray;
        else
            RTTESTI_CHECK_MSG(cStray == cStrayRefusedBefore,
                              ("%u request(s) on the file which keeps the place of the device as the VM went, %u in a VM "
                               "whose device the kernel was not asked for\n", cStray, cStrayRefusedBefore));
    }
}


/**
 * The same with the legacy interface and the kernel module vfio_iommu_type1,
 * which looks for interrupt remapping once, when the group gets its IOMMU as
 * the VM is built, and not again when a function is opened later.  So a VM
 * does not start on a host which is set to hand out devices without interrupt
 * remapping, also not a VM which could start with its slot empty, and what the
 * parameter of that module becomes later changes nothing for a VM which runs.
 * The parameter of iommufd does, as it may be iommufd which serves the
 * container, and it is where the kernel has no module vfio_iommu_type1.
 */
static void tstSlotUnsafeInterruptsLegacy(void)
{
    RTTestISub("Hot-plug slot: host set to hand out devices without interrupt remapping, legacy interface");

    static TSTVFIODEVCFG s_Model; /* Too big for the stack. */
    tstModelInitDefault(&s_Model);

    /*
     * The VM is started with the device on a host which has interrupt remapping
     * and the parameters off, and the device is taken out.  With the parameter
     * of iommufd on it is not put in.  With the one of vfio_iommu_type1 on it
     * is put in all the same, as the kernel has looked and the group is as it
     * was.
     */
    PCIVFIOFUNLAYOUT Layout;
    RT_ZERO(Layout);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    g_fTstLegacy = true;
    int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_fTstLegacy = false;
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstDevQueryLayout(pDevInsDev, 0, &Layout), VINF_SUCCESS);
        RTTESTI_CHECK(tstVfioKrnlGetIommuSetCount() == 1);
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        uint32_t const cOpened = tstVfioKrnlDevGetOpenTotal(pDev);

        tstVfioKrnlSetUnsafeInterrupts(0, 1);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_PERMISSION_DENIED);
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == cOpened, ("the device was opened\n"));
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));

        tstVfioKrnlSetUnsafeInterrupts(1, 0);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        RTTESTI_CHECK(tstVfioKrnlGetIommuSetCount() == 1);
        RTTESTI_CHECK(tstVfioKrnlGetUnsafeHandOutCount() == 0);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
    if (RT_FAILURE(rc))
        return;

    /*
     * A VM with what it was built from for the device in its configuration, on
     * a host without interrupt remapping which has the parameter set.  It does
     * not start, where it would start with its slot empty if the device were
     * only refused when it is opened: the group would have got its IOMMU with
     * the kernel not looking, for a function to be handed out at any time
     * after that, whatever the parameter is by then.
     */
    static const char s_szType1[] = "/sys/module/vfio_iommu_type1/parameters/allow_unsafe_interrupts";
    pDev = NULL;
    g_paTstLayouts        = &Layout;
    g_fTstLegacy          = true;
    g_fTstNoIrqRemapping  = true;
    g_iTstUnsafeIrqsType1 = 1;
    rc = tstPortFixtureSetupEx("RootCmplxRootPort", true /*fHotPlug*/, &s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_paTstLayouts        = NULL;
    g_fTstLegacy          = false;
    g_fTstNoIrqRemapping  = false;
    g_iTstUnsafeIrqsType1 = 0;
    RTTESTI_CHECK_MSG(rc == VERR_PERMISSION_DENIED, ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    RTTESTI_CHECK_MSG(RTStrStr(tstPdmGetLastError(), s_szType1) != NULL,
                      ("the VM error does not name the file: %s\n", tstPdmGetLastError()));
    RTTESTI_CHECK_MSG(tstVfioKrnlGetIommuSetCount() == 0, ("the group got its IOMMU\n"));
    RTTESTI_CHECK(tstVfioKrnlGetUnsafeHandOutCount() == 0);
    if (pDev)
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 0, ("the device was opened\n"));
    tstFixtureTeardown();

    /*
     * The same host with the parameter off: the device model goes on, the
     * kernel refuses the group, and the VM does not start either.
     */
    pDev = NULL;
    g_paTstLayouts        = &Layout;
    g_fTstLegacy          = true;
    g_fTstNoIrqRemapping  = true;
    rc = tstPortFixtureSetupEx("RootCmplxRootPort", true /*fHotPlug*/, &s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_paTstLayouts        = NULL;
    g_fTstLegacy          = false;
    g_fTstNoIrqRemapping  = false;
    RTTESTI_CHECK_MSG(RT_FAILURE(rc) && rc != VERR_PERMISSION_DENIED, ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    RTTESTI_CHECK(tstVfioKrnlGetUnsafeHandOutCount() == 0);
    if (pDev)
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == 0, ("the device was opened\n"));
    tstFixtureTeardown();

    /*
     * A kernel without the module vfio_iommu_type1, where iommufd serves the
     * container and looks each time a function is handed out: as with the
     * IOMMUFD, the VM runs and no device is put into its slot while the host is
     * set to hand out devices without interrupt remapping.
     */
    pDev = NULL;
    g_fTstLegacy          = true;
    g_iTstUnsafeIrqsType1 = -1;
    rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_fTstLegacy          = false;
    g_iTstUnsafeIrqsType1 = 0;
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        uint32_t const cOpened = tstVfioKrnlDevGetOpenTotal(pDev);

        /* The fake kernel is a host without interrupt remapping from here on, which
           hands the device out without it if it is asked to. */
        tstVfioKrnlSetNoIrqRemapping(true);
        tstVfioKrnlSetUnsafeInterrupts(-1, 1);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_PERMISSION_DENIED);
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenTotal(pDev) == cOpened, ("the device was opened\n"));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetUnsafeHandOutCount() == 0, ("a device without interrupt remapping was handed out\n"));
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));

        tstVfioKrnlSetNoIrqRemapping(false);
        tstVfioKrnlSetUnsafeInterrupts(-1, 0);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * Checks that the guest reaches the device in the slot through the legacy VGA
 * ranges: both ranges of I/O ports and the video memory, reading and writing.
 *
 * @param   uLine               The line of the caller.
 * @param   pDev                The PCI function of the fake kernel.
 * @param   bMark               What the device is given to tell: different with every call, neither 0xff nor 0xfe,
 *                              and none of what tstSlotVgaCheckNothingThere() gives it to tell.
 */
static void tstSlotVgaCheckDevice(unsigned uLine, PTSTVFIODEV pDev, uint8_t bMark)
{
    uint8_t *pbVga = (uint8_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_VGA_REGION_INDEX);
    if (!pbVga)
    {
        RTTestIFailed("line %u: the device has no legacy VGA region\n", uLine);
        return;
    }

    /* I/O ports: the port number is the offset into the VGA region. */
    pbVga[0x3ba] = (uint8_t)(bMark + 1);
    pbVga[0x3c5] = bMark;
    uint32_t u32 = 0;
    int rc = tstPdmIoPortRead(0x3ba, &u32, 1);
    if (rc != VINF_SUCCESS || (u32 & 0xff) != (uint8_t)(bMark + 1))
        RTTestIFailed("line %u: read %#RX32 from port 0x3ba (%Rrc)\n", uLine, u32, rc);
    u32 = 0;
    rc = tstPdmIoPortRead(0x3c5, &u32, 1);
    if (rc != VINF_SUCCESS || (u32 & 0xff) != bMark)
        RTTestIFailed("line %u: read %#RX32 from port 0x3c5 (%Rrc)\n", uLine, u32, rc);
    pbVga[0x3d4] = 0;
    pbVga[0x3d5] = 0;
    rc = tstPdmIoPortWrite(0x3d4, 0x1234, 2);
    if (rc != VINF_SUCCESS || pbVga[0x3d4] != 0x34 || pbVga[0x3d5] != 0x12)
        RTTestIFailed("line %u: the device sees %.2Rhxs at port 0x3d4 (%Rrc)\n", uLine, &pbVga[0x3d4], rc);

    /* Video memory: the guest physical address is the offset into the VGA region. */
    pbVga[0xb8000] = bMark;
    uint8_t b = 0;
    rc = tstPdmPhysRead(0xb8000, &b, 1);
    if (rc != VINF_SUCCESS || b != bMark)
        RTTestIFailed("line %u: read %#x from the video memory (%Rrc)\n", uLine, b, rc);
    static const uint8_t s_abWritten[4] = { 0x41, 0x0f, 0x42, 0x0f };
    memset(&pbVga[0xa0010], 0, sizeof(s_abWritten));
    rc = tstPdmPhysWrite(0xa0010, s_abWritten, sizeof(s_abWritten));
    if (rc != VINF_SUCCESS || memcmp(&pbVga[0xa0010], s_abWritten, sizeof(s_abWritten)))
        RTTestIFailed("line %u: the device sees %.4Rhxs in the video memory (%Rrc)\n", uLine, &pbVga[0xa0010], rc);
}


/**
 * Checks what the guest finds in the legacy VGA ranges of a VM while no device
 * is behind them: the VM has the ranges, reads find nothing, and what is
 * written goes nowhere, neither to the device which was there nor to what
 * stands in for it.
 *
 * @param   uLine               The line of the caller.
 * @param   pDev                The PCI function of the fake kernel which was behind the ranges and
 *                              has its legacy VGA region still, to look at what got to it; NULL
 *                              if there is nothing to look at.
 */
static void tstSlotVgaCheckNothingThere(unsigned uLine, PTSTVFIODEV pDev)
{
    uint32_t const cStrayBefore = tstVfioKrnlGetStrayAccessCount();

    /* The ports are somebody's: one which is nobody's reads as all ones too, and takes a write as well. */
    if (   !tstPdmIsIoPortMapped(0x3b0)
        || !tstPdmIsIoPortMapped(0x3bb)
        || !tstPdmIsIoPortMapped(0x3c0)
        || !tstPdmIsIoPortMapped(0x3df))
        RTTestIFailed("line %u: the VM has not got the legacy VGA ports\n", uLine);

    /* What the device would tell if it were asked. */
    uint8_t *pbVga = pDev ? (uint8_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_VGA_REGION_INDEX) : NULL;
    if (pbVga)
    {
        pbVga[0x3ba] = 0x11;
        pbVga[0x3c5] = 0x22;
        memset(&pbVga[0xb8000], 0x33, 4);
    }

    uint32_t u32 = 0;
    int rc = tstPdmIoPortRead(0x3ba, &u32, 1);
    if (rc != VINF_SUCCESS || (u32 & 0xff) != 0xff)
        RTTestIFailed("line %u: read %#RX32 from port 0x3ba with no device there (%Rrc)\n", uLine, u32, rc);
    u32 = 0;
    rc = tstPdmIoPortRead(0x3c5, &u32, 1);
    if (rc != VINF_SUCCESS || (u32 & 0xff) != 0xff)
        RTTestIFailed("line %u: read %#RX32 from port 0x3c5 with no device there (%Rrc)\n", uLine, u32, rc);
    /* Memory which is nobody's would read as what the VM has for RAM there, not as this. */
    u32 = 0;
    rc = tstPdmPhysRead(0xb8000, &u32, sizeof(u32));
    if (rc != VINF_SUCCESS || u32 != UINT32_MAX)
        RTTestIFailed("line %u: read %#RX32 from the video memory with no device there (%Rrc)\n", uLine, u32, rc);

    static const uint8_t s_abWritten[4] = { 0x58, 0x59, 0x5a, 0x5b };
    static const uint8_t s_abNothing[4] = { 0x00, 0x00, 0x00, 0x00 };
    if (pbVga)
    {
        memset(&pbVga[0x3d4], 0, 2);
        memset(&pbVga[0xa0010], 0, sizeof(s_abWritten));
        memset(&pbVga[0xa0020], 0, sizeof(s_abWritten));
    }
    rc = tstPdmIoPortWrite(0x3d4, 0x5958, 2);
    if (rc != VINF_SUCCESS)
        RTTestIFailed("line %u: writing to port 0x3d4 with no device there: %Rrc\n", uLine, rc);
    rc = tstPdmPhysWrite(0xa0010, s_abWritten, sizeof(s_abWritten));
    if (rc != VINF_SUCCESS)
        RTTestIFailed("line %u: writing to the video memory with no device there: %Rrc\n", uLine, rc);
    rc = tstPdmPhysFill(0xa0020, UINT32_C(0x5b5a5958), 4, 1);
    if (rc != VINF_SUCCESS)
        RTTestIFailed("line %u: filling video memory with no device there: %Rrc\n", uLine, rc);
    if (   pbVga
        && (   pbVga[0x3d4] != 0
            || pbVga[0x3d5] != 0
            || memcmp(&pbVga[0xa0010], s_abNothing, sizeof(s_abNothing))
            || memcmp(&pbVga[0xa0020], s_abNothing, sizeof(s_abNothing))))
        RTTestIFailed("line %u: the device which is not in the VM got what the guest wrote: %.2Rhxs, %.4Rhxs, %.4Rhxs\n",
                      uLine, &pbVga[0x3d4], &pbVga[0xa0010], &pbVga[0xa0020]);
    if (tstVfioKrnlGetViolationCount() != 0)
        RTTestIFailed("line %u: %u request(s) to the kernel which are out of bounds\n", uLine, tstVfioKrnlGetViolationCount());
    /* Nobody has asked what stands in for the device either. */
    if (tstVfioKrnlGetStrayAccessCount() != cStrayBefore)
        RTTestIFailed("line %u: %u access(es) to what stands in for the device\n", uLine,
                      tstVfioKrnlGetStrayAccessCount() - cStrayBefore);
}


/**
 * A graphics device in the slot of a VM which has its legacy VGA ranges: the
 * ranges are those of the VM for as long as it lives, and what is behind them
 * goes and comes with the device.  While the slot is empty the guest finds
 * nothing there and what it writes goes nowhere, whichever way the device
 * left; a device the kernel has no such ranges for is another kind of device;
 * and a VM which is started without the device has the ranges for it.
 */
static void tstSlotVga(void)
{
    RTTestISub("Hot-plug slot: a graphics device with its legacy VGA ranges");

    static TSTVFIODEVCFG s_Model; /* Too big for the stack. */
    static TSTVFIODEVCFG s_Other;
    tstModelInit(&s_Model, TST_VFIO_NODE, VBOX_PCI_CLASS_DISPLAY, VBOX_PCI_SUB_DISPLAY_VGA);
    tstModelSetBar(&s_Model, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    s_Model.acIrqs[VFIO_PCI_INTX_IRQ_INDEX] = 1;
    tstModelAddMsiCap(&s_Model, TST_MSI_CAP_OFF, 2 /*cVectorsLog2*/, true /*f64Bit*/, true /*fMaskable*/);
    tstModelAddExpCap(&s_Model, TST_EXP_CAP_OFF);
    /* The region is bigger than what the legacy ranges need, as in tstVga(). */
    s_Model.aRegions[VFIO_PCI_VGA_REGION_INDEX].cb     = _1M;
    s_Model.aRegions[VFIO_PCI_VGA_REGION_INDEX].fFlags = VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE;
    /* The same device as the kernel has it when it has no legacy VGA ranges to give for it. */
    s_Other = s_Model;
    s_Other.aRegions[VFIO_PCI_VGA_REGION_INDEX].cb     = 0;
    s_Other.aRegions[VFIO_PCI_VGA_REGION_INDEX].fFlags = 0;

    /*
     * The VM is started with the device.
     */
    PCIVFIOFUNLAYOUT Layout;
    RT_ZERO(Layout);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    g_fTstExposeVga = true;
    int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_fTstExposeVga = false;
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstDevQueryLayout(pDevInsDev, 0, &Layout), VINF_SUCCESS);
        RTTESTI_CHECK(Layout.fVga);
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
        tstSlotVgaCheckDevice(__LINE__, pDev, 0xa5);
        uint32_t const cFdsOccupied = tstVfioKrnlGetOpenFdCount();

        /* Out and in again: from under the guest in the first round, with the slot switched off in the second. */
        for (unsigned iRound = 0; iRound < 2; iRound++)
        {
            if (iRound > 0)
                tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("round %u\n", iRound));
            RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES), ("round %u\n", iRound));
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            tstSlotVgaCheckNothingThere(__LINE__, pDev);

            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsOccupied,
                              ("round %u: %u file descriptors open, were %u\n", iRound, tstVfioKrnlGetOpenFdCount(), cFdsOccupied));
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
            tstSlotVgaCheckDevice(__LINE__, pDev, (uint8_t)(0x5a + iRound * 2));
        }

        /* A device without legacy VGA ranges where this one was: refused, and nothing is behind the ranges. */
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Other), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_MISMATCH);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & (VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD)));
        tstSlotVgaCheckNothingThere(__LINE__, NULL);
        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Model), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        tstSlotVgaCheckDevice(__LINE__, pDev, 0x77);

        /* The device gets unplugged from the host and plugged in again. */
        tstVfioKrnlDevRemove(pDev);
        RTTESTI_CHECK(tstSlotWaitForRelease(pDev, RT_MS_10SEC));
        RTTESTI_CHECK(tstSlotWaitForEmpty(RT_MS_5SEC));
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
        tstSlotVgaCheckNothingThere(__LINE__, pDev);
        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Model), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        tstSlotVgaCheckDevice(__LINE__, pDev, 0x35);
        RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsOccupied,
                          ("%u file descriptors open, were %u\n", tstVfioKrnlGetOpenFdCount(), cFdsOccupied));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
    }
    tstFixtureTeardown();
    if (RT_FAILURE(rc) || !Layout.fVga)
        return;

    /*
     * A VM with what that one told in its configuration is started without the
     * device: the ranges are there, with nothing behind them until the device comes.
     */
    g_paTstLayouts      = &Layout;
    g_fTstDevicesAbsent = RT_BIT_32(0);
    g_fTstExposeVga     = true;
    rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_paTstLayouts      = NULL;
    g_fTstDevicesAbsent = 0;
    g_fTstExposeVga     = false;
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));
        tstSlotVgaCheckNothingThere(__LINE__, NULL);

        /* A device without legacy VGA ranges is not what this VM was built for. */
        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Other), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_MISMATCH);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));
        tstSlotVgaCheckNothingThere(__LINE__, NULL);

        /* The one it was built for. */
        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Model), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        tstSlotVgaCheckDevice(__LINE__, pDev, 0x3c);
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
    }
    tstFixtureTeardown();
}


/**
 * Checks whether the first BAR register of a function of the fake kernel has an
 * address, as the function itself has it.
 *
 * @returns true if it has one, false if not.
 * @param   pDev                The PCI function of the fake kernel.
 */
static bool tstDevHostHasBar0Address(PTSTVFIODEV pDev)
{
    uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
    return pbCfg
        && (   pbCfg[VBOX_PCI_BASE_ADDRESS_0 + 1]
            || pbCfg[VBOX_PCI_BASE_ADDRESS_0 + 2]
            || pbCfg[VBOX_PCI_BASE_ADDRESS_0 + 3]);
}


/**
 * Returns the command register of a function of the fake kernel, as the function
 * itself has it.
 *
 * @returns The command register, all ones on failure.
 * @param   pDev                The PCI function of the fake kernel.
 */
static uint16_t tstDevHostCommand(PTSTVFIODEV pDev)
{
    uint8_t const *pbCfg = (uint8_t const *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
    return pbCfg ? RT_MAKE_U16(pbCfg[VBOX_PCI_COMMAND], pbCfg[VBOX_PCI_COMMAND + 1]) : UINT16_MAX;
}


/**
 * Waits for a function of the fake kernel to neither decode its addresses nor
 * act as a bus master, going by its command register.
 *
 * @returns true if the function is like that, false if the time is up.
 * @param   pDev                The PCI function of the fake kernel.
 * @param   cMsTimeout          How long to wait at most.
 */
static bool tstDevWaitForHostQuiet(PTSTVFIODEV pDev, RTMSINTERVAL cMsTimeout)
{
    uint64_t const msStart = RTTimeMilliTS();
    while (tstDevHostCommand(pDev) & (VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER))
    {
        if (RTTimeMilliTS() - msStart >= cMsTimeout)
            return false;
        RTThreadSleep(1);
    }
    return true;
}


/**
 * Waits for the MSI interrupt of a function of the fake kernel to be ended: the
 * function has nobody to tell of its first vector any more.  Each look is an
 * interrupt of the function as long as it has somebody.
 *
 * @returns true if the interrupt is ended, false if the time is up.
 * @param   pDev                The PCI function of the fake kernel.
 * @param   cMsTimeout          How long to wait at most.
 */
static bool tstDevWaitForMsiEnded(PTSTVFIODEV pDev, RTMSINTERVAL cMsTimeout)
{
    uint64_t const msStart = RTTimeMilliTS();
    while (tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0) != VERR_NOT_FOUND)
    {
        if (RTTimeMilliTS() - msStart >= cMsTimeout)
            return false;
        RTThreadSleep(1);
    }
    return true;
}


/**
 * Puts the device into its slot like tstDevSlotAttach(), and tries again for a
 * while if the device which was in the slot is held on to still: the device
 * file is closed a moment before the device counts as let go of.
 *
 * @returns VBox status code.
 * @param   pDevIns             The device instance of the passthrough device.
 */
static int tstDevSlotAttachAfterHold(PPDMDEVINS pDevIns)
{
    uint64_t const msStart = RTTimeMilliTS();
    int            rc;
    while (   (rc = tstDevSlotAttach(pDevIns)) == VERR_RESOURCE_IN_USE
           && RTTimeMilliTS() - msStart < RT_MS_5SEC)
        RTThreadSleep(1);
    return rc;
}


/** What tstErrorHoldPowerOffHook() goes by: how many reads of the config space of a
 * function are left until the host asks for the function back, 0 for not asking. */
static uint32_t volatile g_cTstErrorHoldReadsLeft = 0;

/**
 * @callback_method_impl{FNTSTVFIOCFGREAD, Has the host ask for a function back
 *      which is held on to\, some looks of the device at the function after the
 *      test said so: the VM is being powered off by then.}
 */
static DECLCALLBACK(void) tstErrorHoldPowerOffHook(PTSTVFIODEV pDev, uint32_t offReg, size_t cb, void *pvUser)
{
    RT_NOREF(offReg, cb, pvUser);
    uint32_t const cLeft = ASMAtomicReadU32(&g_cTstErrorHoldReadsLeft);
    if (   cLeft
        && ASMAtomicCmpXchgU32(&g_cTstErrorHoldReadsLeft, cLeft - 1, cLeft)
        && cLeft == 1)
        tstVfioKrnlDevRequest(pDev);
}


/**
 * The host reports an error of a device which is not in a hot-plug capable slot
 * and resets the bus the device is on, which leaves the device without its
 * addresses and not answering for a while.  The guest loses the function at
 * once.  The device is held on to until it answers again, so what the host
 * puts back into it when it is let go of gets there: it has its addresses
 * afterwards.  A second error and a reset of the VM meanwhile change nothing
 * about that.  A device the host wants back is not held on to, and the times
 * which can be configured have their limits.
 */
static void tstErrorHold(void)
{
    RTTestISub("A device is held on to after an error the host reported");

    /* Variant 0: the device node; 1: the legacy interface; 2: the host wants the device back, which is no error. */
    for (unsigned iVariant = 0; iVariant < 3; iVariant++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_fTstLegacy         = iVariant == 1;
        g_cMsTstErrorHold    = iVariant == 2 ? 10 * RT_MS_1SEC : 300;
        g_cMsTstErrorHoldMax = 5 * RT_MS_1MIN;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_fTstLegacy         = false;
        g_cMsTstErrorHold    = 0;
        g_cMsTstErrorHoldMax = 0;
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("variant %u: pci-vfio: %Rrc - %s\n", iVariant, rc, tstPdmGetLastError()));
        if (RT_SUCCESS(rc))
        {
            uint32_t const cReqsBefore = tstPdmGetRequestCount();
            tstPdmPowerOn();
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
            tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
            RTTESTI_CHECK_MSG(tstDevHostHasBar0Address(pDev), ("variant %u\n", iVariant));

            if (iVariant == 2)
            {
                tstVfioKrnlDevRemove(pDev);
                RTTESTI_CHECK_MSG(tstWaitForRelease(pDev, cReqsBefore, RT_MS_5SEC),
                                  ("the device is held on to though the host wants it back\n"));
            }
            else
            {
                tstVfioKrnlDevHostReset(pDev);
                tstVfioKrnlDevSignalError(pDev);

                /* The guest loses the function. */
                uint64_t const msStart = RTTimeMilliTS();
                while (   tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2) != UINT32_C(0xffff)
                       && RTTimeMilliTS() - msStart < RT_MS_5SEC)
                    RTThreadSleep(1);
                RTTESTI_CHECK_MSG(tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_VENDOR_ID, 2) == UINT32_C(0xffff), ("variant %u\n", iVariant));

                /* Another error, and the VM is reset: neither is anything to the device. */
                uint32_t const cResetsBefore    = tstVfioKrnlDevGetResetCount(pDev);
                uint32_t const cBusResetsBefore = tstVfioKrnlDevGetBusResetCount(pDev);
                tstVfioKrnlDevSignalError(pDev);
                tstPdmReset();

                /* The time the device is held on to is up, but it doesn't answer: it is not let go of. */
                RTThreadSleep(700);
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 1,
                                  ("variant %u: the device is open %u time(s)\n", iVariant, tstVfioKrnlDevGetOpenCount(pDev)));
                RTTESTI_CHECK_MSG(!tstDevHostHasBar0Address(pDev), ("variant %u\n", iVariant));
                RTTESTI_CHECK_MSG(   tstVfioKrnlDevGetResetCount(pDev)    == cResetsBefore
                                  && tstVfioKrnlDevGetBusResetCount(pDev) == cBusResetsBefore,
                                  ("variant %u: the device was reset while it was held on to\n", iVariant));

                /* It answers again, is let go of, and has what the host puts back. */
                tstVfioKrnlDevSetSilent(pDev, false);
                RTTESTI_CHECK_MSG(tstWaitForRelease(pDev, cReqsBefore, RT_MS_10SEC),
                                  ("variant %u: the device has not let go of the function\n", iVariant));
                RTTESTI_CHECK_MSG(tstDevHostHasBar0Address(pDev), ("variant %u: the device is left without its addresses\n", iVariant));
                tstCheckFunctionIsGone(pDev, TST_PCI_DEVFN, TST_BAR0_ADDR, "held on to after an error");
            }
            RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                              ("variant %u: %u request(s) to the kernel which are out of bounds\n", iVariant, tstVfioKrnlGetViolationCount()));
        }
        tstFixtureTeardown();
    }

    /* The time is ten seconds at most, and the longest time is not below it and five minutes at most. */
    static const struct { uint32_t cMsHold, cMsHoldMax; bool fValid; } s_aTimes[] =
    {
        { 10 * RT_MS_1SEC,                    0, true  },
        { 10 * RT_MS_1SEC + 1,                0, false },
        {             300,                  299, false },
        {             300,                  300, true  },
        {             300,       5 * RT_MS_1MIN, true  },
        {             300,   5 * RT_MS_1MIN + 1, false },
    };
    for (unsigned i = 0; i < RT_ELEMENTS(s_aTimes); i++)
    {
        TSTVFIODEVCFG Model;
        tstModelInitDefault(&Model);
        PTSTVFIODEV pDev = NULL;
        g_cMsTstErrorHold    = s_aTimes[i].cMsHold;
        g_cMsTstErrorHoldMax = s_aTimes[i].cMsHoldMax;
        int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
        g_cMsTstErrorHold    = 0;
        g_cMsTstErrorHoldMax = 0;
        if (s_aTimes[i].fValid)
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("times %u: %Rrc - %s\n", i, rc, tstPdmGetLastError()));
        else
            RTTESTI_CHECK_MSG(rc == VERR_OUT_OF_RANGE, ("times %u: %Rrc\n", i, rc));
        tstFixtureTeardown();
    }
}


/**
 * The host reports an error of the device in the slot and resets the bus the
 * device is on, which leaves the device without its addresses and not
 * answering for a while.  The guest loses the device at once, but the device
 * is held on to until it answers again, so what the host puts back into it
 * when it is let go of gets there: it has its addresses afterwards and goes
 * into the slot again.  Let go of at once, it is left without them.
 *
 * The fake kernel resets the bus before it tells of the error and has nobody
 * wait for the reset to be over; the real one tells first and has whoever asks
 * the device for something wait in most cases.
 */
static void tstSlotErrorHold(void)
{
    RTTestISub("Hot-plug slot: a device is held on to after an error the host reported");

    static TSTVFIODEVCFG s_Model; /* Too big for the stack. */
    tstModelInitDefault(&s_Model);
    tstModelSetBar(&s_Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
    tstModelSetBar(&s_Model, 2, _1M, PCI_ADDRESS_SPACE_MEM | PCI_ADDRESS_SPACE_BAR64 | PCI_ADDRESS_SPACE_MEM_PREFETCH);

    /*
     * The host resets the bus.  Variant 0: the device is held on to; 1: it is let
     * go of at once, as it is configured; 2: like 0 with the legacy interface.
     */
    for (unsigned iVariant = 0; iVariant < 3; iVariant++)
    {
        bool const  fHold       = iVariant != 1;
        PTSTVFIODEV pDev        = NULL;
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        g_fTstLegacy         = iVariant == 2;
        g_cMsTstErrorHold    = fHold ? 200 : 0;
        g_cMsTstErrorHoldMax = fHold ? 5 * RT_MS_1MIN : 0;
        int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        g_fTstLegacy         = false;
        g_cMsTstErrorHold    = 0;
        g_cMsTstErrorHoldMax = 0;
        if (RT_SUCCESS(rc))
        {
            tstSlotGuestEnableDevice();
            RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(pDev), ("variant %u\n", iVariant));
            tstSlotCheckMsi(__LINE__, pDev);
            RTTESTI_CHECK_MSG(tstDevHostHasBar0Address(pDev), ("variant %u\n", iVariant));
            uint32_t const cFdsOccupied = tstVfioKrnlGetOpenFdCount();

            for (unsigned iRound = 0; iRound < 2; iRound++)
            {
                tstVfioKrnlDevHostReset(pDev);
                tstVfioKrnlDevSignalError(pDev);

                /* The guest loses the device at once. */
                RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("variant %u, round %u\n", iVariant, iRound));
                RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == UINT32_C(0xffff),
                                  ("variant %u, round %u\n", iVariant, iRound));
                if (fHold)
                {
                    /* The device is still open, its interrupts are ended, and no device is put into the
                       slot.  It can't be let go of meanwhile, as it doesn't answer. */
                    RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 1,
                                      ("variant %u, round %u: the device is open %u time(s)\n", iVariant, iRound,
                                       tstVfioKrnlDevGetOpenCount(pDev)));
                    RTTESTI_CHECK_MSG(tstDevWaitForMsiEnded(pDev, RT_MS_5SEC),
                                      ("variant %u, round %u: the interrupt of the device is set up still\n", iVariant, iRound));
                    RTTESTI_CHECK_MSG(tstVfioKrnlGetInheritableFdCount() == 0,
                                      ("variant %u, round %u: %u file descriptor(s) a child process would get\n", iVariant, iRound,
                                       tstVfioKrnlGetInheritableFdCount()));

                    /* What the guest had on its way to the device when it lost the device gets the
                       interrupt set up again: nothing of that gets to the guest, and it is ended again. */
                    uint32_t const cMsisBefore = tstPdmMsiGetCount();
                    RTTESTI_CHECK_RC(tstVfioKrnlDevIrqReinstate(pDev, VFIO_PCI_MSI_IRQ_INDEX), VINF_SUCCESS);
                    RTTESTI_CHECK_MSG(tstDevWaitForMsiEnded(pDev, RT_MS_5SEC),
                                      ("variant %u, round %u: the interrupt of the device stays set up\n", iVariant, iRound));
                    RTThreadSleep(100);
                    RTTESTI_CHECK_MSG(tstPdmMsiGetCount() == cMsisBefore,
                                      ("variant %u, round %u: %u interrupt(s) of the device got to the guest\n", iVariant, iRound,
                                       tstPdmMsiGetCount() - cMsisBefore));
                    int const rcHeld = tstDevSlotAttach(pDevInsDev);
                    RTTESTI_CHECK_MSG(rcHeld == VERR_RESOURCE_IN_USE, ("variant %u, round %u: %Rrc\n", iVariant, iRound, rcHeld));
                    RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES),
                                      ("variant %u, round %u\n", iVariant, iRound));

                    /* Another error is nothing to a device which is held on to.  The time it is held on
                       to is up then, but it doesn't answer: what the host puts back would be lost on
                       it, so it is not let go of. */
                    tstVfioKrnlDevSignalError(pDev);
                    RTThreadSleep(700);
                    RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 1,
                                      ("variant %u, round %u: the device is open %u time(s)\n", iVariant, iRound,
                                       tstVfioKrnlDevGetOpenCount(pDev)));
                    RTTESTI_CHECK_MSG(!tstDevHostHasBar0Address(pDev), ("variant %u, round %u\n", iVariant, iRound));

                    /* It answers again and is let go of. */
                    tstVfioKrnlDevSetSilent(pDev, false);
                    RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_10SEC), ("variant %u, round %u\n", iVariant, iRound));
                    RTTESTI_CHECK_MSG(tstDevHostHasBar0Address(pDev),
                                      ("variant %u, round %u: the device is left without its addresses\n", iVariant, iRound));
                }
                else
                {
                    /* Let go of while it doesn't answer: nothing is put back. */
                    RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_10SEC), ("variant %u, round %u\n", iVariant, iRound));
                    tstVfioKrnlDevSetSilent(pDev, false);
                    RTTESTI_CHECK_MSG(!tstDevHostHasBar0Address(pDev), ("variant %u, round %u\n", iVariant, iRound));
                }
                tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);

                int const rcAttach = tstDevSlotAttachAfterHold(pDevInsDev);
                if (!fHold)
                {
                    RTTESTI_CHECK_MSG(rcAttach == VERR_IO_NOT_READY, ("variant %u: %Rrc\n", iVariant, rcAttach));
                    RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("variant %u\n", iVariant));
                    break;
                }
                RTTESTI_CHECK_MSG(rcAttach == VINF_SUCCESS, ("variant %u, round %u: %Rrc\n", iVariant, iRound, rcAttach));
                tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
                tstSlotCheckMsi(__LINE__, pDev);
                RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsOccupied,
                                  ("variant %u, round %u: %u file descriptors open, were %u\n", iVariant, iRound,
                                   tstVfioKrnlGetOpenFdCount(), cFdsOccupied));
            }
            RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                              ("variant %u: %u request(s) to the kernel which are out of bounds\n", iVariant, tstVfioKrnlGetViolationCount()));
        }
        tstFixtureTeardown();
    }

    /*
     * What ends the time a device is held on to, and what a device is not held on
     * to for.  Variant 0: the host resets nothing and the device answers, it is let
     * go of when its time is up and not before, also the second time; 1: it is
     * kept off the bus while it is held on to, and the host gets it without the
     * time being up when it wants it back; 2: the VM is powered off, which waits
     * for the time to be up; 3: the same with a device which doesn't answer, which
     * is waited for no longer than that; 4: nothing is configured, and the device
     * is held on to for two seconds; 5: a device which doesn't answer is let go of
     * when the longest time is up, and is left without its addresses; 6: a device
     * which is taken out of the slot on request is let go of at once; 7: so is
     * one the host wants back; 8: the host gets a device it wants back while the
     * VM is being powered off; 9: a device which was unplugged is let go of at
     * once.
     */
    uint16_t const fCmdActive = VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER;
    for (unsigned iVariant = 0; iVariant < 10; iVariant++)
    {
        PTSTVFIODEV pDev        = NULL;
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        switch (iVariant)
        {
            case 0:  g_cMsTstErrorHold = 300; break;
            case 2:
            case 3:  g_cMsTstErrorHold = 500; break;
            case 4:  g_cMsTstErrorHold = UINT32_MAX; break;
            case 5:  g_cMsTstErrorHold = 200; g_cMsTstErrorHoldMax = 800; break;
            default: g_cMsTstErrorHold = 10 * RT_MS_1SEC; break;
        }
        g_cMsTstGuestRelease = RT_MS_1MIN;
        int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        g_cMsTstErrorHold    = 0;
        g_cMsTstErrorHoldMax = 0;
        g_cMsTstGuestRelease = 0;
        bool fTornDown = false;
        if (RT_SUCCESS(rc))
        {
            tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
            tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_BASE_ADDRESS_1, TST_IOBAR_PORT, 4);
            tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, VBOX_PCI_COMMAND, fCmdActive, 2);
            RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(pDev), ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG((tstDevHostCommand(pDev) & fCmdActive) == fCmdActive,
                              ("variant %u: command %#x\n", iVariant, tstDevHostCommand(pDev)));

            uint64_t const msStart = RTTimeMilliTS();
            if (iVariant == 6)
            {
                RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("the device is held on to after it was taken out on request\n"));
            }
            else if (iVariant == 7)
            {
                tstVfioKrnlDevRequest(pDev);
                RTTESTI_CHECK_MSG(tstSlotGuestLetGoWhenAsked(RT_MS_5SEC), ("the guest was not asked\n"));
                RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_5SEC), ("the device is held on to though the host wants it back\n"));
            }
            else if (iVariant == 9)
            {
                tstVfioKrnlDevRemove(pDev);
                RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_5SEC), ("the device is held on to though it was unplugged\n"));
            }
            else
            {
                if (iVariant == 3 || iVariant == 5)
                    tstVfioKrnlDevHostReset(pDev);
                tstVfioKrnlDevSignalError(pDev);
            }
            RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("variant %u\n", iVariant));

            if (iVariant == 2 || iVariant == 3 || iVariant == 8)
            {
                if (iVariant == 8)
                {
                    /* The host asks after the device has looked at the function a few more times. */
                    tstVfioKrnlSetCfgReadHook(tstErrorHoldPowerOffHook, NULL);
                    ASMAtomicWriteU32(&g_cTstErrorHoldReadsLeft, 6);
                }
                tstFixtureTeardown();
                fTornDown = true;
                ASMAtomicWriteU32(&g_cTstErrorHoldReadsLeft, 0);
                uint64_t const cMsHeld = RTTimeMilliTS() - msStart;
                if (iVariant == 8)
                    RTTESTI_CHECK_MSG(cMsHeld < 8 * RT_MS_1SEC, ("the host was kept waiting, powering off took %RU64 ms\n", cMsHeld));
                else
                {
                    RTTESTI_CHECK_MSG(cMsHeld >= 500, ("variant %u: the device was held on to for %RU64 ms only\n", iVariant, cMsHeld));
                    RTTESTI_CHECK_MSG(cMsHeld < 12 * RT_MS_1SEC, ("variant %u: powering off took %RU64 ms\n", iVariant, cMsHeld));
                }
            }
            else
            {
                if (iVariant == 1)
                {
                    /* Held on to for ten seconds, and told to keep off the bus long before these are up. */
                    RTTESTI_CHECK_MSG(tstDevWaitForHostQuiet(pDev, RT_MS_5SEC), ("command %#x\n", tstDevHostCommand(pDev)));

                    /* A write of the guest to the command register which was on its way when the guest
                       lost the device switches the device on again, and it is told once more. */
                    uint8_t *pbCfg = (uint8_t *)tstVfioKrnlDevGetRegionPtr(pDev, VFIO_PCI_CONFIG_REGION_INDEX);
                    RTTESTI_CHECK(pbCfg != NULL);
                    if (pbCfg)
                        pbCfg[VBOX_PCI_COMMAND] |= (uint8_t)fCmdActive;
                    RTTESTI_CHECK_MSG(tstDevWaitForHostQuiet(pDev, RT_MS_5SEC), ("command %#x\n", tstDevHostCommand(pDev)));
                    RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 1,
                                      ("the device is open %u time(s)\n", tstVfioKrnlDevGetOpenCount(pDev)));
                    tstVfioKrnlDevRequest(pDev);
                }
                RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, iVariant == 1 ? RT_MS_5SEC : RT_MS_10SEC), ("variant %u\n", iVariant));
                uint64_t const cMsHeld = RTTimeMilliTS() - msStart;
                if (iVariant == 0)
                {
                    RTTESTI_CHECK_MSG(cMsHeld >= 300, ("the device was held on to for %RU64 ms only\n", cMsHeld));
                    RTTESTI_CHECK_MSG(!(tstDevHostCommand(pDev) & fCmdActive),
                                      ("the device was not told to keep off the bus: command %#x\n", tstDevHostCommand(pDev)));
                }
                else if (iVariant == 4)
                    RTTESTI_CHECK_MSG(cMsHeld >= 2 * RT_MS_1SEC, ("the device was held on to for %RU64 ms only\n", cMsHeld));
                else if (iVariant == 5)
                    RTTESTI_CHECK_MSG(cMsHeld >= 800, ("the device was held on to for %RU64 ms only\n", cMsHeld));

                /* It goes into the slot again, unless it was let go of while it didn't answer or is gone. */
                tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
                if (iVariant == 5)
                {
                    tstVfioKrnlDevSetSilent(pDev, false);
                    RTTESTI_CHECK_MSG(!tstDevHostHasBar0Address(pDev), ("variant %u\n", iVariant));
                    RTTESTI_CHECK_RC(tstDevSlotAttachAfterHold(pDevInsDev), VERR_IO_NOT_READY);
                }
                else if (iVariant != 9)
                {
                    RTTESTI_CHECK_MSG(tstDevHostHasBar0Address(pDev), ("variant %u\n", iVariant));
                    int const rcAttach = iVariant >= 6 ? tstDevSlotAttach(pDevInsDev) : tstDevSlotAttachAfterHold(pDevInsDev);
                    RTTESTI_CHECK_MSG(rcAttach == VINF_SUCCESS, ("variant %u: %Rrc\n", iVariant, rcAttach));
                    tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
                }

                /* The time begins anew for the next error. */
                if (iVariant == 0)
                {
                    uint64_t const msStart2 = RTTimeMilliTS();
                    tstVfioKrnlDevSignalError(pDev);
                    RTTESTI_CHECK(tstSlotWaitForEmpty(RT_MS_5SEC));
                    RTTESTI_CHECK(tstSlotWaitForRelease(pDev, RT_MS_10SEC));
                    RTTESTI_CHECK_MSG(RTTimeMilliTS() - msStart2 >= 300,
                                      ("the device was held on to for %RU64 ms only the second time\n", RTTimeMilliTS() - msStart2));
                }
                RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                                  ("variant %u: %u request(s) to the kernel which are out of bounds\n", iVariant, tstVfioKrnlGetViolationCount()));
            }
        }
        if (!fTornDown)
            tstFixtureTeardown();
    }

    /*
     * A device of two functions: both are held on to, each until it answers, and
     * no device goes into the slot while one of them is.
     */
    static TSTVFIODEVCFG s_aModels[2];
    tstModelInit(&s_aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
    tstModelInit(&s_aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
    tstModelSetU16(&s_aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
    for (uint32_t i = 0; i < RT_ELEMENTS(s_aModels); i++)
    {
        tstModelSetBar(&s_aModels[i], 0, _64K, PCI_ADDRESS_SPACE_MEM);
        tstModelAddExpCap(&s_aModels[i], TST_EXP_CAP_OFF);
    }
    PTSTVFIODEV apDevs[2]   = { NULL, NULL };
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    g_cMsTstErrorHold    = 200;
    g_cMsTstErrorHoldMax = 5 * RT_MS_1MIN;
    int rc = tstSlotFixtureSetup(s_aModels, RT_ELEMENTS(s_aModels), apDevs, &pDevInsPort, &pDevInsDev);
    g_cMsTstErrorHold    = 0;
    g_cMsTstErrorHoldMax = 0;
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        tstVfioKrnlDevHostReset(apDevs[0]);
        tstVfioKrnlDevHostReset(apDevs[1]);
        tstVfioKrnlDevSignalError(apDevs[1]);
        RTTESTI_CHECK(tstSlotWaitForEmpty(RT_MS_5SEC));
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(apDevs[0]) == 1 && tstVfioKrnlDevGetOpenCount(apDevs[1]) == 1,
                          ("function 0 is open %u time(s), function 1 %u time(s)\n",
                           tstVfioKrnlDevGetOpenCount(apDevs[0]), tstVfioKrnlDevGetOpenCount(apDevs[1])));

        /* The first function answers again and is let go of, the second is held on to still. */
        RTThreadSleep(500);
        tstVfioKrnlDevSetSilent(apDevs[0], false);
        RTTESTI_CHECK(tstSlotWaitForRelease(apDevs[0], RT_MS_10SEC));
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(apDevs[1]) == 1,
                          ("function 1 is open %u time(s)\n", tstVfioKrnlDevGetOpenCount(apDevs[1])));
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_RESOURCE_IN_USE);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(apDevs[0]) == 0);

        /* The second one answers too. */
        tstVfioKrnlDevSetSilent(apDevs[1], false);
        RTTESTI_CHECK(tstSlotWaitForRelease(apDevs[1], RT_MS_10SEC));
        RTTESTI_CHECK(tstDevHostHasBar0Address(apDevs[0]));
        RTTESTI_CHECK(tstDevHostHasBar0Address(apDevs[1]));
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
        RTTESTI_CHECK_RC(tstDevSlotAttachAfterHold(pDevInsDev), VINF_SUCCESS);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, apDevs[0]);
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 1, VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID + 1);

        /* Once more, and the host wants the device back while both functions are held on to:
           it gets both, by asking for one. */
        tstVfioKrnlDevHostReset(apDevs[0]);
        tstVfioKrnlDevHostReset(apDevs[1]);
        tstVfioKrnlDevSignalError(apDevs[0]);
        RTTESTI_CHECK(tstSlotWaitForEmpty(RT_MS_5SEC));
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(apDevs[0]) == 1 && tstVfioKrnlDevGetOpenCount(apDevs[1]) == 1,
                          ("function 0 is open %u time(s), function 1 %u time(s)\n",
                           tstVfioKrnlDevGetOpenCount(apDevs[0]), tstVfioKrnlDevGetOpenCount(apDevs[1])));
        tstVfioKrnlDevRequest(apDevs[1]);
        RTTESTI_CHECK(tstSlotWaitForRelease(apDevs[1], RT_MS_5SEC));
        RTTESTI_CHECK(tstSlotWaitForRelease(apDevs[0], RT_MS_5SEC));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
    }
    tstFixtureTeardown();
}


/**
 * The device which is to go into the slot has lost its addresses on the host,
 * see tstLostAddresses(): it is refused and nothing of it is kept, as often as
 * it is tried, and it is taken once the host has set it up again.  This is
 * what a device can be like after an error of it, when the host has reset the
 * bus the device is on.
 */
static void tstSlotLostAddresses(void)
{
    RTTestISub("Hot-plug slot: a device which has lost its addresses on the host");

    static TSTVFIODEVCFG s_Model; /* Too big for the stack. */
    static TSTVFIODEVCFG s_Lost;
    tstModelInitDefault(&s_Model);
    tstModelSetBar(&s_Model, 1, TST_IOBAR_SIZE, PCI_ADDRESS_SPACE_IO);
    tstModelSetBar(&s_Model, 2, _1M, PCI_ADDRESS_SPACE_MEM | PCI_ADDRESS_SPACE_BAR64 | PCI_ADDRESS_SPACE_MEM_PREFETCH);
    s_Lost = s_Model;
    tstModelLoseAddresses(&s_Lost);

    /*
     * The VM is started with the device.
     */
    PCIVFIOFUNLAYOUT Layout;
    RT_ZERO(Layout);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstDevQueryLayout(pDevInsDev, 0, &Layout), VINF_SUCCESS);
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
        uint32_t const cFdsOccupied = tstVfioKrnlGetOpenFdCount();

        /* In the first round the device is taken out on request, in the second the host reports
           an error of it, which empties the slot.  Then the bus is reset with nobody having the device. */
        for (unsigned iRound = 0; iRound < 2; iRound++)
        {
            if (iRound == 0)
                RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
            else
            {
                tstVfioKrnlDevSignalError(pDev);
                RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_10SEC), ("round %u\n", iRound));
                RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("round %u\n", iRound));
            }
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("round %u\n", iRound));
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            uint32_t const cFdsEmpty = tstVfioKrnlGetOpenFdCount();
            RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Lost), VINF_SUCCESS);

            for (unsigned iTry = 0; iTry < 2; iTry++)
            {
                int const rcAttach = tstDevSlotAttach(pDevInsDev);
                RTTESTI_CHECK_MSG(rcAttach == VERR_IO_NOT_READY, ("round %u, try %u: %Rrc\n", iRound, iTry, rcAttach));
                RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("round %u, try %u\n", iRound, iTry));
                RTTESTI_CHECK_MSG(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & (VBOX_PCI_EXP_SLTSTA_PRES | VBOX_PCI_EXP_SLTSTA_PRSD)),
                                  ("round %u, try %u\n", iRound, iTry));
                RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsEmpty,
                                  ("round %u, try %u: %u file descriptors open, were %u\n", iRound, iTry,
                                   tstVfioKrnlGetOpenFdCount(), cFdsEmpty));
                RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == UINT32_C(0xffff),
                                  ("round %u, try %u\n", iRound, iTry));
            }

            /* The host has set the device up again. */
            RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Model), VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
            tstSlotCheckMsi(__LINE__, pDev);
            RTTESTI_CHECK_MSG(tstVfioKrnlGetOpenFdCount() == cFdsOccupied,
                              ("round %u: %u file descriptors open, were %u\n", iRound, tstVfioKrnlGetOpenFdCount(), cFdsOccupied));
        }
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
    }
    tstFixtureTeardown();

    /*
     * A VM which is started without the device, and the device is like that
     * when it is to go in for the first time.
     */
    if (RT_SUCCESS(rc) && Layout.cbPciCfg)
    {
        g_paTstLayouts      = &Layout;
        g_fTstDevicesAbsent = RT_BIT_32(0);
        rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        g_paTstLayouts      = NULL;
        g_fTstDevicesAbsent = 0;
        if (RT_SUCCESS(rc))
        {
            RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
            RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Lost), VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_IO_NOT_READY);
            RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
            RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));

            RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(pDev, &s_Model), VINF_SUCCESS);
            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
            RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                              ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
        }
        tstFixtureTeardown();
    }

    /*
     * A device of two functions the second of which has lost its addresses:
     * neither is put in.  A virtual function has none at any time, and both are.
     */
    static TSTVFIODEVCFG s_aModels[2];
    static TSTVFIODEVCFG s_Lost1;
    tstModelInit(&s_aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
    tstModelInit(&s_aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
    tstModelSetU16(&s_aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
    for (uint32_t i = 0; i < RT_ELEMENTS(s_aModels); i++)
    {
        tstModelSetBar(&s_aModels[i], 0, _64K, PCI_ADDRESS_SPACE_MEM);
        tstModelAddExpCap(&s_aModels[i], TST_EXP_CAP_OFF);
    }
    s_Lost1 = s_aModels[1];
    tstModelLoseAddresses(&s_Lost1);
    PTSTVFIODEV apDevs[2] = { NULL, NULL };
    rc = tstSlotFixtureSetup(s_aModels, RT_ELEMENTS(s_aModels), apDevs, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(apDevs[0]) == 0 && tstVfioKrnlDevGetOpenCount(apDevs[1]) == 0);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);

        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(apDevs[1], &s_Lost1), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_IO_NOT_READY);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(apDevs[0]) == 0 && tstVfioKrnlDevGetOpenCount(apDevs[1]) == 0);
        RTTESTI_CHECK(!(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES));

        s_Lost1.fVirtFn = true;
        RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(apDevs[1], &s_Lost1), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(apDevs[1]) == 1);
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, apDevs[0]);
        RTTESTI_CHECK(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 1, VBOX_PCI_DEVICE_ID, 2) == TST_DEVICE_ID + 1);
        RTTESTI_CHECK_MSG(tstVfioKrnlGetViolationCount() == 0,
                          ("%u request(s) to the kernel which are out of bounds\n", tstVfioKrnlGetViolationCount()));
    }
    tstFixtureTeardown();
}


/*
 *
 * Saved states with the hot-plug capable slot being empty.
 *
 */

/** @name Where things are in the saved state units, counted in items.
 * @{ */
/** pci-vfio: the number of the first function. */
#define TSTSTATE_VFIO_FUN           0
/** pci-vfio: the size of the config space of the first function. */
#define TSTSTATE_VFIO_CFG_SIZE      1
/** pci-vfio: the size of BAR0 of the first function. */
#define TSTSTATE_VFIO_BAR0_SIZE     2
/** pci-vfio: whether the first function has MSI-X. */
#define TSTSTATE_VFIO_MSIX          34
/** pci-vfio: the number of MSI vectors of the first function. */
#define TSTSTATE_VFIO_MSI_VECTORS   37
/** pci-vfio: what ends the unit if there is one function. */
#define TSTSTATE_VFIO_END           41
/** ich9pcibridge: the config space of the first device. */
#define TSTSTATE_BUS_CONFIG         2
/** ich9pcibridge: the offset of the MSI capability the PCI bus takes care of for the first device. */
#define TSTSTATE_BUS_MSI_CAP_OFF    5
/** @} */

/** What somebody has found who tried to put the device into the slot while a
 * state was being saved or loaded, see tstSlotStateHook(). */
static struct
{
    /** The device instance of the passthrough device. */
    PPDMDEVINS          pDevInsDev;
    /** Function 0 of the device of the fake kernel. */
    PTSTVFIODEV         pDev;
    /** How often this was tried. */
    uint32_t            cCalls;
    /** How often the device was open at that time. */
    uint32_t            cOpen;
    /** How it went. */
    int                 rcAttach;
} g_TstSlotStateHook;


/**
 * @callback_method_impl{FNTSTPDMSTATEHOOK,
 *      Somebody tries to put the device into the slot while a state is being saved or loaded.}
 */
static DECLCALLBACK(void) tstSlotStateHook(void *pvUser)
{
    RT_NOREF(pvUser);
    g_TstSlotStateHook.cCalls++;
    g_TstSlotStateHook.cOpen    = tstVfioKrnlDevGetOpenCount(g_TstSlotStateHook.pDev);
    g_TstSlotStateHook.rcAttach = tstDevSlotAttach(g_TstSlotStateHook.pDevInsDev);
}


/**
 * Gets ready for somebody trying to put the device into the slot while a state
 * is being saved or loaded.
 *
 * @param   pDevInsDev          The device instance of the passthrough device.
 * @param   pDev                Function 0 of the device of the fake kernel.
 */
static void tstSlotStateHookArm(PPDMDEVINS pDevInsDev, PTSTVFIODEV pDev)
{
    g_TstSlotStateHook.pDevInsDev = pDevInsDev;
    g_TstSlotStateHook.pDev       = pDev;
    g_TstSlotStateHook.cCalls     = 0;
    g_TstSlotStateHook.cOpen      = UINT32_MAX;
    g_TstSlotStateHook.rcAttach   = VERR_IPE_UNINITIALIZED_STATUS;
    tstPdmSetStateHook(tstSlotStateHook, NULL);
}


/**
 * Checks that somebody tried to put the device into the slot while a state was
 * being saved or loaded, that this was refused, and that the device was not in
 * use at that time.
 *
 * @param   uLine               The line of the caller.
 */
static void tstSlotStateHookCheck(unsigned uLine)
{
    tstPdmSetStateHook(NULL, NULL);
    if (   g_TstSlotStateHook.cCalls != 1
        || g_TstSlotStateHook.cOpen != 0
        || g_TstSlotStateHook.rcAttach != VERR_VM_INVALID_VM_STATE)
        RTTestIFailed("line %u: putting the device in meanwhile: tried %u time(s), device open %u time(s), %Rrc\n",
                      uLine, g_TstSlotStateHook.cCalls, g_TstSlotStateHook.cOpen, g_TstSlotStateHook.rcAttach);
}


/** What tstSlotStateLetGoHook() and the thread it starts have found. */
static struct
{
    /** The thread which asks whether the state can be saved, NIL_RTTHREAD if it was not started. */
    RTTHREAD            hThread;
    /** Whether the thread has its answer. */
    bool volatile       fAnswered;
    /** Whether the thread had its answer while the device was being let go of. */
    bool                fAnsweredMeanwhile;
    /** The answer. */
    int                 rc;
} g_TstSlotStateLetGo;


/**
 * @callback_method_impl{FNRTTHREAD, Asks whether the state of the VM can be saved.}
 */
static DECLCALLBACK(int) tstSlotStateAskThread(RTTHREAD hThreadSelf, void *pvUser)
{
    RT_NOREF(hThreadSelf, pvUser);
    g_TstSlotStateLetGo.rc = tstPdmSaveStatePrep(false /*fLive*/);
    ASMAtomicWriteBool(&g_TstSlotStateLetGo.fAnswered, true);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNTSTVFIOMMAPHOOK,
 *      The device is being let go of\, its memory is still mapped: somebody else asks
 *      whether the state of the VM can be saved\, and gets time for getting an answer.}
 */
static DECLCALLBACK(void) tstSlotStateLetGoHook(void *pvUser)
{
    RT_NOREF(pvUser);
    if (g_TstSlotStateLetGo.hThread == NIL_RTTHREAD)
    {
        int rc = RTThreadCreate(&g_TstSlotStateLetGo.hThread, tstSlotStateAskThread, NULL, 0 /*cbStack*/,
                                RTTHREADTYPE_DEFAULT, RTTHREADFLAGS_WAITABLE, "tstAsk");
        if (RT_SUCCESS(rc))
        {
            RTThreadSleep(300);
            g_TstSlotStateLetGo.fAnsweredMeanwhile = ASMAtomicReadBool(&g_TstSlotStateLetGo.fAnswered);
        }
        else
            g_TstSlotStateLetGo.hThread = NIL_RTTHREAD;
    }
}


/**
 * Sets up a VM with a passthrough device for the hot-plug capable slot of a root
 * port which is constructed and not powered on, which is how a VM is when a
 * saved state gets loaded into it.
 *
 * tstFixtureTeardown() has to be called regardless of the result.
 *
 * @returns VBox status code, failures are reported.
 * @param   paModels            The PCI functions of the device, the first one becomes function 0.
 * @param   cModels             Number of PCI functions.
 * @param   paLayouts           The layouts for the configuration of the functions, which makes the
 *                              VM start without the device.  NULL for a VM which starts with it.
 * @param   papDevs             Where to return the fake kernel handles of the functions.
 * @param   ppDevInsPort        Where to return the device instance of the root port.
 * @param   ppDevInsDev         Where to return the device instance of the passthrough device.
 */
static int tstSlotStateFixtureSetup(PCTSTVFIODEVCFG paModels, uint32_t cModels, PCPCIVFIOFUNLAYOUT paLayouts,
                                    PTSTVFIODEV *papDevs, PPDMDEVINS *ppDevInsPort, PPDMDEVINS *ppDevInsDev)
{
    g_paTstLayouts      = paLayouts;
    g_fTstDevicesAbsent = paLayouts ? RT_BIT_32(cModels) - 1 : 0;
    int rc = tstPortFixtureSetupEx("RootCmplxRootPort", true /*fHotPlug*/, paModels, cModels, papDevs, ppDevInsPort, ppDevInsDev);
    g_paTstLayouts      = NULL;
    g_fTstDevicesAbsent = 0;
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        rc = tstPdmInitComplete();
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    }
    return rc;
}


/**
 * Has a VM with an empty slot save its state: one which was started without the
 * device, or one which was started with it and had it taken away from under the
 * guest just before.  The guest has set the root port up for native hot-plug.
 *
 * @returns VBox status code, failures are reported.
 * @param   paModels            The PCI functions of the device, the first one becomes function 0.
 * @param   cModels             Number of PCI functions.
 * @param   paLayouts           The layouts for a VM which starts without the device, NULL for
 *                              one which starts with it.
 * @param   fLive               Whether the state is saved by a live save.
 * @param   ppvState            Where to return the saved state, to be freed with tstPdmFreeState().
 * @param   pcbState            Where to return its size.
 */
static int tstSlotStateSave(PCTSTVFIODEVCFG paModels, uint32_t cModels, PCPCIVFIOFUNLAYOUT paLayouts, bool fLive,
                            void **ppvState, size_t *pcbState)
{
    *ppvState = NULL;
    *pcbState = 0;
    PTSTVFIODEV apDevs[2]   = { NULL, NULL };
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    AssertReturn(cModels <= RT_ELEMENTS(apDevs), VERR_INVALID_PARAMETER);

    g_paTstLayouts      = paLayouts;
    g_fTstDevicesAbsent = paLayouts ? RT_BIT_32(cModels) - 1 : 0;
    int rc = tstSlotFixtureSetup(paModels, cModels, apDevs, &pDevInsPort, &pDevInsDev);
    g_paTstLayouts      = NULL;
    g_fTstDevicesAbsent = 0;
    if (RT_SUCCESS(rc))
    {
        if (!paLayouts)
        {
            /* What is left for an EMT to do about the device stays undone until the state is saved. */
            tstSlotGuestEnableDevice();
            RTTESTI_CHECK(tstSlotGuestReachesDevice(apDevs[0]));
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        }

        tstSlotStateHookArm(pDevInsDev, apDevs[0]);
        rc = tstPdmSaveState(fLive, ppvState, pcbState);
        RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("fLive=%RTbool: %Rrc - %s\n", fLive, rc, tstPdmGetLastError()));
        tstSlotStateHookCheck(__LINE__);
        RTTESTI_CHECK(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR));
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
    return rc;
}


/**
 * Loads a saved state into a new VM and checks what the guest finds: an empty
 * slot if the VM was started without the device, and a device which was just
 * plugged in if the VM was started with it.
 *
 * @param   uLine               The line of the caller.
 * @param   paModels            The PCI functions of the device, the first one becomes function 0.
 * @param   cModels             Number of PCI functions.
 * @param   paLayouts           The layouts for a VM which starts without the device, NULL for
 *                              one which starts with it.
 * @param   fMsi                Whether function 0 has MSI the way tstSlotCheckMsi() needs it.
 * @param   fEventSaved         Whether the state was saved with the guest not having dealt with
 *                              the slot having become empty.
 * @param   pvState             The saved state.
 * @param   cbState             Its size.
 */
static void tstSlotStateLoadAndCheck(unsigned uLine, PCTSTVFIODEVCFG paModels, uint32_t cModels, PCPCIVFIOFUNLAYOUT paLayouts,
                                     bool fMsi, bool fEventSaved, const void *pvState, size_t cbState)
{
    PTSTVFIODEV apDevs[2]   = { NULL, NULL };
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    AssertReturnVoid(cModels <= RT_ELEMENTS(apDevs));
    int rc = tstSlotStateFixtureSetup(paModels, cModels, paLayouts, apDevs, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        /* Something in the memory of the device, which loading the state is not to touch. */
        uint32_t * const pau32Bar0 = (uint32_t *)tstVfioKrnlDevGetRegionPtr(apDevs[0], VFIO_PCI_BAR0_REGION_INDEX);
        uint32_t const   cItems    = pau32Bar0
                                   ? (uint32_t)(paModels[0].aRegions[VFIO_PCI_BAR0_REGION_INDEX].cb / sizeof(uint32_t)) : 0;
        if (!pau32Bar0)
            RTTestIFailed("line %u: the device has no BAR0\n", uLine);
        for (uint32_t i = 0; i < cItems; i++)
            pau32Bar0[i] = UINT32_C(0xdead0000) + i;

        tstSlotStateHookArm(pDevInsDev, apDevs[0]);
        rc = tstPdmLoadState(pvState, cbState);
        if (RT_FAILURE(rc))
            RTTestIFailed("line %u: loading failed with %Rrc - %s\n", uLine, rc, tstPdmGetLastError());
        tstSlotStateHookCheck(uLine);

        uint32_t cItemsChanged = 0;
        for (uint32_t i = 0; i < cItems; i++)
            if (pau32Bar0[i] != UINT32_C(0xdead0000) + i)
                cItemsChanged++;
        if (cItemsChanged)
            RTTestIFailed("line %u: loading the state has changed %u item(s) in the memory of the device\n", uLine, cItemsChanged);

        if (RT_SUCCESS(rc))
        {
            tstPdmResume();
            if (paLayouts)
            {
                /* The slot is as empty as it was, with what the guest had left to deal with. */
                uint32_t const uSltSta = tstPortCfgRead(TSTPORT_SLTSTA, 2);
                if (   (uSltSta & VBOX_PCI_EXP_SLTSTA_PRES)
                    || RT_BOOL(uSltSta & VBOX_PCI_EXP_SLTSTA_PRSD) != fEventSaved)
                    RTTestIFailed("line %u: slot status %#RX32\n", uLine, uSltSta);
                if (   devpciR3HotPlugSlotIsLinkUp(pDevInsPort)
                    || tstPdmIsMmio2Mapped(TST_BAR0_ADDR)
                    || tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) != UINT32_C(0xffff)
                    || tstVfioKrnlDevGetOpenCount(apDevs[0]) != 0)
                    RTTestIFailed("line %u: the slot is not empty\n", uLine);
                if (tstPdmMsiGetCount() != 0)
                    RTTestIFailed("line %u: %u interrupt(s)\n", uLine, tstPdmMsiGetCount());

                /* The device gets plugged in and put into the slot. */
                for (uint32_t i = 0; i < cModels; i++)
                    tstVfioKrnlDevSetGone(apDevs[i], false);
                rc = tstDevSlotAttach(pDevInsDev);
                if (RT_FAILURE(rc))
                    RTTestIFailed("line %u: putting the device into the slot failed with %Rrc\n", uLine, rc);
            }
            else
            {
                /* The device was put back into the slot.  The guest gets an interrupt for it unless it
                   has the one for the slot having become empty left to deal with. */
                TSTPDMMSI Msi;
                RT_ZERO(Msi);
                if (   tstPdmMsiGetCount() != (fEventSaved ? 0U : 1U)
                    || (   !fEventSaved
                        && (   !tstPdmMsiGet(0, &Msi)
                            || Msi.uAddr != TSTPORT_MSI_ADDR
                            || Msi.uData != TSTPORT_MSI_DATA)))
                    RTTestIFailed("line %u: %u interrupt(s), address %#RX64, data %#RX32\n",
                                  uLine, tstPdmMsiGetCount(), Msi.uAddr, Msi.uData);
            }
            tstSlotCheckDeviceArrived(uLine, pDevInsPort, apDevs[0]);
            if (fMsi)
                tstSlotCheckMsi(uLine, apDevs[0]);
            if (cModels > 1)
            {
                uint32_t const idDevice = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 1, VBOX_PCI_DEVICE_ID, 2);
                if (   idDevice != TST_DEVICE_ID + 1
                    || tstVfioKrnlDevGetOpenCount(apDevs[1]) != 1)
                    RTTestIFailed("line %u: function 1 has device ID %#RX32 and is open %u time(s)\n",
                                  uLine, idDevice, tstVfioKrnlDevGetOpenCount(apDevs[1]));
            }
            if (tstVfioKrnlGetViolationCount() != 0)
                RTTestIFailed("line %u: %u request(s) to the kernel which are out of bounds\n", uLine, tstVfioKrnlGetViolationCount());
        }
    }
    tstFixtureTeardown();
}


/**
 * The state of a VM is saved while the hot-plug capable slot is empty, and
 * loaded into a VM again: each by a VM which was started with the device and by
 * one which was started without it, with different kinds of devices.
 */
static void tstSlotSavedState(void)
{
    RTTestISub("Hot-plug slot: saved state with the slot being empty");

    static TSTVFIODEVCFG s_aModels[2]; /* Too big for the stack. */
    for (unsigned iVariant = 0; iVariant < 4; iVariant++)
    {
        /* The device: a memory BAR with MSI, MSI-X with the table and the pending bits in a BAR
           of their own, two functions, and the first kind again with the legacy interface. */
        uint32_t cModels = 1;
        bool     fMsi    = true;
        if (iVariant == 1)
        {
            tstModelInitMsixDedicatedBar(&s_aModels[0], 8 /*cVectors*/);
            fMsi = false;
        }
        else
            tstModelInitDefault(&s_aModels[0]);
        if (iVariant == 2)
        {
            tstModelInit(&s_aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
            tstModelSetU16(&s_aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
            tstModelSetBar(&s_aModels[1], 0, _16K, PCI_ADDRESS_SPACE_MEM);
            tstModelAddExpCap(&s_aModels[1], TST_EXP_CAP_OFF);
            cModels = 2;
        }
        g_fTstLegacy = iVariant == 3;

        /* What a VM which is started with the device is built from. */
        PCIVFIOFUNLAYOUT aLayouts[2];
        RT_ZERO(aLayouts);
        PTSTVFIODEV apDevs[2]   = { NULL, NULL };
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        int rc = tstSlotFixtureSetup(s_aModels, cModels, apDevs, &pDevInsPort, &pDevInsDev);
        if (RT_SUCCESS(rc))
            for (uint32_t i = 0; i < cModels; i++)
                RTTESTI_CHECK_RC(rc = tstDevQueryLayout(pDevInsDev, i, &aLayouts[i]), VINF_SUCCESS);
        tstFixtureTeardown();

        /* Saved by a VM which was started with the device or without, loaded by one of each kind. */
        for (unsigned iSaver = 0; iSaver < 2 && RT_SUCCESS(rc); iSaver++)
        {
            void  *pvState = NULL;
            size_t cbState = 0;
            rc = tstSlotStateSave(s_aModels, cModels, iSaver == 1 ? &aLayouts[0] : NULL, RT_BOOL((iVariant + iSaver) & 1) /*fLive*/,
                                  &pvState, &cbState);
            if (RT_SUCCESS(rc))
            {
                RTTestIPrintf(RTTESTLVL_ALWAYS, "variant %u, saved by a VM started %s the device: %zu bytes\n",
                              iVariant, iSaver == 1 ? "without" : "with", cbState);
                tstSlotStateLoadAndCheck(__LINE__, s_aModels, cModels, NULL /*paLayouts*/, fMsi, iSaver == 0 /*fEventSaved*/,
                                         pvState, cbState);
                tstSlotStateLoadAndCheck(__LINE__, s_aModels, cModels, &aLayouts[0], fMsi, iSaver == 0 /*fEventSaved*/,
                                         pvState, cbState);
            }
            tstPdmFreeState(pvState);
        }
        g_fTstLegacy = false;
    }
}


/**
 * States which are not saved and states which are not loaded: no state is
 * saved while the device is in the slot, no device gets into the slot unless
 * the VM is running or suspended, and a state which doesn't go with the VM is
 * refused, as is one which makes no sense.
 */
static void tstSlotSavedStateRefused(void)
{
    RTTestISub("Hot-plug slot: saved states which are refused");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    void       *pvState     = NULL;
    size_t      cbState     = 0;

    /*
     * With the device in the slot nothing is saved, and the device is left alone.
     */
    int rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
        uint32_t const cResets = tstVfioKrnlDevGetResetCount(pDev);
        for (unsigned fLive = 0; fLive < 2; fLive++)
        {
            tstSlotStateHookArm(pDevInsDev, pDev);
            rc = tstPdmSaveState(RT_BOOL(fLive), &pvState, &cbState);
            tstPdmSetStateHook(NULL, NULL);
            RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED, ("fLive=%u: %Rrc\n", fLive, rc));
            RTTESTI_CHECK_MSG(!strcmp(tstPdmGetLastRuntimeErrorId(), "PciVfioNoSavedState"),
                              ("fLive=%u: runtime error '%s'\n", fLive, tstPdmGetLastRuntimeErrorId()));
            RTTESTI_CHECK_MSG(g_TstSlotStateHook.cCalls == 0, ("fLive=%u: saving got to the units\n", fLive));
            RTTESTI_CHECK_MSG(!pvState, ("fLive=%u\n", fLive));
            tstPdmFreeState(pvState);

            /* A VM which is saved the ordinary way was suspended for it. */
            if (!fLive)
                tstPdmResume();
            RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(pDev), ("fLive=%u\n", fLive));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 1, ("fLive=%u\n", fLive));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetResetCount(pDev) == cResets, ("fLive=%u\n", fLive));
        }

        /*
         * With the device taken out the state gets saved.  The VM is suspended then,
         * which doesn't keep a device from being put in: the guest finds it when it
         * runs again.
         */
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        tstSlotCheckEmpty(__LINE__, pDevInsPort);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
        tstSlotStateHookArm(pDevInsDev, pDev);
        RTTESTI_CHECK_RC(rc = tstPdmSaveState(false /*fLive*/, &pvState, &cbState), VINF_SUCCESS);
        tstSlotStateHookCheck(__LINE__);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        tstPdmResume();
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        tstSlotCheckMsi(__LINE__, pDev);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
    if (RT_FAILURE(rc))
    {
        tstPdmFreeState(pvState);
        return;
    }

    /*
     * A VM which was not powered on yet gets no device put into its slot, as a
     * state might get loaded into it.
     */
    PCIVFIOFUNLAYOUT Layout;
    RT_ZERO(Layout);
    rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
        RTTESTI_CHECK_RC(tstDevQueryLayout(pDevInsDev, 0, &Layout), VINF_SUCCESS);
    tstFixtureTeardown();
    rc = tstSlotStateFixtureSetup(&Model, 1, &Layout, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        tstVfioKrnlDevSetGone(pDev, false);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VERR_VM_INVALID_VM_STATE);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        tstPdmPowerOn();
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);
    }
    tstFixtureTeardown();

    /*
     * Somebody asks whether the state can be saved while the device is being let go
     * of: the function is out of service already and memory of the device is still
     * mapped.  The answer waits until that is over.
     */
    rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        RT_ZERO(g_TstSlotStateLetGo);
        g_TstSlotStateLetGo.hThread = NIL_RTTHREAD;
        g_TstSlotStateLetGo.rc      = VERR_IPE_UNINITIALIZED_STATUS;
        tstVfioKrnlSetPlaceholderMmapHook(tstSlotStateLetGoHook, NULL);
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        tstVfioKrnlSetPlaceholderMmapHook(NULL, NULL);
        RTTESTI_CHECK(g_TstSlotStateLetGo.hThread != NIL_RTTHREAD);
        if (g_TstSlotStateLetGo.hThread != NIL_RTTHREAD)
        {
            RTTESTI_CHECK_RC(RTThreadWait(g_TstSlotStateLetGo.hThread, RT_MS_30SEC, NULL), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(!g_TstSlotStateLetGo.fAnsweredMeanwhile,
                              ("%Rrc while the device was being let go of\n", g_TstSlotStateLetGo.rc));
            RTTESTI_CHECK_RC(g_TstSlotStateLetGo.rc, VINF_SUCCESS);
        }
        RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        tstSlotCheckEmpty(__LINE__, pDevInsPort);
    }
    tstFixtureTeardown();

    /*
     * Memory of the device which stays mapped when the device is taken out, because
     * nothing could be put into its place, keeps the state from being saved and a
     * state from being loaded.  A device which is put in and taken out again makes
     * up for that.
     */
    rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        void  *pvState2 = NULL;
        size_t cbState2 = 0;
        for (unsigned iRound = 0; iRound < 2; iRound++)
        {
            tstSlotGuestEnableDevice();
            RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(pDev), ("round %u\n", iRound));
            tstVfioKrnlFailPlaceholderMmap(1);
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
            tstVfioKrnlFailPlaceholderMmap(0);
            tstSlotCheckEmpty(__LINE__, pDevInsPort);
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetOpenCount(pDev) == 0, ("round %u\n", iRound));
            if (iRound == 1)
                break;

            rc = tstPdmSaveState(false /*fLive*/, &pvState2, &cbState2);
            RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED, ("%Rrc\n", rc));
            RTTESTI_CHECK(!strcmp(tstPdmGetLastRuntimeErrorId(), "PciVfioNoSavedState"));
            tstPdmFreeState(pvState2);
            tstPdmResume();

            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
            tstSlotCheckEmpty(__LINE__, pDevInsPort);
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            RTTESTI_CHECK_RC(tstPdmSaveState(false /*fLive*/, &pvState2, &cbState2), VINF_SUCCESS);
            tstPdmFreeState(pvState2);
            tstPdmResume();

            RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        }

        /* Loading: refused before anything is loaded. */
        tstPdmSuspend();
        tstSlotStateHookArm(pDevInsDev, pDev);
        rc = tstPdmLoadState(pvState, cbState);
        tstPdmSetStateHook(NULL, NULL);
        RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED, ("%Rrc - %s\n", rc, tstPdmGetLastError()));
        RTTESTI_CHECK(*tstPdmGetLastError() != '\0');
        RTTESTI_CHECK(g_TstSlotStateHook.cCalls == 0);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();

    /*
     * States which are not loaded.  The VM has the device, which stays out of
     * the slot when loading fails.
     */
    static const struct
    {
        /** What is wrong with the state. */
        const char *pszWhat;
        /** The unit to change an item of, NULL for none. */
        const char *pszUnit;
        /** The item. */
        uint32_t    idxItem;
        /** How many bytes of the item to change, starting with the first. */
        uint32_t    cbValue;
        /** The value to put there. */
        uint64_t    uValue;
        /** How many bytes to leave out at the end of the state. */
        uint32_t    cbCutOff;
        /** How loading has to go, VERR_IPE_UNINITIALIZED_STATUS for any failure. */
        int         rcExpected;
        /** What the message has to say, NULL for anything. */
        const char *pszMsg;
    } s_aBadStates[] =
    {
        { "a function number which is out of range",     "pci-vfio",      TSTSTATE_VFIO_FUN,         4, 8,          0, VERR_SSM_DATA_UNIT_FORMAT_CHANGED, NULL },
        { "a function the VM doesn't have",              "pci-vfio",      TSTSTATE_VFIO_FUN,         4, 1,          0, VERR_SSM_LOAD_CONFIG_MISMATCH,     "function 1" },
        { "the same function twice",                     "pci-vfio",      TSTSTATE_VFIO_END,         4, 0,          0, VERR_SSM_DATA_UNIT_FORMAT_CHANGED, NULL },
        { "no function where the VM has one",            "pci-vfio",      TSTSTATE_VFIO_FUN,         4, UINT32_MAX, 0, VERR_SSM_LOAD_CONFIG_MISMATCH,     "without function 0" },
        { "another config space size",                   "pci-vfio",      TSTSTATE_VFIO_CFG_SIZE,    4, 12345,      0, VERR_SSM_LOAD_CONFIG_MISMATCH,     "config spaces differ" },
        { "another BAR size",                            "pci-vfio",      TSTSTATE_VFIO_BAR0_SIZE,   8, _1M,        0, VERR_SSM_LOAD_CONFIG_MISMATCH,     "BARs differ" },
        { "MSI-X where the device has none",             "pci-vfio",      TSTSTATE_VFIO_MSIX,        1, 1,          0, VERR_SSM_LOAD_CONFIG_MISMATCH,     "MSI-X tables differ" },
        { "another number of MSI vectors",               "pci-vfio",      TSTSTATE_VFIO_MSI_VECTORS, 4, 32,         0, VERR_SSM_LOAD_CONFIG_MISMATCH,     "interrupts differ" },
        { "an MSI capability the PCI bus takes care of", "ich9pcibridge", TSTSTATE_BUS_MSI_CAP_OFF,  1, 0x50,       0, VERR_SSM_LOAD_CONFIG_MISMATCH,     "interrupt capabilities" },
        { "another vendor ID",                           "ich9pcibridge", TSTSTATE_BUS_CONFIG,       2, 0x4321,     0, VERR_SSM_LOAD_CONFIG_MISMATCH,     "vendor id mismatch! saved=21 43 ff ff current=ff ff ff ff" },
        { "the end missing",                             NULL,            0,                         0, 0,          8, VERR_IPE_UNINITIALIZED_STATUS,     NULL },
        { "most of it missing",                          NULL,            0,                         0, 0, UINT32_MAX, VERR_IPE_UNINITIALIZED_STATUS,     NULL },
    };
    for (unsigned iState = 0; iState < RT_ELEMENTS(s_aBadStates); iState++)
    {
        void *pvBadState = RTMemDup(pvState, cbState);
        RTTESTI_CHECK_BREAK(pvBadState);
        size_t const cbBadState = s_aBadStates[iState].cbCutOff == UINT32_MAX ? 100 : cbState - s_aBadStates[iState].cbCutOff;
        if (s_aBadStates[iState].pszUnit)
            RTTESTI_CHECK_RC(tstPdmStatePatchItem(pvBadState, cbState, s_aBadStates[iState].pszUnit, 0 /*uInstance*/,
                                                  s_aBadStates[iState].idxItem, 0 /*offItem*/, &s_aBadStates[iState].uValue,
                                                  s_aBadStates[iState].cbValue), VINF_SUCCESS);

        rc = tstSlotStateFixtureSetup(&Model, 1, NULL /*paLayouts*/, &pDev, &pDevInsPort, &pDevInsDev);
        if (RT_SUCCESS(rc))
        {
            rc = tstPdmLoadState(pvBadState, cbBadState);
            if (   s_aBadStates[iState].rcExpected == VERR_IPE_UNINITIALIZED_STATUS
                 ? RT_SUCCESS(rc)
                 : rc != s_aBadStates[iState].rcExpected)
                RTTestIFailed("a state with %s: %Rrc - %s\n", s_aBadStates[iState].pszWhat, rc, tstPdmGetLastError());
            if (   s_aBadStates[iState].pszMsg
                && !strstr(tstPdmGetLastError(), s_aBadStates[iState].pszMsg))
                RTTestIFailed("a state with %s: the message is '%s'\n", s_aBadStates[iState].pszWhat, tstPdmGetLastError());
            if (tstVfioKrnlDevGetOpenCount(pDev) != 0)
                RTTestIFailed("a state with %s: the device is open %u time(s)\n", s_aBadStates[iState].pszWhat,
                              tstVfioKrnlDevGetOpenCount(pDev));
            if (tstVfioKrnlGetViolationCount() != 0)
                RTTestIFailed("a state with %s: %u request(s) to the kernel which are out of bounds\n",
                              s_aBadStates[iState].pszWhat, tstVfioKrnlGetViolationCount());
        }
        tstFixtureTeardown();
        RTMemFree(pvBadState);
    }

    /*
     * A state which has all it takes but the unit of the device: saved by something
     * which knows nothing of what is needed for saving with an empty slot.
     */
    void *pvStateNoUnit = RTMemDup(pvState, cbState);
    RTTESTI_CHECK(pvStateNoUnit);
    if (pvStateNoUnit)
    {
        size_t cbStateNoUnit = cbState;
        RTTESTI_CHECK_RC(tstPdmStateDropUnit(pvStateNoUnit, &cbStateNoUnit, "pci-vfio", 0 /*uInstance*/), VINF_SUCCESS);
        rc = tstSlotStateFixtureSetup(&Model, 1, NULL /*paLayouts*/, &pDev, &pDevInsPort, &pDevInsDev);
        if (RT_SUCCESS(rc))
        {
            rc = tstPdmLoadState(pvStateNoUnit, cbStateNoUnit);
            RTTESTI_CHECK_MSG(rc == VERR_SSM_LOAD_CONFIG_MISMATCH, ("%Rrc - %s\n", rc, tstPdmGetLastError()));
            RTTESTI_CHECK(*tstPdmGetLastError() != '\0');
            RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        }
        tstFixtureTeardown();
        RTMemFree(pvStateNoUnit);
    }

    tstPdmFreeState(pvState);

    /*
     * The state of a VM which has the root port and no device for the slot is not
     * loaded into a VM with the device.
     */
    pvState = NULL;
    rc = tstPortFixtureSetup("RootCmplxRootPort", true /*fHotPlug*/, NULL, NULL, &pDevInsPort, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("%Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        tstPortGuestSetBusNumbers();
        RTTESTI_CHECK_RC(rc = tstPdmSaveState(false /*fLive*/, &pvState, &cbState), VINF_SUCCESS);
    }
    tstFixtureTeardown();
    if (RT_SUCCESS(rc))
    {
        rc = tstSlotStateFixtureSetup(&Model, 1, NULL /*paLayouts*/, &pDev, &pDevInsPort, &pDevInsDev);
        if (RT_SUCCESS(rc))
        {
            rc = tstPdmLoadState(pvState, cbState);
            RTTESTI_CHECK_MSG(rc == VERR_SSM_LOAD_CONFIG_MISMATCH, ("%Rrc - %s\n", rc, tstPdmGetLastError()));
            RTTESTI_CHECK(*tstPdmGetLastError() != '\0');
            RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 0);
        }
        tstFixtureTeardown();
    }
    tstPdmFreeState(pvState);
}


/**
 * Asks the passthrough device how things are with it and checks the answer.
 *
 * @param   uLine               The line of the caller.
 * @param   pPort               The interface for the management.
 * @param   fHotPlugExpected    Whether the device is in a hot-plug capable slot.
 * @param   fPresentExpected    Whether the PCI device of the host is in the VM.
 * @param   fInUseExpected      Whether the guest can reach it.
 */
static void tstSlotCheckState(unsigned uLine, PPDMIPCIPASSTHROUGHPORT pPort, bool fHotPlugExpected, bool fPresentExpected,
                              bool fInUseExpected)
{
    bool fHotPlug = !fHotPlugExpected;
    bool fPresent = !fPresentExpected;
    bool fInUse   = !fInUseExpected;
    int rc = pPort->pfnQueryState(pPort, &fHotPlug, &fPresent, &fInUse);
    if (   rc != VINF_SUCCESS
        || fHotPlug != fHotPlugExpected
        || fPresent != fPresentExpected
        || fInUse != fInUseExpected)
        RTTestIFailed("line %u: %Rrc, hot-plug %RTbool, present %RTbool, in use %RTbool\n", uLine, rc, fHotPlug, fPresent, fInUse);
}


/**
 * The interface the passthrough device has for whoever manages the VM: how
 * things are with the device, and the layout as values which go into the
 * configuration of the next VM just as they are.
 */
static void tstSlotInterface(void)
{
    RTTestISub("Hot-plug slot: the interface for the management");

    /*
     * A device which is not in a hot-plug capable slot is there and in use, with
     * no way to change that, until the host takes it back.
     */
    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        PPDMIPCIPASSTHROUGHPORT pPort = tstDevGetPort(g_pTstDevInsVfio);
        if (pPort)
        {
            /* The interface is at LUN 0 of this instance and nowhere else. */
            PPDMIBASE pBase = NULL;
            RTTESTI_CHECK_RC(tstPdmQueryDeviceLun("pci-vfio", 0 /*iInstance*/, 1 /*iLun*/, &pBase), VERR_PDM_LUN_NOT_FOUND);
            RTTESTI_CHECK_RC(tstPdmQueryDeviceLun("pci-vfio", 1 /*iInstance*/, 0 /*iLun*/, &pBase), VERR_PDM_DEVICE_INSTANCE_NOT_FOUND);
            RTTESTI_CHECK_RC(tstPdmQueryDeviceLun("pci-vfio", 0 /*iInstance*/, 0 /*iLun*/, &pBase), VINF_SUCCESS);
            RTTESTI_CHECK(pBase && PDMIBASE_QUERY_INTERFACE(pBase, PDMIPCIPASSTHROUGHPORT) == pPort);
            RTTESTI_CHECK(pBase && !pBase->pfnQueryInterface(pBase, "00000000-0000-0000-0000-000000000000"));

            tstSlotCheckState(__LINE__, pPort, false /*fHotPlug*/, true /*fPresent*/, true /*fInUse*/);
            RTTESTI_CHECK_RC(pPort->pfnAttach(pPort), VERR_NOT_SUPPORTED);
            RTTESTI_CHECK_RC(pPort->pfnDetach(pPort, 0 /*cMsWait*/, true /*fForce*/), VERR_NOT_SUPPORTED);
            tstSlotCheckState(__LINE__, pPort, false /*fHotPlug*/, true /*fPresent*/, true /*fInUse*/);

            tstVfioKrnlDevRequest(pDev);
            RTTESTI_CHECK(tstSlotWaitForRelease(pDev, RT_MS_5SEC));
            tstSlotCheckState(__LINE__, pPort, false /*fHotPlug*/, false /*fPresent*/, false /*fInUse*/);
        }
    }
    tstFixtureTeardown();

    /*
     * A device in a hot-plug capable slot.
     */
    static TSTLAYOUTVALUES s_Values; /* Too big for the stack next to the device model. */
    static TSTLAYOUTVALUES s_Values2;
    RT_ZERO(s_Values);
    PPDMDEVINS pDevInsPort = NULL;
    PPDMDEVINS pDevInsDev  = NULL;
    rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        PPDMIPCIPASSTHROUGHPORT pPort = tstDevGetPort(pDevInsDev);
        if (pPort)
        {
            /* In the slot, which the guest has switched on, then off. */
            tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, true /*fPresent*/, true /*fInUse*/);
            tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
            tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, true /*fPresent*/, false /*fInUse*/);

            /* Taken out, put in, and the guest switches the slot on. */
            RTTESTI_CHECK_RC(pPort->pfnDetach(pPort, 0 /*cMsWait*/, false /*fForce*/), VINF_SUCCESS);
            tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, false /*fPresent*/, false /*fInUse*/);
            RTTESTI_CHECK_RC(pPort->pfnAttach(pPort), VINF_SUCCESS);
            tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, true /*fPresent*/, false /*fInUse*/);
            /* The guest has not taken note of the device going yet.  It does, and the time the
               port gives it after that is up: the device is there for it. */
            tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES, 2);
            tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, true /*fPresent*/, false /*fInUse*/);
            tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            RTTESTI_CHECK(tstPdmTimersFire() == 1);
            tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, true /*fPresent*/, false /*fInUse*/);
            tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES, 2);
            tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, true /*fPresent*/, true /*fInUse*/);

            /* The layout: function 0 has one, and there is no other function. */
            RTTESTI_CHECK_RC(pPort->pfnQueryLayout(pPort, 0, tstDevLayoutValue, &s_Values), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(s_Values.cValues >= 14, ("%u values\n", s_Values.cValues));
            static const uint32_t s_aiNoFuns[] = { 1, 7, 8, 9, 255, UINT32_MAX };
            for (unsigned i = 0; i < RT_ELEMENTS(s_aiNoFuns); i++)
            {
                RT_ZERO(s_Values2);
                rc = pPort->pfnQueryLayout(pPort, s_aiNoFuns[i], tstDevLayoutValue, &s_Values2);
                RTTESTI_CHECK_MSG(rc == VERR_NOT_FOUND && s_Values2.cValues == 0,
                                  ("function %#x: %Rrc, %u values\n", s_aiNoFuns[i], rc, s_Values2.cValues));
            }

            /* Somebody who has enough after some values is told no more, wherever that is. */
            for (uint32_t cStopAt = 1; cStopAt <= s_Values.cValues; cStopAt++)
            {
                RT_ZERO(s_Values2);
                s_Values2.cStopAt = cStopAt;
                rc = pPort->pfnQueryLayout(pPort, 0, tstDevLayoutValue, &s_Values2);
                RTTESTI_CHECK_MSG(rc == VERR_CANCELLED && s_Values2.cValues == cStopAt,
                                  ("enough after %u values: %Rrc, %u values\n", cStopAt, rc, s_Values2.cValues));
            }
        }
    }
    tstFixtureTeardown();

    /*
     * A VM which has these values in its configuration starts without the device,
     * tells the same values, and takes the device when it is there.
     */
    if (s_Values.cValues)
    {
        g_pTstLayoutValues  = &s_Values;
        g_fTstDevicesAbsent = RT_BIT_32(0);
        rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        g_pTstLayoutValues  = NULL;
        g_fTstDevicesAbsent = 0;
        if (RT_SUCCESS(rc))
        {
            PPDMIPCIPASSTHROUGHPORT pPort = tstDevGetPort(pDevInsDev);
            if (pPort)
            {
                tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, false /*fPresent*/, false /*fInUse*/);
                RT_ZERO(s_Values2);
                RTTESTI_CHECK_RC(pPort->pfnQueryLayout(pPort, 0, tstDevLayoutValue, &s_Values2), VINF_SUCCESS);
                RTTESTI_CHECK(!memcmp(&s_Values, &s_Values2, sizeof(s_Values)));

                tstVfioKrnlDevSetGone(pDev, false);
                RTTESTI_CHECK_RC(pPort->pfnAttach(pPort), VINF_SUCCESS);
                tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
                tstSlotCheckMsi(__LINE__, pDev);
                tstSlotCheckState(__LINE__, pPort, true /*fHotPlug*/, true /*fPresent*/, true /*fInUse*/);
            }
        }
        tstFixtureTeardown();
    }
}


/**
 * Interrupts of the device after the VM was suspended and resumed: they get
 * through as before, and one the device raised while the VM stood still
 * arrives when the VM runs again, not earlier.
 */
static void tstSuspendResume(void)
{
    RTTestISub("Interrupts after the VM was suspended and resumed");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();

        /* The guest sets MSI up with a single vector and leaves it at that. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4041, 2);
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2,
                          (fMsgCtrl & ~(uint32_t)VBOX_PCI_MSI_FLAGS_QSIZE) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);

        uint32_t cMsis = 0;
        for (unsigned iRound = 0; iRound < 5; iRound++)
        {
            /* The device raises an interrupt while the VM runs. */
            RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
            cMsis++;
            RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsis, RT_MS_5SEC),
                              ("round %u: the MSI did not arrive, %u so far\n", iRound, tstPdmMsiGetCount()));

            /* The VM stands still for a while.  In the later rounds the device raises an interrupt
               meanwhile, which has to wait until the VM runs again. */
            tstPdmSuspend();
            if (iRound >= 2)
            {
                RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
                RTThreadSleep(50);
                RTTESTI_CHECK_MSG(tstPdmMsiGetCount() == cMsis, ("round %u: an MSI arrived while the VM was suspended\n", iRound));
                cMsis++;
            }
            tstPdmResume();
            RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsis, RT_MS_5SEC),
                              ("round %u: the MSI raised while the VM was suspended did not arrive, %u so far\n",
                               iRound, tstPdmMsiGetCount()));
        }

        /* Each one arrived once, the way the guest has set it up. */
        RTThreadSleep(20);
        RTTESTI_CHECK_MSG(tstPdmMsiGetCount() == cMsis, ("%u MSIs, expected %u\n", tstPdmMsiGetCount(), cMsis));
        TSTPDMMSI Msi;
        RT_ZERO(Msi);
        RTTESTI_CHECK(tstPdmMsiGet(cMsis - 1, &Msi));
        RTTESTI_CHECK_MSG(Msi.uAddr == UINT64_C(0xfee00000) && Msi.uData == 0x4041,
                          ("address %#RX64, data %#RX32\n", Msi.uAddr, Msi.uData));
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * A host which is short of interrupt vectors: the device gets the vectors the
 * host has instead of none, and those work.
 */
static void tstIrqHostShortOfVectors(void)
{
    RTTestISub("Interrupts with a host which is short of vectors");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        RTTESTI_CHECK(Model.acIrqs[VFIO_PCI_MSI_IRQ_INDEX] == 4);

        /* The guest asks for the four MSI vectors of the device, the host has two. */
        tstVfioKrnlDevSetIrqsAvailable(pDev, VFIO_PCI_MSI_IRQ_INDEX, 2);
        uint32_t const fMsgCtrl =   tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2)
                                  & ~(uint32_t)(VBOX_PCI_MSI_FLAGS_QSIZE | VBOX_PCI_MSI_FLAGS_ENABLE);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4040, 2);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | (2 << 4) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        uint32_t cEnabled = tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX);
        RTTESTI_CHECK_MSG(cEnabled == 2, ("%u vector(s) enabled, expected 2\n", cEnabled));

        /* The two work, the others are not there. */
        for (uint32_t iVector = 0; iVector < 2; iVector++)
        {
            uint32_t const cMsisBefore = tstPdmMsiGetCount();
            rc = tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, iVector);
            TSTPDMMSI Msi;
            RT_ZERO(Msi);
            RTTESTI_CHECK_MSG(   RT_SUCCESS(rc)
                              && tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC)
                              && tstPdmMsiGetLast(&Msi)
                              && Msi.uData == UINT32_C(0x4040) + iVector,
                              ("vector %u: %Rrc, data %#RX32\n", iVector, rc, Msi.uData));
        }
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 3), VERR_NOT_FOUND);

        /* The guest sets MSI up once more when the host has all vectors: it gets all. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 0);
        tstVfioKrnlDevSetIrqsAvailable(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | (2 << 4) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        cEnabled = tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX);
        RTTESTI_CHECK_MSG(cEnabled == 4, ("%u vector(s) enabled, expected 4\n", cEnabled));
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * Waits for the interrupt thread of the passthrough device to have asked for an
 * EMT, and plays that EMT.
 *
 * @returns true if it has asked in time, false if not.
 * @param   cReqsBefore         tstPdmGetRequestCount() before the device raised its interrupt.
 * @param   fDeliver            Whether to play the EMT, or to leave what was asked for undone.
 */
static bool tstIntxWait(uint32_t cReqsBefore, bool fDeliver)
{
    uint64_t const msStart = RTTimeMilliTS();
    while (tstPdmGetRequestCount() == cReqsBefore)
    {
        if (RTTimeMilliTS() - msStart >= RT_MS_5SEC)
            return false;
        RTThreadSleep(1);
    }
    if (fDeliver)
        tstPdmProcessRequests();
    return true;
}


/**
 * Waits until the guest has got at least the given number of INTx pulses, doing
 * meanwhile what the device asks an EMT to do.
 *
 * @returns true if it has, false if the time is up.
 * @param   cPulses             The number of pulses since the fixture was set up.
 * @param   cMsWait             How long to wait.
 */
static bool tstIntxWaitPulses(uint32_t cPulses, RTMSINTERVAL cMsWait)
{
    uint64_t const msStart = RTTimeMilliTS();
    for (;;)
    {
        tstPdmProcessRequests();
        if (tstPdmIntxGetRaisedCount() >= cPulses)
            return true;
        if (RTTimeMilliTS() - msStart >= cMsWait)
            return false;
        RTThreadSleep(1);
    }
}


/**
 * Waits until the device was asked for its next INTx interrupt at least the
 * given number of times, doing meanwhile what the device asks an EMT to do.
 *
 * @returns true if it was, false if the time is up.
 * @param   pDev                The PCI function of the fake kernel.
 * @param   cAsked              The number of times since the function was added.
 * @param   cMsWait             How long to wait.
 */
static bool tstIntxWaitAsked(PTSTVFIODEV pDev, uint32_t cAsked, RTMSINTERVAL cMsWait)
{
    uint64_t const msStart = RTTimeMilliTS();
    for (;;)
    {
        tstPdmProcessRequests();
        if (tstVfioKrnlDevGetIntxUnmaskCount(pDev) >= cAsked)
            return true;
        if (RTTimeMilliTS() - msStart >= cMsWait)
            return false;
        RTThreadSleep(1);
    }
}


/**
 * Lets time pass, doing meanwhile what the device asks an EMT to do.
 *
 * @param   cMs                 How long.
 */
static void tstIntxPass(RTMSINTERVAL cMs)
{
    uint64_t const msStart = RTTimeMilliTS();
    do
    {
        tstPdmProcessRequests();
        RTThreadSleep(1);
    } while (RTTimeMilliTS() - msStart < cMs);
    tstPdmProcessRequests();
}


/**
 * INTx: how long the device waits until it asks a function for its next
 * interrupt.  This goes through the rule by its numbers, which the tests with a
 * device can only do by their timing.
 */
static void tstIntxAskDelay(void)
{
    RTTestISub("INTx: the time until the device is asked again");

    uint64_t const nsAsked = UINT64_C(5000000000);

    /* A device which answers while it is being asked has not been dealt with: 100
       microseconds become 200, 400, 800, 1600 and 2000, and it stays at that. */
    static const uint32_t s_acUsGrowing[] = { 200, 400, 800, 1600, 2000, 2000 };
    uint32_t cUs = 100;
    for (unsigned i = 0; i < RT_ELEMENTS(s_acUsGrowing); i++)
    {
        cUs = pciVfioIntxNextAskDelay(cUs, true /*fAnswered*/, nsAsked, nsAsked + RT_NS_1SEC);
        RTTESTI_CHECK_MSG(cUs == s_acUsGrowing[i], ("step %u: %u microseconds, expected %u\n", i, cUs, s_acUsGrowing[i]));
    }

    /* An interrupt which is no answer is a new one of a device which was dealt with: the
       time starts short again, from wherever it was. */
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(2000, false /*fAnswered*/, nsAsked, nsAsked + 10 * RT_NS_1MS) == 100);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(400,  false /*fAnswered*/, nsAsked, nsAsked + 10 * RT_NS_1MS) == 100);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(100,  false /*fAnswered*/, nsAsked, nsAsked + 10 * RT_NS_1MS) == 100);

    /* A device which the host cannot ask directly answers a little later.  What comes within
       twice the time waited before is its answer, what comes later is not. */
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(100,  false /*fAnswered*/, nsAsked, nsAsked) == 200);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(100,  false /*fAnswered*/, nsAsked, nsAsked + 199 * RT_NS_1US) == 200);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(100,  false /*fAnswered*/, nsAsked, nsAsked + 200 * RT_NS_1US) == 100);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(800,  false /*fAnswered*/, nsAsked, nsAsked + 1599 * RT_NS_1US) == 1600);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(800,  false /*fAnswered*/, nsAsked, nsAsked + 1600 * RT_NS_1US) == 100);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(2000, false /*fAnswered*/, nsAsked, nsAsked + 3999 * RT_NS_1US) == 2000);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(2000, false /*fAnswered*/, nsAsked, nsAsked + 4000 * RT_NS_1US) == 100);

    /* A function which was not asked under its interrupt setup yet has not answered by its timing. */
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(100, false /*fAnswered*/, 0 /*nsAsked*/, 50 * RT_NS_1US) == 100);
    RTTESTI_CHECK(pciVfioIntxNextAskDelay(100, true  /*fAnswered*/, 0 /*nsAsked*/, 50 * RT_NS_1US) == 200);
}


/**
 * INTx: each interrupt of the device is a pulse on the interrupt line for the
 * guest, the line does not stay high, and the device is asked for its next
 * interrupt.  A device which holds its interrupt is asked again and again, with
 * growing times between, until it lets go or the guest ends INTx.
 */
static void tstIntx(void)
{
    RTTestISub("INTx: a pulse for each interrupt, and the device is asked for the next");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1);
        RTTESTI_CHECK(!tstPdmIntxIsHigh());

        /* The device is asked once when the VM gets going: it could have raised its interrupt
           while nobody was listening. */
        RTTESTI_CHECK_MSG(tstIntxWaitAsked(pDev, 1, RT_MS_5SEC), ("the device was not asked when the VM got going\n"));
        RTTESTI_CHECK(tstPdmIntxGetRaisedCount() == 0);

        /*
         * A device whose driver deals with every interrupt at once.  Each interrupt is a pulse,
         * and the next one arrives: with the line left high, or with the device not asked
         * again, the first interrupt would be the last.
         */
        uint32_t cPulses = 0;
        for (uint32_t i = 0; i < 5; i++)
        {
            uint32_t const cAskedBefore = tstVfioKrnlDevGetIntxUnmaskCount(pDev);
            RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_INTX_IRQ_INDEX, 0), VINF_SUCCESS);
            cPulses++;
            RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulses, RT_MS_5SEC), ("interrupt %u did not arrive\n", i));
            RTTESTI_CHECK_MSG(!tstPdmIntxIsHigh(), ("interrupt %u: the line stays high\n", i));
            RTTESTI_CHECK_MSG(tstIntxWaitAsked(pDev, cAskedBefore + 1, RT_MS_5SEC),
                              ("the device was not asked again after interrupt %u\n", i));
        }
        tstIntxPass(30);
        RTTESTI_CHECK_MSG(tstPdmIntxGetRaisedCount() == cPulses, ("%u pulses for %u interrupts\n", tstPdmIntxGetRaisedCount(), cPulses));

        /*
         * A device which holds its interrupt, as one does whose driver has not got around to
         * it.  Each time it is asked it says that it has an interrupt, which is a pulse for the
         * guest each time.  The time until it is asked grows from 100 microseconds to 2
         * milliseconds: five pulses in the first 3 milliseconds, one every 2 after that.
         */
        uint64_t const msHeld = RTTimeMilliTS();
        tstVfioKrnlDevSetIntxLevel(pDev, true);
        RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulses + 3, RT_MS_5SEC), ("the device which holds its interrupt was not asked again\n"));
        tstIntxPass(200);
        uint32_t const cPulsesHeld = tstPdmIntxGetRaisedCount() - cPulses;
        uint64_t const cMsHeld     = RTTimeMilliTS() - msHeld;
        RTTESTI_CHECK_MSG(cPulsesHeld <= 8 + cMsHeld / 2 + cMsHeld / 4 + 4,
                          ("%u pulses in %RU64 ms: the times between do not grow\n", cPulsesHeld, cMsHeld));
        RTTESTI_CHECK_MSG(cPulsesHeld >= RT_MAX(UINT64_C(8), cMsHeld / 6),
                          ("%u pulses in %RU64 ms: the device is not asked often enough\n", cPulsesHeld, cMsHeld));
        RTTESTI_CHECK(!tstPdmIntxIsHigh());

        /* The driver deals with it and the device lets go: the pulses end. */
        tstVfioKrnlDevSetIntxLevel(pDev, false);
        tstIntxPass(40);
        cPulses = tstPdmIntxGetRaisedCount();
        tstIntxPass(60);
        RTTESTI_CHECK_MSG(tstPdmIntxGetRaisedCount() == cPulses, ("%u pulse(s) from a device which has let go\n", tstPdmIntxGetRaisedCount() - cPulses));

        /* An interrupt after that arrives, and the device is asked soon again. */
        uint32_t cAsked = tstVfioKrnlDevGetIntxUnmaskCount(pDev);
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_INTX_IRQ_INDEX, 0), VINF_SUCCESS);
        cPulses++;
        RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulses, RT_MS_5SEC), ("the interrupt after the held one did not arrive\n"));
        RTTESTI_CHECK_MSG(tstIntxWaitAsked(pDev, cAsked + 1, RT_MS_5SEC), ("the device was not asked again\n"));

        /*
         * The host refuses once when the device is asked.  It has the interrupt of the device
         * masked still then, and no interrupt brings anybody back to asking: the device is
         * asked again without one.  A device which holds its interrupt shows that, as each of
         * its pulses but the first follows from its having been asked.
         */
        tstIntxPass(10);
        cPulses = tstPdmIntxGetRaisedCount();
        tstVfioKrnlFailIoctl(VFIO_DEVICE_SET_IRQS, 0 /*cSkip*/, EIO);
        tstVfioKrnlDevSetIntxLevel(pDev, true);
        RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulses + 3, RT_MS_5SEC),
                          ("the device was not asked again after the host had refused once, %u pulse(s)\n",
                           tstPdmIntxGetRaisedCount() - cPulses));
        tstVfioKrnlFailIoctl(VFIO_DEVICE_SET_IRQS, 0 /*cSkip*/, 0 /*iErrno*/);

        /*
         * The VM is suspended while the device holds its interrupt, and resumed.  The interrupt
         * thread had taken an interrupt and was about to ask the device, or it had asked: either
         * way the device is asked when the VM runs again and the pulses go on.  There is none
         * while the VM stands still.
         */
        tstPdmSuspend();
        tstPdmProcessRequests();
        cPulses = tstPdmIntxGetRaisedCount();
        RTThreadSleep(30);
        tstPdmProcessRequests();
        RTTESTI_CHECK_MSG(tstPdmIntxGetRaisedCount() == cPulses,
                          ("%u pulse(s) while the VM was suspended\n", tstPdmIntxGetRaisedCount() - cPulses));
        tstPdmResume();
        RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulses + 3, RT_MS_5SEC),
                          ("the device which holds its interrupt is not heard after the VM was resumed, %u pulse(s)\n",
                           tstPdmIntxGetRaisedCount() - cPulses));
        tstVfioKrnlDevSetIntxLevel(pDev, false);
        tstIntxPass(40);
        cPulses = tstPdmIntxGetRaisedCount();

        /*
         * The guest ends INTx while the device holds its interrupt: it disables INTx, or it
         * switches to MSI.  No pulse after that and nobody asks the device.  When the guest
         * goes back to INTx the device, which still holds its interrupt, says so at once.
         */
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);
        for (unsigned iVariant = 0; iVariant < 2; iVariant++)
        {
            tstVfioKrnlDevSetIntxLevel(pDev, true);
            RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulses + 1, RT_MS_5SEC), ("variant %u: no pulse from the device\n", iVariant));

            tstPdmSetRequestProcessing(false /*fAutomatic*/);
            if (iVariant == 0)
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND + 1, VBOX_PCI_COMMAND_INTX_DISABLE >> 8, 1);
            else
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 0, ("variant %u\n", iVariant));
            cPulses = tstPdmIntxGetRaisedCount();
            cAsked  = tstVfioKrnlDevGetIntxUnmaskCount(pDev);
            tstIntxPass(40); /* What was on its way when the guest ended INTx is dropped here. */
            RTTESTI_CHECK_MSG(tstPdmIntxGetRaisedCount() == cPulses,
                              ("variant %u: %u pulse(s) after INTx was ended\n", iVariant, tstPdmIntxGetRaisedCount() - cPulses));
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetIntxUnmaskCount(pDev) == cAsked,
                              ("variant %u: the device was asked %u time(s) after INTx was ended\n",
                               iVariant, tstVfioKrnlDevGetIntxUnmaskCount(pDev) - cAsked));
            RTTESTI_CHECK_MSG(!tstPdmIntxIsHigh(), ("variant %u\n", iVariant));

            if (iVariant == 0)
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND + 1, 0, 1);
            else
                tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, fMsgCtrl & ~(uint32_t)VBOX_PCI_MSI_FLAGS_ENABLE, 2);
            tstPdmSetRequestProcessing(true /*fAutomatic*/);
            RTTESTI_CHECK_MSG(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1, ("variant %u\n", iVariant));
            RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulses + 1, RT_MS_5SEC),
                              ("variant %u: the device which holds its interrupt is not heard when the guest is back at INTx\n", iVariant));

            tstVfioKrnlDevSetIntxLevel(pDev, false);
            tstIntxPass(40);
            cPulses = tstPdmIntxGetRaisedCount();
        }

        /* A reset of the VM: the device is asked afterwards, and its next interrupt arrives. */
        cAsked = tstVfioKrnlDevGetIntxUnmaskCount(pDev);
        tstPdmReset();
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1);
        RTTESTI_CHECK_MSG(tstIntxWaitAsked(pDev, cAsked + 1, RT_MS_5SEC), ("the device was not asked after the reset\n"));
        tstIntxPass(10);
        cAsked = tstVfioKrnlDevGetIntxUnmaskCount(pDev);
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_INTX_IRQ_INDEX, 0), VINF_SUCCESS);
        cPulses++;
        RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulses, RT_MS_5SEC), ("the interrupt after the reset did not arrive\n"));
        RTTESTI_CHECK_MSG(tstIntxWaitAsked(pDev, cAsked + 1, RT_MS_5SEC), ("the device was not asked again after the reset\n"));
        tstIntxPass(10);
        RTTESTI_CHECK_MSG(tstPdmIntxGetRaisedCount() == cPulses, ("%u\n", tstPdmIntxGetRaisedCount()));

        /* An interrupt which is on its way when the guest ends the interrupt setup it came from is
           none of the setup which follows, be that of the same kind. */
        tstPdmSetRequestProcessing(false /*fAutomatic*/);
        uint32_t const cReqsBefore = tstPdmGetRequestCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_INTX_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstIntxWait(cReqsBefore, false /*fDeliver*/), ("the interrupt did not arrive\n"));
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND + 1, VBOX_PCI_COMMAND_INTX_DISABLE >> 8, 1);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND + 1, 0, 1);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1);
        tstPdmProcessRequests();
        tstPdmSetRequestProcessing(true /*fAutomatic*/);
        RTTESTI_CHECK(!tstPdmIntxIsHigh());
        RTTESTI_CHECK_MSG(tstPdmIntxGetRaisedCount() == cPulses, ("%u\n", tstPdmIntxGetRaisedCount()));
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * INTx: the device raises its interrupt while an EMT holds the PCI lock, which
 * it does when the guest changes the interrupt setup.  The interrupt thread has
 * to be there for that change, it must not wait for the lock.
 */
static void tstIntxWhileSetupChanges(void)
{
    RTTestISub("INTx: raised while the guest changes the interrupt setup");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 12, 0x4041, 2);
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2, 2);

        /* An EMT is in a config space access, the device raises its interrupt. */
        tstPdmSetRequestProcessing(false /*fAutomatic*/);
        tstPdmPciLock();
        uint32_t const cReqsBefore = tstPdmGetRequestCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_INTX_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstIntxWait(cReqsBefore, false /*fDeliver*/),
                          ("the interrupt thread did not get done with the interrupt while the PCI lock was held\n"));

        /* The access is the guest enabling MSI. */
        uint64_t const msStart = RTTimeMilliTS();
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, TST_MSI_CAP_OFF + 2,
                          (fMsgCtrl & ~(uint32_t)VBOX_PCI_MSI_FLAGS_QSIZE) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        uint64_t const cMsElapsed = RTTimeMilliTS() - msStart;
        tstPdmPciUnlock();
        RTTESTI_CHECK_MSG(cMsElapsed < 2 * RT_MS_1SEC, ("enabling MSI took %RU64 ms\n", cMsElapsed));
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 1);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 0);

        /* The INTx interrupt is one of a setup which is over when an EMT gets around to it. */
        tstPdmProcessRequests();
        tstPdmSetRequestProcessing(true /*fAutomatic*/);
        RTTESTI_CHECK(!tstPdmIntxIsHigh());

        /* MSI works. */
        uint32_t const cMsisBefore = tstPdmMsiGetCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC), ("the MSI did not arrive\n"));
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * Interrupts of a device which was taken out of the hot-plug capable slot: what
 * it raised and nobody got around to is no interrupt of the device which is put
 * in next, and an interrupt line it raised does not stay raised.
 */
static void tstSlotIrqLeftOver(void)
{
    RTTestISub("Hot-plug slot: interrupts of a device which was taken out");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        /* The guest uses the device with MSI, with all four vectors it has. */
        tstSlotGuestEnableDevice();
        tstSlotCheckMsi(__LINE__, pDev);
        uint32_t const fMsgCtrlOld = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2, 2);
        tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2,
                          (fMsgCtrlOld & ~(uint32_t)VBOX_PCI_MSI_FLAGS_QSIZE) | (2 << 4) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_MSI_IRQ_INDEX) == 4);

        /* The VM stands still.  The device raises two interrupts, is taken out, and one is put in. */
        tstPdmSuspend();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 2), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        RTTESTI_CHECK_RC(tstDevSlotAttach(pDevInsDev), VINF_SUCCESS);
        uint32_t const cReqsBefore = tstPdmGetRequestCount();
        tstPdmResume();

        /* The device which is in the slot now has not raised an interrupt: not the one it starts out with ... */
        RTThreadSleep(100);
        RTTESTI_CHECK_MSG(tstPdmGetRequestCount() == cReqsBefore, ("%u request(s) for an EMT\n", tstPdmGetRequestCount() - cReqsBefore));
        tstPdmProcessRequests();
        RTTESTI_CHECK(!tstPdmIntxIsHigh());

        /* ... and not the one the guest sets up. */
        tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);
        uint32_t const cMsisBefore = tstPdmMsiGetCount();
        tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee00000), 4);
        tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 8,  0, 4);
        tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 12, 0x4041, 2);
        uint32_t const fMsgCtrl = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2, 2);
        tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2,
                          (fMsgCtrl & ~(uint32_t)VBOX_PCI_MSI_FLAGS_QSIZE) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTThreadSleep(100);
        RTTESTI_CHECK_MSG(tstPdmMsiGetCount() == cMsisBefore, ("%u interrupt(s) nobody raised\n", tstPdmMsiGetCount() - cMsisBefore));
        tstSlotCheckMsi(__LINE__, pDev);

        /* The guest goes back to INTx and the device holds its interrupt, so the guest gets
           pulses.  Then the device is taken out from under the guest: that is the end of the
           pulses, the line is not high, and nobody asks what stands in for the device. */
        tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2, fMsgCtrl & ~(uint32_t)VBOX_PCI_MSI_FLAGS_ENABLE, 2);
        RTTESTI_CHECK(tstVfioKrnlDevGetIrqCount(pDev, VFIO_PCI_INTX_IRQ_INDEX) == 1);
        uint32_t const cPulsesBefore = tstPdmIntxGetRaisedCount();
        tstVfioKrnlDevSetIntxLevel(pDev, true);
        RTTESTI_CHECK_MSG(tstIntxWaitPulses(cPulsesBefore + 2, RT_MS_5SEC), ("the interrupt did not arrive\n"));
        RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
        tstPdmProcessRequests();
        uint32_t const cPulsesOut = tstPdmIntxGetRaisedCount();
        uint32_t const cStrayOut  = tstVfioKrnlGetStrayIoctlCount();
        tstIntxPass(50);
        RTTESTI_CHECK_MSG(tstPdmIntxGetRaisedCount() == cPulsesOut,
                          ("%u pulse(s) of a device which was taken out\n", tstPdmIntxGetRaisedCount() - cPulsesOut));
        RTTESTI_CHECK_MSG(tstVfioKrnlGetStrayIoctlCount() == cStrayOut,
                          ("%u request(s) to what stands in for the device which was taken out\n",
                           tstVfioKrnlGetStrayIoctlCount() - cStrayOut));
        RTTESTI_CHECK(!tstPdmIntxIsHigh());
        tstSlotCheckEmpty(__LINE__, pDevInsPort);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * What tstSlotLiveRefusedHook() goes by and reports.
 */
typedef struct TSTSLOTLIVEREFUSED
{
    /** Whether the VM was told of a runtime error. */
    bool            fCalled;
    /** Whether there was a thread to play the EMT. */
    bool            fEmt;
    /** Whether that thread got done with the requests while the VM was being told. */
    bool            fDoneInTime;
    /** The thread which plays the EMT. */
    RTTHREAD        hThreadEmt;
    /** Set by that thread when it is done. */
    bool volatile   fDone;
} TSTSLOTLIVEREFUSED;


/**
 * @callback_method_impl{FNRTTHREAD, Plays an EMT which gets around to what the
 *      device has asked to be done on one.}
 */
static DECLCALLBACK(int) tstSlotLiveRefusedThread(RTTHREAD hThreadSelf, void *pvUser)
{
    TSTSLOTLIVEREFUSED *pState = (TSTSLOTLIVEREFUSED *)pvUser;
    RT_NOREF(hThreadSelf);
    tstPdmProcessRequests();
    ASMAtomicWriteBool(&pState->fDone, true);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNTSTPDMRUNTIMEERROR, A thread which is no EMT has an
 *      EMT tell the VM of a runtime error and waits for that.  The EMT has
 *      taken up something the device asked to be done on one and gets to the
 *      telling when it is done with that.}
 */
static DECLCALLBACK(void) tstSlotLiveRefusedHook(const char *pszErrorId, void *pvUser)
{
    TSTSLOTLIVEREFUSED *pState = (TSTSLOTLIVEREFUSED *)pvUser;
    RT_NOREF(pszErrorId);
    if (pState->fCalled)
        return;
    pState->fCalled = true;
    int rc = RTThreadCreate(&pState->hThreadEmt, tstSlotLiveRefusedThread, pState, 0 /*cbStack*/,
                            RTTHREADTYPE_DEFAULT, RTTHREADFLAGS_WAITABLE, "tstEmt");
    pState->fEmt = RT_SUCCESS(rc);
    if (RT_SUCCESS(rc))
    {
        /* Five seconds, of which it takes none where nothing is in its way. */
        for (uint32_t i = 0; i < 500 && !ASMAtomicReadBool(&pState->fDone); i++)
            RTThreadSleep(10);
        pState->fDoneInTime = ASMAtomicReadBool(&pState->fDone);
    }
}


/**
 * Saving the state of a VM which keeps running is refused while the device is
 * in the slot.  That is found by a thread which is no EMT, and the VM is told
 * of it, which such a thread has an EMT do and waits for.  The EMT can have
 * taken up something which the device asked to be done on an EMT, all of
 * which takes the lock of the slot: whoever refuses must not hold that lock
 * while the VM is being told, or the two wait for each other.
 */
static void tstSlotLiveStateRefused(void)
{
    RTTestISub("Hot-plug slot: a live state is refused while an EMT has work of the device to do");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));

        /* The device raises its INTx interrupt, and what there is to do for that on an EMT waits for one. */
        tstPdmSetRequestProcessing(false /*fAutomatic*/);
        uint32_t const cReqsBefore = tstPdmGetRequestCount();
        RTTESTI_CHECK_RC(tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_INTX_IRQ_INDEX, 0), VINF_SUCCESS);
        RTTESTI_CHECK_MSG(tstIntxWait(cReqsBefore, false /*fDeliver*/), ("the interrupt did not arrive\n"));

        /* The state is to be saved with the VM running on. */
        TSTSLOTLIVEREFUSED State;
        State.fCalled     = false;
        State.fEmt        = false;
        State.fDoneInTime = false;
        State.hThreadEmt  = NIL_RTTHREAD;
        State.fDone       = false;
        tstPdmSetRuntimeErrorHook(tstSlotLiveRefusedHook, &State);
        rc = tstPdmSaveStatePrep(true /*fLive*/);
        tstPdmSetRuntimeErrorHook(NULL, NULL);
        RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED, ("%Rrc\n", rc));
        RTTESTI_CHECK_MSG(State.fCalled, ("the VM was not told that its state can't be saved\n"));
        RTTESTI_CHECK_MSG(State.fEmt, ("no thread for the EMT\n"));
        RTTESTI_CHECK_MSG(State.fDoneInTime,
                          ("the EMT did not get done with what the device asked for while the VM was being told\n"));
        if (State.fEmt)
            RTTESTI_CHECK_RC(RTThreadWait(State.hThreadEmt, RT_MS_30SEC, NULL), VINF_SUCCESS);
        tstPdmProcessRequests();
        tstPdmSetRequestProcessing(true /*fAutomatic*/);

        /* The device is where it was and the guest has it. */
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
        RT_NOREF(pDevInsPort, pDevInsDev);
    }
    tstFixtureTeardown();
}


/**
 * @callback_method_impl{FNTSTPDMSTATEHOOK,
 *      Time passes between the preparations for loading a state and loading it.}
 */
static DECLCALLBACK(void) tstSlotStateDelayHook(void *pvUser)
{
    RT_NOREF(pvUser);
    RTThreadSleep(250);
}


/**
 * The host wants the device back, the guest is asked and takes its time, and
 * before that is over a saved state is loaded.  The device is in the slot again
 * afterwards.  The host asks again, which it does until it has the device, and
 * this has to be noticed although the thread watching out for it has seen the
 * device go meanwhile.
 */
static void tstSlotStateHostRequest(void)
{
    RTTestISub("Hot-plug slot: a state is loaded while the host waits for the device");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    void  *pvState = NULL;
    size_t cbState = 0;
    int rc = tstSlotStateSave(&Model, 1, NULL /*paLayouts*/, false /*fLive*/, &pvState, &cbState);
    if (RT_SUCCESS(rc))
    {
        PTSTVFIODEV pDev        = NULL;
        PPDMDEVINS  pDevInsPort = NULL;
        PPDMDEVINS  pDevInsDev  = NULL;
        g_cMsTstGuestRelease = 30 * RT_MS_1SEC;
        rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
        g_cMsTstGuestRelease = 0;
        if (RT_SUCCESS(rc))
        {
            tstSlotGuestEnableDevice();
            RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));

            /* The host wants the device back.  The guest is asked and does nothing about it for now. */
            tstVfioKrnlDevRequest(pDev);
            uint64_t const msStart = RTTimeMilliTS();
            while (   !(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_ATNB)
                   && RTTimeMilliTS() - msStart < RT_MS_5SEC)
                RTThreadSleep(1);
            RTTESTI_CHECK(tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_ATNB);
            RTTESTI_CHECK(tstVfioKrnlDevGetOpenCount(pDev) == 1);

            /* A state is loaded meanwhile, which takes a moment. */
            tstPdmSuspend();
            tstPdmSetStateHook(tstSlotStateDelayHook, NULL);
            RTTESTI_CHECK_RC(rc = tstPdmLoadState(pvState, cbState), VINF_SUCCESS);
            tstPdmSetStateHook(NULL, NULL);
            if (RT_SUCCESS(rc))
            {
                tstPdmResume();
                tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, pDev);

                /* The host asks again: the guest is asked again, lets go this time, and the host gets the device. */
                tstVfioKrnlDevRequest(pDev);
                RTTESTI_CHECK_MSG(tstSlotGuestLetGoWhenAsked(RT_MS_10SEC), ("the guest was not asked to let go of the device\n"));
                RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_10SEC), ("the host didn't get the device\n"));
                RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("the slot tells of a card after the host got the device\n"));
                tstSlotCheckEmpty(__LINE__, pDevInsPort);
            }
            RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
        }
        tstFixtureTeardown();
    }
    tstPdmFreeState(pvState);
}


/**
 * The host does not reset a device it is waiting for, it has it locked.  A guest
 * which lets go of the device switches the slot off, and that resets the device:
 * the reset of the function is refused then.  There is no point in asking for a
 * reset of the bus instead, which is refused for the same reason, and nothing of
 * this keeps the host from getting the device.
 */
static void tstSlotHostRequestReset(void)
{
    RTTestISub("Hot-plug slot: the host does not reset a device it waits for");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    g_cMsTstGuestRelease = RT_MS_1MIN;
    int rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    g_cMsTstGuestRelease = 0;
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
        uint32_t const cResetsBefore = tstVfioKrnlDevGetResetCount(pDev);

        /* The host wants the device back, the guest is asked and switches the slot off. */
        tstVfioKrnlDevRequest(pDev);
        RTTESTI_CHECK_MSG(tstSlotGuestLetGoWhenAsked(RT_MS_5SEC), ("the guest was not asked to let go of the device\n"));
        RTTESTI_CHECK_MSG(tstSlotWaitForRelease(pDev, RT_MS_10SEC), ("the host didn't get the device\n"));
        RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("the slot tells of a card after the host got the device\n"));

        /* The function was not reset, at most it was tried once, and the bus was left alone. */
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetResetCount(pDev) == cResetsBefore,
                          ("%u reset(s)\n", tstVfioKrnlDevGetResetCount(pDev) - cResetsBefore));
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetRefusedResetCount(pDev) <= 1,
                          ("%u reset(s) of the function refused\n", tstVfioKrnlDevGetRefusedResetCount(pDev)));
        RTTESTI_CHECK_MSG(tstVfioKrnlDevGetRefusedBusResetCount(pDev) == 0,
                          ("%u reset(s) of the bus asked for and refused\n", tstVfioKrnlDevGetRefusedBusResetCount(pDev)));

        tstSlotCheckEmpty(__LINE__, pDevInsPort);
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/*
 *
 * Random operations on a VM with a device in a hot-plug capable slot.
 *
 */

/**
 * What the random test of the slot goes by.
 */
typedef struct TSTSLOTFUZZ
{
    /** The interface of the passthrough device for the management. */
    PPDMIPCIPASSTHROUGHPORT pPort;
    /** The device instance of the root port. */
    PPDMDEVINS              pDevInsPort;
    /** Function 0 of the device of the fake kernel. */
    PTSTVFIODEV             pDev;
    /** Number of file descriptors the passthrough device has open with the device in the slot. */
    uint32_t                cFdsOccupied;
    /** The same with the slot empty, UINT32_MAX until that was seen. */
    uint32_t                cFdsEmpty;
    /** How much guest memory is mapped for DMA. */
    uint64_t                cbDmaMapped;
    /** Whether the host has reported an error of the device since a device was put into
     * the slot last, with a time configured for holding on to a device: the device which
     * was in the slot can be held on to, and it can be without its addresses. */
    bool                    fErrorSinceAttach;
} TSTSLOTFUZZ;


/**
 * Asks the passthrough device whether the device is in the slot.
 *
 * @returns true if it is, false if not.
 * @param   pFuzz               What the test goes by.
 * @param   pfInUse             Where to return whether the guest can reach it, optional.
 */
static bool tstSlotFuzzIsPresent(TSTSLOTFUZZ const *pFuzz, bool *pfInUse)
{
    bool fHotPlug = false;
    bool fPresent = false;
    bool fInUse   = false;
    int rc = pFuzz->pPort->pfnQueryState(pFuzz->pPort, &fHotPlug, &fPresent, &fInUse);
    if (rc != VINF_SUCCESS || !fHotPlug)
        RTTestIFailed("asking for the state: %Rrc, hot-plug %RTbool\n", rc, fHotPlug);
    if (pfInUse)
        *pfInUse = fInUse;
    return fPresent;
}


/**
 * Checks whether the root port has a device in its slot.  That is not what it
 * tells the guest: a device which was put in is not there for a guest which has
 * not taken note of the last one going, see tstPortSlotGoneAndBack().
 *
 * @returns true if the port has a device in its slot, false if not.
 * @param   pDevInsPort         The device instance of the root port.
 */
static bool tstSlotPortHasDevice(PPDMDEVINS pDevInsPort)
{
    PDEVPCIBUSCC const pBusCC = PDMINS_2_DATA_CC(pDevInsPort, PDEVPCIBUSCC);
    int const rcLock = pBusCC->pPciHlpR3->pfnLock(pDevInsPort, VERR_IGNORED);
    bool const fPresent = pBusCC->HotPlugSlot.fPresent;
    if (RT_SUCCESS(rcLock))
        pBusCC->pPciHlpR3->pfnUnlock(pDevInsPort);
    return fPresent;
}


/**
 * Waits for the thread of the passthrough device which watches what the host
 * wants to have taken the device out of the slot and to have told the root
 * port.  The slot telling the guest of no card is no sign of that: it tells of
 * none either while the guest was not told of the device yet.
 *
 * @param   pFuzz               What the test goes by.
 * @param   fHeld               Whether the device is held on to after an error
 *                              and stays open therefore.
 */
static void tstSlotFuzzWaitForEmpty(TSTSLOTFUZZ const *pFuzz, bool fHeld)
{
    uint64_t const msStart = RTTimeMilliTS();
    while (   (   !fHeld
               && tstVfioKrnlDevGetOpenCount(pFuzz->pDev) != 0)
           || tstSlotPortHasDevice(pFuzz->pDevInsPort)
           || (tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_PRES))
    {
        if (RTTimeMilliTS() - msStart >= RT_MS_10SEC)
        {
            RTTestIFailed("the device was not taken out of the slot\n");
            break;
        }
        RTThreadSleep(1);
    }
}


/**
 * Has the guest set the root port up for native hot-plug with the slot switched
 * on, and function 0 of the device in the slot if it finds one.
 */
static void tstSlotFuzzGuestSetup(void)
{
    tstPortGuestSetBusNumbers();
    tstPortGuestEnableMsi();
    tstPortCfgWrite(VBOX_PCI_BRIDGE_CONTROL, 0, 2);
    tstPortCfgWrite(TSTPORT_LNKCTL, 0, 2);
    tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED | TSTPORT_SLTCTL_ENABLES, 2);
    tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
    /* A device which was put in before the guest had taken note of the last one going is
       there for it when the time is up which the root port gives it after that. */
    tstPdmTimersFire();
    if (tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == TST_VENDOR_ID)
        tstSlotGuestEnableDevice();
}


/**
 * Has the guest set up MSI for function 0 of the device in the slot and the
 * device raise an interrupt, which has to arrive the way the guest set it up.
 *
 * @param   pDev                Function 0 of the device of the fake kernel.
 */
static void tstSlotFuzzCheckMsi(PTSTVFIODEV pDev)
{
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 16, 0, 4); /* No vector is masked. */
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 4,  UINT32_C(0xfee02000), 4);
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 8,  0, 4);
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 12, 0x4051, 2);
    uint32_t const fMsgCtrl = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2, 2);
    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSI_CAP_OFF + 2,
                      (fMsgCtrl & ~(uint32_t)VBOX_PCI_MSI_FLAGS_QSIZE) | VBOX_PCI_MSI_FLAGS_ENABLE, 2);

    uint32_t const cMsisBefore = tstPdmMsiGetCount();
    int rc = tstVfioKrnlDevTriggerIrq(pDev, VFIO_PCI_MSI_IRQ_INDEX, 0);
    TSTPDMMSI Msi;
    RT_ZERO(Msi);
    if (   RT_FAILURE(rc)
        || !tstPdmMsiWait(cMsisBefore + 1, RT_MS_5SEC)
        || !tstPdmMsiGetLast(&Msi)
        || Msi.uAddr != UINT64_C(0xfee02000)
        || Msi.uData != 0x4051)
        RTTestIFailed("the interrupt of the device did not arrive as the guest set it up (%Rrc, address %#RX64, data %#RX32)\n",
                      rc, Msi.uAddr, Msi.uData);
}


/**
 * Checks what has to hold for a passthrough device in a hot-plug capable slot
 * whatever the guest, the host and the management do.
 *
 * @returns true if all is well, false if not (test failure reported).
 * @param   pFuzz               What the test goes by.
 */
static bool tstSlotFuzzCheck(TSTSLOTFUZZ *pFuzz)
{
    /* The first access of the guest has what was left for an EMT to do done as well. */
    uint32_t const uSltSta  = tstPortCfgRead(TSTPORT_SLTSTA, 2);
    bool           fInUse   = false;
    bool const     fPresent = tstSlotFuzzIsPresent(pFuzz, &fInUse);

    /* A device which is held on to after an error is let go of by a thread of the passthrough
       device in its own time, so both numbers are taken until they are of one moment. */
    uint32_t cOpen = 0;
    uint32_t cFds  = 0;
    for (unsigned cTries = 0; cTries < 16; cTries++)
    {
        cOpen = tstVfioKrnlDevGetOpenCount(pFuzz->pDev);
        cFds  = tstVfioKrnlGetOpenFdCount();
        if (tstVfioKrnlDevGetOpenCount(pFuzz->pDev) == cOpen)
            break;
    }
    bool const fHeld = !fPresent && cOpen == 1 && pFuzz->fErrorSinceAttach;
    if (!fPresent && !fHeld && pFuzz->cFdsEmpty == UINT32_MAX)
        pFuzz->cFdsEmpty = cFds;

    const char *pszWhat = NULL;
    if (cOpen != (fPresent || fHeld ? 1U : 0U))
        pszWhat = "how often the device is open";
    else if (cFds != (fPresent || fHeld ? pFuzz->cFdsOccupied : pFuzz->cFdsEmpty))
        pszWhat = "the number of open file descriptors";
    else if (tstVfioKrnlGetDmaMappedBytes() != pFuzz->cbDmaMapped)
        pszWhat = "the guest memory mapped for DMA";
    else if (   RT_BOOL(uSltSta & VBOX_PCI_EXP_SLTSTA_PRES) != fPresent
             && (   !fPresent
                 || (   !tstPortGuestHasNotTakenNote(uSltSta)
                     && tstPdmTimersGetSetCount() == 0)))
        /* A device which is put in is not there for a guest which has not taken note of the last
           one going, and not before the time is up which the root port gives it after that. */
        pszWhat = "what the slot tells the guest about a device being there";
    else if (fInUse != (fPresent && devpciR3HotPlugSlotIsLinkUp(pFuzz->pDevInsPort)))
        pszWhat = "the device being in use";
    else if (!fPresent && tstPdmGetMmio2MappedCount() != 0)
        pszWhat = "memory of an absent device being mapped into the guest";
    else if (   (   !fPresent
                 || !(uSltSta & VBOX_PCI_EXP_SLTSTA_PRES))
             && tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) != UINT32_C(0xffff))
        pszWhat = "the guest finding a function of a device which is absent or which it was not told of";
    else if (tstVfioKrnlGetViolationCount() != 0)
        pszWhat = "requests to the kernel which are out of bounds";
    if (!pszWhat)
        return true;
    RTTestIFailed("wrong: %s (present %RTbool, in use %RTbool, open %u time(s), %u file descriptors, slot status %#RX32)\n",
                  pszWhat, fPresent, fInUse, cOpen, cFds, uSltSta);
    return false;
}


/**
 * Random operations of the guest, the host and the management on a VM with a
 * passthrough device in a hot-plug capable slot: accesses, devices which come
 * and go in every way there is, resets, and states which are saved and
 * loaded.  What has to hold is checked after each.
 *
 * With a time for holding on to a device after an error the host reported, the
 * host reports more errors and resets the bus of the device for half of them,
 * which leaves the device without its addresses and not answering until it is
 * said to answer again.  Everything else goes on while a device is held on to.
 *
 * @param   cMsHold             How long a device is held on to after an error, in
 *                              milliseconds, 0 for letting go of it at once.
 */
static void tstSlotFuzzWorker(uint32_t cMsHold)
{
    RTTestISub(cMsHold ? "Hot-plug slot: random operations with a device held on to after an error"
                       : "Hot-plug slot: random operations with devices coming and going");

    uint32_t    cOps  = 150 * 20;
    uint32_t    uSeed = cMsHold ? UINT32_C(0x20261114) : UINT32_C(0x20261113);
    const char *psz   = RTEnvGet("TSTDEVPCIVFIO_FUZZ_MODELS");
    if (psz)
        cOps = RT_MIN(RTStrToUInt32(psz), 5000) * 20;
    psz = RTEnvGet("TSTDEVPCIVFIO_FUZZ_SEED");
    if (psz)
        uSeed = RTStrToUInt32(psz);

    int rc = RTRandAdvCreateParkMiller(&g_hTstRand);
    RTTESTI_CHECK_RC(rc, VINF_SUCCESS);
    if (RT_FAILURE(rc))
        return;
    RTRandAdvSeed(g_hTstRand, uSeed);

    /* The device, and another kind of device which gets plugged in where it was now and then. */
    static TSTVFIODEVCFG   s_Model; /* Too big for the stack. */
    static TSTVFIODEVCFG   s_Other;
    static TSTLAYOUTVALUES s_Values;
    static TSTLAYOUTVALUES s_Values2;
    tstModelInitDefault(&s_Model);
    tstModelInitDefault(&s_Other);
    tstModelSetBar(&s_Other, 0, TST_BAR0_SIZE * 2, PCI_ADDRESS_SPACE_MEM);

    TSTSLOTFUZZ Fuzz;
    RT_ZERO(Fuzz);
    PPDMDEVINS  pDevInsDev   = NULL;
    void       *pvState      = NULL;
    size_t      cbState      = 0;
    uint32_t    cAttached    = 0;
    uint32_t    cTakenByHost = 0;
    uint32_t    cStatesSaved = 0;
    uint32_t    cStatesLoaded = 0;
    uint32_t    cInterrupts  = 0;
    g_cMsTstGuestRelease = 20;
    g_cMsTstErrorHold    = cMsHold;
    g_cMsTstErrorHoldMax = cMsHold * 5;
    rc = tstSlotFixtureSetup(&s_Model, 1, &Fuzz.pDev, &Fuzz.pDevInsPort, &pDevInsDev);
    g_cMsTstGuestRelease = 0;
    g_cMsTstErrorHold    = 0;
    g_cMsTstErrorHoldMax = 0;
    if (RT_SUCCESS(rc))
        Fuzz.pPort = tstDevGetPort(pDevInsDev);
    if (RT_SUCCESS(rc) && Fuzz.pPort)
    {
        Fuzz.cFdsOccupied = tstVfioKrnlGetOpenFdCount();
        Fuzz.cFdsEmpty    = UINT32_MAX;
        Fuzz.cbDmaMapped  = tstVfioKrnlGetDmaMappedBytes();
        RT_ZERO(s_Values);
        RTTESTI_CHECK_RC(Fuzz.pPort->pfnQueryLayout(Fuzz.pPort, 0, tstDevLayoutValue, &s_Values), VINF_SUCCESS);

        bool fKrnlThere = true;     /* Whether the host has the device. */
        bool fOtherKind = false;    /* Whether it is the other kind of device. */
        bool fSilent    = false;    /* Whether the device doesn't answer since the host has reset its bus. */
        for (uint32_t iOp = 0; iOp < cOps; iOp++)
        {
            uint32_t const cErrorsBefore = RTTestIErrorCount();
            /* Time passes: what the root port has a timer running for is due now and then. */
            if (tstRndChance(10))
                tstPdmTimersFire();
            bool           fInUse        = false;
            bool const     fPresent      = tstSlotFuzzIsPresent(&Fuzz, &fInUse);
            uint32_t const uOp           = tstRnd(0, 99);
            if (uOp < 22)
            {
                /* The guest writes to the root port, mostly at and around the PCI express capability.
                   The bus numbers are left alone, the checks need the secondary bus to be reachable. */
                static const unsigned s_acb[] = { 1, 2, 4 };
                unsigned const cb  = s_acb[tstRnd(0, 2)];
                uint32_t       off = tstRndChance(70)
                                   ? tstRnd(TSTPORT_EXP_CAP - 4, TSTPORT_EXP_CAP + TSTPORT_EXP_CAP_SIZE + 3)
                                   : tstRnd(0, 0x100 - cb);
                if (tstRndChance(80))
                    off &= ~(uint32_t)(cb - 1);
                if (   off + cb > VBOX_PCI_PRIMARY_BUS
                    && off <= VBOX_PCI_SUBORDINATE_BUS)
                    continue;
                tstPortCfgWrite(off, tstRndValue(), cb);
            }
            else if (uOp < 42)
            {
                /* The guest accesses the config space of what is behind the port.  The BARs are left
                   alone, the guest sets them up in its own time. */
                static const unsigned s_acb[] = { 1, 2, 4 };
                unsigned const cb     = s_acb[tstRnd(0, 2)];
                uint32_t const off    = tstRnd(0, (tstRndChance(70) ? 0x100 : 0x1000) - cb) & ~(uint32_t)(cb - 1);
                uint8_t const  uDevFn = tstRndChance(80) ? 0 : (uint8_t)tstRnd(1, 9);
                if (tstRndChance(50))
                    tstPdmPciCfgRead(TSTPORT_SEC_BUS, uDevFn, off, cb);
                else if (   off + cb <= VBOX_PCI_BASE_ADDRESS_0
                         || off >= VBOX_PCI_ROM_ADDRESS + 4)
                    tstPdmPciCfgWrite(TSTPORT_SEC_BUS, uDevFn, off, tstRndValue(), cb);
            }
            else if (uOp < 50)
            {
                /* The guest accesses the memory where it has put BAR0, whether something is there or not. */
                uint32_t u32 = tstRndValue();
                if (tstRndChance(50))
                    tstPdmPhysRead(TST_BAR0_ADDR + (tstRnd(0, TST_BAR0_SIZE / 4 - 1) * 4), &u32, sizeof(u32));
                else
                    tstPdmPhysWrite(TST_BAR0_ADDR + (tstRnd(0, TST_BAR0_SIZE / 4 - 1) * 4), &u32, sizeof(u32));
            }
            else if (uOp < 57)
            {
                /* The guest sets everything up, and reaches the device if there is one. */
                tstSlotFuzzGuestSetup();
                if (fPresent && fKrnlThere)
                {
                    RTTESTI_CHECK_MSG(tstSlotGuestReachesDevice(Fuzz.pDev), ("the guest doesn't reach the device in the slot\n"));
                    tstSlotFuzzCheckMsi(Fuzz.pDev);
                    cInterrupts++;
                }
            }
            else if (uOp < 61)
                /* The guest switches the power of the slot. */
                tstPortCfgWrite(TSTPORT_SLTCTL, tstPortCfgRead(TSTPORT_SLTCTL, 2) ^ VBOX_PCI_EXP_SLTCTL_PWRC, 2);
            else if (uOp < 64)
            {
                /* The guest lets go of the device if it was asked to. */
                if (tstPortCfgRead(TSTPORT_SLTSTA, 2) & VBOX_PCI_EXP_SLTSTA_ATNB)
                {
                    tstPortCfgWrite(TSTPORT_SLTSTA, VBOX_PCI_EXP_SLTSTA_ATNB, 2);
                    tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
                }
            }
            else if (uOp < 73)
            {
                /* The management puts the device into the slot.  Not one which doesn't answer:
                   what becomes of that is no matter of this test. */
                if (fSilent && !fPresent)
                    continue;
                rc = Fuzz.pPort->pfnAttach(Fuzz.pPort);
                if (fPresent)
                    RTTESTI_CHECK_MSG(rc == VERR_ALREADY_EXISTS, ("putting a device into the occupied slot: %Rrc\n", rc));
                else if (rc == VERR_RESOURCE_IN_USE && Fuzz.fErrorSinceAttach)
                { /* The device which was in the slot is held on to after an error. */ }
                else if (!fKrnlThere)
                    RTTESTI_CHECK_MSG(RT_FAILURE(rc), ("putting a device in which isn't there: %Rrc\n", rc));
                else if (fOtherKind)
                    RTTESTI_CHECK_MSG(rc == VERR_MISMATCH, ("putting another kind of device in: %Rrc\n", rc));
                else if (rc == VERR_IO_NOT_READY && Fuzz.fErrorSinceAttach)
                    /* The device was let go of while it didn't answer and is without its addresses since. */
                    RTTESTI_CHECK_MSG(!tstDevHostHasBar0Address(Fuzz.pDev), ("a device which has its addresses was refused as one without\n"));
                else
                {
                    RTTESTI_CHECK_MSG(rc == VINF_SUCCESS, ("putting the device in: %Rrc\n", rc));
                    RTTESTI_CHECK_MSG(tstDevHostHasBar0Address(Fuzz.pDev), ("a device without its addresses was put in\n"));
                    cAttached++;
                }
                if (rc == VINF_SUCCESS)
                    Fuzz.fErrorSinceAttach = false;
                if (cMsHold)
                    RTTESTI_CHECK_MSG(tstSlotFuzzIsPresent(&Fuzz, NULL) == (fPresent || rc == VINF_SUCCESS),
                                      ("after putting a device in (%Rrc)\n", rc));
                else
                    RTTESTI_CHECK_MSG(tstSlotFuzzIsPresent(&Fuzz, NULL) == (fPresent || (fKrnlThere && !fOtherKind)),
                                      ("after putting a device in (%Rrc)\n", rc));
            }
            else if (uOp < 81)
            {
                /* The management takes the device out, insisting or not. */
                bool const fForce = tstRndChance(50);
                rc = Fuzz.pPort->pfnDetach(Fuzz.pPort, 0 /*cMsWait*/, fForce);
                if (fInUse && !fForce)
                    RTTESTI_CHECK_MSG(rc == VERR_TIMEOUT && tstSlotFuzzIsPresent(&Fuzz, NULL), ("taking a device out which is in use: %Rrc\n", rc));
                else
                    RTTESTI_CHECK_MSG(rc == VINF_SUCCESS && !tstSlotFuzzIsPresent(&Fuzz, NULL), ("taking the device out: %Rrc\n", rc));
            }
            else if (uOp < 84)
            {
                /* The host wants the device back, or reports an error of it. */
                if (fPresent)
                {
                    if (tstRndChance(cMsHold ? 30 : 70))
                    {
                        tstVfioKrnlDevRequest(Fuzz.pDev);
                        tstSlotFuzzWaitForEmpty(&Fuzz, false /*fHeld*/);
                    }
                    else if (!cMsHold)
                    {
                        tstVfioKrnlDevSignalError(Fuzz.pDev);
                        tstSlotFuzzWaitForEmpty(&Fuzz, false /*fHeld*/);
                    }
                    else
                    {
                        /* The device is held on to, and for half of the errors the host resets its bus.
                           The guest has lost it when the slot tells of no card. */
                        if (tstRndChance(50))
                        {
                            tstVfioKrnlDevHostReset(Fuzz.pDev);
                            fSilent = true;
                        }
                        tstVfioKrnlDevSignalError(Fuzz.pDev);
                        Fuzz.fErrorSinceAttach = true;
                        tstSlotFuzzWaitForEmpty(&Fuzz, true /*fHeld*/);
                    }
                    cTakenByHost++;
                }
                else if (cMsHold && fKrnlThere && tstRndChance(50))
                    /* The host wants a device back which may be held on to. */
                    tstVfioKrnlDevRequest(Fuzz.pDev);
            }
            else if (uOp < 86)
            {
                /* The device gets unplugged. */
                if (fKrnlThere)
                {
                    tstVfioKrnlDevRemove(Fuzz.pDev);
                    if (fPresent)
                    {
                        tstSlotFuzzWaitForEmpty(&Fuzz, false /*fHeld*/);
                        cTakenByHost++;
                    }
                    fKrnlThere = false;
                }
            }
            else if (uOp < 90)
            {
                /* A device gets plugged in where none is, or another one where one is which the VM doesn't have.
                   Or the device which didn't answer does again. */
                if (fSilent && tstRndChance(50))
                {
                    tstVfioKrnlDevSetSilent(Fuzz.pDev, false);
                    fSilent = false;
                }
                else if (!fPresent)
                {
                    /* Nobody plugs another device in where the VM still has one. */
                    if (cMsHold)
                        RTTESTI_CHECK_MSG(tstSlotWaitForRelease(Fuzz.pDev, RT_MS_10SEC), ("a device stays held on to\n"));
                    fOtherKind = tstRndChance(25);
                    RTTESTI_CHECK_RC(tstVfioKrnlDevReplace(Fuzz.pDev, fOtherKind ? &s_Other : &s_Model), VINF_SUCCESS);
                    fKrnlThere = true;
                    fSilent    = false;
                }
            }
            else if (uOp < 92)
            {
                /* A reset of the VM, usually followed by the guest setting things up again. */
                tstPdmReset();
                if (tstRndChance(90))
                    tstSlotFuzzGuestSetup();
            }
            else if (uOp < 94)
            {
                /* The VM is suspended for a while, during which the management is at it. */
                tstPdmSuspend();
                if (tstRndChance(50) && !fSilent)
                {
                    if (Fuzz.pPort->pfnAttach(Fuzz.pPort) == VINF_SUCCESS)
                        Fuzz.fErrorSinceAttach = false;
                }
                else
                    Fuzz.pPort->pfnDetach(Fuzz.pPort, 0 /*cMsWait*/, true /*fForce*/);
                tstPdmResume();
            }
            else if (uOp < 97)
            {
                /* The state is saved or the VM is teleported: with the slot empty only. */
                void  *pvNew = NULL;
                size_t cbNew = 0;
                rc = tstPdmSaveState(tstRndChance(50) /*fLive*/, &pvNew, &cbNew);
                if (fPresent)
                    RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED && !pvNew, ("saving with the device in the slot: %Rrc\n", rc));
                else
                {
                    RTTESTI_CHECK_MSG(rc == VINF_SUCCESS, ("saving with the slot empty: %Rrc - %s\n", rc, tstPdmGetLastError()));
                    if (RT_SUCCESS(rc))
                    {
                        tstPdmFreeState(pvState);
                        pvState = pvNew;
                        cbState = cbNew;
                        pvNew   = NULL;
                        cStatesSaved++;
                    }
                }
                tstPdmFreeState(pvNew);
                if (!tstPdmIsRunning())
                    tstPdmResume();
            }
            else if (uOp < 99)
            {
                /* A state which was saved before is loaded.  The memory of the device, if there is one,
                   stays as it is, and a device which was in the slot is in it again afterwards. */
                if (pvState)
                {
                    uint32_t * const pau32Bar0 = fKrnlThere
                                               ? (uint32_t *)tstVfioKrnlDevGetRegionPtr(Fuzz.pDev, VFIO_PCI_BAR0_REGION_INDEX) : NULL;
                    for (uint32_t i = 0; pau32Bar0 && i < TST_BAR0_SIZE / sizeof(uint32_t); i++)
                        pau32Bar0[i] = UINT32_C(0xfeed0000) + i;

                    tstPdmSuspend();
                    rc = tstPdmLoadState(pvState, cbState);
                    RTTESTI_CHECK_MSG(rc == VINF_SUCCESS, ("loading: %Rrc - %s\n", rc, tstPdmGetLastError()));
                    if (RT_FAILURE(rc))
                        break;
                    tstPdmResume();
                    cStatesLoaded++;

                    for (uint32_t i = 0; pau32Bar0 && i < TST_BAR0_SIZE / sizeof(uint32_t); i++)
                        if (pau32Bar0[i] != UINT32_C(0xfeed0000) + i)
                        {
                            RTTestIFailed("loading has changed the memory of the device at %#x\n", i * 4);
                            break;
                        }
                    RTTESTI_CHECK_MSG(tstSlotFuzzIsPresent(&Fuzz, NULL) == fPresent, ("after loading, was present: %RTbool\n", fPresent));
                }
            }
            else
            {
                /* The layout is what it was whatever has happened. */
                RT_ZERO(s_Values2);
                RTTESTI_CHECK_RC(Fuzz.pPort->pfnQueryLayout(Fuzz.pPort, 0, tstDevLayoutValue, &s_Values2), VINF_SUCCESS);
                RTTESTI_CHECK_MSG(!memcmp(&s_Values, &s_Values2, sizeof(s_Values)), ("the layout has changed\n"));
            }

            if (   !tstSlotFuzzCheck(&Fuzz)
                || RTTestIErrorCount() != cErrorsBefore)
            {
                RTTestIFailureDetails("operation %u (kind %u) with seed %#RX32 failed; run with TSTDEVPCIVFIO_FUZZ_SEED=%u to get it again\n",
                                      iOp, uOp, uSeed, uSeed);
                break;
            }
        }
        RTTestIPrintf(RTTESTLVL_ALWAYS,
                      "%u operation(s) with seed %#RX32: device put in %u time(s), taken by the host %u time(s), "
                      "%u state(s) saved, %u loaded, %u interrupt(s) of the device\n",
                      cOps, uSeed, cAttached, cTakenByHost, cStatesSaved, cStatesLoaded, cInterrupts);
    }
    tstPdmFreeState(pvState);
    tstFixtureTeardown();

    RTRandAdvDestroy(g_hTstRand);
    g_hTstRand = NIL_RTRAND;
}


/**
 * The random operations on a VM with a device in a hot-plug capable slot, once
 * with a device being let go of at once when the host reports an error of it,
 * and once with it being held on to.
 */
static void tstSlotFuzz(void)
{
    tstSlotFuzzWorker(0 /*cMsHold*/);
    tstSlotFuzzWorker(30 /*cMsHold*/);
}


/**
 * The order of PCI addresses, which the configuration of a VM is built in for the
 * functions of the devices of the host: the domain counts first, and of two
 * addresses only one is before the other.
 */
static void tstHostAddressOrder(void)
{
    RTTestISub("Order of PCI addresses");

    static const struct
    {
        uint16_t u16Domain;
        int      iBus;
        int      iDevice;
        int      iFn;
    } s_aAddrs[] =
    {   /* In ascending order. */
        { 0x0000, 0x00, 0x1f, 7 },
        { 0x0000, 0x05, 0x00, 0 },
        { 0x0000, 0x05, 0x00, 1 },
        { 0x0000, 0x05, 0x01, 0 },
        { 0x0000, 0x06, 0x00, 0 },
        { 0x0001, 0x00, 0x00, 0 },
        { 0x0001, 0x03, 0x00, 0 },
        { 0x0002, 0x00, 0x02, 0 },
    };
    for (uint32_t i = 0; i < RT_ELEMENTS(s_aAddrs); i++)
        for (uint32_t j = 0; j < RT_ELEMENTS(s_aAddrs); j++)
        {
            PCIBusAddress const First(s_aAddrs[i].u16Domain, s_aAddrs[i].iBus, s_aAddrs[i].iDevice, s_aAddrs[i].iFn);
            PCIBusAddress const Second(s_aAddrs[j].u16Domain, s_aAddrs[j].iBus, s_aAddrs[j].iDevice, s_aAddrs[j].iFn);
            if ((First < Second) != (i < j))
                RTTestIFailed("address %u is %s address %u", i, First < Second ? "before" : "not before", j);
        }
}


/**
 * An access to the config space through the MCFG region gets to the bus and
 * to the device with the size it has.  Nothing but one, two and four bytes is
 * read or written: an access of another size comes back at once and changes
 * nothing, for the device and for the port with the hot-plug capable slot.
 */
static void tstCfgAccessSizes(void)
{
    RTTestISub("Config space accesses of other sizes than 1, 2 and 4 bytes");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(&Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));

        static unsigned const s_acbAccess[] = { 5, 8, 16, 255, 256, 512, _1K };
        static uint32_t const s_aoffRegs[]  = { VBOX_PCI_VENDOR_ID, VBOX_PCI_COMMAND, VBOX_PCI_BASE_ADDRESS_0, TST_MSI_CAP_OFF,
                                                TST_EXP_CAP_OFF, TSTPORT_SLTCTL, 0xfc };
        static uint8_t        s_abBuf[_1K];
        RTGCPHYS const        aGCPhysCfg[2] =
        {
            TSTPDM_MCFG_BASE + ((RTGCPHYS)TSTPORT_SEC_BUS << 20),   /* The device in the slot. */
            TSTPDM_MCFG_BASE + ((RTGCPHYS)TSTPORT_DEVFN << 12)      /* The port. */
        };
        uint32_t              aau32Before[2][64];
        for (unsigned iWho = 0; iWho < RT_ELEMENTS(aGCPhysCfg); iWho++)
            for (unsigned i = 0; i < RT_ELEMENTS(aau32Before[0]); i++)
            {
                aau32Before[iWho][i] = 0;
                RTTESTI_CHECK_RC(tstPdmPhysRead(aGCPhysCfg[iWho] + i * 4, &aau32Before[iWho][i], sizeof(uint32_t)), VINF_SUCCESS);
            }

        /* What comes back for such an access is up to the bus.  It has to come back, and to leave things as they are. */
        for (unsigned iWho = 0; iWho < RT_ELEMENTS(aGCPhysCfg); iWho++)
            for (unsigned iReg = 0; iReg < RT_ELEMENTS(s_aoffRegs); iReg++)
                for (unsigned iSize = 0; iSize < RT_ELEMENTS(s_acbAccess); iSize++)
                {
                    memset(s_abBuf, 0xa5, sizeof(s_abBuf));
                    tstPdmPhysRead(aGCPhysCfg[iWho] + s_aoffRegs[iReg], s_abBuf, s_acbAccess[iSize]);
                    memset(s_abBuf, 0, sizeof(s_abBuf));
                    tstPdmPhysWrite(aGCPhysCfg[iWho] + s_aoffRegs[iReg], s_abBuf, s_acbAccess[iSize]);
                }

        for (unsigned iWho = 0; iWho < RT_ELEMENTS(aGCPhysCfg); iWho++)
            for (unsigned i = 0; i < RT_ELEMENTS(aau32Before[0]); i++)
            {
                uint32_t u32 = 0;
                RTTESTI_CHECK_RC(tstPdmPhysRead(aGCPhysCfg[iWho] + i * 4, &u32, sizeof(u32)), VINF_SUCCESS);
                if (u32 != aau32Before[iWho][i])
                    RTTestIFailed("%s: config space offset %#x is %#RX32, was %#RX32\n",
                                  iWho == 0 ? "device" : "port", i * 4, u32, aau32Before[iWho][i]);
            }
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * The guest enables decoding and bus mastering with a write to the command
 * register which the device doesn't take, as the host has lost the device and
 * has not told yet.  What the device was not told it doesn't do: the guest
 * gets no mapping of the BAR and reads the register as it was.
 */
static void tstCmdRegDeviceRefuses(void)
{
    RTTestISub("Command register, the device doesn't take the write");

    TSTVFIODEVCFG Model;
    tstModelInitDefault(&Model);
    PTSTVFIODEV pDev = NULL;
    int rc = tstFixtureSetup(&Model, 1, &pDev, NULL);
    RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("pci-vfio: %Rrc - %s\n", rc, tstPdmGetLastError()));
    if (RT_SUCCESS(rc))
    {
        tstPdmPowerOn();
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_BASE_ADDRESS_0, TST_BAR0_ADDR, 4);
        uint16_t const fActive = VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER;

        /* Nothing is enabled, and the device takes nothing. */
        tstVfioKrnlDevSetGone(pDev, true);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
        RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("BAR0 is mapped into the guest\n"));
        tstVfioKrnlDevSetGone(pDev, false);
        uint32_t u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 2);
        RTTESTI_CHECK_MSG(!(u32 & fActive), ("command register %#RX32\n", u32));
        RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("BAR0 is mapped into the guest\n"));

        /* The device takes it: enabled, mapped. */
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER, 2);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 2);
        RTTESTI_CHECK_MSG((u32 & fActive) == (VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER), ("command register %#RX32\n", u32));
        RTTESTI_CHECK_MSG(tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("BAR0 is not mapped into the guest\n"));

        /* What is enabled stays as it is when the device doesn't take a write which changes
           nothing about it, and what the guest disables is disabled for the guest. */
        tstVfioKrnlDevSetGone(pDev, true);
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, fActive, 2);
        RTTESTI_CHECK_MSG(tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("BAR0 is not mapped into the guest\n"));
        tstPdmPciCfgWrite(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 0, 2);
        RTTESTI_CHECK_MSG(!tstPdmIsMmio2Mapped(TST_BAR0_ADDR), ("BAR0 is mapped into the guest\n"));
        tstVfioKrnlDevSetGone(pDev, false);
        u32 = tstPdmPciCfgRead(0, TST_PCI_DEVFN, VBOX_PCI_COMMAND, 2);
        RTTESTI_CHECK_MSG(!(u32 & fActive), ("command register %#RX32\n", u32));
    }
    tstFixtureTeardown();
}


/**
 * The ROM of a device is copied into memory of the VM process, as much of it
 * as the device says it has.  A device whose ROM has a size no layout can
 * have is not passed through.
 */
static void tstRomSize(void)
{
    RTTestISub("ROM of a size which is not passed through");

    static TSTVFIODEVCFG  s_Model; /* Too big for the stack. */
    static uint64_t const s_acbRom[] = { _64K, _64K + _4K, _512M };
    for (unsigned iVariant = 0; iVariant < RT_ELEMENTS(s_acbRom); iVariant++)
    {
        tstModelInitDefault(&s_Model);
        s_Model.aRegions[VFIO_PCI_ROM_REGION_INDEX].cb     = s_acbRom[iVariant];
        s_Model.aRegions[VFIO_PCI_ROM_REGION_INDEX].fFlags = VFIO_REGION_INFO_FLAG_READ;
        PTSTVFIODEV pDev = NULL;
        int rc = tstFixtureSetup(&s_Model, 1, &pDev, NULL);
        if (iVariant == 0)
            RTTESTI_CHECK_MSG(RT_SUCCESS(rc), ("ROM of %#RX64 bytes: %Rrc - %s\n", s_acbRom[iVariant], rc, tstPdmGetLastError()));
        else
        {
            RTTESTI_CHECK_MSG(rc == VERR_NOT_SUPPORTED,
                              ("ROM of %#RX64 bytes: %Rrc - %s\n", s_acbRom[iVariant], rc, tstPdmGetLastError()));
            RTTESTI_CHECK_MSG(strstr(tstPdmGetLastError(), "ROM") != NULL,
                              ("ROM of %#RX64 bytes, the message: %s\n", s_acbRom[iVariant], tstPdmGetLastError()));
        }
        tstFixtureTeardown();
    }
}


/**
 * What tstSlotAttachErrorHook() goes by.
 */
typedef struct TSTSLOTATTACHERROR
{
    /** The function whose config space gets read while the device is put into the slot. */
    PTSTVFIODEV         pDevRead;
    /** The function the host reports an error of at that moment. */
    PTSTVFIODEV         pDevError;
    /** Whether the error was reported. */
    bool volatile       fReported;
} TSTSLOTATTACHERROR;


/**
 * @callback_method_impl{FNTSTVFIOCFGREAD, Has the host report an error of one
 *      function at the first read from the config space of another one.}
 */
static DECLCALLBACK(void) tstSlotAttachErrorHook(PTSTVFIODEV pDev, uint32_t offReg, size_t cb, void *pvUser)
{
    TSTSLOTATTACHERROR *pState = (TSTSLOTATTACHERROR *)pvUser;
    RT_NOREF(offReg, cb);
    if (   pDev == pState->pDevRead
        && !ASMAtomicXchgBool(&pState->fReported, true))
        tstVfioKrnlDevSignalError(pState->pDevError);
}


/**
 * The host reports an error of a device which is just being put into the
 * slot: its first function is in, the second one is on its way.  The error is
 * about the device which is in the slot when that is done, and the device goes
 * for it, all of it.  The device before it was taken out by the management,
 * which is not the thread watching the notifications of the host.
 */
static void tstSlotAttachErrorMeanwhile(void)
{
    RTTestISub("Hot-plug slot: an error of a device which is just being put into the slot");

    TSTVFIODEVCFG aModels[2];
    tstModelInit(&aModels[0], "/dev/vfio/devices/vfio0", 0x03 /* display */, 0x80 /* other */);
    tstModelInit(&aModels[1], "/dev/vfio/devices/vfio1", 0x04 /* multimedia */, 0x03 /* audio device */);
    tstModelSetU16(&aModels[1], VBOX_PCI_DEVICE_ID, TST_DEVICE_ID + 1);
    for (uint32_t i = 0; i < RT_ELEMENTS(aModels); i++)
    {
        tstModelSetBar(&aModels[i], 0, _64K, PCI_ADDRESS_SPACE_MEM);
        tstModelAddExpCap(&aModels[i], TST_EXP_CAP_OFF);
    }

    PTSTVFIODEV apDevs[2]   = { NULL, NULL };
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(aModels, RT_ELEMENTS(aModels), apDevs, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(apDevs[0]));

        for (unsigned iRound = 0; iRound < 3; iRound++)
        {
            /* Out, by the management. */
            tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_EMPTY | TSTPORT_SLTCTL_ENABLES, 2);
            RTTESTI_CHECK_RC(tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(   tstVfioKrnlDevGetOpenCount(apDevs[0]) == 0
                              && tstVfioKrnlDevGetOpenCount(apDevs[1]) == 0, ("round %u\n", iRound));
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);

            /* In again, with the host reporting an error of the first function while the second one is put in. */
            TSTSLOTATTACHERROR State;
            State.pDevRead  = apDevs[1];
            State.pDevError = apDevs[0];
            State.fReported = false;
            tstVfioKrnlSetCfgReadHook(tstSlotAttachErrorHook, &State);
            rc = tstDevSlotAttach(pDevInsDev);
            tstVfioKrnlSetCfgReadHook(NULL, NULL);
            RTTESTI_CHECK_MSG(rc == VINF_SUCCESS, ("round %u: %Rrc\n", iRound, rc));
            RTTESTI_CHECK_MSG(State.fReported, ("round %u: no error was reported while the device was put in\n", iRound));

            /* The device goes for that error, and the guest finds the slot empty. */
            RTTESTI_CHECK_MSG(tstSlotWaitForRelease(apDevs[0], RT_MS_5SEC), ("round %u: the first function stays in use\n", iRound));
            RTTESTI_CHECK_MSG(tstSlotWaitForRelease(apDevs[1], RT_MS_5SEC), ("round %u: the second function stays in use\n", iRound));
            RTTESTI_CHECK_MSG(tstSlotWaitForEmpty(RT_MS_5SEC), ("round %u: the slot still tells of a card\n", iRound));
            RTTESTI_CHECK_MSG(tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, VBOX_PCI_VENDOR_ID, 2) == UINT32_C(0xffff), ("round %u\n", iRound));
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);

            /* It can be put in again, and the guest gets it. */
            RTTESTI_CHECK_MSG(tstDevSlotAttach(pDevInsDev) == VINF_SUCCESS, ("round %u\n", iRound));
            tstSlotCheckDeviceArrived(__LINE__, pDevInsPort, apDevs[0]);
        }
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


/**
 * What the threads of tstSlotAttachUnderLoad() go by.
 */
typedef struct TSTSLOTATTACHLOAD
{
    /** Where the guest has the MSI-X table. */
    RTGCPHYS            GCPhysTable;
    /** Where the guest has the pending bit array. */
    RTGCPHYS            GCPhysPba;
    /** Number of vectors. */
    uint32_t            cVectors;
    /** Set when the threads are to end. */
    bool volatile       fStop;
    /** Counts the accesses. */
    uint64_t volatile   cAccesses;
} TSTSLOTATTACHLOAD;


/**
 * @callback_method_impl{FNRTTHREAD, Plays a virtual CPU of a guest which keeps
 *      reading and writing its MSI-X table and reading the pending bits.}
 */
static DECLCALLBACK(int) tstSlotAttachUnderLoadThread(RTTHREAD hThreadSelf, void *pvUser)
{
    TSTSLOTATTACHLOAD *pLoad = (TSTSLOTATTACHLOAD *)pvUser;
    RT_NOREF(hThreadSelf);
    for (uint32_t i = 0; !ASMAtomicReadBool(&pLoad->fStop); i++)
    {
        uint32_t const idxVector = (i / 4) % pLoad->cVectors;
        uint32_t       u32       = i;
        uint64_t       u64       = 0;
        switch (i % 4)
        {
            case 0:  /* The message data. */
                tstPdmPhysWrite(pLoad->GCPhysTable + idxVector * 16 + 8, &u32, sizeof(u32));
                break;
            case 1:  /* The message address. */
                tstPdmPhysRead(pLoad->GCPhysTable + idxVector * 16, &u64, sizeof(u64));
                break;
            case 2:  /* The vector control: masked, unmasked. */
                u32 = (i / 4) & 1;
                tstPdmPhysWrite(pLoad->GCPhysTable + idxVector * 16 + 12, &u32, sizeof(u32));
                break;
            default: /* The pending bits. */
                tstPdmPhysRead(pLoad->GCPhysPba, &u64, sizeof(u64));
                break;
        }
        ASMAtomicIncU64(&pLoad->cAccesses);
    }
    return VINF_SUCCESS;
}


/**
 * A device is taken out of the slot and put in again, over and over, while
 * other virtual CPUs of the guest are at the MSI-X table and the pending bits.
 * Nobody waits for an access which is on its way when the device goes, so it
 * can still be on its way when the next one is put in.  The table and the
 * pending bits the guest gets stay what they are for that, and work for the
 * device which is in the slot at the end.
 */
static void tstSlotAttachUnderLoad(void)
{
    RTTestISub("Hot-plug slot: a device is put in while the guest is at the MSI-X table");

    uint16_t const       cVectors = 8;
    uint32_t const       offTable = _8K;
    uint32_t const       offPba   = _8K + _4K;
    static TSTVFIODEVCFG s_Model; /* Too big for the stack. */
    tstModelInit(&s_Model, TST_VFIO_NODE, 0x01 /* mass storage */, 0x08 /* non-volatile memory */);
    tstModelSetBar(&s_Model, 0, TST_BAR0_SIZE, PCI_ADDRESS_SPACE_MEM);
    tstModelAddExpCap(&s_Model, TST_EXP_CAP_OFF);
    tstModelAddMsixCap(&s_Model, TST_MSIX_CAP_OFF, cVectors, 0 /*iBar*/, offTable, offPba);

    PTSTVFIODEV pDev        = NULL;
    PPDMDEVINS  pDevInsPort = NULL;
    PPDMDEVINS  pDevInsDev  = NULL;
    int rc = tstSlotFixtureSetup(&s_Model, 1, &pDev, &pDevInsPort, &pDevInsDev);
    if (RT_SUCCESS(rc))
    {
        tstSlotGuestEnableDevice();
        RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
        uint32_t const fMsixCtrl = tstPdmPciCfgRead(TSTPORT_SEC_BUS, 0, TST_MSIX_CAP_OFF + 2, 2);

        /* What is left to do on an EMT about a device which went is done when this says so:
           until then the guest has its way to the table, like a virtual CPU which got there
           before the device went. */
        tstPdmSetRequestProcessing(false /*fAutomatic*/);

        /* The guest doesn't ask for interrupts of the slot here: what gets to the interrupt
           controller is kept for a look up to a number only, and the interrupt of the device
           at the end is to be among that. */
        tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED, 2);
        tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);

        TSTSLOTATTACHLOAD Load;
        Load.GCPhysTable = TST_BAR0_ADDR + offTable;
        Load.GCPhysPba   = TST_BAR0_ADDR + offPba;
        Load.cVectors    = cVectors;
        Load.fStop       = false;
        Load.cAccesses   = 0;
        RTTHREAD ahThreads[12];
        for (unsigned i = 0; i < RT_ELEMENTS(ahThreads); i++)
        {
            ahThreads[i] = NIL_RTTHREAD;
            RTTESTI_CHECK_RC(RTThreadCreate(&ahThreads[i], tstSlotAttachUnderLoadThread, &Load, 0 /*cbStack*/,
                                            RTTHREADTYPE_DEFAULT, RTTHREADFLAGS_WAITABLE, "tstVcpu"), VINF_SUCCESS);
        }

        uint64_t const msStart = RTTimeMilliTS();
        uint32_t       cRounds = 0;
        while (   cRounds < 2000
               && (   cRounds < 40
                   || RTTimeMilliTS() - msStart < 2500))
        {
            /* Out from under the guest, and in again at once. */
            rc = tstDevSlotDetach(pDevInsDev, 0 /*cMsWait*/, true /*fForce*/);
            if (rc == VINF_SUCCESS)
                rc = tstDevSlotAttach(pDevInsDev);
            tstPdmProcessRequests();
            if (rc != VINF_SUCCESS)
            {
                RTTestIFailed("round %u: %Rrc - %s\n", cRounds, rc, tstPdmGetLastError());
                break;
            }

            /* The guest takes the device. */
            tstPortCfgWrite(TSTPORT_SLTCTL, TSTPORT_SLTCTL_OCCUPIED, 2);
            tstPortCfgWrite(TSTPORT_SLTSTA, tstPortCfgRead(TSTPORT_SLTSTA, 2), 2);
            tstSlotGuestEnableDevice();
            cRounds++;
        }

        ASMAtomicWriteBool(&Load.fStop, true);
        for (unsigned i = 0; i < RT_ELEMENTS(ahThreads); i++)
            if (ahThreads[i] != NIL_RTTHREAD)
                RTTESTI_CHECK_RC(RTThreadWait(ahThreads[i], RT_MS_30SEC, NULL), VINF_SUCCESS);
        tstPdmProcessRequests();
        tstPdmSetRequestProcessing(true /*fAutomatic*/);
        RTTestIPrintf(RTTESTLVL_ALWAYS, "%u rounds, %RU64 accesses to the table and the pending bits\n",
                      cRounds, ASMAtomicReadU64(&Load.cAccesses));
        RTTESTI_CHECK(ASMAtomicReadU64(&Load.cAccesses) > 0);

        /* The device which is in the slot now is the guest's, with its table. */
        if (rc == VINF_SUCCESS)
        {
            RTTESTI_CHECK(tstSlotGuestReachesDevice(pDev));
            tstGuestWriteMsixEntry(Load.GCPhysTable, 3, UINT32_C(0x4711), false /*fMasked*/);
            uint32_t au32Entry[4] = { 0, 0, 0, 0 };
            for (unsigned i = 0; i < RT_ELEMENTS(au32Entry); i++)
                RTTESTI_CHECK_RC(tstPdmPhysRead(Load.GCPhysTable + 3 * 16 + i * 4, &au32Entry[i], sizeof(uint32_t)), VINF_SUCCESS);
            RTTESTI_CHECK_MSG(   au32Entry[0] == UINT32_C(0xfee00000)
                              && au32Entry[1] == 0
                              && au32Entry[2] == UINT32_C(0x4711)
                              && au32Entry[3] == 0,
                              ("entry 3 of the table: %#RX32 %#RX32 %#RX32 %#RX32\n",
                               au32Entry[0], au32Entry[1], au32Entry[2], au32Entry[3]));
            tstPdmPciCfgWrite(TSTPORT_SEC_BUS, 0, TST_MSIX_CAP_OFF + 2, fMsixCtrl | VBOX_PCI_MSIX_FLAGS_ENABLE, 2);
            tstMsixTriggerAndCheck(pDev, 3, UINT32_C(0x4711));
        }
        RTTESTI_CHECK(tstVfioKrnlGetViolationCount() == 0);
    }
    tstFixtureTeardown();
}


int main()
{
    RTTEST hTest;
    RTEXITCODE rcExit = RTTestInitAndCreate("tstDevPciVfio", &hTest);
    if (rcExit != RTEXITCODE_SUCCESS)
        return rcExit;
    RTTestBanner(hTest);

    tstBasics();
    tstMsi();
    tstMsiVectorCount();
    tstMsixDedicatedBar();
    tstMsixSharedBar();
    tstMsiSmallLayout();
    tstMsiMasking();
    tstCfgWriteWidths();
    tstCfgAccessSizes();
    tstCapsDescending();
    tstCapsLoop();
    tstExtCapsLoop();
    tstMultiFunction();
    tstUnmappableBar();
    tstResetMsi();
    tstResetMsix();
    tstUnknownNode();
    tstExecEngine();
    tstDmaMapFailure();
    tstIoBarAndSilentDevice();
    tstVga();
    tstLostAddresses();
    tstQuirkConfigRange();
    tstReadOnlyBar();
    tstFdsNotInherited();
    tstInterceptMmio();
    tstUnsuitableDevices();
    tstUnsafeInterrupts();
    tstHostAddress();
    tstHostAddressOrder();
    tstCmdRegOrder();
    tstCmdRegDeviceRefuses();
    tstRomSize();
    tstResetFallback();
    tstTrappedAccessMappingGone();
    tstDuplicateCaps();
    tstLegacy();
    tstRemoval();
    tstRemovalWhileWriting();
    tstRemovalOtherCases();
    tstRemovalUnderLoad();
    tstSavedState();
    tstSuspendResume();
    tstIrqHostShortOfVectors();
    tstIntxAskDelay();
    tstIntx();
    tstIntxWhileSetupChanges();
    tstPortRegisters();
    tstPortSlotEvents();
    tstPortSlotInsert();
    tstPortSlotGoneAndBack();
    tstPortDevice();
    tstPortSavedState();
    tstSlotPower();
    tstSlotDetach();
    tstSlotHostRequest();
    tstSlotPowerOffHostRequest();
    tstDestructWaitsForWatcher();
    tstSlotAttach();
    tstSlotAttachErrorMeanwhile();
    tstSlotIrqLeftOver();
    tstSlotStartEmpty();
    tstSlotUnsafeInterrupts();
    tstSlotUnsafeInterruptsLegacy();
    tstSlotVga();
    tstSlotLostAddresses();
    tstErrorHold();
    tstSlotErrorHold();
    tstSlotSavedState();
    tstSlotSavedStateRefused();
    tstSlotStateHostRequest();
    tstSlotInterface();
    tstSlotHostRequestReset();
    tstSlotLiveStateRefused();
    tstSlotAttachUnderLoad();
    tstFuzz();
    tstPortFuzz();
    tstSlotFuzz();

    return RTTestSummaryAndDestroy(hTest);
}
