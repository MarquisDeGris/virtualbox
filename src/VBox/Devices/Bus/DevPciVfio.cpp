/* $Id: DevPciVfio.cpp 115384 2026-10-17 13:31:43Z aleksey.ilyushin@oracle.com $ */
/** @file
 * PCI passthrough device emulation using VFIO/IOMMUFD.
 */

/*
 * Copyright (C) 2026 Oracle and/or its affiliates.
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


/** @page   pg_dev_vfio     DevPciVfio - VFIO based PCI passthrough
 *
 * This device emulation utilizes the VFIO framework on Linux and allows passing
 * through real PCI Express devices to the guest, including support for Graphics
 * Processing Units (GPUs).
 *
 * Not that this in early stages and has a few shortcomings currently.
 *
 * @section sec_dev_vfio_shortcomings
 *
 * The emulation supports MSI and MSI-X interrupts, and the legacy INTx style in a
 * way which is good for devices which interrupt now and then.  VFIO masks the INTx
 * interrupt of a device when it passes one on, to prevent an interrupt storm on the
 * host, and wants it unmasked once the guest has dealt with it.  We lack a callback
 * from the I/O APIC about the EOI of the guest, so the device doesn't know when
 * that is.  The guest therefore gets a pulse on the interrupt line for each
 * interrupt instead of a line which stays raised, and the device is asked again a
 * moment later, which is what unmasking comes to: a device which still has an
 * interrupt says so at once and the guest gets another pulse.  The time until the
 * device is asked again grows as long as it keeps saying so.  See pciVfioIrqPoller().
 * A device with many interrupts is better off with MSI or MSI-X.
 *
 * The state of the device can't be saved, and never will be as we can't capture the PCIe device
 * state and replay it when resuming. Saving the state of the VM and teleporting it are refused
 * while the device is part of the VM, and a saved state isn't loaded into a VM which has the
 * device, as it can only have been made without it. A device in a hot-plug capable slot is the
 * exception: the state can be saved while the slot is empty, see @ref sec_dev_vfio_hotplug.
 *
 * @section sec_dev_vfio_guest_view     What the guest gets to see
 *
 * The config space is assembled from what the device has: the identification registers, the BARs
 * with their sizes and types, and the capabilities this emulation knows how to deal with. Each
 * config space byte is either emulated, passed through to the device or not there for the guest;
 * capabilities which are not handled are left out of the capability list. A device whose
 * capability lists loop or overlap is refused.
 *
 * The MSI capability is emulated with the layout it has on the device. MSI-X is emulated with a
 * table and pending bit array of the guest's own at the place where the device has them; the
 * table of the device belongs to the host kernel and is never reachable by the guest. Interrupts
 * arrive through eventfds, one per vector, and are forwarded with what the guest has programmed,
 * masked ones are held back and marked pending.
 *
 * Memory BARs are mapped into the guest where VFIO allows it, except for the pages holding the
 * MSI-X table and pending bit array, which are trapped. Trapped accesses, I/O port BARs and the
 * legacy VGA ranges go through the device file descriptor. A device which doesn't answer reads as
 * all ones and ignores writes, the guest never gets an error for it.
 *
 * @section sec_dev_vfio_memory         Guest memory
 *
 * All guest RAM is made available to the device through the IOMMU when the VM is constructed, at
 * guest physical addresses. If this fails the VM doesn't start. The mappings stay as they are for
 * as long as the VM exists, which is why the guest memory has to stay at the same place in the VM
 * process, see the requirements. The guest can't enable bus mastering without them.
 *
 * @section sec_dev_vfio_reset          Reset
 *
 * A reset of the VM disables interrupts, bus mastering and decoding of each function and then
 * resets it. Functions which can't be reset on their own, as is common for devices with several
 * functions, are reset through the bus they are on, which the host kernel permits if everything on
 * that bus is passed through to the VM. If there is no way to reset a function it stays disabled
 * until the guest sets it up again, but keeps the rest of its state; this is noted in the release
 * log.
 *
 * @section sec_dev_vfio_removal        The host taking the device back
 *
 * The host can want the device back while the VM exists, when it gets unplugged above all, and it
 * can report an error of the device it can't recover from. A thread which doesn't depend on the
 * state of the VM watches out for both. The function is taken out of service then, see
 * pciVfioFunSetGone(): accesses of the guest are answered like those to hardware which isn't
 * there, the device memory mapped into the guest is replaced by ordinary memory in place, and the
 * device is let go of so the host isn't kept waiting. An EMT then removes the guest mappings of
 * the BARs, and from there on the guest finds nothing where the function was. Other functions of
 * the device stay in service.
 *
 * Unless the device is in a hot-plug capable slot, see below, the guest isn't asked and isn't told,
 * for it this is hardware which stops answering. There is no way back either: the function stays
 * out of service until the VM is powered off.
 *
 * A device the host reported an error of is not let go of at once. The kernel of the host resets
 * the device for an error it takes for fatal, as a rule by resetting the bus the device is on and
 * right after it has told of the error, and it doesn't put back what the device had before that,
 * the addresses in its BAR registers above all. That is put back when the device file is closed,
 * which is of use only when it comes after the reset. So the function is taken out of service at
 * once like above, but the device file is kept for a moment, see pciVfioFunLetGo() and
 * pciVfioWatcherHolds(): the interrupts of the device are ended, the device is told to neither
 * decode its addresses nor act as a bus master, and the file is closed when the time is up and the
 * device answers. The ErrorHoldMs setting of the device is that time in milliseconds, 2000 unless
 * set, and 0 for letting go at once
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/ErrorHoldMs" 2000
 * A device which doesn't answer when the time is up is held on to until it does, for no longer than
 * the ErrorHoldMaxMs setting says, 15000 unless set. The host gets a device it asks for meanwhile
 * without the time being up. No device is put into the slot while one is held on to, a device which
 * is held on to is not there for anybody else on the host either, though the slot tells of none,
 * and a VM which is powered off holds on to the device for what is left of ErrorHoldMs. The kernel
 * doesn't tell an error it resets the bus for from one it doesn't, so all of this is done for both.
 *
 * A device which was let go of at the wrong moment nevertheless is left without its addresses by
 * the host. Such a device is refused when it is opened the next time, be it for a VM which starts
 * with it or for the slot it is put into, and the message says how the host gets to set it up
 * again, see pciVfioFunCheckHostAddresses().
 *
 * @section sec_dev_vfio_hotplug        Hot-plug capable slot
 *
 * A device behind a PCI express root port with a hot-plug capable slot is the device in that slot,
 * with all its functions. The port has such a slot with the HotPlug setting of ich9pcibridge, and
 * the guest makes use of it if the ACPI device has the PciExpressNativeHotPlug setting. The guest
 * can switch the slot off and on then, which disables and resets the device like a reset of the VM
 * does.
 *
 * Before a device in such a slot is taken away from the guest, the guest is asked to let go of it
 * by the attention button of the slot and gets time for it; it shows that it is done by switching
 * the slot off. This is how it goes when the host wants the device back while the device still
 * answers, and when the device is detached on request, see pciVfioPortDetach(). A guest which
 * doesn't react loses the device the hard way when the time is up, if it is the host which waits
 * or if the one who made the request insists. The slot is empty afterwards and the guest is told
 * so. An error of the device reported by the host and a device which no longer answers empty the
 * slot at once.
 *
 * A device can be put into the empty slot while the VM runs, see pciVfioPortAttach(). It has to be
 * like the device the VM was started with as far as the VM was built around that one: the BARs,
 * the place of the MSI-X table, the size of the ROM and the interrupts. A device which is not is
 * refused. The guest is told that there is a device in the slot and takes it from there.
 *
 * The VM can also start without the device and get it later. It has to know what to be built
 * from then, which is the Layout node in the configuration of each function, see
 * pciVfioFunLayoutFromCfg(). The values are those pciVfioPortQueryLayout() tells for a VM which
 * was started with the device. A device which is there when the VM starts is what counts, the
 * configured layout is not looked at then.
 *
 * The state of the VM can be saved and the VM can be teleported while the slot is empty, and
 * only then: the device has to be taken out first, and no device is put in while the state is
 * being saved. The guest finds the slot empty when the state is loaded. If the VM which loads
 * the state has the device, the device is taken out of the slot before anything is loaded and
 * put in again afterwards, which is a device being plugged in for the guest. This way whatever
 * reads and writes the memory of the VM for the saved state gets the ordinary memory keeping
 * the place of the device memory, and never the memory of a device. A state is only loaded
 * into a VM which is built from the same layout as the one which saved it.
 *
 * Whoever manages the VM does all of this through the PDMIPCIPASSTHROUGHPORT interface of the
 * device: taking the device out of the slot, putting it in, asking how things are with it, and
 * getting the layout to store for the next start of the VM. The interface is found at LUN 0 of
 * the device instance, which has no driver.
 *
 * @section sec_dev_vfio_requirements
 *
 * The following requirements have to be met in order to support PCIe passthrough:
 *     - Recent enough hardware with IOMMU support
 *     - Linux host with at least kernel 6.12
 *     - The VM needs to have ICH9 configured
 *     - The VM needs to have UEFI configured
 *     - The VM needs to use the native execution engine (KVM), as the guest memory has to stay
 *       at a fixed place in the VM process while a device can access it
 *     - The user running the VM needs to be allowed to lock all of the guest memory (RLIMIT_MEMLOCK),
 *       it is made available to the device when the VM starts
 *
 * @section sec_dev_vfio_configuration
 *
 * In order to be able to pass through a device it needs to be bound to the vfio-pci kernel module.
 * Depending on the complexity of the device this can be done after the original driver was loaded
 * or needs to be done before the driver initialized the device because unloading the driver will leave
 * it in a broken state only a host reset can cure. An example is the AMD Radeon 5700 XT which will serve
 * as the example throughout this section.
 *
 * First identify the device's bus, device and function number for every device you want to pass through using lspci:
 *     lspci
 *     [...]
 *     0a:00.0 VGA compatible controller: Advanced Micro Devices, Inc. [AMD/ATI] Navi 10 [Radeon RX 5600 OEM/5600 XT / 5700/5700 XT] (rev c1)
 *     0a:00.1 Audio device: Advanced Micro Devices, Inc. [AMD/ATI] Navi 10 HDMI Audio
 *     [...]
 *
 * Also retrieve the PCI IDs for the devices:
 *     lspci -n
 *     [...]
 *     0a:00.0 0300: 1002:731f (rev c1)
 *     0a:00.1 0403: 1002:ab38
 *     [...]
 *
 * As this is a multi function device all functions need to be passed through. Also ensure that the device being passed through
 * is in a single IOMMU group.
 *
 * In order to override the default driver directly on boot get at the modalias for all devices using
 *     cat /sys/bus/pci/devices/0000\\:0a\\:00.0/modalias
 *     pci:v00001002d0000731Fsv00001682sd00005701bc03sc00i00
 *     cat /sys/bus/pci/devices/0000\\:0a\\:00.1/modalias
 *     pci:v00001002d0000AB38sv00001002sd0000AB38bc04sc03i00
 *
 * Then edit /etc/modprobe.d/local.conf and add the following lines to override the kernel module
 * for the devices (insert your modalias output for the devices)
 *     alias pci:v00001002d0000AB38sv00001002sd0000AB38bc04sc03i00 vfio-pci
 *     alias pci:v00001002d0000731Fsv00001682sd00005701bc03sc00i00 vfio-pci
 *
 * Also add the PCI IDs from the devices as an option when loading vfio-pci
 *     options vfio-pci ids=1002:731f,1002:ab38
 *
 * On the next host reboot the devices should be bound to vfio-pci and /dev/vfio/devices should
 * have vfio0 and vfio1.
 *
 * In case the device to be passed through to the guest doesn't suffer from broken state after a driver unload the following
 * commands will unbind the driver from the device and bind it to vfio-pci
 *    echo 0000:09:00.0 > /sys/bus/pci/devices/0000\\:09\\:00.0/driver/unbind (the bus, device and function number is dependent on the device)
 *    modprobe vfio-pci
 *    echo 10ec 8126 > /sys/bus/pci/drivers/vfio-pci/new_id (the two hex numbers are the PCI vendor and device ID of the device being passed through)
 *
 * Make /dev/vfio/devices/vfio0, /dev/vfio/devices/vfio1 and /dev/iommu read/write accessible to the user running the VM.
 *
 * Create a VM and configure it to make use of the ICH9 chipset and enable EFI. Select the native execution engine with
 *    VBoxManage modifyvm vmname --vm-execution-engine native-api
 *
 * Then add the following extradata to the VM
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/ich9pcibridge/0/Config/ExpressEnabled" 1
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/ich9pcibridge/0/Config/ExpressPortType" "RootCmplxRootPort"
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/Fun0/ExposeVga" 1
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/Fun0/VfioPath" /dev/vfio/devices/vfio0
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/Fun1/VfioPath" /dev/vfio/devices/vfio1
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/IommuPath" /dev/iommu
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/PCIBusNo" 1
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/PCIDeviceNo" 0
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/PCIFunctionNo" 0
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Trusted" 1
 *
 * If you intend to pass through multiple devices you have to change the pci-vfio instance number to 1, 2, etc.
 * and adjust the PCI device number accordingly
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/instance/..."
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/instance/PCIDeviceNo" instance
 *
 * The ExposeVga setting is only required for graphics card devices which expose the legacy VGA I/O ranges to the guest
 * so it can output early during boot. However you need to disable the VirtualBox emulated graphics controller or starting the VM
 * fails because both devices want to register those ranges. Disable the emulated graphics controller with
 *    VBoxManage modifyvm vmname --graphicscontroller none
 * The kernel of the host has to give these ranges away: it has to be built with CONFIG_VFIO_PCI_VGA, and the parameter
 * disable_vga of its module vfio-pci must not be set. Starting the VM fails with a message about it otherwise.
 *
 * Instead of the VFIO device node with VfioPath a function can be given by its address on the host, the node is
 * looked up in sysfs then. The address has to have the form the host kernel uses for it
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/Fun0/HostAddress" 0000:0a:00.0
 *
 * The InterceptMmio setting of a function makes all accesses to its memory BARs go through the device emulation
 * instead of mapping the BARs into the guest. This is slow and meant for debugging
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/Fun0/InterceptMmio" 1
 *
 * A function none of whose BAR registers has an address on the host is refused, as one which has lost them through
 * a reset of its bus, see pciVfioFunCheckHostAddresses(). The SkipHostAddressCheck setting of a function switches
 * that off, for a device which is like that at all times and works
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/Fun0/SkipHostAddressCheck" 1
 *
 * A function is refused on a host which is set to hand out devices without interrupt remapping: the parameter
 * allow_unsafe_interrupts of the kernel module iommufd, and with the legacy interface the one of vfio_iommu_type1 as
 * well where sysfs has it. With it set the kernel does not tell whether a device has interrupt remapping in front of
 * it, and a device without can send interrupts which are not its own, see pciVfioReadUnsafeInterrupts(). Switch the
 * parameter off. That of iommufd is looked at each time a function is opened: before the kernel is asked for the
 * function and, if it was off then, once more when the kernel has handed the function out. That of vfio_iommu_type1
 * is looked at when the VM is built: before the group gets its IOMMU, which is when the kernel looks, and, if it was
 * off then, once more after, and the VM does not start then. A parameter which is there and cannot be read counts
 * as one which is on, and so does a missing one of iommufd, unless sysfs has the one of vfio_iommu_type1 with the
 * legacy interface. All of it goes by what the process of the VM sees of sysfs. The AllowUnsafeInterrupts
 * setting takes a device all the same, for a host without interrupt remapping and a guest which is trusted with what
 * that means
 *    VBoxManage setextradata vmname "VBoxInternal/Devices/pci-vfio/0/Config/AllowUnsafeInterrupts" 1
 *
 * After that you can start the VM with either the usual GUI or VBoxHeadless.
 *
 * @section sec_dev_vfio_configuration_hotplug     Configuration for hot-plug
 *
 * For a device which is to be taken out of the VM and put into it while the VM runs, leave out the extradata for
 * pci-vfio from above, ExposeVga excepted, and attach each function of the device to the VM, at device 0 of guest
 * PCI bus 1 or 2
 *    VBoxManage modifyvm vmname --pci-attach 0000:0a:00.0@0000:01:00.0
 *    VBoxManage modifyvm vmname --pci-attach 0000:0a:00.1@0000:01:00.1
 *
 * The device has to be the only one on that bus, the VM does not start otherwise. That makes two such devices the
 * most a VM can have.
 *
 * Then switch hot-plug on for the VM
 *    VBoxManage setextradata vmname "VBoxInternal2/HostPCIHotPlug" 1
 *
 * This puts the device into the hot-plug capable slot of a root port and has the guest take care of PCI express
 * hot-plug itself. While the VM runs the device is taken out and put in with
 *    VBoxManage controlvm vmname unplugpci 0000:0a:00.0
 *    VBoxManage controlvm vmname plugpci 0000:0a:00.0
 *
 * The VM has to be started with the device once. What it is built from for the device is stored with the VM then,
 * and from there on the VM also starts without the device.
 */


/*********************************************************************************************************************************
*   Header Files                                                                                                                 *
*********************************************************************************************************************************/
#define LOG_GROUP LOG_GROUP_DEV_PCI_RAW
#define PDMPCIDEV_INCLUDE_PRIVATE  /* Hack to get pdmpcidevint.h included at the right point. */
#include <VBox/pci.h>
#include <VBox/log.h>
#include <VBox/msi.h>
#include <VBox/vmm/pdmdev.h>
#include <VBox/vmm/stam.h>
#include <VBox/vmm/pdmpci.h>
#include <VBox/vmm/pdmpcidev.h>
#include <VBox/vmm/vmapi.h>
#include <iprt/asm.h>
#include <iprt/assert.h>
#include <iprt/critsect.h>
#include <iprt/ctype.h>
#include <iprt/dir.h>
#include <iprt/mem.h>
#include <iprt/path.h>
#include <iprt/string.h>
#include <iprt/thread.h>
#include <iprt/time.h>
#include <iprt/uuid.h>
#include <iprt/errcore.h>

#include <iprt/linux/sysfs.h>

#include <sys/ioctl.h>
#include <sys/mman.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <time.h>
#include <unistd.h>

# include "DevPciInternal.h"

#if 0 /* Allow building on older hosts. */
# include <linux/vfio.h>
# include <linux/iommufd.h>
#else
# include "DevPciVfio.h"
#endif


#include "VBoxDD.h"


/*********************************************************************************************************************************
*   Defined Constants And Macros                                                                                                 *
*********************************************************************************************************************************/

/** eventfd2() syscall for the interrupt handling. */
#define LNX_SYSCALL_EVENTFD2          290
/** Flag for eventfd2(): close the file descriptor on exec, same value as O_CLOEXEC. */
#define LNX_EFD_CLOEXEC               O_CLOEXEC
/** Flag for eventfd2(): reading doesn't block, same value as O_NONBLOCK. */
#define LNX_EFD_NONBLOCK              O_NONBLOCK

/** Invalid access. */
#define VFIO_PCI_CFG_SPACE_ACCESS_INVALID     0
/** Passthrough the access to VFIO. */
#define VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH 1
/** Just do the default action for the access. */
#define VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  2
/** Emulate the access using a special handler. */
#define VFIO_PCI_CFG_SPACE_ACCESS_EMULATE     3

/** Start of the legacy VGA memory range. */
#define VFIO_PCI_VGA_MEM_START                UINT32_C(0x000a0000)
/** Size of the legacy VGA memory range. */
#define VFIO_PCI_VGA_MEM_SIZE                 UINT32_C(0x00020000)

/** How long the attention button of a hot-plug capable slot is left alone after it was
 * pressed, in milliseconds.  A guest takes five seconds from the button being pressed
 * to doing something about it, and what it does takes time too.  Pressing the button
 * again meanwhile takes the request back or, once the slot is off, asks for the
 * opposite. */
#define VFIO_PCI_ATTN_BUTTON_HOLDOFF_MS       (10 * RT_MS_1SEC)

/** How long a device the host reported an error of is held on to before it is let
 * go of, in milliseconds, unless the configuration says otherwise (ErrorHoldMs).
 * The kernel of the host resets the device right after it has told of an error
 * it takes for fatal, as a rule by resetting the bus the device is on, and that
 * takes it a tenth of a second as a rule and a second and more with some
 * devices. */
#define VFIO_PCI_ERROR_HOLD_MS_DEFAULT        (2 * RT_MS_1SEC)
/** How long at most a device the host reported an error of is held on to when it
 * doesn't answer, in milliseconds, unless the configuration says otherwise
 * (ErrorHoldMaxMs). */
#define VFIO_PCI_ERROR_HOLD_MAX_MS_DEFAULT    (15 * RT_MS_1SEC)
/** How long it is at most until a device which is held on to is looked at again:
 * it is kept quiet, and asked whether it answers when its time is up, in
 * milliseconds. */
#define VFIO_PCI_ERROR_HOLD_ASK_MS            UINT32_C(100)
/** How long the destructor waits for the watcher thread before it says in the
 * log that it is waiting and waits again, in milliseconds.  The testcase has it
 * shorter. */
#ifndef VFIO_PCI_DESTRUCT_WAIT_MS
# define VFIO_PCI_DESTRUCT_WAIT_MS            RT_MS_30SEC
#endif

/** The version of the saved state unit.  The unit has the layout the VM is built
 * from for each function, nothing of the device. */
#define VFIO_PCI_SAVED_STATE_VERSION          1


/*********************************************************************************************************************************
*   Structures and Typedefs                                                                                                      *
*********************************************************************************************************************************/

/**
 * MSI-X table entry.
 */
typedef struct MSIXTBLENTRY
{
    volatile uint32_t u32MsgAddr;
    volatile uint32_t u32MsgAddrUpper;
    volatile uint32_t u32MsgData;
    volatile uint32_t u32VecCtrl;
} MSIXTBLENTRY;
typedef MSIXTBLENTRY *PMSIXTBLENTRY;


/** Maximum number of segments a memory BAR gets split into: the two page
 * ranges holding the MSI-X table and the pending bit array, and what is in
 * front of, between and behind them. */
#define VFIO_PCI_BAR_SEGS_MAX       5


/**
 * A part of a memory BAR which is either mapped into the guest or trapped.
 */
typedef struct VFIOPCIBARSEG
{
    /** The VFIO PCI function this segment belongs to. */
    uint8_t             iPciFun;
    /** The BAR this segment belongs to. */
    uint8_t             iBar;
    /** Flag whether accesses to the segment are trapped (true) or whether the
     * device memory is mapped into the guest (false). */
    bool                fTrapped;
    /** Offset of the segment in the BAR. */
    uint64_t            offBar;
    /** Size of the segment, a multiple of the guest page size. */
    uint64_t            cbSeg;
    /** Type dependent handle. */
    union
    {
        /** MMIO region of a trapped segment. */
        IOMMMIOHANDLE   hMmio;
        /** MMIO2 region of a mapped segment. */
        PGMMMIO2HANDLE  hMmio2;
    } hnd;
} VFIOPCIBARSEG;
typedef VFIOPCIBARSEG *PVFIOPCIBARSEG;
typedef const VFIOPCIBARSEG *PCVFIOPCIBARSEG;


/**
 * A single PCI BAR.
 */
typedef struct VFIOPCIBAR
{
    /** The VFIO PCI function this BAR belongs to. */
    uint8_t             iPciFun;
    /** Region type, 0 - disabled, 1 - PIO, 2 - MMIO. */
    uint8_t             bType;
    /** Flag whether all of an MMIO region is trapped and handled through regular
     * MMIO handlers, because it was configured that way or because the region
     * can't be mapped. */
    bool                fInterceptMmio;
    /** Number of segments of an MMIO region. */
    uint8_t             cSegs;
    /** The address space flags for an MMIO region. */
    PCIADDRESSSPACE     enmAddrSpace;
    /** Size of the region. */
    uint64_t            cbRegion;
    /** Start offset of the region in the VFIO device file. */
    uint64_t            offVfio;
    /** Start of the mapping of an MMIO region, NULL if the region is not mapped. */
    volatile void       *pvMmio;
    /** I/O port region handle of a PIO region. */
    IOMIOPORTHANDLE     hIoPort;
    /** The segments of an MMIO region, sorted by offset and without gaps. */
    VFIOPCIBARSEG       aSegs[VFIO_PCI_BAR_SEGS_MAX];
} VFIOPCIBAR;
typedef VFIOPCIBAR *PVFIOPCIBAR;
typedef const VFIOPCIBAR *PCVFIOPCIBAR;


/**
 * What the VM was built from for a function, as far as it isn't kept with the
 * BARs.  A device which is put into the slot while the VM runs has to match it.
 */
typedef struct VFIOPCIFUNLAYOUT
{
    /** Size of the PCI config space. */
    size_t              cbPciCfg;
    /** Size of the ROM, 0 if there is none. */
    size_t              cbRom;
    /** The number of interrupt vectors for each interrupt type. */
    uint32_t            acIrqVectors[3];
    /** The BAR which VFIO says holds the MSI-X state, UINT8_MAX if none. */
    uint8_t             iBarMsix;
    /** Flag whether the guest gets MSI-X. */
    bool                fMsix;
    /** Offset of the MSI-X table in its BAR. */
    uint32_t            offMsixTbl;
    /** Size of the MSI-X table in bytes. */
    uint32_t            cbMsixTbl;
    /** Offset of the MSI-X pending bit array in its BAR. */
    uint32_t            offMsixPba;
    /** Size of the MSI-X pending bit array in bytes. */
    uint32_t            cbMsixPba;
} VFIOPCIFUNLAYOUT;


/**
 * VFIO PCI function.
 */
typedef struct VFIOPCIFUN
{
    /** The function name. */
    char                 szName[16];
    /** The function index. */
    uint32_t             uPciFun;
    /** The vfio cdev file descriptor .*/
    int                  iFdVfio;
    /** Flag whether the function is attached to the I/O address space (IOMMUFD only). */
    bool                 fIoasAttached;
    /** Flag whether the host tells that the device is an ordinary function with BAR
     * registers of its own and no virtual one (SR-IOV), see pciVfioIsOrdinaryFunction().
     * False also if the host tells nothing, and if the configuration says not to go by
     * the BAR registers (SkipHostAddressCheck). */
    bool                 fOrdinaryFn;
    /** The directory sysfs of the host has the device in, empty if it isn't known. */
    char                 szSysDev[128];
    /** Flag whether the configuration says not to go by the BAR registers of the device
     * for whether the host has it set up (SkipHostAddressCheck). */
    bool                 fSkipHostAddressCheck;
    /** Flag whether the function is out of service because the host took the device
     * back or reported an error of it.  iFdVfio refers to what iFdInert refers to then. */
    bool volatile        fGone;
    /** Flag whether the guest finds nothing where the function was.  This follows fGone
     * once the guest mappings of the BARs are removed, see pciVfioFunGoneOnEmt(). */
    bool volatile        fGoneForGuest;
    /** Flag whether something of the device stayed in use when the function went out of
     * service: memory of it stayed mapped because putting ordinary memory into its
     * place failed, or the device file stayed open. */
    bool volatile        fDevMemLeft;
    /** What takes the place of the device file when the function goes out of service:
     * a file descriptor which refuses everything the device file is used for. */
    int                  iFdInert;
    /** The eventfd the host signals when it wants the device back, -1 if it doesn't offer that. */
    int                  iFdEvtReq;
    /** The eventfd the host signals on an error of the device it can't recover from, -1 if it doesn't offer that. */
    int                  iFdEvtErr;
    /** Where the device file is kept while the device is held on to after an error the
     * host reported of it, see pciVfioFunLetGo().  The number belongs to the function
     * from the start and refers to what iFdInert refers to while nothing is held on
     * to. */
    int                  iFdHeld;
    /** Flag whether the device is held on to: the function is out of service and
     * iFdHeld refers to the device file.  Set with the critical section of the slot
     * held, and cleared with it held by the watcher thread once the device file is
     * closed.  The watcher thread is the one to use iFdHeld meanwhile. */
    bool volatile        fHeld;
    /** When the time the device is held on to began, which is when it was told to keep
     * quiet for the first time, see pciVfioFunHeldKeepQuiet(); 0 before that.  For the
     * watcher thread. */
    uint64_t             msHeldSince;

    /** The start offset of the PCI config space. */
    uint64_t             offPciCfg;
    /** Size of the PCI config space. */
    size_t               cbPciCfg;
    /** The access table indicating how to treat
     * config space accesses for each byte.. Each config space byte
     * requires 4bits (2bit each for read write) and the config space can be 4096 bytes large. */
    uint8_t              abPciCfgIntercept[(4096 * 4) / 8];
    /** The PCI BAR information. */
    VFIOPCIBAR           aBars[VBOX_PCI_NUM_REGIONS];
    /** The BAR containing MSI-X state if available. */
    uint8_t              iBarMsix;

    /** Flag whether MMIO regions are intercepted and handled through
     * regular MMIO handlers or are mapped into the guest. */
    bool                 fInterceptMmio;
    /** Flag whether VGA capabilities are exposed. */
    bool                 fVga;
    /** The start offset of the VGA region. */
    uint64_t             offVga;
    /** The legacy I/O port range from 0x3b0 - 0x3bb. */
    IOMIOPORTHANDLE      hVgaIoPort1;
    /** The legacy I/O port range from 0x3c0 - 0x3df. */
    IOMIOPORTHANDLE      hVgaIoPort2;
    /** The legacy MMIO range from 0xa0000 - 0xbffff*/
    IOMMMIOHANDLE        hVgaMmio;

    /** ROM region start offset. */
    uint64_t             offRom;
    /** Size of the ROM region. */
    size_t               cbRom;
    /** Pointer to the ROM region memory. */
    void                 *pvRom;
    /** ROM region handle. */
    PGMMMIO2HANDLE       hRom;
    /** The write protection layer for the ROM MMIO2 region. */
    PGMPHYSHANDLERTYPE   hRomAccHndType;
    /** The physical guest address the ROM is currently mapped at. */
    RTGCPHYS             GCPhysRom;

    /** The number of interrupt vectors for each interrupt type. */
    AssertCompile(   VFIO_PCI_INTX_IRQ_INDEX == 0
                  && VFIO_PCI_MSI_IRQ_INDEX  == 1
                  && VFIO_PCI_MSIX_IRQ_INDEX == 2);
    uint32_t             acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX + 1];

    /** The eventfd to wakeup the IRQ poller. */
    int                  iFdWakeup;

    /** The eventfds being pre-created, one for each vector of the interrupt
     * type with the most vectors. */
    int                  *paFdEvts;
    /** Number of entries in paFdEvts. */
    uint32_t             cFdEvts;
    /** The interrupt type currently set up with VFIO, UINT8_MAX if none.
     * This is what the thread changing the interrupt configuration goes by. */
    uint8_t              uIrqMode;
    /** The number of vectors VFIO was asked to set up for uIrqMode.  A host which is
     * short of vectors has set up fewer, see pciVfioIrqReconfigure(). */
    uint32_t             cIrqVectors;
    /** The IRQ mode the poller currently works in. */
    uint8_t              uIrqModeCur;
    /** The IRQ mode the poller shall switch to. */
    volatile uint8_t     uIrqModeNew;
    /** Sequence number of the last mode switch requested from the poller. */
    volatile uint32_t    uIrqSeqReq;
    /** Sequence number of the last mode switch the poller has completed. */
    volatile uint32_t    uIrqSeqAck;
    /** Counts how often INTx was set up with VFIO.  An INTx interrupt is good for the
     * setup it came from only, see pciVfioIntxPulseOnEmt(). */
    volatile uint32_t    uIntxGen;

    /** The interrupt polling thread. */
    PPDMTHREAD           pThrdIrq;

    /** The MSI capability offset if enabled. */
    uint8_t              offMsiCtrl;
    /** Flag whether the MSI capability has a 64-bit message address. */
    bool                 fMsi64Bit;
    /** Flag whether the MSI capability has per-vector masking. */
    bool                 fMsiMaskable;

    /** The MSI-X capability offset if enabled. */
    uint8_t              offMsixCtrl;
    /** Offset of the MSI-X table in the BAR given by iBarMsix. */
    uint32_t             offMsixTbl;
    /** Size of the MSI-X table in bytes. */
    uint32_t             cbMsixTbl;
    /** Offset of the MSI-X pending bit array in the BAR given by iBarMsix. */
    uint32_t             offMsixPba;
    /** Size of the MSI-X pending bit array in bytes. */
    uint32_t             cbMsixPba;
    /** The MSI-X table the guest sees.  The table of the device is managed by
     * the host kernel and never exposed to the guest.  Allocated once and freed
     * by the destructor only, see pciVfioMsixStateAlloc(). */
    PMSIXTBLENTRY        paMsixTbl;
    /** The MSI-X pending bit array the guest sees.  Allocated and freed with the
     * table. */
    volatile uint64_t    *pbmMsixPba;
    /** Size of what paMsixTbl points to in bytes, 0 if nothing was allocated. */
    uint32_t             cbMsixTblAlloc;
    /** Size of what pbmMsixPba points to in bytes, 0 if nothing was allocated. */
    uint32_t             cbMsixPbaAlloc;

    /** What the VM was built from, set once by the constructor. */
    VFIOPCIFUNLAYOUT     Layout;
} VFIOPCIFUN;
/** Pointer to the a VFIO PCI function. */
typedef VFIOPCIFUN *PVFIOPCIFUN;
/** Pointer to the a constant VFIO PCI function. */
typedef const VFIOPCIFUN *PCVFIOPCIFUN;


/**
 * Passed through VFIO PCI device instance.
 */
typedef struct VFIOPCI
{
    /** Pointer to the device instance. */
    PPDMDEVINSR3         pDevIns;
    /** The device instance. */
    int                  iInstance;

    /** Flag whether the legacy VFIO container API is used. */
    bool                 fVfioLegacy;
    /** Whether sysfs has the parameter of the kernel module vfio_iommu_type1, with
     * the legacy interface: it was looked at when the VM was built, which is when
     * that module looks for interrupt remapping, see pciVfioConfigureAccess().
     * It does not say that it is this module which is behind the container. */
    bool                 fVfioType1;
    /** Whether a function is taken from a host which is set to hand out devices
     * without interrupt remapping, or of which that cannot be told
     * (AllowUnsafeInterrupts), see pciVfioCheckUnsafeInterrupts(). */
    bool                 fAllowUnsafeInterrupts;

    /** Type dependent data. */
    union
    {
        /** IOMMUFD based data. */
        struct
        {
            /** The IOMMU file descriptor. */
            int          iFdIommu;
            /** The IOMMU page table object id. */
            uint32_t     idIommuHwpt;
        } IommuFd;
        /** VFIO container based data. */
        struct
        {
            /** The VFIO container file descriptor. */
            int          iFdVfioContainer;
            /** The VFIO group filedescriptor. */
            int          iFdVfioGroup;
        } VfioGroup;
    };

    /** The VFIO PCI functions. */
    VFIOPCIFUN           aPciFuns[8];

    /** Flag whether the guest RAM was mapped to the IOMMU. */
    bool                 fGuestRamMapped;
    /** Flag whether the I/O address space was allocated (IOMMUFD only). */
    bool                 fIoasAllocated;
    /** Flag whether a failure of setting up a device is a matter for the log.  It is
     * once the constructor is done, and when the constructor tries to open a device
     * it can do without.  Otherwise it stops the VM construction. */
    bool                 fSetupErrorsToLog;

    /** The thread watching for the host wanting a function back or reporting an error on it. */
    RTTHREAD             hThrdWatcher;
    /** The eventfd for waking up the watcher thread. */
    int                  iFdWatcherWakeup;
    /** Flag telling the watcher thread to terminate. */
    bool volatile        fWatcherStop;
    /** Flag telling the watcher thread that the constructor is done with the
     * instance, which is when its work starts. */
    bool volatile        fWatcherGo;
    /** Flag set when the VM is powered off, and by the destructor for a VM which was
     * not: there is no guest from then on, so nobody is asked or given time and
     * nothing is asked of an EMT.  Set with the critical section of the slot held. */
    bool volatile        fVmOff;

    /** The root port with the hot-plug capable slot the device is in, NULL if the
     * device is somewhere else. */
    PPDMDEVINSR3         pDevInsPort;
    /** How long the guest gets for letting go of the device before it is taken away
     * from it because the host wants it back, in milliseconds. */
    uint32_t             cMsGuestRelease;
    /** How long a device the host reported an error of is held on to before it is let
     * go of, in milliseconds, 0 for letting go of it at once (ErrorHoldMs). */
    uint32_t             cMsErrorHold;
    /** How long at most such a device is held on to when it doesn't answer, in
     * milliseconds, not less than cMsErrorHold (ErrorHoldMaxMs). */
    uint32_t             cMsErrorHoldMax;
    /** When the attention button of the slot was pressed last to ask the guest to let
     * go of the device, 0 if it wasn't since the link to the slot went down last. */
    uint64_t volatile    msAttnPressed;
    /** Counts how often putting a device into the slot was begun, for telling whether
     * the device in the slot is still the one something was decided about. */
    uint32_t volatile    uSlotGen;
    /** Serializes what is done about the slot being empty or not: putting a device in,
     * completing the removal of one on an EMT, and saving and loading the state of the
     * VM, which are for an empty slot only. */
    RTCRITSECT           CritSectSlot;
    /** Flag whether the device was taken out of the slot for loading a saved state and
     * is to be put in again when that is done. */
    bool                 fLoadReattach;
    /** Flag whether the saved state being loaded has the unit of this device. */
    bool                 fLoadUnitSeen;
    /** The interface for whoever manages the VM. */
    PDMIPCIPASSTHROUGHPORT IPassthroughPort;
} VFIOPCI;
/** Pointer to the raw PCI instance data. */
typedef VFIOPCI *PVFIOPCI;


/** Pointer to a const PCI quirk. */
typedef const struct VFIOPCIQUIRK *PCVFIOPCIQUIRK;


/**
 * Applies quirks based on the detected vendir/device ID.
 *
 * @returns VBox status code.
 * @param   pThis               The VFIO PCI device instance.
 * @param   pFun                The function to apply the quirk to.
 * @param   pQuirk              The quirk to apply.
 */
typedef DECLCALLBACKTYPE(int, FNVFIOPCIQUIRKAPPLY, (PVFIOPCI pThis, PVFIOPCIFUN pFun, PCVFIOPCIQUIRK pQuirk));
/** Pointer to a quirk apply callback. */
typedef FNVFIOPCIQUIRKAPPLY *PFNVFIOPCIQUIRKAPPLY;


/**
 * A quirk entry.
 */
typedef struct VFIOPCIQUIRK
{
    /** The vendor ID. */
    uint16_t                idVendor;
    /** The device ID. */
    uint16_t                idDevice;
    /** Some flags for the quirk. */
    uint32_t                fQuirk;
    /** The quirk handler. */
    PFNVFIOPCIQUIRKAPPLY    pfnApply;
    /** The quirk description for logging. */
    const char              *pszDesc;
} VFIOPCIQUIRK;


#ifndef VBOX_DEVICE_STRUCT_TESTCASE

/**
 * eventfd2() syscall wrapper.
 *
 * @returns IPRT status code.
 * @param   uValInit            The initial value of the maintained counter.
 * @param   fFlags              Flags controlling the eventfd behavior.
 * @param   piFdEvt             Where to store the file descriptor of the eventfd object on success.
 */
DECLINLINE(int) pciVfioLnxEventfd2(uint32_t uValInit, uint32_t fFlags, int *piFdEvt)
{
    int rcLnx = syscall(LNX_SYSCALL_EVENTFD2, uValInit, fFlags);
    if (RT_UNLIKELY(rcLnx == -1))
        return RTErrConvertFromErrno(errno);

    *piFdEvt = rcLnx;
    return VINF_SUCCESS;
}


/**
 * Reports a failure of setting up a device.
 *
 * While the VM is constructed this is a VM error, the VM doesn't start.  When a
 * device is put into the slot of a running VM it goes to the release log, the
 * VM goes on without the device.
 *
 * @returns rc.
 * @param   pThis       The VFIO PCI device instance.
 * @param   rc          The status code.
 * @param   SRC_POS     The source position of the caller.
 * @param   pszFormat   The message.
 * @param   ...         Arguments for the message.
 */
static int pciVfioSetError(PVFIOPCI pThis, int rc, RT_SRC_POS_DECL, const char *pszFormat, ...)
{
    va_list va;
    va_start(va, pszFormat);
    if (!pThis->fSetupErrorsToLog)
        rc = pThis->pDevIns->pHlpR3->pfnVMSetErrorV(pThis->pDevIns, rc, RT_SRC_POS_ARGS, pszFormat, va);
    else
    {
        RT_SRC_POS_NOREF();
        LogRel(("VFIO#%d: %N (%Rrc)\n", pThis->iInstance, pszFormat, &va, rc));
    }
    va_end(va);
    return rc;
}


DECLINLINE(int) pciVfioCfgSpaceReadU8(PCVFIOPCIFUN pFun, uint32_t offReg, uint8_t *pb)
{
    ssize_t cb = pread(pFun->iFdVfio, pb, 1, pFun->offPciCfg + offReg);
    if (cb != 1)
        return RTErrConvertFromErrno(errno);

    return VINF_SUCCESS;
}


DECLINLINE(int) pciVfioCfgSpaceReadU16(PCVFIOPCIFUN pFun, uint32_t offReg, uint16_t *pu16)
{
    ssize_t cb = pread(pFun->iFdVfio, pu16, 2, pFun->offPciCfg + offReg);
    if (cb != 2)
        return RTErrConvertFromErrno(errno);

    return VINF_SUCCESS;
}


DECLINLINE(int) pciVfioCfgSpaceReadU32(PCVFIOPCIFUN pFun, uint32_t offReg, uint32_t *pu32)
{
    ssize_t cb = pread(pFun->iFdVfio, pu32, 4, pFun->offPciCfg + offReg);
    if (cb != 4)
        return RTErrConvertFromErrno(errno);

    return VINF_SUCCESS;
}


#if 0 /* unused */
DECLINLINE(int) pciVfioCfgSpaceReadU64(PCVFIOPCIFUN pFun, uint32_t offReg, uint64_t *pu64)
{
    ssize_t cb = pread(pFun->iFdVfio, pu64, 8, pFun->offPciCfg + offReg);
    if (cb != 8)
        return RTErrConvertFromErrno(errno);

    return VINF_SUCCESS;
}
#endif


DECLINLINE(int) pciVfioCfgSpaceWriteU8(PCVFIOPCIFUN pFun, uint32_t offReg, uint8_t u8)
{
    ssize_t cb = pwrite(pFun->iFdVfio, &u8, 1, pFun->offPciCfg + offReg);
    if (cb != 1)
        return RTErrConvertFromErrno(errno);

    return VINF_SUCCESS;
}


DECLINLINE(int) pciVfioCfgSpaceWriteU16(PCVFIOPCIFUN pFun, uint32_t offReg, uint16_t u16)
{
    ssize_t cb = pwrite(pFun->iFdVfio, &u16, 2, pFun->offPciCfg + offReg);
    if (cb != 2)
        return RTErrConvertFromErrno(errno);

    return VINF_SUCCESS;
}

DECLINLINE(int) pciVfioCfgSpaceWriteU32(PCVFIOPCIFUN pFun, uint32_t offReg, uint32_t u32)
{
    ssize_t cb = pwrite(pFun->iFdVfio, &u32, 4, pFun->offPciCfg + offReg);
    if (cb != 4)
        return RTErrConvertFromErrno(errno);

    return VINF_SUCCESS;
}


#if 0 /* unused */
DECLINLINE(int) pciVfioCfgSpaceWriteU64(PCVFIOPCIFUN pFun, uint32_t offReg, uint64_t u64)
{
    ssize_t cb = pwrite(pFun->iFdVfio, &u64, 8, pFun->offPciCfg + offReg);
    if (cb != 8)
        return RTErrConvertFromErrno(errno);

    return VINF_SUCCESS;
}
#endif


/**
 * Reads from or writes to a region of the device through the device file
 * descriptor on behalf of the guest.
 *
 * A device which doesn't answer is treated like one which isn't there: reads
 * return all ones and writes are dropped.  There is no failure status, it is
 * nothing the guest could be blamed for.
 *
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   offVfio     Offset into the device file.
 * @param   pv          Where to store what was read, or what to write.
 * @param   cb          Number of bytes to access.
 * @param   fWrite      Flag whether this is a write (true) or a read (false).
 */
static void pciVfioFdAccess(PVFIOPCI pThis, PCVFIOPCIFUN pFun, uint64_t offVfio, void *pv, size_t cb, bool fWrite)
{
    if (pFun->fGone)
    {
        if (!fWrite)
            memset(pv, 0xff, cb);
        return;
    }

    ssize_t const cbDone = fWrite
                         ? pwrite(pFun->iFdVfio, pv, cb, offVfio)
                         : pread(pFun->iFdVfio, pv, cb, offVfio);
    if (cbDone != (ssize_t)cb)
    {
        int const iErrno = cbDone < 0 ? errno : 0;
        if (!fWrite)
            memset(pv, 0xff, cb);
        /* A function which went out of service while this was on its way has the stand-in in the
           place of its device, which refuses.  That is no failure to tell about. */
        if (!pFun->fGone)
            LogRelMax(32, ("VFIO#%d.%u: %s %zu byte(s) at offset %#RX64 of the device file failed with %d\n", pThis->iInstance,
                           pFun->uPciFun, fWrite ? "Writing" : "Reading", cb, offVfio, iErrno));
    }
}


/**
 * @callback_method_impl{FNIOMIOPORTNEWOUT}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioPioWrite(PPDMDEVINS pDevIns, void *pvUser, RTIOPORT offPort, uint32_t u32, unsigned cb)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCVFIOPCIBAR pBar = (PCVFIOPCIBAR)pvUser;
    PCVFIOPCIFUN pFun = &pThis->aPciFuns[pBar->iPciFun];
    AssertReturn(cb <= sizeof(u32), VINF_SUCCESS);

    pciVfioFdAccess(pThis, pFun, pBar->offVfio + offPort, &u32, cb, true /*fWrite*/);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNIOMIOPORTNEWIN}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioPioRead(PPDMDEVINS pDevIns, void *pvUser, RTIOPORT offPort, uint32_t *pu32, unsigned cb)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCVFIOPCIBAR pBar = (PCVFIOPCIBAR)pvUser;
    PCVFIOPCIFUN pFun = &pThis->aPciFuns[pBar->iPciFun];
    AssertReturn(cb <= sizeof(*pu32), VERR_IOM_IOPORT_UNUSED);

    uint32_t u32 = UINT32_MAX;
    pciVfioFdAccess(pThis, pFun, pBar->offVfio + offPort, &u32, cb, false /*fWrite*/);
    *pu32 = u32;
    return VINF_SUCCESS;
}


/**
 * Sends a message signalled interrupt of a function to the interrupt controller.
 *
 * @param   pDevIns     The device instance.
 * @param   pPciDev     The PCI device of the function raising the interrupt.
 * @param   uAddr       The message address.
 * @param   uData       The message data.
 */
static void pciVfioMsgSend(PPDMDEVINS pDevIns, PPDMPCIDEV pPciDev, uint64_t uAddr, uint32_t uData)
{
    /* Can't use PDMDevHlpPCISetIrqEx here as the PCI stuff is not aware of the MSI and MSI-X support of this device. */
    /** @todo This isn't pretty as it accesses stuff internal to the PCI subsystem. */
    PCPDMPCIHLPR3 pPciHlp = (PCPDMPCIHLPR3)pPciDev->Int.s.pvPciBusPtrR3;
    AssertPtrReturnVoid(pPciHlp);
    PPDMDEVINS pDevInsBus = pPciHlp->pfnGetBusByNo(pDevIns, pPciDev->Int.s.idxPdmBus);
    AssertPtrReturnVoid(pDevInsBus);
    PDEVPCIBUS pBus = PDMINS_2_DATA(pDevInsBus, PDEVPCIBUS);
    uint16_t const uBusDevFn = PCIBDF_MAKE(pBus->iBus, pPciDev->uDevFn);

    MSIMSG Msi;
    Msi.Addr.u64 = uAddr;
    Msi.Data.u32 = uData;
    pPciHlp->pfnIoApicSendMsi(pDevIns, uBusDevFn, &Msi, 0 /*uTagSrc*/);
}


/**
 * Returns the config space offset of the MSI message data register.
 *
 * The mask bits follow at +4 and the pending bits at +8 if the capability has
 * per-vector masking.
 *
 * @returns Config space offset.
 * @param   pFun        The function, which has to have an MSI capability.
 */
DECLINLINE(uint32_t) pciVfioMsiGetDataOff(PCVFIOPCIFUN pFun)
{
    return pFun->offMsiCtrl - VBOX_MSI_CAP_MESSAGE_CONTROL
         + (pFun->fMsi64Bit ? VBOX_MSI_CAP_MESSAGE_DATA_64 : VBOX_MSI_CAP_MESSAGE_DATA_32);
}


/**
 * Checks whether an MSI vector can be delivered right now: MSI is enabled and
 * the vector is not masked.
 *
 * @returns true if the vector can be delivered, false if it has to be held back.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 * @param   idxVector   The vector.
 */
DECLINLINE(bool) pciVfioMsiIsVectorOpen(PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t idxVector)
{
    if (!(PDMPciDevGetWord(pPciDev, pFun->offMsiCtrl) & VBOX_PCI_MSI_FLAGS_ENABLE))
        return false;
    return    !pFun->fMsiMaskable
           || !(PDMPciDevGetDWord(pPciDev, pciVfioMsiGetDataOff(pFun) + 4) & RT_BIT_32(idxVector));
}


/**
 * Sends the MSI message the guest has configured to the interrupt controller.
 *
 * @param   pDevIns     The device instance.
 * @param   pFun        The function raising the interrupt.
 * @param   pPciDev     The PCI device of the function.
 * @param   idxVector   The vector.
 */
static void pciVfioMsiSend(PPDMDEVINS pDevIns, PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t idxVector)
{
    uint32_t const offCap = pFun->offMsiCtrl - VBOX_MSI_CAP_MESSAGE_CONTROL;
    uint64_t       uAddr  = PDMPciDevGetDWord(pPciDev, offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO);
    if (pFun->fMsi64Bit)
        uAddr |= (uint64_t)PDMPciDevGetDWord(pPciDev, offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_HI) << 32;

    /* The vector number replaces the low bits of the message data, as many as the guest has enabled vectors for. */
    uint32_t const cVectorsLog2 = (PDMPciDevGetWord(pPciDev, pFun->offMsiCtrl) & VBOX_PCI_MSI_FLAGS_QSIZE) >> 4;
    uint32_t const fVectorMask  = RT_BIT_32(RT_MIN(cVectorsLog2, 5)) - 1;
    uint32_t const uData        =   (PDMPciDevGetWord(pPciDev, pciVfioMsiGetDataOff(pFun)) & ~fVectorMask)
                                  | (idxVector & fVectorMask);

    pciVfioMsgSend(pDevIns, pPciDev, uAddr, uData);
}


/**
 * Delivers an MSI vector if it is pending and can be delivered now.
 *
 * @param   pDevIns     The device instance.
 * @param   pFun        The function, which has to have an MSI capability with per-vector masking.
 * @param   pPciDev     The PCI device of the function.
 * @param   idxVector   The vector.
 */
static void pciVfioMsiDeliverPending(PPDMDEVINS pDevIns, PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t idxVector)
{
    uint32_t volatile *pfPending = (uint32_t volatile *)&pPciDev->abConfig[pciVfioMsiGetDataOff(pFun) + 8];
    if (   pciVfioMsiIsVectorOpen(pFun, pPciDev, idxVector)
        && ASMAtomicBitTestAndClear(pfPending, (int32_t)idxVector))
        pciVfioMsiSend(pDevIns, pFun, pPciDev, idxVector);
}


/**
 * Handles an MSI interrupt of the device: delivers it to the guest or records
 * it as pending if the guest has it masked.
 *
 * @param   pDevIns     The device instance.
 * @param   pFun        The function raising the interrupt.
 * @param   pPciDev     The PCI device of the function.
 * @param   idxVector   The vector.
 */
static void pciVfioMsiRaise(PPDMDEVINS pDevIns, PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t idxVector)
{
    if (pciVfioMsiIsVectorOpen(pFun, pPciDev, idxVector))
        pciVfioMsiSend(pDevIns, pFun, pPciDev, idxVector);
    else if (pFun->fMsiMaskable)
    {
        /* The guest might be unmasking the vector right now, so look again after recording it. */
        ASMAtomicBitSet((uint32_t volatile *)&pPciDev->abConfig[pciVfioMsiGetDataOff(pFun) + 8], (int32_t)idxVector);
        pciVfioMsiDeliverPending(pDevIns, pFun, pPciDev, idxVector);
    }
    /* else: The guest has disabled MSI in the meantime, the interrupt is lost like on real hardware. */
}


/**
 * Sends the MSI-X message the guest has configured for a vector to the
 * interrupt controller.
 *
 * @param   pDevIns     The device instance.
 * @param   pFun        The function raising the interrupt.
 * @param   pPciDev     The PCI device of the function.
 * @param   idxVector   The vector.
 */
static void pciVfioMsixSend(PPDMDEVINS pDevIns, PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t idxVector)
{
    PMSIXTBLENTRY pVec = &pFun->paMsixTbl[idxVector];
    pciVfioMsgSend(pDevIns, pPciDev, ((uint64_t)pVec->u32MsgAddrUpper << 32) | pVec->u32MsgAddr, pVec->u32MsgData);
}


/**
 * Checks whether an MSI-X vector can be delivered right now: MSI-X is enabled
 * and neither the function nor the vector is masked.
 *
 * @returns true if the vector can be delivered, false if it has to be held back.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 * @param   idxVector   The vector.
 */
DECLINLINE(bool) pciVfioMsixIsVectorOpen(PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t idxVector)
{
    /* Nothing is open while the config space is put together for a device which is
       being put into the slot, see pciVfioFunAttach().  A write of the guest to the
       table which was on its way when the device before went can get here then. */
    uint8_t const offMsixCtrl = pFun->offMsixCtrl;
    if (!offMsixCtrl)
        return false;
    uint16_t const fMsixCtrl = PDMPciDevGetWord(pPciDev, offMsixCtrl);
    return    (fMsixCtrl & (VBOX_PCI_MSIX_FLAGS_ENABLE | VBOX_PCI_MSIX_FLAGS_FUNCMASK)) == VBOX_PCI_MSIX_FLAGS_ENABLE
           && !(pFun->paMsixTbl[idxVector].u32VecCtrl & RT_BIT_32(0));
}


/**
 * Delivers an MSI-X vector if it is pending and can be delivered now.
 *
 * @param   pDevIns     The device instance.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 * @param   idxVector   The vector.
 */
static void pciVfioMsixDeliverPending(PPDMDEVINS pDevIns, PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t idxVector)
{
    if (   pciVfioMsixIsVectorOpen(pFun, pPciDev, idxVector)
        && ASMAtomicBitTestAndClear(pFun->pbmMsixPba, (int32_t)idxVector))
        pciVfioMsixSend(pDevIns, pFun, pPciDev, idxVector);
}


/**
 * Handles an MSI-X interrupt of the device: delivers it to the guest or
 * records it as pending if the guest has it masked.
 *
 * @param   pDevIns     The device instance.
 * @param   pFun        The function raising the interrupt.
 * @param   pPciDev     The PCI device of the function.
 * @param   idxVector   The vector.
 */
static void pciVfioMsixRaise(PPDMDEVINS pDevIns, PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t idxVector)
{
    if (pciVfioMsixIsVectorOpen(pFun, pPciDev, idxVector))
        pciVfioMsixSend(pDevIns, pFun, pPciDev, idxVector);
    else
    {
        /* The guest might be unmasking the vector right now, so look again after recording it. */
        ASMAtomicBitSet(pFun->pbmMsixPba, (int32_t)idxVector);
        pciVfioMsixDeliverPending(pDevIns, pFun, pPciDev, idxVector);
    }
}


/**
 * Handles a guest write to the MSI-X table.
 *
 * @param   pDevIns     The device instance.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 * @param   offTbl      Offset into the table, the caller made sure the access is inside of it.
 * @param   pv          What to write.
 * @param   cb          Number of bytes to write.
 */
static void pciVfioMsixTblWrite(PPDMDEVINS pDevIns, PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t offTbl,
                                void const *pv, size_t cb)
{
    memcpy((uint8_t *)pFun->paMsixTbl + offTbl, pv, cb);

    /* Only the mask bit of the vector control is implemented.  A vector which just
       got unmasked is sent what it has pending. */
    uint32_t const idxFirst = offTbl / sizeof(MSIXTBLENTRY);
    uint32_t const idxLast  = (uint32_t)((offTbl + cb - 1) / sizeof(MSIXTBLENTRY));
    for (uint32_t idxVector = idxFirst; idxVector <= idxLast; idxVector++)
    {
        pFun->paMsixTbl[idxVector].u32VecCtrl &= RT_BIT_32(0);
        pciVfioMsixDeliverPending(pDevIns, pFun, pPciDev, idxVector);
    }
}


/**
 * Reads from or writes to the device memory behind a memory BAR on behalf of
 * the guest.
 *
 * This always goes through the device file, also for a BAR which is mapped
 * into this process.  The host kernel takes the mapping away at times, while
 * the device doesn't decode memory for instance, and touching it then gets the
 * process a signal.  An access through the device file just fails.
 *
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   pBar        The BAR.
 * @param   offBar      Offset into the BAR, the caller made sure the access is inside of it.
 * @param   pv          Where to store what was read, or what to write.
 * @param   cb          Number of bytes to access.
 * @param   fWrite      Flag whether this is a write (true) or a read (false).
 */
static void pciVfioBarDevAccess(PVFIOPCI pThis, PCVFIOPCIFUN pFun, PCVFIOPCIBAR pBar, uint64_t offBar, void *pv, size_t cb,
                                bool fWrite)
{
    pciVfioFdAccess(pThis, pFun, pBar->offVfio + offBar, pv, cb, fWrite);
}


/**
 * Handles a guest access to a trapped segment of a memory BAR.
 *
 * The access is taken apart into what hits the MSI-X table, the MSI-X pending
 * bit array and the device memory around them.
 *
 * Nobody waits for an access which is on its way when the function goes out of
 * service: the guest loses its mappings then, which keeps new accesses away
 * and not one which got here before.  Such an access can still be at it when
 * the next device is put into the slot.  So this goes by nothing which changes
 * after the VM was built: where the table and the pending bit array are is
 * taken from the layout the VM was built from, which a device has to match to
 * get into the slot, and the memory of the two is allocated once, see
 * pciVfioMsixStateAlloc().  What such an access reads or writes there is of
 * no use to anybody and does no harm.
 *
 * @param   pDevIns     The device instance.
 * @param   pSeg        The segment being accessed.
 * @param   off         Offset into the segment.
 * @param   pv          Where to store what was read, or what to write.
 * @param   cb          Number of bytes to access.
 * @param   fWrite      Flag whether this is a write (true) or a read (false).
 */
static void pciVfioBarSegAccess(PPDMDEVINS pDevIns, PCVFIOPCIBARSEG pSeg, RTGCPHYS off, void *pv, unsigned cb, bool fWrite)
{
    PVFIOPCI     pThis   = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCVFIOPCIFUN pFun    = &pThis->aPciFuns[pSeg->iPciFun];
    PCVFIOPCIBAR pBar    = &pFun->aBars[pSeg->iBar];
    PPDMPCIDEV   pPciDev = pDevIns->apPciDevs[pSeg->iPciFun];
    bool const   fMsix   = pFun->Layout.fMsix && pFun->Layout.iBarMsix == pSeg->iBar;
    uint32_t const offMsixTbl = pFun->Layout.offMsixTbl;
    uint32_t const cbMsixTbl  = pFun->Layout.cbMsixTbl;
    uint32_t const offMsixPba = pFun->Layout.offMsixPba;
    uint32_t const cbMsixPba  = pFun->Layout.cbMsixPba;
    uint64_t     offBar  = pSeg->offBar + off;
    uint8_t     *pb      = (uint8_t *)pv;

    while (cb > 0)
    {
        /* Find out what the access hits first and how far that reaches. */
        enum { kNothing, kDevice, kMsixTbl, kMsixPba } enmWhat;
        uint64_t cbChunk = cb;
        if (offBar >= pBar->cbRegion)
            enmWhat = kNothing; /* The padding behind a BAR which doesn't end on a page boundary. */
        else
        {
            enmWhat = kDevice;
            cbChunk = RT_MIN(cbChunk, pBar->cbRegion - offBar);
            if (fMsix)
            {
                if (offBar - offMsixTbl < cbMsixTbl)
                {
                    enmWhat = kMsixTbl;
                    cbChunk = RT_MIN(cbChunk, (uint64_t)offMsixTbl + cbMsixTbl - offBar);
                }
                else if (offBar - offMsixPba < cbMsixPba)
                {
                    enmWhat = kMsixPba;
                    cbChunk = RT_MIN(cbChunk, (uint64_t)offMsixPba + cbMsixPba - offBar);
                }
                else
                {
                    if (offBar < offMsixTbl)
                        cbChunk = RT_MIN(cbChunk, offMsixTbl - offBar);
                    if (offBar < offMsixPba)
                        cbChunk = RT_MIN(cbChunk, offMsixPba - offBar);
                }
            }
        }

        switch (enmWhat)
        {
            case kDevice:
                pciVfioBarDevAccess(pThis, pFun, pBar, offBar, pb, (size_t)cbChunk, fWrite);
                break;
            case kMsixTbl:
                if (fWrite)
                    pciVfioMsixTblWrite(pDevIns, pFun, pPciDev, (uint32_t)(offBar - offMsixTbl), pb, (size_t)cbChunk);
                else
                    memcpy(pb, (uint8_t const *)pFun->paMsixTbl + (offBar - offMsixTbl), (size_t)cbChunk);
                break;
            case kMsixPba:
                /* Read-only for the guest. */
                if (!fWrite)
                    memcpy(pb, (uint8_t const *)pFun->pbmMsixPba + (offBar - offMsixPba), (size_t)cbChunk);
                break;
            default:
                if (!fWrite)
                    memset(pb, 0xff, (size_t)cbChunk);
                break;
        }

        offBar += cbChunk;
        pb     += cbChunk;
        cb     -= (unsigned)cbChunk;
    }
}


/**
 * @callback_method_impl{FNIOMMMIONEWREAD}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioMmioRead(PPDMDEVINS pDevIns, void *pvUser, RTGCPHYS off, void *pv, unsigned cb)
{
    pciVfioBarSegAccess(pDevIns, (PCVFIOPCIBARSEG)pvUser, off, pv, cb, false /*fWrite*/);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNIOMMMIONEWWRITE}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioMmioWrite(PPDMDEVINS pDevIns, void *pvUser, RTGCPHYS off, void const *pv, unsigned cb)
{
    pciVfioBarSegAccess(pDevIns, (PCVFIOPCIBARSEG)pvUser, off, (void *)(uintptr_t)pv, cb, true /*fWrite*/);
    return VINF_SUCCESS;
}


/**
 * Asks the kernel about a region of a function.
 *
 * @returns VBox status code.
 * @param   pThis               The VFIO PCI device instance.
 * @param   pFun                The function, with the device file in place.
 * @param   uRegion             The region, VFIO_PCI_XXX_REGION_INDEX.
 * @param   pRegionInfo         Where to return the information about the region.
 * @param   fRefusalIsNoRegion  Whether the kernel refusing to tell of the region, with
 *                              EINVAL, is to come back as a region without flags and
 *                              without a size, see pciVfioQueryVgaRegionInfo().
 */
static int pciVfioQueryRegionInfoWorker(PVFIOPCI pThis, PVFIOPCIFUN pFun, uint32_t uRegion, struct vfio_region_info *pRegionInfo,
                                        bool fRefusalIsNoRegion)
{
    RT_ZERO(*pRegionInfo);
    pRegionInfo->argsz = sizeof(*pRegionInfo);
    pRegionInfo->index = uRegion;

    int rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_GET_REGION_INFO, pRegionInfo);
    if (rcLnx == -1)
    {
        int const iErrno = errno;
        if (   fRefusalIsNoRegion
            && iErrno == EINVAL)
        {
            RT_ZERO(*pRegionInfo);
            return VINF_SUCCESS;
        }
        return pciVfioSetError(pThis, RTErrConvertFromErrno(iErrno), RT_SRC_POS,
                               N_("Getting information for region %u of opened VFIO device failed with %d"), uRegion, iErrno);
    }

    const int iInstance = pThis->iInstance;
    LogRel(("VFIO#%d.%u: Region %u:\n"
            "VFIO#%d.%u:     flags:       %#RX32\n"
            "VFIO#%d.%u:     index:       %#RU32\n"
            "VFIO#%d.%u:     cap_offset:  %#RX32\n"
            "VFIO#%d.%u:     size:        %#RX64\n"
            "VFIO#%d.%u:     offset:      %#RX64\n",
            iInstance, pFun->uPciFun, uRegion,
            iInstance, pFun->uPciFun, pRegionInfo->flags,
            iInstance, pFun->uPciFun, pRegionInfo->index,
            iInstance, pFun->uPciFun, pRegionInfo->cap_offset,
            iInstance, pFun->uPciFun, pRegionInfo->size,
            iInstance, pFun->uPciFun, pRegionInfo->offset));

    return VINF_SUCCESS;
}


DECLINLINE(int) pciVfioQueryRegionInfo(PVFIOPCI pThis, PVFIOPCIFUN pFun, uint32_t uRegion, struct vfio_region_info *pRegionInfo)
{
    return pciVfioQueryRegionInfoWorker(pThis, pFun, uRegion, pRegionInfo, false /*fRefusalIsNoRegion*/);
}


/**
 * Checks whether VFIO flags a region as one where the MSI-X table may be mapped.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   uRegion     The VFIO region.
 * @param   cbInfo      Size of the region information including its capabilities, as VFIO reported it.
 * @param   pfMsix      Where to return whether the region has the capability.
 */
static int pciVfioBarContainsMsix(PVFIOPCI pThis, PVFIOPCIFUN pFun, uint32_t uRegion, uint32_t cbInfo, bool *pfMsix)
{
    *pfMsix = false;
    if (   cbInfo < sizeof(struct vfio_region_info) + sizeof(struct vfio_info_cap_header)
        || cbInfo > _64K)
        return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                   N_("The information for region %u of the VFIO device has an unexpected size of %u bytes"),
                                   uRegion, cbInfo);

    struct vfio_region_info *pRegionInfo = (struct vfio_region_info *)RTMemTmpAllocZ(cbInfo);
    if (!pRegionInfo)
        return VERR_NO_TMP_MEMORY;

    pRegionInfo->argsz = cbInfo;
    pRegionInfo->index = uRegion;

    int rc = VINF_SUCCESS;
    int rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_GET_REGION_INFO, pRegionInfo);
    if (rcLnx != -1)
    {
        /* Walk the capabilities, they form a list linked by offsets into the buffer. */
        uint32_t offCap = pRegionInfo->cap_offset;
        for (unsigned cCapsLeft = 64; offCap != 0; cCapsLeft--)
        {
            if (   !cCapsLeft
                || offCap < sizeof(*pRegionInfo)
                || offCap > cbInfo - sizeof(struct vfio_info_cap_header))
            {
                rc = pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                         N_("The capabilities of region %u of the VFIO device are malformed"), uRegion);
                break;
            }

            struct vfio_info_cap_header const *pHdr = (struct vfio_info_cap_header const *)((uint8_t *)pRegionInfo + offCap);
            if (pHdr->id == VFIO_REGION_INFO_CAP_MSIX_MAPPABLE)
            {
                *pfMsix = true;
                break;
            }
            offCap = pHdr->next;
        }
    }
    else
        rc = pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                 N_("Getting information for region %u of opened VFIO device failed with %d"), uRegion, errno);

    RTMemTmpFree(pRegionInfo);
    return rc;
}


static int pciVfioSetupBar(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMDEVINS pDevIns, PPDMPCIDEV pPciDev, uint32_t uRegion, uint32_t uVfioRegion)
{
    struct vfio_region_info RegionInfo; RT_ZERO(RegionInfo);
    int rc = pciVfioQueryRegionInfo(pThis, pFun, uVfioRegion, &RegionInfo);
    if (RT_FAILURE(rc))
        return rc;

    pFun->aBars[uRegion].iPciFun = pFun->uPciFun;

    if (   RegionInfo.flags
        && RegionInfo.size)
    {
        uint32_t u32PciBar;
        rc = pciVfioCfgSpaceReadU32(pFun, VBOX_PCI_BASE_ADDRESS_0 + (uRegion * sizeof(uint32_t)), &u32PciBar);
        if (RT_FAILURE(rc))
            return rc;

        pFun->aBars[uRegion].cbRegion  = RegionInfo.size;
        if (u32PciBar & RT_BIT_32(0))
        {
            /* PIO. */
            pFun->aBars[uRegion].bType    = 1;
            pFun->aBars[uRegion].offVfio = RegionInfo.offset;

            rc = PDMDevHlpPCIIORegionCreateIoEx(pDevIns, pPciDev, uRegion, RegionInfo.size,
                                                pciVfioPioWrite, pciVfioPioRead, &pFun->aBars[uRegion],
                                                "PIO", NULL /*paExtDescs*/, &pFun->aBars[uRegion].hIoPort);
            AssertRCReturn(rc, PDMDEV_SET_ERROR(pDevIns, rc, N_("Cannot register PCI I/O region")));
        }
        else
        {
            /* Check whether this might be a region containing MSI-X state. */
            if (RegionInfo.flags & VFIO_REGION_INFO_FLAG_CAPS)
            {
                bool fMsix = false;

                rc = pciVfioBarContainsMsix(pThis, pFun, uVfioRegion, RegionInfo.argsz, &fMsix);
                if (RT_FAILURE(rc))
                    return rc;

                if (fMsix)
                    pFun->iBarMsix = uRegion;
            }

            /*
             * Map the region if VFIO allows it, if it can be read and written and if it
             * consists of whole pages.  A region which can't be mapped is accessed through
             * the device file descriptor, which means trapping every access of the guest.
             */
            PVFIOPCIBAR    pBar          = &pFun->aBars[uRegion];
            uint32_t const fVfioMappable = VFIO_REGION_INFO_FLAG_MMAP | VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE;
            pBar->bType   = 2;
            pBar->offVfio = RegionInfo.offset;
            pBar->pvMmio  = NULL;
            if (   (RegionInfo.flags & fVfioMappable) == fVfioMappable
                && !(RegionInfo.size & GUEST_PAGE_OFFSET_MASK))
            {
                void *pvMmio = mmap(NULL, RegionInfo.size, PROT_READ | PROT_WRITE, MAP_FILE | MAP_SHARED, pFun->iFdVfio,
                                    RegionInfo.offset);
                if (pvMmio == MAP_FAILED)
                    return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                               N_("Mapping BAR%u at offset %#RX64 with size %RX64 failed with %d"),
                                               uRegion, RegionInfo.offset, RegionInfo.size, errno);
                pBar->pvMmio = pvMmio;
            }
            else
                LogRel(("VFIO#%d.%u: BAR%u can't be mapped (flags %#RX32, size %#RX64), trapping all accesses to it\n",
                        pThis->iInstance, pFun->uPciFun, uRegion, RegionInfo.flags, RegionInfo.size));

            uint32_t enmAddrSpace = PCI_ADDRESS_SPACE_MEM;
            if ((u32PciBar & (RT_BIT_32(2) | RT_BIT_32(1))) == PCI_ADDRESS_SPACE_BAR64)
                enmAddrSpace |= PCI_ADDRESS_SPACE_BAR64;
            if (u32PciBar & PCI_ADDRESS_SPACE_MEM_PREFETCH)
                enmAddrSpace |= PCI_ADDRESS_SPACE_MEM_PREFETCH;

            pBar->fInterceptMmio = pFun->fInterceptMmio || !pBar->pvMmio;
            pBar->enmAddrSpace   = (PCIADDRESSSPACE)enmAddrSpace;
            /* The MMIO regions get created at a later stage. */
        }
    }
    else /* Not available. */
        Assert(RegionInfo.size == 0);

    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNIOMIOPORTNEWOUT}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioVgaPioWrite(PPDMDEVINS pDevIns, void *pvUser, RTIOPORT offPort, uint32_t u32, unsigned cb)
{
    PVFIOPCI     pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCVFIOPCIFUN pFun  = (PCVFIOPCIFUN)pvUser;
    AssertReturn(cb <= sizeof(u32), VINF_SUCCESS);

    pciVfioFdAccess(pThis, pFun, pFun->offVga + offPort, &u32, cb, true /*fWrite*/);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNIOMIOPORTNEWIN}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioVgaPioRead(PPDMDEVINS pDevIns, void *pvUser, RTIOPORT offPort, uint32_t *pu32, unsigned cb)
{
    PVFIOPCI     pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCVFIOPCIFUN pFun  = (PCVFIOPCIFUN)pvUser;
    AssertReturn(cb <= sizeof(*pu32), VERR_IOM_IOPORT_UNUSED);

    uint32_t u32 = UINT32_MAX;
    pciVfioFdAccess(pThis, pFun, pFun->offVga + offPort, &u32, cb, false /*fWrite*/);
    *pu32 = u32;
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNIOMMMIONEWREAD}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioVgaMmioRead(PPDMDEVINS pDevIns, void *pvUser, RTGCPHYS off, void *pv, unsigned cb)
{
    PVFIOPCI     pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCVFIOPCIFUN pFun  = (PCVFIOPCIFUN)pvUser;

    pciVfioFdAccess(pThis, pFun, pFun->offVga + off, pv, cb, false /*fWrite*/);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNIOMMMIONEWWRITE}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioVgaMmioWrite(PPDMDEVINS pDevIns, void *pvUser, RTGCPHYS off, void const *pv, unsigned cb)
{
    PVFIOPCI     pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCVFIOPCIFUN pFun  = (PCVFIOPCIFUN)pvUser;

    pciVfioFdAccess(pThis, pFun, pFun->offVga + off, (void *)(uintptr_t)pv, cb, true /*fWrite*/);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNIOMMMIONEWFILL}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioVgaMmioFill(PPDMDEVINS pDevIns, void *pvUser, RTGCPHYS off, uint32_t u32Item, unsigned cbItem, unsigned cItems)
{
    PVFIOPCI     pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCVFIOPCIFUN pFun  = (PCVFIOPCIFUN)pvUser;
    AssertReturn(cbItem == 1 || cbItem == 2 || cbItem == 4, VINF_SUCCESS);

    /* What is filled has to be inside the legacy video memory range, the offset is the absolute address. */
    if (   off <  VFIO_PCI_VGA_MEM_START
        || off >= VFIO_PCI_VGA_MEM_START + VFIO_PCI_VGA_MEM_SIZE)
        return VINF_SUCCESS;
    uint64_t cbLeft = RT_MIN((uint64_t)cbItem * cItems, VFIO_PCI_VGA_MEM_START + VFIO_PCI_VGA_MEM_SIZE - off);

    /* Write it in pieces from a buffer full of items; the buffer size is a multiple of all item sizes. */
    uint8_t abBuf[_1K];
    for (unsigned i = 0; i < sizeof(abBuf); i++)
        abBuf[i] = (uint8_t)(u32Item >> ((i % cbItem) * 8));
    while (cbLeft > 0)
    {
        size_t const cbChunk = (size_t)RT_MIN(cbLeft, sizeof(abBuf));
        pciVfioFdAccess(pThis, pFun, pFun->offVga + off, abBuf, cbChunk, true /*fWrite*/);
        off    += cbChunk;
        cbLeft -= cbChunk;
    }
    return VINF_SUCCESS;
}


/**
 * Creates the legacy VGA I/O port and memory ranges for a function.
 *
 * @returns VBox status code.
 * @param   pFun        The function.
 * @param   pDevIns     The device instance.
 */
static int pciVfioVgaCreateRanges(PVFIOPCIFUN pFun, PPDMDEVINS pDevIns)
{
    int rc = PDMDevHlpIoPortCreateExAndMap(pDevIns, 0x3b0, 0x3bb - 0x3b0 + 1, IOM_IOPORT_F_ABS,
                                           pciVfioVgaPioWrite, pciVfioVgaPioRead, NULL, NULL, pFun, /** @todo String I/O */
                                           "VFIO VGA #1", NULL /*paExtDescs*/, &pFun->hVgaIoPort1);
    if (RT_FAILURE(rc))
        return PDMDEV_SET_ERROR(pDevIns, rc, "Mapping legacy VGA ports 0x3b0 - 0x3bb failed");

    rc = PDMDevHlpIoPortCreateExAndMap(pDevIns, 0x3c0, 0x3df - 0x3c0 + 1, IOM_IOPORT_F_ABS,
                                       pciVfioVgaPioWrite, pciVfioVgaPioRead, NULL, NULL, pFun, /** @todo String I/O */
                                       "VFIO VGA #2", NULL /*paExtDescs*/, &pFun->hVgaIoPort2);
    if (RT_FAILURE(rc))
        return PDMDEV_SET_ERROR(pDevIns, rc, "Mapping legacy VGA ports 0x3c0 - 0x3df failed");

    /*
     * The MDA/CGA/EGA/VGA/whatever fixed MMIO area.
     */
    rc = PDMDevHlpMmioCreateExAndMap(pDevIns, VFIO_PCI_VGA_MEM_START, VFIO_PCI_VGA_MEM_SIZE,
                                     IOMMMIO_FLAGS_READ_PASSTHRU | IOMMMIO_FLAGS_WRITE_PASSTHRU | IOMMMIO_FLAGS_ABS,
                                     NULL /*pPciDev*/, UINT32_MAX /*iPciRegion*/,
                                     pciVfioVgaMmioWrite, pciVfioVgaMmioRead, pciVfioVgaMmioFill, pFun,
                                     "VFIO VGA - VGA Video Buffer", &pFun->hVgaMmio);
    AssertRCReturn(rc, rc);
    return VINF_SUCCESS;
}


/**
 * Asks the kernel for the legacy VGA region of a function.
 *
 * The kernel refuses to tell of this region, with EINVAL, where it has none to
 * give for the function: the function is no VGA device, the kernel was built
 * without CONFIG_VFIO_PCI_VGA, or vfio-pci was told not to give it away (its
 * parameter disable_vga).  That comes back from here as a region without flags
 * and without a size, which is how the kernel tells of a BAR the device
 * doesn't have.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function, with the device file in place.
 * @param   pRegionInfo Where to return the information about the region.
 */
static int pciVfioQueryVgaRegionInfo(PVFIOPCI pThis, PVFIOPCIFUN pFun, struct vfio_region_info *pRegionInfo)
{
    int rc = pciVfioQueryRegionInfoWorker(pThis, pFun, VFIO_PCI_VGA_REGION_INDEX, pRegionInfo, true /*fRefusalIsNoRegion*/);
    if (   RT_SUCCESS(rc)
        && (   !pRegionInfo->flags
            || !pRegionInfo->size))
        LogRel(("VFIO#%d.%u: The kernel of the host has no legacy VGA ranges to give for the function: the function is no VGA "
                "device, or the kernel was built without CONFIG_VFIO_PCI_VGA, or its module vfio-pci has the parameter "
                "disable_vga set\n", pThis->iInstance, pFun->uPciFun));
    return rc;
}


static int pciVfioSetupVga(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMDEVINS pDevIns)
{
    struct vfio_region_info RegionInfo; RT_ZERO(RegionInfo);
    int rc = pciVfioQueryVgaRegionInfo(pThis, pFun, &RegionInfo);
    if (RT_FAILURE(rc))
        return rc;

    if (   !RegionInfo.flags
        || !RegionInfo.size)
        return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                   N_("The kernel of the host has no legacy VGA ranges of the device which could be exposed to the "
                                      "guest, as ExposeVga asks for. It was built without CONFIG_VFIO_PCI_VGA, or its module "
                                      "vfio-pci has the parameter disable_vga set"));

    pFun->offVga = RegionInfo.offset;

    rc = pciVfioVgaCreateRanges(pFun, pDevIns);
    if (RT_SUCCESS(rc))
        pFun->fVga = true;
    return rc;
}


/**
 * HC access handler for the ROM.
 *
 * @returns VINF_SUCCESS if the handler have carried out the operation.
 * @returns VINF_PGM_HANDLER_DO_DEFAULT if the caller should carry out the access operation.
 * @param   pVM             VM Handle.
 * @param   pVCpu           The cross context CPU structure for the calling EMT.
 * @param   GCPhys          The physical address the guest is writing to.
 * @param   pvPhys          The HC mapping of that address.
 * @param   pvBuf           What the guest is reading/writing.
 * @param   cbBuf           How much it's reading/writing.
 * @param   enmAccessType   The access type.
 * @param   fOrigin         Who is making the access.
 * @param   uUser           User argument.
 */
static DECLCALLBACK(VBOXSTRICTRC)
pciVfioRomWriteHandler(PVM pVM, PVMCPU pVCpu, RTGCPHYS GCPhys, void *pvPhys, void *pvBuf, size_t cbBuf,
                          PGMACCESSTYPE enmAccessType, PGMACCESSORIGIN fOrigin, uint64_t uUser)
{
    RT_NOREF(pVM, pVCpu, GCPhys, pvPhys, pvBuf, cbBuf, enmAccessType, fOrigin, uUser);

    LogRelMax(10, ("VFIO: Attempted write access to ROM region\n"));
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNPCIIOREGIONMAP}
 */
DECLCALLBACK(int) pciVfioRomRegionMapUnmap(PPDMDEVINS pDevIns, PPDMPCIDEV pPciDev, uint32_t iRegion,
                                           RTGCPHYS GCPhysAddress, RTGCPHYS cb, PCIADDRESSSPACE enmType)
{
    RT_NOREF(iRegion, enmType);
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    int      rc;
    Assert(pPciDev == pDevIns->apPciDevs[pPciDev->uDevFn & 0x7]);
    PVFIOPCIFUN pFun = &pThis->aPciFuns[pPciDev->uDevFn & 0x7];

    Log(("pciVfioRomRegionMapUnmap: iRegion=%d GCPhysAddress=%RGp cb=%RGp enmType=%d\n", iRegion, GCPhysAddress, cb, enmType));
    if (GCPhysAddress != NIL_RTGCPHYS)
    {
        /* Map the ROM. */
        rc = PDMDevHlpMmio2Map(pDevIns, pFun->hRom, GCPhysAddress);
        AssertRC(rc);

        if (RT_SUCCESS(rc))
        {
            rc = PDMDevHlpPGMHandlerPhysicalRegister(pDevIns, GCPhysAddress, GCPhysAddress + cb - 1,
                                                     pFun->hRomAccHndType, "VFIO ROM");
            AssertRC(rc);
        }

        if (RT_SUCCESS(rc))
        {
            pFun->GCPhysRom = GCPhysAddress;
            Log(("pciVfioRomRegionMapUnmap: GCPhysRom=%RGp cb=%RGp\n", GCPhysAddress, cb));
        }
        rc = VINF_PCI_MAPPING_DONE; /* caller only cares about this status, so it is okay that we overwrite errors here. */
    }
    else
    {
        rc = PDMDevHlpPGMHandlerPhysicalDeregister(pDevIns, pFun->GCPhysRom);
        AssertRC(rc);
        pFun->GCPhysRom = NIL_RTGCPHYS;
    }
    return rc;
}


/**
 * Creates the ROM of a function for the guest: memory which the ROM of the
 * device gets copied to, and what it takes to keep the guest from writing to it.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function, with the size of the ROM set.
 * @param   pPciDev     The PCI device of the function.
 */
static int pciVfioRomCreate(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev)
{
    PPDMDEVINS const pDevIns = pThis->pDevIns;

    /** @todo Currently we will map the ROM as MMIO2 region as we lack the necessary
     * infrastructure to register ROMs for PCI BARs. This is wrong because MMIO2 regions
     * are mapped read/write. To protect against writes we put an access handler over the region,
     * which will discard (and log) all writes.
     */
    int rc = PDMDevHlpPCIIORegionCreateMmio2Ex(pDevIns, pPciDev, VBOX_PCI_ROM_SLOT, pFun->cbRom,
                                               PCI_ADDRESS_SPACE_MEM_PREFETCH, 0 /*fFlags*/,
                                               pciVfioRomRegionMapUnmap, "ROM",
                                               &pFun->pvRom, &pFun->hRom);
    AssertLogRelRCReturn(rc, PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                                 N_("Failed to allocate %zu bytes of ROM"), pFun->cbRom));

    rc = PDMDevHlpPGMHandlerPhysicalTypeRegister(pDevIns, PGMPHYSHANDLERKIND_WRITE,
                                                 pciVfioRomWriteHandler, "VFIO ROM", &pFun->hRomAccHndType);
    AssertRCReturn(rc, rc);
    return VINF_SUCCESS;
}


static int pciVfioSetupRom(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, PPDMDEVINS pDevIns)
{
    struct vfio_region_info RegionInfo; RT_ZERO(RegionInfo);
    int rc = pciVfioQueryRegionInfo(pThis, pFun, VFIO_PCI_ROM_REGION_INDEX, &RegionInfo);
    if (RT_FAILURE(rc))
        return rc;

    /* No ROM, nothing to do. */
    if (   RegionInfo.flags == 0
        && RegionInfo.size == 0)
        return VINF_SUCCESS;

    /*
     * The ROM is copied into memory of this process, as much of it as the device
     * says it has.  The size has to be one a layout can have, which is what a
     * VM starting without the device is built from, see pciVfioFunLayoutFromCfg().
     */
    if (   RegionInfo.size
        && (   !RT_IS_POWER_OF_TWO(RegionInfo.size)
            || (RegionInfo.size & GUEST_PAGE_OFFSET_MASK)
            || RegionInfo.size > _256M))
        return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                   N_("The ROM of the PCI device has a size which can't be passed through (%#RX64 bytes)"),
                                   (uint64_t)RegionInfo.size);

    pFun->offRom = RegionInfo.offset;
    pFun->cbRom  = RegionInfo.size;

    rc = pciVfioRomCreate(pThis, pFun, pPciDev);
    if (RT_FAILURE(rc))
        return rc;

    ssize_t cbRead = pread(pFun->iFdVfio, pFun->pvRom, pFun->cbRom, pFun->offRom);
    if (cbRead != (ssize_t)pFun->cbRom)
        return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                   N_("Failed to read %zu bytes of ROM from the device"), pFun->cbRom);

    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNPCIIOREGIONMAP}
 */
DECLCALLBACK(int) pciVfioMmioMapUnmap(PPDMDEVINS pDevIns, PPDMPCIDEV pPciDev, uint32_t iRegion,
                                      RTGCPHYS GCPhysAddress, RTGCPHYS cb, PCIADDRESSSPACE enmType)
{
    RT_NOREF(enmType, cb);
    PVFIOPCI     pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    Assert(pPciDev == pDevIns->apPciDevs[pPciDev->idxSubDev]);
    PVFIOPCIFUN  pFun  = &pThis->aPciFuns[pPciDev->idxSubDev];
    PCVFIOPCIBAR pBar  = &pFun->aBars[iRegion];

    Log(("pciVfioMmioMapUnmap: iRegion=%d GCPhysAddress=%RGp cb=%RGp enmType=%d\n", iRegion, GCPhysAddress, cb, enmType));

    /* The segments of the BAR follow each other without gaps. */
    for (uint8_t iSeg = 0; iSeg < pBar->cSegs; iSeg++)
    {
        PCVFIOPCIBARSEG pSeg = &pBar->aSegs[iSeg];
        int             rc;
        if (GCPhysAddress != NIL_RTGCPHYS)
        {
            if (pSeg->fTrapped)
                rc = PDMDevHlpMmioMap(pDevIns, pSeg->hnd.hMmio, GCPhysAddress + pSeg->offBar);
            else
                rc = PDMDevHlpMmio2Map(pDevIns, pSeg->hnd.hMmio2, GCPhysAddress + pSeg->offBar);
        }
        else if (pSeg->fTrapped)
            rc = PDMDevHlpMmioUnmap(pDevIns, pSeg->hnd.hMmio);
        else
            rc = PDMDevHlpMmio2Unmap(pDevIns, pSeg->hnd.hMmio2);
        AssertRC(rc);
    }

    return VINF_PCI_MAPPING_DONE;
}


/**
 * Creates the MMIO and MMIO2 regions for a memory BAR and registers the BAR
 * with the PCI bus.
 *
 * The guest gets to see the BAR with the size it has on the device.  The device
 * memory is mapped into the guest, except for the pages holding the MSI-X table
 * and the MSI-X pending bit array, which are trapped.  All of the BAR is
 * trapped if it can't be mapped or if this was requested in the configuration.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function the BAR belongs to.
 * @param   pPciDev     The PCI device of the function.
 * @param   iBar        The BAR.
 */
static int pciVfioBarSetupMmio(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint8_t iBar)
{
    PPDMDEVINS     pDevIns      = pThis->pDevIns;
    PVFIOPCIBAR    pBar         = &pFun->aBars[iBar];
    uint64_t const cbBarAligned = RT_ALIGN_64(pBar->cbRegion, GUEST_PAGE_SIZE);

    /*
     * Work out the page ranges to trap, sorted by offset.
     */
    struct
    {
        uint64_t offStart;
        uint64_t offEnd;
    }        aTraps[2];
    unsigned cTraps = 0;
    RT_ZERO(aTraps);
    if (pBar->fInterceptMmio)
    {
        aTraps[0].offStart = 0;
        aTraps[0].offEnd   = cbBarAligned;
        cTraps = 1;
    }
    else if (   pFun->Layout.fMsix
             && pFun->Layout.iBarMsix == iBar)
    {
        uint64_t const offTblStart = pFun->Layout.offMsixTbl & ~(uint64_t)GUEST_PAGE_OFFSET_MASK;
        uint64_t const offPbaStart = pFun->Layout.offMsixPba & ~(uint64_t)GUEST_PAGE_OFFSET_MASK;
        unsigned const iTbl        = offTblStart <= offPbaStart ? 0 : 1;
        aTraps[iTbl].offStart     = offTblStart;
        aTraps[iTbl].offEnd       = RT_ALIGN_64((uint64_t)pFun->Layout.offMsixTbl + pFun->Layout.cbMsixTbl, GUEST_PAGE_SIZE);
        aTraps[iTbl ^ 1].offStart = offPbaStart;
        aTraps[iTbl ^ 1].offEnd   = RT_ALIGN_64((uint64_t)pFun->Layout.offMsixPba + pFun->Layout.cbMsixPba, GUEST_PAGE_SIZE);
        cTraps = 2;
        if (aTraps[1].offStart <= aTraps[0].offEnd)
        {
            /* The same or neighbouring pages, make it one range. */
            aTraps[0].offEnd = RT_MAX(aTraps[0].offEnd, aTraps[1].offEnd);
            cTraps = 1;
        }
    }

    /*
     * Split the BAR into segments accordingly.
     */
    uint64_t offBar = 0;
    pBar->cSegs = 0;
    for (unsigned i = 0; i <= cTraps; i++)
    {
        uint64_t const offEndMapped = i < cTraps ? aTraps[i].offStart : cbBarAligned;
        if (offEndMapped > offBar)
        {
            AssertReturn(pBar->cSegs < RT_ELEMENTS(pBar->aSegs), VERR_INTERNAL_ERROR_3);
            PVFIOPCIBARSEG pSeg = &pBar->aSegs[pBar->cSegs++];
            pSeg->iPciFun  = (uint8_t)pFun->uPciFun;
            pSeg->iBar     = iBar;
            pSeg->fTrapped = false;
            pSeg->offBar   = offBar;
            pSeg->cbSeg    = offEndMapped - offBar;
        }
        if (i < cTraps)
        {
            AssertReturn(pBar->cSegs < RT_ELEMENTS(pBar->aSegs), VERR_INTERNAL_ERROR_3);
            PVFIOPCIBARSEG pSeg = &pBar->aSegs[pBar->cSegs++];
            pSeg->iPciFun  = (uint8_t)pFun->uPciFun;
            pSeg->iBar     = iBar;
            pSeg->fTrapped = true;
            pSeg->offBar   = aTraps[i].offStart;
            pSeg->cbSeg    = aTraps[i].offEnd - aTraps[i].offStart;
            offBar = aTraps[i].offEnd;
        }
    }

    /*
     * Create the regions.
     */
    for (uint8_t iSeg = 0; iSeg < pBar->cSegs; iSeg++)
    {
        PVFIOPCIBARSEG pSeg = &pBar->aSegs[iSeg];
        int            rc;
        if (pSeg->fTrapped)
            rc = PDMDevHlpMmioCreate(pDevIns, pSeg->cbSeg, pPciDev, iBar /*iPciRegion*/,
                                     pciVfioMmioWrite, pciVfioMmioRead, pSeg,
                                     IOMMMIO_FLAGS_READ_PASSTHRU | IOMMMIO_FLAGS_WRITE_PASSTHRU, "MMIO",
                                     &pSeg->hnd.hMmio);
        else
            rc = PDMDevHlpMmio2CreateFromExisting(pDevIns, pPciDev, iBar + iSeg * 0x10 /* has to be unique for the PCI device */,
                                                  pSeg->cbSeg, 0 /*fFlags*/, "MMIO",
                                                  (uint8_t *)pBar->pvMmio + pSeg->offBar, &pSeg->hnd.hMmio2);
        AssertLogRelRCReturn(rc, rc);
    }

    /* The mapping is done by us as it depends on the segments. */
    return pDevIns->pHlpR3->pfnPCIIORegionRegister(pDevIns, pPciDev, iBar, pBar->cbRegion, pBar->enmAddrSpace,
                                                   PDMPCIDEV_IORGN_F_NO_HANDLE | PDMPCIDEV_IORGN_F_NEW_STYLE,
                                                   UINT64_MAX, pciVfioMmioMapUnmap);
}


/** @name INTx: how long after an interrupt the device is asked for the next one.
 *
 * The first time is short: a guest which deals with the interrupt right away
 * gets the next one without much of a delay.  A device which says each time it
 * is asked that it has an interrupt is one the guest has not dealt with yet, or
 * one the guest doesn't deal with at all.  The time is doubled then, up to the
 * longest one, which bounds what such a device costs: the pulses for the guest,
 * each of which takes an EMT out of the guest, and the turns of the interrupt
 * thread.  A device which has its next interrupt ready each time it is asked
 * looks the same, so the longest time is also what a device with many
 * interrupts gets by with: 500 a second.
 *
 * That holds for a device which answers while it is being asked, see
 * pciVfioIntxNextAskDelay().  One the host has to mask at its interrupt
 * controller answers a little later and is told by how long it takes; a host
 * which is slow passing that on has the time start short again, and what such
 * a device costs is bounded by the shortest time plus that slowness then.
 * @{ */
/** The shortest time, in microseconds. */
#define PCIVFIO_INTX_ASK_DELAY_MIN_US   UINT32_C(100)
/** The longest time, in microseconds. */
#define PCIVFIO_INTX_ASK_DELAY_MAX_US   UINT32_C(2000)
/** @} */


RT_C_DECLS_BEGIN
DECLHIDDEN(uint32_t) pciVfioIntxNextAskDelay(uint32_t cUsDelay, bool fAnswered, uint64_t nsAsked, uint64_t nsNow);
RT_C_DECLS_END

/**
 * Works out how long to wait until a function is asked for its next INTx
 * interrupt, when it has just raised one.
 *
 * An interrupt which is the answer of the device to being asked is one the guest
 * has not dealt with yet, and the time grows.  A device answers while it is being
 * asked if the host can tell by looking at the device, which it can for all but
 * old ones.  One which the host has to mask at its interrupt controller takes a
 * little longer: what comes within twice the time waited before counts as its
 * answer.  Any other interrupt is a new one of a device which was dealt with,
 * and the time starts short again.
 *
 * This has no caller outside of this file but the testcase.
 *
 * @returns The time to wait, in microseconds.
 * @param   cUsDelay    The time waited before the device was asked last.
 * @param   fAnswered   Whether the device answered while it was being asked.
 * @param   nsAsked     When the device was asked last, 0 if it wasn't under this interrupt setup.
 * @param   nsNow       The time now.
 */
DECLHIDDEN(uint32_t) pciVfioIntxNextAskDelay(uint32_t cUsDelay, bool fAnswered, uint64_t nsAsked, uint64_t nsNow)
{
    if (   fAnswered
        || (   nsAsked
            && nsNow - nsAsked < (uint64_t)cUsDelay * 2 * RT_NS_1US))
        return RT_MIN(cUsDelay * 2, PCIVFIO_INTX_ASK_DELAY_MAX_US);
    return PCIVFIO_INTX_ASK_DELAY_MIN_US;
}


/**
 * Passes an INTx interrupt of a function on to the guest, on an EMT.
 *
 * The guest gets a pulse on the interrupt line: the line goes up and down again.
 * A line which stays up would be an interrupt which never ends for the guest, as
 * nothing tells the device when the guest is done with it, see the remarks on
 * shortcomings at the top of this file.  An interrupt controller which is busy
 * with an earlier pulse lets this one pass; pciVfioIrqPoller() keeps asking the
 * device, so a pulse follows for as long as the device has something.
 *
 * This takes the PCI lock, and the interrupt thread must not wait for that
 * lock: whoever changes the interrupt setup holds it and waits for the thread,
 * see pciVfioIrqPollerSwitchMode().  By the time this gets its turn the setup
 * the interrupt came from may be history, the interrupt is dropped then.
 *
 * @returns VBox status code.
 * @param   pDevIns     The device instance.
 * @param   iPciFun     The function.
 * @param   uIntxGen    VFIOPCIFUN::uIntxGen when the interrupt came.
 */
static DECLCALLBACK(int) pciVfioIntxPulseOnEmt(PPDMDEVINS pDevIns, uintptr_t iPciFun, uintptr_t uIntxGen)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    AssertReturn(iPciFun < RT_ELEMENTS(pThis->aPciFuns), VERR_INVALID_PARAMETER);
    PVFIOPCIFUN   pFun    = &pThis->aPciFuns[iPciFun];
    PPDMPCIDEV    pPciDev = pDevIns->apPciDevs[iPciFun];
    PCPDMPCIHLPR3 pPciHlp = (PCPDMPCIHLPR3)pPciDev->Int.s.pvPciBusPtrR3;
    AssertPtrReturn(pPciHlp, VERR_INTERNAL_ERROR_3);

    /* Not while a device is put into the slot or taken out of it, and not while the guest changes the interrupt setup. */
    int rc = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRCReturn(rc, rc);
    rc = pPciHlp->pfnLock(pDevIns, VERR_IGNORED);
    if (RT_SUCCESS(rc))
    {
        if (   !pFun->fGone
            && pFun->uIrqMode == VFIO_PCI_INTX_IRQ_INDEX
            && ASMAtomicReadU32(&pFun->uIntxGen) == (uint32_t)uIntxGen)
            PDMDevHlpPCISetIrqEx(pDevIns, pPciDev, 0 /*iIrq*/, PDM_IRQ_LEVEL_FLIP_FLOP);
        pPciHlp->pfnUnlock(pDevIns);
    }
    else
        AssertRC(rc);
    RTCritSectLeave(&pThis->CritSectSlot);
    return VINF_SUCCESS;
}


/**
 * Asks the device again whether it has an INTx interrupt.  The host has masked
 * the interrupt of the device when it passed the last one on; this unmasks it.
 * A device which has an interrupt at that moment is masked again at once and
 * the interrupt arrives the usual way.
 *
 * Asking a device which is not masked does nothing.
 *
 * A function which is out of service is not asked: its file descriptor refers
 * to a stand-in then, or to a device which was put into the slot this moment and
 * has no interrupt setup yet.  Whoever takes a function out of service or puts a
 * device into the slot holds the critical section of the slot meanwhile, and may
 * wait for this thread while holding it, so this thread does not wait for that
 * critical section.
 *
 * @returns VBox status code.
 * @retval  VERR_TRY_AGAIN if the critical section of the slot is busy.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 *
 * @thread  The interrupt thread of the function, which is what keeps this from
 *          meeting a change of the interrupt setup.
 */
static int pciVfioIntxAskAgain(PVFIOPCI pThis, PCVFIOPCIFUN pFun)
{
    if (RT_FAILURE(RTCritSectTryEnter(&pThis->CritSectSlot)))
        return VERR_TRY_AGAIN;

    int rc = VINF_SUCCESS;
    if (!pFun->fGone)
    {
        struct vfio_irq_set IrqSet;
        IrqSet.argsz = sizeof(IrqSet);
        IrqSet.flags = VFIO_IRQ_SET_DATA_NONE | VFIO_IRQ_SET_ACTION_UNMASK;
        IrqSet.index = VFIO_PCI_INTX_IRQ_INDEX;
        IrqSet.start = 0;
        IrqSet.count = 1;
        if (ioctl(pFun->iFdVfio, VFIO_DEVICE_SET_IRQS, &IrqSet) == -1)
        {
            int const iErrno = errno;
            LogRelMax(8, ("VFIO#%d.%u: Asking the device for its next interrupt failed with %d\n",
                          pThis->iInstance, pFun->uPciFun, iErrno));
            rc = RTErrConvertFromErrno(iErrno);
        }
    }

    RTCritSectLeave(&pThis->CritSectSlot);
    return rc;
}


/**
 * Empties the eventfds of the interrupts of a function.  What the device has left
 * in them under an interrupt setup which is over is no interrupt of the setup
 * which begins.  The interrupt thread is not looking at them when this is called.
 *
 * All of them are emptied, as the interrupt thread looks at all the eventfds an
 * interrupt type can have, whether the guest uses that many vectors or not.
 * Reading takes all there is in an eventfd, and it does not wait if there is
 * nothing.
 *
 * @param   pFun        The function.
 */
static void pciVfioIrqEvtFdsDrain(PCVFIOPCIFUN pFun)
{
    for (uint32_t i = 0; i < pFun->cFdEvts; i++)
    {
        uint64_t      u64Ign = 0;
        ssize_t const cbRead = read(pFun->paFdEvts[i], &u64Ign, sizeof(u64Ign));
        RT_NOREF(cbRead);
    }
}


/**
 * The IRQ poller thread.
 *
 * @returns VBox status code.
 * @param   pDevIns     The device instance.
 * @param   pThread     The command thread.
 */
static DECLCALLBACK(int) pciVfioIrqPoller(PPDMDEVINS pDevIns, PPDMTHREAD pThread)
{
    PVFIOPCI    pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PVFIOPCIFUN pFun = (PVFIOPCIFUN)pThread->pvUser;
    PPDMPCIDEV  pPciDev = pDevIns->apPciDevs[pFun->uPciFun];

    if (pThread->enmState == PDMTHREADSTATE_INITIALIZING)
        return VINF_SUCCESS;

    /* The poll structure for the interrupts, big enough for the wakeup eventfd and every vector we have an eventfd for. */
    uint32_t const  cEntriesAlloc = pFun->cFdEvts + 1;
    struct pollfd   *paIrqFds = (struct pollfd *)RTMemAllocZ(cEntriesAlloc * sizeof(*paIrqFds));
    if (!paIrqFds)
    {
        LogRel(("VFIO#%d.%u: Failed to allocate memory for %u interrupt polling entries",
                pThis->iInstance, pFun->uPciFun, cEntriesAlloc));
        return VERR_NO_MEMORY;
    }

    paIrqFds[0].fd = pFun->iFdWakeup;
    paIrqFds[0].events = POLLIN | POLLRDNORM | POLLRDBAND | POLLPRI | POLLERR;

    /*
     * This is entered each time the VM gets going: when it is powered on and when
     * it is resumed.  What to poll has to be put together each time, also if the
     * interrupt mode is what it was when the VM stopped.
     */
    uint32_t cIrqs      = 0;
    bool     fPollSetUp = false;
    /* INTx: when the device is to be asked again whether it has an interrupt (0 if it
       isn't waiting to be asked), when it was asked last, whether it answered that
       with an interrupt, and the time between an interrupt and asking, see
       PCIVFIO_INTX_ASK_DELAY_MIN_US. */
    uint64_t nsIntxAsk      = 0;
    uint64_t nsIntxAsked    = 0;
    bool     fIntxAnswered  = false;
    uint32_t cUsIntxDelay   = PCIVFIO_INTX_ASK_DELAY_MIN_US;
    while (pThread->enmState == PDMTHREADSTATE_RUNNING)
    {
        /* The sequence number has to be read before the mode, see pciVfioIrqPollerSwitchMode(). */
        uint32_t const uIrqSeqReq  = ASMAtomicReadU32(&pFun->uIrqSeqReq);
        uint8_t const  uIrqModeNew = ASMAtomicReadU8(&pFun->uIrqModeNew);
        if (   !fPollSetUp
            || pFun->uIrqModeCur != uIrqModeNew)
        {
            if (uIrqModeNew < RT_ELEMENTS(pFun->acIrqVectors))
                cIrqs = RT_MIN(pFun->acIrqVectors[uIrqModeNew], pFun->cFdEvts);
            else
                cIrqs = 0;

            for (uint32_t i = 0; i < cIrqs; i++)
            {
                paIrqFds[i + 1].fd      = pFun->paFdEvts[i];
                paIrqFds[i + 1].events  = POLLIN | POLLRDNORM | POLLRDBAND | POLLPRI | POLLERR;
                paIrqFds[i + 1].revents = 0;
            }

            ASMAtomicWriteU8(&pFun->uIrqModeCur, uIrqModeNew);
            fPollSetUp = true;

            /* With INTx the device is asked at once: the host has it masked if this thread took
               an interrupt out of the eventfd and was stopped before it got to asking, which is
               so when the VM was suspended at that moment.  An interrupt which came while nobody
               looked is in the eventfd still, and asking a device which is not masked does nothing. */
            nsIntxAsk     = uIrqModeNew == VFIO_PCI_INTX_IRQ_INDEX ? RTTimeNanoTS() : 0;
            nsIntxAsked   = 0;
            fIntxAnswered = false;
            cUsIntxDelay  = PCIVFIO_INTX_ASK_DELAY_MIN_US;
        }

        /* Inform the initiator of a mode switch that we are done with it. */
        if (ASMAtomicReadU32(&pFun->uIrqSeqAck) != uIrqSeqReq)
        {
            ASMAtomicWriteU32(&pFun->uIrqSeqAck, uIrqSeqReq);
            RTThreadUserSignal(pThread->Thread);
        }

        /* Wait for an interrupt, for being woken up, or until it is time to ask the device again. */
        struct timespec  Timeout;
        struct timespec *pTimeout = NULL;
        if (nsIntxAsk)
        {
            uint64_t const nsNow   = RTTimeNanoTS();
            uint64_t const cNsLeft = nsIntxAsk > nsNow ? nsIntxAsk - nsNow : 0;
            Timeout.tv_sec  = (time_t)(cNsLeft / RT_NS_1SEC);
            Timeout.tv_nsec = (long)(cNsLeft % RT_NS_1SEC);
            pTimeout = &Timeout;
        }
        int rcPsx = ppoll(&paIrqFds[0], 1 + cIrqs, pTimeout, NULL /*pSigMask*/);
        if (rcPsx > 0)
        {
            if (paIrqFds[0].revents)
            {
                /* We got woken up externally. */
                paIrqFds[0].revents = 0;
                uint64_t u64;
                ssize_t cb = read(paIrqFds[0].fd, &u64, sizeof(u64));
                Assert(cb == sizeof(u64)); RT_NOREF(cb);
                if (pThread->enmState != PDMTHREADSTATE_RUNNING)
                    break;
            }

            for (uint32_t i = 1; i < cIrqs + 1; i++)
            {
                if (paIrqFds[i].revents)
                {
                    paIrqFds[i].revents = 0;
                    uint64_t u64;
                    ssize_t cb = read(paIrqFds[i].fd, &u64, sizeof(u64));
                    if (cb != (ssize_t)sizeof(u64)) /* Nothing in it after all, the eventfds don't make a reader wait. */
                        continue;

                    /* Nothing of a function which is out of service gets to the guest.  Its device can
                       be there still and have got an interrupt set up after these were ended, see
                       pciVfioFunHeldKeepQuiet(). */
                    if (pFun->fGone)
                        continue;

                    uint16_t const uVec = i - 1;
                    if (pFun->uIrqModeCur == VFIO_PCI_MSIX_IRQ_INDEX)
                        pciVfioMsixRaise(pDevIns, pFun, pPciDev, uVec);
                    else if (pFun->uIrqModeCur == VFIO_PCI_MSI_IRQ_INDEX)
                        pciVfioMsiRaise(pDevIns, pFun, pPciDev, uVec);
                    else
                    {
                        /* An EMT passes it on, this thread must not wait for the PCI lock which that takes. */
                        int rc2 = PDMDevHlpVMReqCallNoWait(pDevIns, VMCPUID_ANY, (PFNRT)pciVfioIntxPulseOnEmt, 3, pDevIns,
                                                           (uintptr_t)pFun->uPciFun, (uintptr_t)ASMAtomicReadU32(&pFun->uIntxGen));
                        if (RT_FAILURE(rc2))
                            LogRelMax(16, ("VFIO#%d.%u: Failed to schedule passing on the interrupt of the function (%Rrc)\n",
                                           pThis->iInstance, pFun->uPciFun, rc2));

                        /*
                         * The host has the interrupt of the device masked now, and nothing tells
                         * when the guest is done with it (KVM could, with KVM_CAP_IRQFD_RESAMPLE and
                         * an interrupt controller in the kernel).  So the device is asked again in
                         * a moment, a longer one if this interrupt is the answer of the device to
                         * being asked, see pciVfioIntxNextAskDelay().
                         */
                        uint64_t const nsNow = RTTimeNanoTS();
                        cUsIntxDelay  = pciVfioIntxNextAskDelay(cUsIntxDelay, fIntxAnswered, nsIntxAsked, nsNow);
                        fIntxAnswered = false;
                        nsIntxAsk     = nsNow + (uint64_t)cUsIntxDelay * RT_NS_1US;
                    }
                }
            }
        }
        else
            Assert(rcPsx == 0 || errno == EINTR);

        /* INTx: ask the device again when it is time. */
        if (   nsIntxAsk
            && pFun->uIrqModeCur == VFIO_PCI_INTX_IRQ_INDEX
            && RTTimeNanoTS() >= nsIntxAsk)
        {
            nsIntxAsk     = 0;
            fIntxAnswered = false;
            int const rcAsk = pciVfioIntxAskAgain(pThis, pFun);
            if (RT_SUCCESS(rcAsk))
            {
                nsIntxAsked = RTTimeNanoTS();

                /* A device which still has its interrupt has said so by now, if the host can tell
                   by looking at the device, which it can for all but old ones.  This only looks,
                   the interrupt is taken in the next round. */
                if (cIrqs >= 1)
                {
                    struct pollfd IntxFd;
                    IntxFd.fd      = paIrqFds[1].fd;
                    IntxFd.events  = POLLIN;
                    IntxFd.revents = 0;
                    fIntxAnswered = poll(&IntxFd, 1, 0 /*timeout*/) == 1 && (IntxFd.revents & POLLIN);
                }
            }
            else
            {
                /* The device was not asked, and the host has its interrupt masked still: no
                   interrupt brings this thread back to asking.  So it tries again, after the
                   time it is at if the critical section of the slot was busy, and at the
                   slowest pace if the host refused. */
                if (rcAsk != VERR_TRY_AGAIN)
                    cUsIntxDelay = PCIVFIO_INTX_ASK_DELAY_MAX_US;
                nsIntxAsk = RTTimeNanoTS() + (uint64_t)cUsIntxDelay * RT_NS_1US;
            }
        }
    }

    RTMemFree(paIrqFds);
    LogFlowFunc(("Poller thread terminating\n"));
    return VINF_SUCCESS;
}


/**
 * Wakes up the IRQ poller to respond to state changes.
 *
 * @returns VBox status code.
 * @param   pDevIns     The device instance.
 * @param   pThread     The command thread.
 */
static DECLCALLBACK(int) pciVfioIrqPollerWakeup(PPDMDEVINS pDevIns, PPDMTHREAD pThread)
{
    RT_NOREF(pDevIns);
    Log4Func(("\n"));
    PVFIOPCIFUN pFun = (PVFIOPCIFUN)pThread->pvUser;

    uint64_t u64 = 1;
    ssize_t cb = write(pFun->iFdWakeup, &u64, sizeof(u64));
    Assert(cb == sizeof(u64)); RT_NOREF(cb);

    return VINF_SUCCESS;
}


/**
 * Makes the IRQ poller switch to the given mode.
 *
 * If the poller is running this waits until it did, so the caller can go on
 * changing the interrupt setup of the device without the poller looking at the
 * eventfds with a wrong idea of what they mean.  A poller which is not running
 * (the VM is being constructed, is suspended or is powering off) does not look
 * at the eventfds at all and picks up the mode when it gets going.
 *
 * @returns VBox status code.
 * @retval  VERR_TIMEOUT if the poller did not react in time.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function the poller belongs to.
 * @param   uVfioIrq    The VFIO interrupt index to switch to, UINT8_MAX for none.
 */
static int pciVfioIrqPollerSwitchMode(PVFIOPCI pThis, PVFIOPCIFUN pFun, uint8_t uVfioIrq)
{
    PPDMTHREAD const pThread = pFun->pThrdIrq;
    if (!pThread)
    {
        /* No poller yet, it starts out in the mode set here. */
        ASMAtomicWriteU8(&pFun->uIrqModeNew, uVfioIrq);
        return VINF_SUCCESS;
    }

    /* The mode has to be written before the sequence number, the poller reads them the other way around. */
    RTThreadUserReset(pThread->Thread);
    ASMAtomicWriteU8(&pFun->uIrqModeNew, uVfioIrq);
    uint32_t const uIrqSeqReq = ASMAtomicIncU32(&pFun->uIrqSeqReq);
    pciVfioIrqPollerWakeup(pThis->pDevIns, pThread);

    if (pThread->enmState != PDMTHREADSTATE_RUNNING)
        return VINF_SUCCESS;

    /* Wait until it got confirmed. */
    uint64_t const msStart = RTTimeMilliTS();
    for (;;)
    {
        if (ASMAtomicReadU32(&pFun->uIrqSeqAck) == uIrqSeqReq)
            return VINF_SUCCESS;

        uint64_t const cMsElapsed = RTTimeMilliTS() - msStart;
        if (cMsElapsed >= 5 * RT_MS_1SEC)
            return VERR_TIMEOUT;
        RTThreadUserWait(pThread->Thread, (RTMSINTERVAL)(5 * RT_MS_1SEC - cMsElapsed));
        RTThreadUserReset(pThread->Thread);
    }
}


DECLINLINE(int) pciVfioQueryIrqInfo(PVFIOPCI pThis, PCVFIOPCIFUN pFun, uint32_t uIrq, uint32_t *pcVectors)
{
    struct vfio_irq_info IrqInfo;
    RT_ZERO(IrqInfo);
    IrqInfo.argsz = sizeof(IrqInfo);
    IrqInfo.index = uIrq;

    int rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_GET_IRQ_INFO, &IrqInfo);
    if (rcLnx == -1)
        return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                N_("Getting information for irq %u of opened VFIO device failed with %d"), uIrq, errno);

    const int iInstance = pThis->iInstance;
    LogRel(("VFIO#%d.%u: Irq %u:\n"
            "VFIO#%d.%u:     flags:       %#RX32\n"
            "VFIO#%d.%u:     index:       %#RU32\n"
            "VFIO#%d.%u:     count:       %#RU32\n",
            iInstance, pFun->uPciFun, uIrq,
            iInstance, pFun->uPciFun, IrqInfo.flags,
            iInstance, pFun->uPciFun, IrqInfo.index,
            iInstance, pFun->uPciFun, IrqInfo.count));

    *pcVectors = IrqInfo.count;
    return VINF_SUCCESS;
}


/**
 * Sets up the given interrupt type with VFIO, tearing down what is currently
 * set up if it differs.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function to configure.
 * @param   uVfioIrq    The VFIO interrupt index to set up, UINT8_MAX for none.
 * @param   cVectors    The number of vectors to enable; none is set up if this is 0.
 */
static int pciVfioIrqReconfigure(PVFIOPCI pThis, PVFIOPCIFUN pFun, uint8_t uVfioIrq, uint32_t cVectors)
{
    /* There are no interrupts to come from a function which is out of service. */
    if (pFun->fGone)
        return VINF_SUCCESS;

    if (!cVectors)
        uVfioIrq = UINT8_MAX;
    else if (uVfioIrq == UINT8_MAX)
        cVectors = 0;

    if (   pFun->uIrqMode    == uVfioIrq
        && pFun->cIrqVectors == cVectors)
        return VINF_SUCCESS;

    /*
     * Tear down the current setup.  The poller has to stop looking at the
     * eventfds before the meaning of them changes.
     */
    if (pFun->uIrqMode != UINT8_MAX)
    {
        /* An INTx interrupt which is on its way to the guest is not wanted any more.  This
           comes first, as what follows can fail. */
        if (pFun->uIrqMode == VFIO_PCI_INTX_IRQ_INDEX)
            ASMAtomicIncU32(&pFun->uIntxGen);

        int rc = pciVfioIrqPollerSwitchMode(pThis, pFun, UINT8_MAX);
        if (RT_FAILURE(rc))
            return rc;

        struct vfio_irq_set IrqSet;
        IrqSet.argsz = sizeof(IrqSet);
        IrqSet.flags = VFIO_IRQ_SET_DATA_NONE | VFIO_IRQ_SET_ACTION_TRIGGER;
        IrqSet.index = pFun->uIrqMode;
        IrqSet.start = 0;
        IrqSet.count = 0;

        int rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_SET_IRQS, &IrqSet);
        if (rcLnx == -1)
            return RTErrConvertFromErrno(errno);

        pFun->uIrqMode    = UINT8_MAX;
        pFun->cIrqVectors = 0;
    }

    if (uVfioIrq == UINT8_MAX)
        return VINF_SUCCESS;

    /*
     * Set up the new one.  The number of vectors is limited by what the device
     * has and by the number of eventfds created for it.
     */
    AssertReturn(uVfioIrq < RT_ELEMENTS(pFun->acIrqVectors), VERR_INVALID_PARAMETER);
    AssertReturn(   cVectors <= pFun->acIrqVectors[uVfioIrq]
                 && cVectors <= pFun->cFdEvts,
                 VERR_OUT_OF_RANGE);

    /* What is in the eventfds from before is no interrupt of this setup, and an INTx
       interrupt which is on its way to the guest is none of it either. */
    pciVfioIrqEvtFdsDrain(pFun);
    if (uVfioIrq == VFIO_PCI_INTX_IRQ_INDEX)
        ASMAtomicIncU32(&pFun->uIntxGen);

    size_t const         cbIrqSet = sizeof(struct vfio_irq_set) + cVectors * sizeof(int32_t);
    struct vfio_irq_set *pIrqSet  = (struct vfio_irq_set *)RTMemTmpAllocZ(cbIrqSet);
    if (!pIrqSet)
        return VERR_NO_TMP_MEMORY;

    pIrqSet->argsz = (uint32_t)cbIrqSet;
    pIrqSet->flags = VFIO_IRQ_SET_DATA_EVENTFD | VFIO_IRQ_SET_ACTION_TRIGGER;
    pIrqSet->index = uVfioIrq;
    pIrqSet->start = 0;
    pIrqSet->count = cVectors;

    int32_t *paiFds = (int32_t *)(pIrqSet + 1);
    for (uint32_t i = 0; i < cVectors; i++)
        paiFds[i] = pFun->paFdEvts[i];

    /*
     * The host may be short of interrupt vectors.  It sets up none then and tells
     * how many it has, which the device gets: the vectors beyond those do not
     * work, and a guest which uses the first ones only is none the wiser.
     */
    uint32_t cVectorsSet = cVectors;
    int      rcLnx       = ioctl(pFun->iFdVfio, VFIO_DEVICE_SET_IRQS, pIrqSet);
    if (   rcLnx > 0
        && (uint32_t)rcLnx < cVectors)
    {
        cVectorsSet    = (uint32_t)rcLnx;
        pIrqSet->argsz = (uint32_t)(sizeof(struct vfio_irq_set) + cVectorsSet * sizeof(int32_t));
        pIrqSet->count = cVectorsSet;
        rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_SET_IRQS, pIrqSet);
    }
    int const rc = rcLnx == 0  ? VINF_SUCCESS
                 : rcLnx == -1 ? RTErrConvertFromErrno(errno)
                 :               VERR_OUT_OF_RESOURCES;
    RTMemTmpFree(pIrqSet);
    if (RT_FAILURE(rc))
        return rc;
    if (cVectorsSet < cVectors)
        LogRelMax(32, ("VFIO#%d.%u: The host has %u of the %u vectors of interrupt type %u for the device, the others do not work\n",
                       pThis->iInstance, pFun->uPciFun, cVectorsSet, cVectors, uVfioIrq));

    pFun->uIrqMode    = uVfioIrq;
    pFun->cIrqVectors = cVectors;
    return pciVfioIrqPollerSwitchMode(pThis, pFun, uVfioIrq);
}


/**
 * Brings the interrupt setup of the device in line with what the guest has
 * configured.
 *
 * MSI-X takes precedence over MSI, which takes precedence over INTx.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function to configure.
 * @param   u16Cmd      The PCI command register.
 * @param   u16MsiCtrl  The MSI message control register, ignored if the function has no MSI capability.
 * @param   u16MsixCtrl The MSI-X message control register, ignored if the function has no MSI-X capability.
 */
static int pciVfioIrqUpdate(PVFIOPCI pThis, PVFIOPCIFUN pFun, uint16_t u16Cmd, uint16_t u16MsiCtrl, uint16_t u16MsixCtrl)
{
    uint8_t  uVfioIrq = UINT8_MAX;
    uint32_t cVectors = 0;
    if (   pFun->offMsixCtrl
        && (u16MsixCtrl & VBOX_PCI_MSIX_FLAGS_ENABLE))
    {
        uVfioIrq = VFIO_PCI_MSIX_IRQ_INDEX;
        cVectors = pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX];
    }
    else if (   pFun->offMsiCtrl
             && (u16MsiCtrl & VBOX_PCI_MSI_FLAGS_ENABLE))
    {
        /*
         * The guest picks how many of the vectors it wants to use with the
         * Multiple Message Enable field.  Whatever it writes there, it can't
         * get more than the device has.
         */
        uVfioIrq = VFIO_PCI_MSI_IRQ_INDEX;
        cVectors = RT_MIN(RT_BIT_32((u16MsiCtrl & VBOX_PCI_MSI_FLAGS_QSIZE) >> 4), pFun->acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX]);
    }
    else if (   pFun->acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX]
             && !(u16Cmd & VBOX_PCI_COMMAND_INTX_DISABLE))
    {
        uVfioIrq = VFIO_PCI_INTX_IRQ_INDEX;
        cVectors = 1;
    }

    /* Nothing is broken when this fails because the function went out of service meanwhile. */
    int rc = pciVfioIrqReconfigure(pThis, pFun, uVfioIrq, cVectors);
    if (   RT_FAILURE(rc)
        && !pFun->fGone)
        LogRelMax(32, ("VFIO#%d.%u: Failed to set up interrupt type %u with %u vector(s), expect a broken device (%Rrc)\n",
                       pThis->iInstance, pFun->uPciFun, uVfioIrq, cVectors, rc));
    return rc;
}


/**
 * Sets how reads and writes of a config space byte are handled, replacing what
 * was set for it before.
 *
 * @param   pFun        The function.
 * @param   off         The config space offset of the byte.
 * @param   fRd         How to handle reads, VFIO_PCI_CFG_SPACE_ACCESS_XXX.
 * @param   fWr         How to handle writes, VFIO_PCI_CFG_SPACE_ACCESS_XXX.
 */
DECLINLINE(void) pciVfioCfgSpaceSetInterceptU8(PVFIOPCIFUN pFun, uint32_t off, uint8_t fRd, uint8_t fWr)
{
    AssertReturnVoid(off < sizeof(pFun->abPciCfgIntercept) * 8 / 4);
    uint32_t offByte = off >> 1;
    uint8_t  cShift  = (off & 0x1) ? 4 : 0;

    pFun->abPciCfgIntercept[offByte] = (uint8_t)(  (pFun->abPciCfgIntercept[offByte] & ~(0xf << cShift))
                                                 | ((((fWr & 0x3) << 2) | (fRd & 0x3)) << cShift));
}


DECLINLINE(void) pciVfioCfgSpaceSetInterceptRoU8(PVFIOPCIFUN pFun, uint32_t off, uint8_t fRd)
{
    pciVfioCfgSpaceSetInterceptU8(pFun, off,     fRd, VFIO_PCI_CFG_SPACE_ACCESS_INVALID);
}


DECLINLINE(void) pciVfioCfgSpaceSetInterceptU16(PVFIOPCIFUN pFun, uint32_t off, uint8_t fRd, uint8_t fWr)
{
    pciVfioCfgSpaceSetInterceptU8(pFun, off,     fRd, fWr);
    pciVfioCfgSpaceSetInterceptU8(pFun, off + 1, fRd, fWr);
}


DECLINLINE(void) pciVfioCfgSpaceSetInterceptRoU16(PVFIOPCIFUN pFun, uint32_t off, uint8_t fRd)
{
    pciVfioCfgSpaceSetInterceptU8(pFun, off,     fRd, VFIO_PCI_CFG_SPACE_ACCESS_INVALID);
    pciVfioCfgSpaceSetInterceptU8(pFun, off + 1, fRd, VFIO_PCI_CFG_SPACE_ACCESS_INVALID);
}


DECLINLINE(void) pciVfioCfgSpaceSetInterceptU32(PVFIOPCIFUN pFun, uint32_t off, uint8_t fRd, uint8_t fWr)
{
    pciVfioCfgSpaceSetInterceptU16(pFun, off,     fRd, fWr);
    pciVfioCfgSpaceSetInterceptU16(pFun, off + 2, fRd, fWr);
}


DECLINLINE(void) pciVfioCfgSpaceSetInterceptRoU32(PVFIOPCIFUN pFun, uint32_t off, uint8_t fRd)
{
    pciVfioCfgSpaceSetInterceptRoU16(pFun, off,     fRd);
    pciVfioCfgSpaceSetInterceptRoU16(pFun, off + 2, fRd);
}


DECLINLINE(uint8_t) pciVfioCfgSpaceGetInterceptRd(PVFIOPCIFUN pFun, uint32_t off)
{
    AssertReturn(off < sizeof(pFun->abPciCfgIntercept) * 8 / 4, VFIO_PCI_CFG_SPACE_ACCESS_INVALID);

    uint32_t offByte = off >> 1;
    uint8_t  cShift  = (off & 0x1) ? 4 : 0;

    return (pFun->abPciCfgIntercept[offByte] >> cShift) & 0x3;
}


DECLINLINE(uint8_t) pciVfioCfgSpaceGetInterceptWr(PVFIOPCIFUN pFun, uint32_t off)
{
    AssertReturn(off < sizeof(pFun->abPciCfgIntercept) * 8 / 4, VFIO_PCI_CFG_SPACE_ACCESS_INVALID);

    uint32_t offByte = off >> 1;
    uint8_t  cShift  = (off & 0x1) ? 4 + 2 : 2;

    return (pFun->abPciCfgIntercept[offByte] >> cShift) & 0x3;
}


/**
 * Makes sure a function has the MSI-X table and the pending bit array the
 * guest gets to see, of the given sizes, and starts them over: every vector
 * masked, nothing pending.
 *
 * The two are allocated once for a function and stay until the instance is
 * destroyed, whatever goes in and out of a hot-plug capable slot meanwhile:
 * an access of the guest which is on its way when a function goes out of
 * service is not waited for and may get to them at any time after, see
 * pciVfioBarSegAccess().  A device which is put into the slot later has its
 * table where the first one had it and of the same size, or it doesn't get
 * in, see pciVfioFunAttach().
 *
 * @returns VBox status code.
 * @retval  VERR_MISMATCH if the function has the two in other sizes already.
 * @param   pFun        The function.
 * @param   cbTbl       Size of the table in bytes.
 * @param   cbPba       Size of the pending bit array in bytes.
 */
static int pciVfioMsixStateAlloc(PVFIOPCIFUN pFun, uint32_t cbTbl, uint32_t cbPba)
{
    if (!pFun->paMsixTbl)
    {
        PMSIXTBLENTRY      paTbl  = (PMSIXTBLENTRY)RTMemAllocZ(cbTbl);
        volatile uint64_t *pbmPba = (volatile uint64_t *)RTMemAllocZ(cbPba);
        if (!paTbl || !pbmPba)
        {
            RTMemFree(paTbl);
            RTMemFree((void *)pbmPba);
            return VERR_NO_MEMORY;
        }
        pFun->paMsixTbl      = paTbl;
        pFun->pbmMsixPba     = pbmPba;
        pFun->cbMsixTblAlloc = cbTbl;
        pFun->cbMsixPbaAlloc = cbPba;
    }
    else if (   cbTbl != pFun->cbMsixTblAlloc
             || cbPba != pFun->cbMsixPbaAlloc)
        return VERR_MISMATCH;
    else
    {
        RT_BZERO(pFun->paMsixTbl, cbTbl);
        RT_BZERO((void *)pFun->pbmMsixPba, cbPba);
    }

    /* Each vector is masked by default. */
    for (uint32_t i = 0; i < cbTbl / sizeof(MSIXTBLENTRY); i++)
        pFun->paMsixTbl[i].u32VecCtrl = RT_BIT_32(0);
    return VINF_SUCCESS;
}


static int pciVfioTrySetupMsix(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint8_t offCap)
{
    /*
     * The MSI-X table and the pending bit array of the device belong to the host
     * kernel, which programs the table for delivering the interrupts to our
     * eventfds.  The guest gets a table and a pending bit array of its own at the
     * place where the device has them, see pciVfioBarSetupMmio() and
     * pciVfioBarSegAccess().
     */

    /* First get at the information from the capability. */
    uint16_t u16Mmc = 0;
    int rc = pciVfioCfgSpaceReadU16(pFun, offCap + 2, &u16Mmc);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                   N_("Failed to read MSI-X message control register with %Rrc"), rc);

    uint32_t u32TblCfg = 0;
    rc = pciVfioCfgSpaceReadU32(pFun, offCap + 4, &u32TblCfg);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                   N_("Failed to read MSI-X table config register with %Rrc"), rc);

    uint32_t u32PbaCfg = 0;
    rc = pciVfioCfgSpaceReadU32(pFun, offCap + 8, &u32PbaCfg);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                   N_("Failed to read MSI-X PBA config register with %Rrc"), rc);

    uint32_t const cVectors = (u16Mmc & 0x7ff) + 1;
    uint8_t  const uTblBir  = u32TblCfg & 0x7;
    uint8_t  const uPbaBir  = u32PbaCfg & 0x7;
    uint32_t const offTbl   = u32TblCfg & UINT32_C(0xfffffff8);
    uint32_t const offPba   = u32PbaCfg & UINT32_C(0xfffffff8);
    uint32_t const cbTbl    = cVectors * sizeof(MSIXTBLENTRY);
    uint32_t const cbPba    = RT_ALIGN_32(cVectors, 64) / 8;
    uint64_t const cbBar    = uTblBir < 6 ? pFun->aBars[uTblBir].cbRegion : 0;

    if (   uTblBir >= 6                                            /* 6 and 7 are reserved, indicates a broken device. */
        || uTblBir != uPbaBir                                      /* Same region */
        || uTblBir != pFun->iBarMsix                               /* BAR doesn't match what VFIO presented to us. */
        || pFun->aBars[uTblBir].bType != 2                         /* Has to be a memory BAR. */
        || cVectors != pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX] /* The indicated table size must match what VFIO reported as number of IRQ vectors. */
        || (uint64_t)offTbl + cbTbl > cbBar                        /* The table has to be inside the BAR ... */
        || (uint64_t)offPba + cbPba > cbBar                        /* ... and so does the PBA. */
        || (   offTbl < (uint64_t)offPba + cbPba                   /* PBA must not intersect table. */
            && offPba < (uint64_t)offTbl + cbTbl)
       )
    {
        /* Just log and don't set an error. */
        LogRel(("VFIO#%d.%u: MSI-X not supported for this device as it doesn't meet the requirements: uTblBir=%u uPbaBir=%u offTbl=%#x offPba=%#x cVectors=%u cVfioVectors=%u cbBar=%#RX64\n",
                pThis->iInstance, pFun->uPciFun, uTblBir, uPbaBir, offTbl, offPba, cVectors,
                pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX], cbBar));
        return VERR_NOT_SUPPORTED;
    }

    /* The table and the pending bit array for the guest, which a function gets once. */
    rc = pciVfioMsixStateAlloc(pFun, cbTbl, cbPba);
    if (rc == VERR_MISMATCH)
        return pciVfioSetError(pThis, rc, RT_SRC_POS,
                               N_("The PCI device is not like the one the VM was started with: the %s differ"), "MSI-X tables");
    if (RT_FAILURE(rc))
    {
        LogRel(("VFIO#%d.%u: Failed to allocate the MSI-X state for %u vectors, MSI-X not supported for this device\n",
                pThis->iInstance, pFun->uPciFun, cVectors));
        return rc;
    }

    pFun->offMsixTbl = offTbl;
    pFun->cbMsixTbl  = cbTbl;
    pFun->offMsixPba = offPba;
    pFun->cbMsixPba  = cbPba;

    /* Configure the capability if everything succeeded.  MSI-X starts out disabled for the guest. */
    pFun->offMsixCtrl = offCap + 2;
    PDMPciDevSetWord( pPciDev, offCap + 2, u16Mmc & ~(VBOX_PCI_MSIX_FLAGS_ENABLE | VBOX_PCI_MSIX_FLAGS_FUNCMASK)); /* Message control */
    PDMPciDevSetDWord(pPciDev, offCap + 4, offTbl | uTblBir); /* Table config */
    PDMPciDevSetDWord(pPciDev, offCap + 8, offPba | uPbaBir); /* PBA config   */
    pciVfioCfgSpaceSetInterceptU16(  pFun, offCap + 2, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT, VFIO_PCI_CFG_SPACE_ACCESS_EMULATE);    /* Message Control */
    pciVfioCfgSpaceSetInterceptRoU32(pFun, offCap + 4, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT);                                       /* Table config */
    pciVfioCfgSpaceSetInterceptRoU32(pFun, offCap + 8, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT);                                       /* PBA config */

    return VINF_SUCCESS;
}


static int pciVfioCfgSpaceParseCapabilities(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev)
{
    /* Initialize with 0. */
    PDMPciDevSetCapabilityList(pPciDev, 0);

    /*
     * Try building a 1:1 mapping of the capabilities, punching holes for capabilities
     * currently not being supported.
     */
    uint8_t offCap = 0;
    int rc = pciVfioCfgSpaceReadU8(pFun, VBOX_PCI_CAPABILITY_LIST, &offCap);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                   N_("Failed to read capabilities list pointer with %Rrc"), rc);

    pciVfioCfgSpaceSetInterceptRoU8(pFun, VBOX_PCI_CAPABILITY_LIST, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT);
    offCap &= 0xfc; /* The bottom two bits are reserved. */
    if (!offCap)
    {
        /* No capabilities, return early. */
        return VINF_SUCCESS;
    }

    /*
     * The capabilities can come in any order.  Keep track of the config space
     * bytes claimed by the capabilities seen so far, in order to catch lists
     * which loop and capabilities which overlap.
     */
    uint64_t bmClaimed[256 / 64];
    RT_ZERO(bmClaimed);
    uint8_t offCapNextPrev = VBOX_PCI_CAPABILITY_LIST;
    for (;;)
    {
        if (offCap < 0x40)
            return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                       N_("The capability pointer %#x points into the PCI header"), offCap);

        uint8_t bCapId = 0;
        rc = pciVfioCfgSpaceReadU8(pFun, offCap, &bCapId);
        if (RT_FAILURE(rc))
            return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                       N_("Failed to read capabilitiy ID at offset %#x with %Rrc"), offCap, rc);

        uint8_t offCapNext = 0;
        rc = pciVfioCfgSpaceReadU8(pFun, offCap + 1, &offCapNext);
        if (RT_FAILURE(rc))
            return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                       N_("Failed to read next capability pointer at offset %#x with %Rrc"), offCap, rc);
        offCapNext &= 0xfc; /* The bottom two bits are reserved. */

        uint8_t cbCap = 2;
        bool    fSupported = false;
        switch (bCapId)
        {
            case VBOX_PCI_CAP_ID_PM:  LogRel(("VFIO#%d.%u: Cap[%#x]: PCI Power Management Interface -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap)); break;
            case VBOX_PCI_CAP_ID_AGP: LogRel(("VFIO#%d.%u: Cap[%#x]: AGP -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));                            break;
            case VBOX_PCI_CAP_ID_VPD:
            {
                LogRel(("VFIO#%d.%u: Cap[%#x]: VPD -> passthrough\n", pThis->iInstance, pFun->uPciFun, offCap));
                pciVfioCfgSpaceSetInterceptU16(pFun, offCap + 2, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH);
                pciVfioCfgSpaceSetInterceptU32(pFun, offCap + 4, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH);
                cbCap      = 2 + 2 + 4;
                fSupported = true;
                break;
            }
            case VBOX_PCI_CAP_ID_SLOTID: LogRel(("VFIO#%d.%u: Cap[%#x]: Slot Identification -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap)); break;
            case VBOX_PCI_CAP_ID_MSI:
            {
                /* There is one per function.  Whatever a second one is, the guest doesn't get to see it. */
                if (pFun->offMsiCtrl)
                {
                    LogRel(("VFIO#%d.%u: Cap[%#x]: Message Signaled Interrupts -> unsupported, the function has one already\n",
                            pThis->iInstance, pFun->uPciFun, offCap));
                    break;
                }

                /* Read the message control from the device. */
                uint16_t u16Mmc = 0;
                rc = pciVfioCfgSpaceReadU16(pFun, offCap + 2, &u16Mmc);
                if (RT_FAILURE(rc))
                    return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                               N_("Failed to read MSI message control register with %Rrc"), rc);

                uint32_t const cVectors = pFun->acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX];
                if (!cVectors)
                {
                    LogRel(("VFIO#%d.%u: Cap[%#x]: Message Signaled Interrupts -> unsupported, VFIO has no vectors for it\n",
                            pThis->iInstance, pFun->uPciFun, offCap));
                    break;
                }

                LogRel(("VFIO#%d.%u: Cap[%#x]: Message Signaled Interrupts -> emulate\n", pThis->iInstance, pFun->uPciFun, offCap));
                fSupported = true;

                /*
                 * The guest gets the capability with the layout it has on the device, so it
                 * never extends into whatever follows in the config space.  The registers are
                 * all emulated here, see pciVfioCfgEmulatedRegWrite() and pciVfioMsiRaise();
                 * the MSI support of the PCI bus is not used as it knows one layout only.
                 */
                bool const    f64Bit    = RT_BOOL(u16Mmc & VBOX_PCI_MSI_FLAGS_64BIT);
                bool const    fMaskable = RT_BOOL(u16Mmc & VBOX_PCI_MSI_FLAGS_MASKBIT);
                uint8_t const offData   = offCap + (f64Bit ? VBOX_MSI_CAP_MESSAGE_DATA_64 : VBOX_MSI_CAP_MESSAGE_DATA_32);
                cbCap = (uint8_t)(offData - offCap) + (fMaskable ? 2 + 2 + 4 + 4 : 2);
                if ((uint32_t)offCap + cbCap > 256)
                    return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                               N_("The MSI capability at offset %#x doesn't fit into the PCI config space"), offCap);

                /* The message control register describes the device: the layout and as many vectors
                   as VFIO has for us.  MSI starts out disabled. */
                uint32_t cVectorsLog2 = (u16Mmc & VBOX_PCI_MSI_FLAGS_QMASK) >> 1;
                while (cVectorsLog2 > 0 && RT_BIT_32(cVectorsLog2) > cVectors)
                    cVectorsLog2--;
                PDMPciDevSetWord(pPciDev, offCap + VBOX_MSI_CAP_MESSAGE_CONTROL,
                                   (u16Mmc & (VBOX_PCI_MSI_FLAGS_64BIT | VBOX_PCI_MSI_FLAGS_MASKBIT))
                                 | (uint16_t)(cVectorsLog2 << 1));
                for (uint32_t off = offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO; off < (uint32_t)offCap + cbCap; off++)
                    PDMPciDevSetByte(pPciDev, off, 0);

                pciVfioCfgSpaceSetInterceptU16(pFun, offCap + VBOX_MSI_CAP_MESSAGE_CONTROL,    VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT, VFIO_PCI_CFG_SPACE_ACCESS_EMULATE); /* Message Control */
                pciVfioCfgSpaceSetInterceptU32(pFun, offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT, VFIO_PCI_CFG_SPACE_ACCESS_EMULATE); /* Message Address [Low] */
                if (f64Bit)
                    pciVfioCfgSpaceSetInterceptU32(pFun, offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_HI, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT, VFIO_PCI_CFG_SPACE_ACCESS_EMULATE); /* Message Address High */
                pciVfioCfgSpaceSetInterceptU16(pFun, offData, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT, VFIO_PCI_CFG_SPACE_ACCESS_EMULATE);          /* Message Data */
                if (fMaskable)
                {
                    pciVfioCfgSpaceSetInterceptRoU16(pFun, offData + 2, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT);                                  /* Reserved */
                    pciVfioCfgSpaceSetInterceptU32(  pFun, offData + 4, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT, VFIO_PCI_CFG_SPACE_ACCESS_EMULATE); /* Mask */
                    pciVfioCfgSpaceSetInterceptRoU32(pFun, offData + 8, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT);                                  /* Pending */
                }

                pFun->offMsiCtrl   = offCap + 2;
                pFun->fMsi64Bit    = f64Bit;
                pFun->fMsiMaskable = fMaskable;
                break;
            }
            case VBOX_PCI_CAP_ID_CHSWP: LogRel(("VFIO#%d.%u: Cap[%#x]: CompactPCI Hot Swap -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap)); break;
            case VBOX_PCI_CAP_ID_PCIX:  LogRel(("VFIO#%d.%u: Cap[%#x]: PCI-X -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));               break;
            case VBOX_PCI_CAP_ID_HT:    LogRel(("VFIO#%d.%u: Cap[%#x]: HyperTransport -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));      break;
            case VBOX_PCI_CAP_ID_VNDR:
            {
                LogRel(("VFIO#%d.%u: Cap[%#x]: Vendor Specific -> passthrough\n", pThis->iInstance, pFun->uPciFun, offCap));

                /* The next byte after the header is a length field. */
                uint8_t cbVendor = 0;
                rc = pciVfioCfgSpaceReadU8(pFun, offCap + 2, &cbVendor);
                if (RT_FAILURE(rc))
                    return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                               N_("Failed to read vendor length field at offset %#x with %Rrc"), offCap + 2, rc);
                if (cbVendor < 2 || cbVendor > 256 - offCap)
                    return pciVfioSetError(pThis, VERR_BUFFER_OVERFLOW, RT_SRC_POS,
                                               N_("Invalid vendor length field %#x"), cbVendor);

                for (uint8_t i = 0; i < cbVendor - 2; i++)
                    pciVfioCfgSpaceSetInterceptU8(pFun, offCap + 2 + i, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH);

                cbCap      = cbVendor;
                fSupported = true;
                break;
            }
            case VBOX_PCI_CAP_ID_DBG:    LogRel(("VFIO#%d.%u: Cap[%#x]: Debug port -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));                          break;
            case VBOX_PCI_CAP_ID_CCRC:   LogRel(("VFIO#%d.%u: Cap[%#x]: CompactPCI central resource control -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap)); break;
            case VBOX_PCI_CAP_ID_SHPC:   LogRel(("VFIO#%d.%u: Cap[%#x]: Standard PCI Hot-Plug Controller -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));    break;
            case VBOX_PCI_CAP_ID_SSVID:  LogRel(("VFIO#%d.%u: Cap[%#x]: SPCI Bridge Subsystem Vendor ID -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));     break;
            case VBOX_PCI_CAP_ID_AGP3:   LogRel(("VFIO#%d.%u: Cap[%#x]: AGP 8x -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));                              break;
            case VBOX_PCI_CAP_ID_SECURE: LogRel(("VFIO#%d.%u: Cap[%#x]: Secure Device -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));                       break;
            case VBOX_PCI_CAP_ID_EXP:
            {
                LogRel(("VFIO#%d.%u: Cap[%#x]: PCI Express -> emulate\n", pThis->iInstance, pFun->uPciFun, offCap));
                fSupported = true;

#if 1 /** @todo Proper support. */
                uint16_t u16ExpReg = 0;
                rc = pciVfioCfgSpaceReadU16(pFun, offCap + 2, &u16ExpReg);
                if (RT_FAILURE(rc))
                    return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                               N_("Failed to read PCI Express Capabilities Register at offset %#x with %Rrc"), offCap + 2, rc);

                uint8_t const bVers = u16ExpReg & 0xf;
                uint8_t cbCap2 = 0;
                if (bVers == 1)
                    cbCap2 = 36;
                else if (bVers == 2)
                    cbCap2 = 60;

                if (!cbCap2)
                {
                    LogRel(("VFIO#%d.%u: Cap[%#x]: PCI Express capability version %u is unknown -> unsupported\n",
                            pThis->iInstance, pFun->uPciFun, offCap, bVers));
                    fSupported = false;
                    break;
                }
                if ((uint32_t)offCap + cbCap2 > 256)
                    return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                               N_("The PCI Express capability at offset %#x doesn't fit into the PCI config space"), offCap);

                for (uint16_t i = offCap + 2; i < (uint16_t)offCap + cbCap2; i += 2)
                    pciVfioCfgSpaceSetInterceptU16(pFun, i, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH);
                cbCap = cbCap2;
#endif

                break;
            }
            case VBOX_PCI_CAP_ID_MSIX:
            {
                /* There is one per function.  Whatever a second one is, the guest doesn't get to see it. */
                if (pFun->offMsixCtrl)
                {
                    LogRel(("VFIO#%d.%u: Cap[%#x]: MSI-X -> unsupported, the function has one already\n",
                            pThis->iInstance, pFun->uPciFun, offCap));
                    break;
                }
                if ((uint32_t)offCap + 12 > 256)
                    return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                               N_("The MSI-X capability at offset %#x doesn't fit into the PCI config space"), offCap);

                LogRel(("VFIO#%d.%u: Cap[%#x]: MSI-X -> emulate\n", pThis->iInstance, pFun->uPciFun, offCap));
                rc = pciVfioTrySetupMsix(pThis, pFun, pPciDev, offCap);
                if (RT_SUCCESS(rc))
                {
                    fSupported = true;
                    cbCap      = 12;
                }
                else if (rc != VERR_NOT_SUPPORTED) /* Not supported means doing without it, anything else is a failure. */
                    return rc;
                break;
            }
            case VBOX_PCI_CAP_ID_SATA: LogRel(("VFIO#%d.%u: Cap[%#x]: Serial ATA HBA -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap));        break;
            case VBOX_PCI_CAP_ID_AF:   LogRel(("VFIO#%d.%u: Cap[%#x]: PCI Advanced Features -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap)); break;
            default:
                LogRel(("VFIO#%d.%u: Cap[%#x]: Unknown capability ID %#x encountered -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapId));
                break;
        }

        /*
         * Whatever the capability is, it has to be inside the config space and must
         * not touch what a capability seen earlier has claimed.  The latter also
         * catches a list which loops.
         */
        if ((uint32_t)offCap + cbCap > 256)
            return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                       N_("The capability at offset %#x with %u bytes doesn't fit into the PCI config space"),
                                       offCap, cbCap);
        for (uint32_t off = offCap; off < (uint32_t)offCap + cbCap; off++)
            if (ASMBitTestAndSet(&bmClaimed[0], (int32_t)off))
                return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                           N_("The capability at offset %#x overlaps with another one or the capability list loops"),
                                           offCap);

        if (fSupported)
        {
            /* Accesses to capability ID and pointer to the next capability are never passed through. */
            pciVfioCfgSpaceSetInterceptRoU16(pFun, offCap, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT);
            PDMPciDevSetByte(pPciDev, offCap, bCapId);
            PDMPciDevSetByte(pPciDev, offCapNextPrev, offCap);
            offCapNextPrev = offCap + 1;
        }

        if (!offCapNext)
            break;

        offCap = offCapNext;
    }

    /* Mark the end of the list. */
    PDMPciDevSetByte(pPciDev, offCapNextPrev, 0);

    return VINF_SUCCESS;
}


static int pciVfioCfgSpaceParseExtCapabilities(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev)
{
    RT_NOREF(pPciDev);

    uint16_t offCap = 256;

    /*
     * The capabilities can come in any order.  Keep track of the capability
     * headers seen so far in order to catch lists which loop.
     */
    uint64_t bmVisited[4096 / sizeof(uint32_t) / 64];
    RT_ZERO(bmVisited);
    for (;;)
    {
        if (   offCap < 256
            || offCap > 4096 - sizeof(uint32_t))
            return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                       N_("The extended capability pointer %#x is invalid"), offCap);
        if (ASMBitTestAndSet(&bmVisited[0], (int32_t)(offCap / sizeof(uint32_t))))
            return pciVfioSetError(pThis, VERR_INVALID_STATE, RT_SRC_POS,
                                       N_("The extended capability list loops at offset %#x"), offCap);

        uint32_t u32CapHdr = 0;
        int rc = pciVfioCfgSpaceReadU32(pFun, offCap, &u32CapHdr);
        if (RT_FAILURE(rc))
            return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                       N_("Failed to read extended capabilitiy header at offset %#x with %Rrc"), offCap, rc);

        if (   !u32CapHdr
            || u32CapHdr == UINT32_MAX)
            break;

        uint16_t const u16CapId   = u32CapHdr & UINT16_C(0xffff);
        uint8_t  const bCapVers   = (u32CapHdr >> 16) & 0xf; RT_NOREF(bCapVers);
        uint16_t const offCapNext = (u32CapHdr >> 20) & 0xffc; /* The bottom two bits are reserved. */
        bool fSupported = false;
        switch (u16CapId)
        {
            case VBOX_PCI_EXT_CAP_ID_ERR:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Advanced Error Reporting -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));               break;
            case VBOX_PCI_EXT_CAP_ID_VC:      LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Virtual Channel -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                        break;
            case VBOX_PCI_EXT_CAP_ID_DSN:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Device Serial Number -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                   break;
            case VBOX_PCI_EXT_CAP_ID_PWR:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Power Budgeting -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                        break;
            case VBOX_PCI_EXT_CAP_ID_RCLINK:  LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Root Complex Link Declaration -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));          break;
            case VBOX_PCI_EXT_CAP_ID_RCILINK: LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Coot Complex Internal Link Declaration -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers)); break;
            case VBOX_PCI_EXT_CAP_ID_RCECOLL: LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Root Complex Event Collector -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));           break;
            case VBOX_PCI_EXT_CAP_ID_MFVC:    LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Multi-Function Virtual Channel -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));         break;
            case VBOX_PCI_EXT_CAP_ID_RBCB:    LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Root Bridge Control Block -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));              break;
            case VBOX_PCI_EXT_CAP_ID_VNDR:    LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Vendor Specific -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                        break;
            case VBOX_PCI_EXT_CAP_ID_ACS:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Access Controls -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                        break;
            case VBOX_PCI_EXT_CAP_ID_ARI:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Alternative Routing ID -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                 break;
            case VBOX_PCI_EXT_CAP_ID_ATS:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Address Translation Service -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));            break;
            case VBOX_PCI_EXT_CAP_ID_SRIOV:   LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Single Root I/O Virtualization -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));         break;
            case VBOX_PCI_EXT_CAP_ID_MCAST:   LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Multicast -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                              break;
            case VBOX_PCI_EXT_CAP_ID_RESZBAR: LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Resizable BAR -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                          break;
            case VBOX_PCI_EXT_CAP_ID_DPA:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Dynamic Power Allocation -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));               break;
            case VBOX_PCI_EXT_CAP_ID_TPH:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: TPH Requester -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                          break;
            case VBOX_PCI_EXT_CAP_ID_LTR:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Latency Tolerance Reporting -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));            break;
            case VBOX_PCI_EXT_CAP_ID_SECPCIE: LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Secondary PCI Express -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                  break;
            case VBOX_PCI_EXT_CAP_ID_PASID:   LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Process Address Space Identifier -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));       break;
            case VBOX_PCI_EXT_CAP_ID_LNR:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: LN Requester -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                           break;
            case VBOX_PCI_EXT_CAP_ID_DPC:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Downstream Port Containment -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));            break;
            case VBOX_PCI_EXT_CAP_ID_L1PM:    LogRel(("VFIO#%d.%u: Cap[%#x v%u]: L1 PM Substates -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                        break;
            case VBOX_PCI_EXT_CAP_ID_PTM:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Precision Time Management -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));              break;
            case VBOX_PCI_EXT_CAP_ID_MPCIE:   LogRel(("VFIO#%d.%u: Cap[%#x v%u]: M-PCI Express -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));                          break;
            case VBOX_PCI_EXT_CAP_ID_FRS:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Function Readiness Status -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));              break;
            case VBOX_PCI_EXT_CAP_ID_RTR:     LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Readiness Time Reporting -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));               break;
            case VBOX_PCI_EXT_CAP_ID_DVSEC:   LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Desginated Vendor-Specific -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers));             break;
            default:
                LogRel(("VFIO#%d.%u: Cap[%#x v%u]: Unknown capability ID %#x encountered -> unsupported\n", pThis->iInstance, pFun->uPciFun, offCap, bCapVers, u16CapId));
                break;
        }

        if (fSupported)
        {
            /** @todo */
        }

        if (!offCapNext)
            break;

        offCap = offCapNext;
    }

#if 1 /** @todo Proper support. */
    for (uint32_t i = 256; i < 4096; i += 4)
        pciVfioCfgSpaceSetInterceptU32(pFun, i, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH);
#endif

    return VINF_SUCCESS;
}


/**
 * The descriptors for the standard PCI config space.
 */
static const struct
{
    uint8_t offReg;
    uint8_t cbReg;
    bool    fInitFromDev;
    uint8_t fRd;
    uint8_t fWr;
} s_aCfgSpaceDesc[] =
{
    { VBOX_PCI_VENDOR_ID,           sizeof(uint16_t), true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_DEVICE_ID,           sizeof(uint16_t), true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_COMMAND,             sizeof(uint16_t), true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_EMULATE     },
    { VBOX_PCI_STATUS,              sizeof(uint16_t), true,  VFIO_PCI_CFG_SPACE_ACCESS_EMULATE,     VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH },
    { VBOX_PCI_REVISION_ID,         sizeof(uint8_t),  true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_CLASS_PROG,          sizeof(uint8_t),  true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_CLASS_SUB,           sizeof(uint8_t),  true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_CLASS_BASE,          sizeof(uint8_t),  true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_CACHE_LINE_SIZE,     sizeof(uint8_t),  false, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH },
    { VBOX_PCI_LATENCY_TIMER,       sizeof(uint8_t),  false, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH },
    { VBOX_PCI_HEADER_TYPE,         sizeof(uint8_t),  false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_BIST,                sizeof(uint8_t),  false, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH },
    { VBOX_PCI_BASE_ADDRESS_0,      sizeof(uint32_t), false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_BASE_ADDRESS_1,      sizeof(uint32_t), false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_BASE_ADDRESS_2,      sizeof(uint32_t), false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_BASE_ADDRESS_3,      sizeof(uint32_t), false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_BASE_ADDRESS_4,      sizeof(uint32_t), false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_BASE_ADDRESS_5,      sizeof(uint32_t), false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_CARDBUS_CIS,         sizeof(uint32_t), false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_SUBSYSTEM_VENDOR_ID, sizeof(uint16_t), true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_SUBSYSTEM_ID,        sizeof(uint16_t), true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_ROM_ADDRESS,         sizeof(uint32_t), false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_INTERRUPT_LINE,      sizeof(uint8_t),  false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT  },
    { VBOX_PCI_INTERRUPT_PIN,       sizeof(uint8_t),  false, VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_MIN_GNT,             sizeof(uint8_t),  true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
    { VBOX_PCI_MAX_LAT,             sizeof(uint8_t),  true,  VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT,  VFIO_PCI_CFG_SPACE_ACCESS_INVALID     },
};

static int pciVfioCfgSpaceSetup(PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev)
{
    for (uint32_t i = 0; i < RT_ELEMENTS(s_aCfgSpaceDesc); i++)
    {
        switch (s_aCfgSpaceDesc[i].cbReg)
        {
            case 1:
            {
                if (s_aCfgSpaceDesc[i].fInitFromDev)
                {
                    uint8_t u8;
                    int rc = pciVfioCfgSpaceReadU8(pFun, s_aCfgSpaceDesc[i].offReg, &u8);
                    if (RT_FAILURE(rc)) return rc;
                    PDMPciDevSetByte(pPciDev, s_aCfgSpaceDesc[i].offReg, u8);
                }
                pciVfioCfgSpaceSetInterceptU8(pFun, s_aCfgSpaceDesc[i].offReg, s_aCfgSpaceDesc[i].fRd, s_aCfgSpaceDesc[i].fWr);
                break;
            }
            case 2:
            {
                if (s_aCfgSpaceDesc[i].fInitFromDev)
                {
                    uint16_t u16;
                    int rc = pciVfioCfgSpaceReadU16(pFun, s_aCfgSpaceDesc[i].offReg, &u16);
                    if (RT_FAILURE(rc)) return rc;
                    PDMPciDevSetWord(pPciDev, s_aCfgSpaceDesc[i].offReg, u16);
                }
                pciVfioCfgSpaceSetInterceptU16(pFun, s_aCfgSpaceDesc[i].offReg, s_aCfgSpaceDesc[i].fRd, s_aCfgSpaceDesc[i].fWr);
                break;
            }
            case 4:
            {
                if (s_aCfgSpaceDesc[i].fInitFromDev)
                {
                    uint32_t u32;
                    int rc = pciVfioCfgSpaceReadU32(pFun, s_aCfgSpaceDesc[i].offReg, &u32);
                    if (RT_FAILURE(rc)) return rc;
                    PDMPciDevSetDWord(pPciDev, s_aCfgSpaceDesc[i].offReg, u32);
                }
                pciVfioCfgSpaceSetInterceptU32(pFun, s_aCfgSpaceDesc[i].offReg, s_aCfgSpaceDesc[i].fRd, s_aCfgSpaceDesc[i].fWr);
                break;
            }
            default:
                AssertReleaseFailed();
        }
    }

    return VINF_SUCCESS;
}


/**
 * Maps a piece of guest memory for DMA by the device.
 *
 * @returns VBox status code.
 * @param   pThis           The VFIO PCI device instance.
 * @param   GCPhysStart     The guest physical address of the memory, which is the address the device uses for it.
 * @param   uPtrMapping     Where the memory is in this process.
 * @param   cbMapping       Size of the piece.
 */
static int pciVfioMapRegion(PVFIOPCI pThis, RTGCPHYS GCPhysStart, uintptr_t uPtrMapping, size_t cbMapping)
{
    int rcLnx;
    if (pThis->fVfioLegacy)
    {
        struct vfio_iommu_type1_dma_map Map;
        Map.argsz      = sizeof(Map);
        Map.flags      = VFIO_DMA_MAP_FLAG_READ | VFIO_DMA_MAP_FLAG_WRITE;
        Map.vaddr      = uPtrMapping;
        Map.size       = cbMapping;
        Map.iova       = GCPhysStart;

        rcLnx = ioctl(pThis->VfioGroup.iFdVfioContainer, VFIO_IOMMU_MAP_DMA, &Map);
    }
    else
    {
        struct iommu_ioas_map Map;
        Map.size       = sizeof(Map);
        Map.flags      = IOMMU_IOAS_MAP_FIXED_IOVA | IOMMU_IOAS_MAP_WRITEABLE | IOMMU_IOAS_MAP_READABLE;
        Map.ioas_id    = pThis->IommuFd.idIommuHwpt;
        Map.__reserved = 0;
        Map.user_va    = uPtrMapping;
        Map.length     = cbMapping;
        Map.iova       = GCPhysStart;

        rcLnx = ioctl(pThis->IommuFd.iFdIommu, IOMMU_IOAS_MAP, &Map);
    }
    if (rcLnx == -1)
    {
        int const iErrno = errno;
        LogRel(("VFIO#%d: Mapping %zu bytes of guest memory at %RGp for the device failed with %d\n",
                pThis->iInstance, cbMapping, GCPhysStart, iErrno));
        return RTErrConvertFromErrno(iErrno);
    }

    return VINF_SUCCESS;
}


/**
 * Removes everything which is mapped for DMA by the device.
 *
 * @param   pThis           The VFIO PCI device instance.
 */
static void pciVfioIommuUnmapAll(PVFIOPCI pThis)
{
    int rcLnx;
    if (pThis->fVfioLegacy)
    {
        struct vfio_iommu_type1_dma_unmap Unmap;
        Unmap.argsz   = sizeof(Unmap);
        Unmap.flags   = VFIO_DMA_UNMAP_FLAG_ALL;
        Unmap.iova    = 0;
        Unmap.size    = 0;

        rcLnx = ioctl(pThis->VfioGroup.iFdVfioContainer, VFIO_IOMMU_UNMAP_DMA, &Unmap);
    }
    else
    {
        struct iommu_ioas_unmap Unmap;
        Unmap.size    = sizeof(Unmap);
        Unmap.ioas_id = pThis->IommuFd.idIommuHwpt;
        Unmap.iova    = 0;
        Unmap.length  = UINT64_MAX; /* Everything. */

        rcLnx = ioctl(pThis->IommuFd.iFdIommu, IOMMU_IOAS_UNMAP, &Unmap);
    }
    if (rcLnx == -1)
        LogRel(("VFIO#%d: Removing the guest memory mappings of the device failed with %d\n", pThis->iInstance, errno));
    pThis->fGuestRamMapped = false;
}


/**
 * Maps the guest RAM in a guest physical address range for DMA by the device.
 *
 * @returns VBox status code.  A part of the range may be mapped on failure.
 * @param   pThis           The VFIO PCI device instance.
 * @param   pDevIns         The device instance.
 * @param   GCPhysStart     Start of the range.
 * @param   cbMap           Size of the range.
 */
static int pciVfioIommuGuestRamMapRange(PVFIOPCI pThis, PPDMDEVINS pDevIns, RTGCPHYS GCPhysStart, RTGCPHYS cbMap)
{
    /** @todo This is a really gross hack because we currently lack
     * a dedicated interface to get knowledge about guest RAM mappings.
     * This might also return mappings for stuff not being guest RAM.
     * Also this will allocate all guest RAM instantly but there is no way
     * around that anyway in order for the IOMMU to work correctly.
     */
    int       rc          = VINF_SUCCESS;
    RTGCPHYS  GCPhysRun   = GCPhysStart;
    uintptr_t uPtrMapping = 0;
    size_t    cbMapping   = 0;
    for (RTGCPHYS GCPhys = GCPhysStart; GCPhys < GCPhysStart + cbMap && RT_SUCCESS(rc); GCPhys += GUEST_PAGE_SIZE)
    {
        void          *pv = NULL;
        PGMPAGEMAPLOCK Lock;
        int rc2 = PDMDevHlpPhysGCPhys2CCPtr(pDevIns, GCPhys, 0 /*fFlags*/, &pv, &Lock);
        if (RT_SUCCESS(rc2))
        {
            PDMDevHlpPhysReleasePageMappingLock(pDevIns, &Lock);
            if (   cbMapping
                && uPtrMapping + cbMapping == (uintptr_t)pv)
                cbMapping += GUEST_PAGE_SIZE;
            else
            {
                /* The memory continues elsewhere in this process: map what we have and start over. */
                if (cbMapping)
                    rc = pciVfioMapRegion(pThis, GCPhysRun, uPtrMapping, cbMapping);
                GCPhysRun   = GCPhys;
                uPtrMapping = (uintptr_t)pv;
                cbMapping   = GUEST_PAGE_SIZE;
            }
        }
        else if (cbMapping)
        {
            /* Not RAM: map what we have. */
            rc = pciVfioMapRegion(pThis, GCPhysRun, uPtrMapping, cbMapping);
            cbMapping = 0;
        }
    }

    if (   RT_SUCCESS(rc)
        && cbMapping)
        rc = pciVfioMapRegion(pThis, GCPhysRun, uPtrMapping, cbMapping);
    return rc;
}


/**
 * Maps all of the guest RAM for DMA by the device.
 *
 * Nothing is left mapped if this fails.
 *
 * @returns VBox status code.
 * @param   pThis           The VFIO PCI device instance.
 * @param   pDevIns         The device instance.
 */
static int pciVfioIommuGuestRamMap(PVFIOPCI pThis, PPDMDEVINS pDevIns)
{
    if (pThis->fGuestRamMapped)
        return VINF_SUCCESS;

    int rc = pciVfioIommuGuestRamMapRange(pThis, pDevIns,   0 /*GCPhysStart*/, PDMDevHlpMMPhysGetRamSizeBelow4GB(pDevIns));
    if (RT_SUCCESS(rc))
        rc = pciVfioIommuGuestRamMapRange(pThis, pDevIns, _4G /*GCPhysStart*/, PDMDevHlpMMPhysGetRamSizeAbove4GB(pDevIns));
    if (RT_SUCCESS(rc))
        pThis->fGuestRamMapped = true;
    else
        pciVfioIommuUnmapAll(pThis);
    return rc;
}


static int pciVfioConfigPassthroughRead(PVFIOPCIFUN pFun, uint32_t uAddress, unsigned cb, uint32_t *pu32Value)
{
    switch (cb)
    {
        case 1:
        {
            uint8_t u8;
            int rc = pciVfioCfgSpaceReadU8(pFun, uAddress, &u8);
            if (RT_FAILURE(rc)) return rc;
            *pu32Value = u8;
            break;
        }
        case 2:
        {
            uint16_t u16;
            int rc = pciVfioCfgSpaceReadU16(pFun, uAddress, &u16);
            if (RT_FAILURE(rc)) return rc;
            *pu32Value = u16;
            break;
        }
        case 4:
        {
            uint32_t u32;
            int rc = pciVfioCfgSpaceReadU32(pFun, uAddress, &u32);
            if (RT_FAILURE(rc)) return rc;
            *pu32Value = u32;
            break;
        }
        default:
            AssertFailedReturn(VERR_INVALID_PARAMETER);
    }

    return VINF_SUCCESS;
}


static int pciVfioConfigPassthroughWrite(PVFIOPCIFUN pFun, uint32_t uAddress, unsigned cb, uint32_t u32Value)
{
    switch (cb)
    {
        case 1:
        {
            int rc = pciVfioCfgSpaceWriteU8(pFun, uAddress, (uint8_t)u32Value);
            if (RT_FAILURE(rc)) return rc;
            break;
        }
        case 2:
        {
            int rc = pciVfioCfgSpaceWriteU16(pFun, uAddress, (uint16_t)u32Value);
            if (RT_FAILURE(rc)) return rc;
            break;
        }
        case 4:
        {
            int rc = pciVfioCfgSpaceWriteU32(pFun, uAddress, (uint32_t)u32Value);
            if (RT_FAILURE(rc)) return rc;
            break;
        }
        default:
            AssertFailedReturn(VERR_INVALID_PARAMETER);
    }

    return VINF_SUCCESS;
}


/**
 * Reads a register of the config space of the device for the guest.
 *
 * A function can go out of service at any time, see pciVfioFunSetGone(), and it
 * takes a moment until an EMT has made it go away for the guest as well.  There
 * is no device to ask in between, which is no failure of anything: the guest
 * gets what the PCI bus has of the register then.  Of a register which is
 * passed through nothing is kept there but what it was when the device was put
 * in, if that: most of them read as zero.
 *
 * @returns VBox status code, a failure only if the device was asked and has
 *          not answered while the function is in service.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 * @param   uAddress    Offset of the register in the config space.
 * @param   cb          Size of the register, one or two bytes.
 * @param   pu32Value   Where to return the register, untouched on failure.
 */
static int pciVfioConfigReadFromDev(PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t uAddress, unsigned cb, uint32_t *pu32Value)
{
    AssertReturn(cb == sizeof(uint8_t) || cb == sizeof(uint16_t), VERR_INVALID_PARAMETER);

    if (!pFun->fGone)
    {
        /* The function going out of service right now makes this fail too. */
        int rc = pciVfioConfigPassthroughRead(pFun, uAddress, cb, pu32Value);
        if (RT_SUCCESS(rc) || !pFun->fGone)
            return rc;
    }

    *pu32Value = cb == sizeof(uint8_t) ? PDMPciDevGetByte(pPciDev, uAddress) : PDMPciDevGetWord(pPciDev, uAddress);
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNPCICONFIGREAD}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioConfigRead(PPDMDEVINS pDevIns, PPDMPCIDEV pPciDev,
                                                    uint32_t uAddress, unsigned cb, uint32_t *pu32Value)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PVFIOPCIFUN pFun = &pThis->aPciFuns[pPciDev->idxSubDev];

    /*
     * There is nothing to read but one, two or four bytes.  An access through the
     * MCFG region gets here with the size it has, whatever that is, and the bus
     * looks at the size when it has the answer.
     */
    if (RT_UNLIKELY(cb > sizeof(*pu32Value)))
    {
        *pu32Value = UINT32_MAX;
        return VINF_SUCCESS;
    }

    /*
     * A function which is out of service reads like one which isn't there.  Not
     * before the guest mappings of its BARs are removed though: the PCI bus gets
     * what it needs to know for that through here too.
     */
    if (pFun->fGoneForGuest)
    {
        *pu32Value = cb < sizeof(uint32_t) ? RT_BIT_32(cb * 8) - 1 : UINT32_MAX;
        return VINF_SUCCESS;
    }

    uint32_t u32 = 0;
    for (uint8_t i = 0; i < cb; i++)
    {
        uint32_t bRead = 0;
        uint8_t fRd = pciVfioCfgSpaceGetInterceptRd(pFun, uAddress + i);
        switch (fRd)
        {
            case VFIO_PCI_CFG_SPACE_ACCESS_INVALID:
            {
                Log(("VFIO#%d.%u: Invalid PCI config read at offset %#x, returning 0\n", pThis->iInstance, pFun->uPciFun, uAddress + i));
                break;
            }
            case VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH:
            {
                int rc = pciVfioConfigReadFromDev(pFun, pPciDev, uAddress + i, 1, &bRead);
                if (RT_FAILURE(rc))
                    LogRelMax(32, ("VFIO#%d.%u: Failed to passthrough PCI config read at offset %#x with %Rrc, returning 0\n",
                                   pThis->iInstance, pFun->uPciFun, uAddress + i, rc));
                break;
            }
            case VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT:
            {
                bRead = PDMPciDevGetByte(pPciDev, uAddress + i);
                break;
            }
            case VFIO_PCI_CFG_SPACE_ACCESS_EMULATE:
            {
                switch (uAddress + i)
                {
                    case VBOX_PCI_STATUS:
                    case VBOX_PCI_STATUS + 1:
                    {
                        uint32_t u32Status = 0;
                        int rc = pciVfioConfigReadFromDev(pFun, pPciDev, VBOX_PCI_STATUS, sizeof(uint16_t), &u32Status);
                        if (RT_SUCCESS(rc))
                        {
                            uint16_t u16 = (uint16_t)u32Status;

                            /* Reflect proper capabilities bit. */
                            uint8_t offCap = PDMPciDevGetCapabilityList(pPciDev);
                            if (offCap)
                                u16 |= RT_BIT(4);
                            else
                                u16 &= ~RT_BIT(4);
                            bRead = (u16 >> ((uAddress + i) == VBOX_PCI_STATUS ? 0 : 8)) & 0xff;
                        }
                        break;
                    }
                    default: /* Nothing else is emulated for reading, reads as zero. */
                        AssertFailed();
                        break;
                }
                break;
            }
            default:
                AssertFailed();
                break;
        }

        u32 |= (uint32_t)bRead << (i * 8);
    }

    *pu32Value = u32;
    return VINF_SUCCESS;
}


/**
 * Returns the MSI message control register as the guest sees it.
 *
 * @returns The register value, 0 if the function has no MSI capability.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 */
DECLINLINE(uint16_t) pciVfioGetMsiCtrl(PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev)
{
    return pFun->offMsiCtrl ? PDMPciDevGetWord(pPciDev, pFun->offMsiCtrl) : 0;
}


/**
 * Returns the MSI-X message control register as the guest sees it.
 *
 * @returns The register value, 0 if the function has no MSI-X capability.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 */
DECLINLINE(uint16_t) pciVfioGetMsixCtrl(PCVFIOPCIFUN pFun, PPDMPCIDEV pPciDev)
{
    return pFun->offMsixCtrl ? PDMPciDevGetWord(pPciDev, pFun->offMsixCtrl) : 0;
}


/**
 * Finds the emulated config space register a byte belongs to.
 *
 * @returns true if the byte belongs to an emulated register, false if not.
 * @param   pFun        The function.
 * @param   off         The config space offset of the byte.
 * @param   poffReg     Where to return the config space offset of the register.
 * @param   pcbReg      Where to return the size of the register, 2 or 4.
 */
static bool pciVfioCfgEmulatedRegLookup(PCVFIOPCIFUN pFun, uint32_t off, uint32_t *poffReg, uint32_t *pcbReg)
{
    uint32_t const cbU16 = sizeof(uint16_t);
    uint32_t const cbU32 = sizeof(uint32_t);

    uint32_t offReg = VBOX_PCI_COMMAND;
    uint32_t cbReg  = cbU16;
    if (off - offReg >= cbReg)
    {
        offReg = UINT32_MAX;
        if (pFun->offMsiCtrl)
        {
            uint32_t const offCap  = pFun->offMsiCtrl - VBOX_MSI_CAP_MESSAGE_CONTROL;
            uint32_t const offData = pciVfioMsiGetDataOff(pFun);
            if (off - pFun->offMsiCtrl < cbU16)
            {
                offReg = pFun->offMsiCtrl;
                cbReg  = cbU16;
            }
            else if (off - (offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO) < cbU32)
            {
                offReg = offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO;
                cbReg  = cbU32;
            }
            else if (   pFun->fMsi64Bit
                     && off - (offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_HI) < cbU32)
            {
                offReg = offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_HI;
                cbReg  = cbU32;
            }
            else if (off - offData < cbU16)
            {
                offReg = offData;
                cbReg  = cbU16;
            }
            else if (   pFun->fMsiMaskable
                     && off - (offData + 4) < cbU32)
            {
                offReg = offData + 4;
                cbReg  = cbU32;
            }
        }
        if (   offReg == UINT32_MAX
            && pFun->offMsixCtrl
            && off - pFun->offMsixCtrl < cbU16)
        {
            offReg = pFun->offMsixCtrl;
            cbReg  = cbU16;
        }
        if (offReg == UINT32_MAX)
            return false;
    }

    *poffReg = offReg;
    *pcbReg  = cbReg;
    return true;
}


/**
 * Handles the guest writing an emulated config space register.
 *
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 * @param   offReg      The config space offset of the register as returned by pciVfioCfgEmulatedRegLookup().
 * @param   uValue      The new value of the whole register; what the guest did not write is the current content.
 */
static void pciVfioCfgEmulatedRegWrite(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, uint32_t offReg, uint32_t uValue)
{
    PPDMDEVINS pDevIns = pThis->pDevIns;

    if (offReg == VBOX_PCI_COMMAND)
    {
        /*
         * The device gets to do DMA only with the guest memory mapped for it, which
         * is done before the VM starts running, see pciVfioInitComplete().
         */
        if (   (uValue & VBOX_PCI_COMMAND_MASTER)
            && !pThis->fGuestRamMapped)
        {
            LogRelMax(8, ("VFIO#%d.%u: Not enabling bus mastering, the guest memory is not mapped for the device\n",
                          pThis->iInstance, pFun->uPciFun));
            uValue &= ~(uint32_t)VBOX_PCI_COMMAND_MASTER;
        }

        /* The INTx disable bit decides whether INTx gets used when neither MSI nor MSI-X is enabled. */
        pciVfioIrqUpdate(pThis, pFun, (uint16_t)uValue, pciVfioGetMsiCtrl(pFun, pPciDev), pciVfioGetMsixCtrl(pFun, pPciDev));

        /*
         * The host kernel takes the mappings of the BARs away while the device doesn't
         * decode its I/O ports or memory.  The guest must not be left with a mapping
         * which got unusable, so the order matters: the PCI bus removes the guest
         * mappings of what gets disabled, then the device is written to, and then the
         * PCI bus does the rest, which includes creating the guest mappings of what
         * got enabled.
         */
        uint16_t const fDecode  = VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY;
        uint16_t const u16Old   = PDMPciDevGetCommand(pPciDev);
        uint16_t const u16First = (uint16_t)((u16Old & ~fDecode) | (u16Old & uValue & fDecode));
        VBOXSTRICTRC rcStrict;
        if (u16First != u16Old)
        {
            rcStrict = PDMDevHlpPCIConfigWrite(pDevIns, pPciDev, VBOX_PCI_COMMAND, sizeof(uint16_t), u16First);
            Assert(rcStrict == VINF_SUCCESS);
        }

        /* A function which went out of service while this was on its way has the stand-in in the
           place of its device, which refuses the write.  That is no failure to tell about. */
        int rc = pciVfioCfgSpaceWriteU16(pFun, VBOX_PCI_COMMAND, (uint16_t)uValue);
        if (RT_FAILURE(rc))
        {
            if (!pFun->fGone)
                LogRelMax(64, ("VFIO#%d.%u: Failed to update command register in device (%Rrc)\n",
                               pThis->iInstance, pFun->uPciFun, rc));

            /* What the device was not told it does not do.  The guest is not given a
               mapping of what the device does not decode as far as this end knows, nor
               is it told that the device is a bus master now. */
            uint16_t const fNotNew = fDecode | VBOX_PCI_COMMAND_MASTER;
            uValue = (uValue & ~(uint32_t)fNotNew) | (uValue & u16Old & fNotNew);
        }

        rcStrict = PDMDevHlpPCIConfigWrite(pDevIns, pPciDev, VBOX_PCI_COMMAND, sizeof(uint16_t), uValue);
        Assert(rcStrict == VINF_SUCCESS); RT_NOREF(rcStrict);
    }
    else if (offReg == pFun->offMsixCtrl)
    {
        /* Only the enable and the function mask bit are writable, the rest describes the device. */
        uint16_t const fMsixCtrlRw = VBOX_PCI_MSIX_FLAGS_ENABLE | VBOX_PCI_MSIX_FLAGS_FUNCMASK;
        uint16_t const u16MsixCtrl = (uint16_t)(  (PDMPciDevGetWord(pPciDev, offReg) & ~fMsixCtrlRw)
                                                | ((uint16_t)uValue & fMsixCtrlRw));
        pciVfioIrqUpdate(pThis, pFun, PDMPciDevGetCommand(pPciDev), pciVfioGetMsiCtrl(pFun, pPciDev), u16MsixCtrl);

        /* Now write to the device. */
        int rc = pciVfioCfgSpaceWriteU16(pFun, offReg, u16MsixCtrl);
        if (   RT_FAILURE(rc)
            && !pFun->fGone)
            LogRelMax(64, ("VFIO#%d.%u: Failed to update MSI-X control register in device (%Rrc)\n",
                           pThis->iInstance, pFun->uPciFun, rc));
        PDMPciDevSetWord(pPciDev, offReg, u16MsixCtrl);

        /* Vectors held back by the function mask can go out now. */
        for (uint32_t i = 0; i < pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX]; i++)
            pciVfioMsixDeliverPending(pDevIns, pFun, pPciDev, i);
    }
    else if (offReg == pFun->offMsiCtrl)
    {
        /* Only the enable bit and the number of vectors to use are writable, the rest describes the device. */
        uint16_t const fMsiCtrlRw = VBOX_PCI_MSI_FLAGS_ENABLE | VBOX_PCI_MSI_FLAGS_QSIZE;
        uint16_t const u16MsiCtrl = (uint16_t)(  (PDMPciDevGetWord(pPciDev, offReg) & ~fMsiCtrlRw)
                                               | ((uint16_t)uValue & fMsiCtrlRw));
        pciVfioIrqUpdate(pThis, pFun, PDMPciDevGetCommand(pPciDev), u16MsiCtrl, pciVfioGetMsixCtrl(pFun, pPciDev));

        /* Now write to the device. */
        int rc = pciVfioCfgSpaceWriteU16(pFun, offReg, u16MsiCtrl);
        if (   RT_FAILURE(rc)
            && !pFun->fGone)
            LogRelMax(64, ("VFIO#%d.%u: Failed to update MSI control register in device (%Rrc)\n",
                           pThis->iInstance, pFun->uPciFun, rc));
        PDMPciDevSetWord(pPciDev, offReg, u16MsiCtrl);
    }
    else
    {
        uint32_t const offCap  = pFun->offMsiCtrl - VBOX_MSI_CAP_MESSAGE_CONTROL;
        uint32_t const offData = pciVfioMsiGetDataOff(pFun);
        if (offReg == offData)
            PDMPciDevSetWord(pPciDev, offReg, (uint16_t)uValue);
        else if (offReg == offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_LO)
            PDMPciDevSetDWord(pPciDev, offReg, uValue & ~UINT32_C(3)); /* The bottom two bits are always zero. */
        else if (   pFun->fMsi64Bit
                 && offReg == offCap + VBOX_MSI_CAP_MESSAGE_ADDRESS_HI)
            PDMPciDevSetDWord(pPciDev, offReg, uValue);
        else
        {
            /* The mask bits: one for each vector of the device.  Vectors which got unmasked are sent what they have pending. */
            Assert(pFun->fMsiMaskable && offReg == offData + 4);
            uint32_t const cVectors = pFun->acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX];
            PDMPciDevSetDWord(pPciDev, offReg, uValue & (uint32_t)(RT_BIT_64(cVectors) - 1));
            for (uint32_t i = 0; i < cVectors; i++)
                pciVfioMsiDeliverPending(pDevIns, pFun, pPciDev, i);
        }
    }
}


/**
 * @callback_method_impl{FNPCICONFIGWRITE}
 */
static DECLCALLBACK(VBOXSTRICTRC) pciVfioConfigWrite(PPDMDEVINS pDevIns, PPDMPCIDEV pPciDev,
                                                     uint32_t uAddress, unsigned cb, uint32_t u32Value)
{
    PVFIOPCI    pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PVFIOPCIFUN pFun  = &pThis->aPciFuns[pPciDev->idxSubDev];

    /* There is nothing to write but one, two or four bytes, see pciVfioConfigRead(). */
    if (RT_UNLIKELY(cb > sizeof(u32Value)))
        return VINF_SUCCESS;

    /* Nothing can be written to a function which is out of service. */
    if (pFun->fGone)
        return VINF_SUCCESS;

    /*
     * The bytes of an access can be subject to different handling.  Take the access
     * apart into runs of bytes which are handled the same way and, in the case of
     * emulated registers, belong to the same register.
     */
    uint32_t offAccess = 0;
    while (offAccess < cb)
    {
        uint32_t const offCfg = uAddress + offAccess;
        uint8_t        fWr    = pciVfioCfgSpaceGetInterceptWr(pFun, offCfg);
        uint32_t       offReg = 0;
        uint32_t       cbReg  = 0;
        if (   fWr == VFIO_PCI_CFG_SPACE_ACCESS_EMULATE
            && !pciVfioCfgEmulatedRegLookup(pFun, offCfg, &offReg, &cbReg))
        {
            AssertFailed();
            fWr = VFIO_PCI_CFG_SPACE_ACCESS_INVALID;
        }

        uint32_t cbRun = 1;
        while (   offAccess + cbRun < cb
               && pciVfioCfgSpaceGetInterceptWr(pFun, offCfg + cbRun) == fWr
               && (   fWr != VFIO_PCI_CFG_SPACE_ACCESS_EMULATE
                   || offCfg + cbRun < offReg + cbReg))
            cbRun++;
        uint32_t const fRunMask = cbRun < sizeof(uint32_t) ? RT_BIT_32(cbRun * 8) - 1 : UINT32_MAX;
        uint32_t const uRun     = (u32Value >> (offAccess * 8)) & fRunMask;

        switch (fWr)
        {
            case VFIO_PCI_CFG_SPACE_ACCESS_INVALID:
                Log(("VFIO#%d.%u: Invalid PCI config write at offset %#x LB %u, ignoring\n",
                     pThis->iInstance, pFun->uPciFun, offCfg, cbRun));
                break;

            case VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH:
            case VFIO_PCI_CFG_SPACE_ACCESS_DO_DEFAULT:
            {
                /* Hand it on in naturally aligned pieces of one, two or four bytes. */
                uint32_t offRun = 0;
                while (offRun < cbRun)
                {
                    uint32_t const offPiece = offCfg + offRun;
                    uint32_t const cbLeft   = cbRun - offRun;
                    uint32_t const cbPiece  = (offPiece & 1) || cbLeft == 1       ? 1
                                            : (offPiece & 2) || cbLeft < 4        ? 2
                                            :                                       4;
                    uint32_t const uPiece   = (uRun >> (offRun * 8)) & (cbPiece < sizeof(uint32_t) ? RT_BIT_32(cbPiece * 8) - 1 : UINT32_MAX);
                    if (fWr == VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH)
                    {
                        /* A function which goes out of service right now takes nothing, which is no failure. */
                        int rc = pciVfioConfigPassthroughWrite(pFun, offPiece, cbPiece, uPiece);
                        if (RT_FAILURE(rc) && !pFun->fGone)
                            LogRelMax(32, ("VFIO#%d.%u: Failed to passthrough PCI config write at offset %#x LB %u (%Rrc)\n",
                                           pThis->iInstance, pFun->uPciFun, offPiece, cbPiece, rc));
                    }
                    else
                    {
                        VBOXSTRICTRC rcStrict = PDMDevHlpPCIConfigWrite(pDevIns, pPciDev, offPiece, cbPiece, uPiece);
                        Assert(rcStrict == VINF_SUCCESS); RT_NOREF(rcStrict);
                    }
                    offRun += cbPiece;
                }
                break;
            }

            case VFIO_PCI_CFG_SPACE_ACCESS_EMULATE:
            {
                /* Merge what is written into the current content of the register. */
                uint32_t const cShift = (offCfg - offReg) * 8;
                uint32_t       uReg   = cbReg == sizeof(uint16_t) ? PDMPciDevGetWord(pPciDev, offReg) : PDMPciDevGetDWord(pPciDev, offReg);
                uReg = (uReg & ~(fRunMask << cShift)) | (uRun << cShift);
                pciVfioCfgEmulatedRegWrite(pThis, pFun, pPciDev, offReg, uReg);
                break;
            }

            default:
                AssertFailed();
                break;
        }

        offAccess += cbRun;
    }

    return VINF_SUCCESS;
}


/**
 * Quirk handler for Intel Battlemage GPUs where the Windows driver reads from PCI config space 0x50
 * when no hypervisor is detected and the physical device is passed through (does not apply to virtual functions in the SR-IOV case).
 * The driver uses this to determine how much bytes to map for a PCI bar. However the 0x50 offset is not passed through because
 * it is not part of the standard config space and not part of a capability and therefore returns 0.
 * This results in the driver trying to map 0 bytes when calling DxgkcbMapMemory() which fails with NTSTATUS_INVALID_PARAMETER.
 * The quirk just statically passes through the 0x50 offset readonly.
 */
static DECLCALLBACK(int) pciVfioQuirkIntelBattlemageApply(PVFIOPCI pThis, PVFIOPCIFUN pFun, PCVFIOPCIQUIRK pQuirk)
{
    RT_NOREF(pThis, pQuirk);

    /* Only bytes which are not handled otherwise, like being part of a capability. */
    for (uint32_t off = 0x50; off < 0x50 + 16; off++)
        if (   pciVfioCfgSpaceGetInterceptRd(pFun, off) == VFIO_PCI_CFG_SPACE_ACCESS_INVALID
            && pciVfioCfgSpaceGetInterceptWr(pFun, off) == VFIO_PCI_CFG_SPACE_ACCESS_INVALID)
            pciVfioCfgSpaceSetInterceptRoU8(pFun, off, VFIO_PCI_CFG_SPACE_ACCESS_PASSTHROUGH);

    return VINF_SUCCESS;
}


/*
 * Quirk handling.
 */
static const VFIOPCIQUIRK g_aQuirks[] =
{
    /** Intel */
    { 0x8086, 0xe223, 0, pciVfioQuirkIntelBattlemageApply, "Intel Arc Pro B70 config space passthrough" } /**< Intel Corporation Battlemage G31 [Arc Pro B70] */
};


/**
 * Applies quirks for the given function.
 *
 * @returns VBox status code.
 * @param   pThis               Pointer to the PCI VFIO device instance.
 * @param   pFun                The function to apply a possible quirk for.
 */
static int pciVfioQuirkApply(PVFIOPCI pThis, PVFIOPCIFUN pFun)
{
    uint16_t idVendor = 0;
    uint16_t idDevice = 0;
    int rc = pciVfioCfgSpaceReadU16(pFun, VBOX_PCI_VENDOR_ID, &idVendor);
    if (RT_SUCCESS(rc))
        rc = pciVfioCfgSpaceReadU16(pFun, VBOX_PCI_DEVICE_ID, &idDevice);
    if (RT_SUCCESS(rc))
    {
        for (uint32_t i = 0; i < RT_ELEMENTS(g_aQuirks); i++)
        {
            PCVFIOPCIQUIRK pQuirk = &g_aQuirks[i];

            if (   pQuirk->idVendor == idVendor
                && pQuirk->idDevice == idDevice)
            {
                LogRel(("VFIO#%d.%u: Applying quirk \"%s\" for device %#RX16:%#RX16\n", pThis->iInstance, pFun->uPciFun,
                        pQuirk->pszDesc, idVendor, idDevice));
                return pQuirk->pfnApply(pThis, pFun, pQuirk);
            }
        }
    }

    return rc;
}


/**
 * Checks that a string is the address of a PCI function the way the host
 * kernel writes it: domain:bus:device.function, like 0000:0a:00.1.
 *
 * The address becomes a part of sysfs paths and of device names handed to the
 * kernel, so nothing but this format is let through.
 *
 * @returns true if the string is a PCI function address, false if not.
 * @param   pszAddress  The string to check.
 */
static bool pciVfioIsHostAddressValid(const char *pszAddress)
{
    static const char s_szFormat[] = "xxxx:xx:xx.f"; /* x: hex digit, f: function number */
    size_t off = 0;
    for (; off < sizeof(s_szFormat) - 1; off++)
    {
        char const ch = pszAddress[off];
        if (s_szFormat[off] == 'x')
        {
            if (!RT_C_IS_XDIGIT(ch))
                return false;
        }
        else if (s_szFormat[off] == 'f')
        {
            if (ch < '0' || ch > '7')
                return false;
        }
        else if (ch != s_szFormat[off])
            return false;
    }
    return pszAddress[off] == '\0';
}


/** The parameter of the kernel module vfio_iommu_type1 which says to go on without interrupt remapping. */
static const char g_szPciVfioUnsafeIrqsType1[]   = "/sys/module/vfio_iommu_type1/parameters/allow_unsafe_interrupts";
/** The same of the kernel module iommufd. */
static const char g_szPciVfioUnsafeIrqsIommufd[] = "/sys/module/iommufd/parameters/allow_unsafe_interrupts";


/**
 * Reads whether the host is set to hand out devices without interrupt
 * remapping: the parameter allow_unsafe_interrupts of a kernel module which
 * brings a device together with an I/O address space.
 *
 * The kernel refuses a device which has no interrupt remapping in front of it,
 * or what does the same on other hardware.  Such a device can have interrupts
 * arrive at the host which are not its own, by the addresses it writes its
 * messages to, and whoever has the device has that.  With the parameter set
 * the kernel hands the device out, and whoever opens the device is not told:
 * iommufd leaves a line in the log of the kernel, vfio_iommu_type1 leaves
 * none.  So it is the parameter which is looked at: a host which has it set
 * is one which may hand out such a device.
 *
 * @returns VBox status code.
 * @retval  VINF_SUCCESS if the file was read and has what the kernel writes.
 * @retval  VERR_FILE_NOT_FOUND if there is no such file, which is the case
 *          when the kernel has no such module, and when the process does not
 *          see that part of sysfs.
 * @param   pszFile     The file of the parameter.
 * @param   pfOn        Where to return whether the parameter is on.
 */
static int pciVfioReadUnsafeInterrupts(const char *pszFile, bool *pfOn)
{
    *pfOn = false;

    int const iFd = open(pszFile, O_RDONLY | O_CLOEXEC);
    if (iFd == -1)
        return errno == ENOENT || errno == ENOTDIR ? VERR_FILE_NOT_FOUND : RTErrConvertFromErrno(errno);

    /* The kernel writes Y or N and a line feed for a parameter which is on or off. */
    char    achValue[4] = { 0, 0, 0, 0 };
    ssize_t cbRead;
    do
        cbRead = read(iFd, &achValue[0], sizeof(achValue) - 1);
    while (cbRead == -1 && errno == EINTR);
    int const rc = cbRead == -1 ? RTErrConvertFromErrno(errno) : VINF_SUCCESS;
    close(iFd);
    if (RT_FAILURE(rc))
        return rc;

    if (cbRead >= 1 && (achValue[0] == 'Y' || achValue[0] == 'y' || achValue[0] == '1'))
        *pfOn = true;
    else if (cbRead < 1 || (achValue[0] != 'N' && achValue[0] != 'n' && achValue[0] != '0'))
        return VERR_PARSE_ERROR;
    return VINF_SUCCESS;
}


/**
 * Refuses on a host which is set to hand out devices without interrupt
 * remapping, and on one of which that cannot be told, unless the
 * configuration says to go on.
 *
 * @returns VBox status code, with the error set on failure.
 * @retval  VINF_SUCCESS if the parameter is off, or if the configuration says
 *          to go on, which leaves a line in the release log.
 * @retval  VERR_PERMISSION_DENIED if the parameter is on or cannot be told.
 *          Nothing else on the way of a function into the VM returns this.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pszFile     The file of the parameter.
 * @param   rcRead      What pciVfioReadUnsafeInterrupts() returned for it.
 * @param   fOn         What it told of the parameter.
 * @param   fStart      Whether the kernel only goes by the parameter when the
 *                      VM is started (true) or each time a function is opened
 *                      (false), for what the message says to do.
 */
static int pciVfioCheckUnsafeInterrupts(PVFIOPCI pThis, const char *pszFile, int rcRead, bool fOn, bool fStart)
{
    if (RT_SUCCESS(rcRead) && !fOn)
        return VINF_SUCCESS;

    if (pThis->fAllowUnsafeInterrupts)
    {
        if (RT_SUCCESS(rcRead))
            LogRel(("VFIO#%d: The host is set to hand out devices without interrupt remapping (\"%s\" is on), and the "
                    "device is taken all the same as \"AllowUnsafeInterrupts\" says\n", pThis->iInstance, pszFile));
        else
            LogRel(("VFIO#%d: Whether the host is set to hand out devices without interrupt remapping cannot be told "
                    "(reading \"%s\" failed with %Rrc), and the device is taken all the same as \"AllowUnsafeInterrupts\" "
                    "says\n", pThis->iInstance, pszFile, rcRead));
        return VINF_SUCCESS;
    }

    if (rcRead == VERR_PARSE_ERROR)
        return pciVfioSetError(pThis, VERR_PERMISSION_DENIED, RT_SRC_POS,
                               N_("Whether the host is set to hand out devices without interrupt remapping cannot be told: "
                                  "\"%s\" has neither Y nor N in it. No device is taken from a host of which that is not "
                                  "known"), pszFile);
    if (RT_FAILURE(rcRead))
        return pciVfioSetError(pThis, VERR_PERMISSION_DENIED, RT_SRC_POS,
                               N_("Whether the host is set to hand out devices without interrupt remapping cannot be told: "
                                  "reading \"%s\" failed with %Rrc. No device is taken from a host of which that is not "
                                  "known, so the process of the VM has to be able to read that file"), pszFile, rcRead);
    if (fStart)
        return pciVfioSetError(pThis, VERR_PERMISSION_DENIED, RT_SRC_POS,
                               N_("The host is set to hand out devices without interrupt remapping (\"%s\" is on), "
                                  "and a device which has none in front of it can send interrupts that are not its "
                                  "own. Write N to that file as root and start the VM again. If the kernel refuses "
                                  "the group of the device after that, the host has no interrupt remapping for it"), pszFile);
    return pciVfioSetError(pThis, VERR_PERMISSION_DENIED, RT_SRC_POS,
                           N_("The host is set to hand out devices without interrupt remapping (\"%s\" is on), "
                              "and a device which has none in front of it can send interrupts that are not its "
                              "own. Write N to that file as root. If the kernel refuses the device after that, the "
                              "host has no interrupt remapping for it"), pszFile);
}


/**
 * Looks at the parameter once more when the kernel has looked, for one which
 * was off when it was read before: it may have gone on by the time the kernel
 * went by it.  See pciVfioCheckUnsafeInterrupts().
 *
 * What the two looks leave open is a parameter which goes on and off again in
 * between, which takes root writing it twice in that time.
 *
 * @returns VBox status code, with the error set on failure.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pszFile     The file of the parameter.
 * @param   fStart      As for pciVfioCheckUnsafeInterrupts().
 * @param   fNotFoundOk Whether a file which is not there is no reason to
 *                      refuse, as it is none for the caller's first look.
 */
static int pciVfioCheckUnsafeInterruptsAgain(PVFIOPCI pThis, const char *pszFile, bool fStart, bool fNotFoundOk)
{
    bool fOn = false;
    int const rcRead = pciVfioReadUnsafeInterrupts(pszFile, &fOn);
    if (   fNotFoundOk
        && rcRead == VERR_FILE_NOT_FOUND)
        return VINF_SUCCESS;
    return pciVfioCheckUnsafeInterrupts(pThis, pszFile, rcRead, fOn, fStart);
}


static int pciVfioConfigureAccess(PPDMDEVINS pDevIns, PVFIOPCI pThis, PCPDMDEVHLPR3 pHlp, PCFGMNODE pCfg)
{
    /* Query configuration, configuration using the IOMMUFD takes precedence over the legacy VFIO group style. */
    char szPath[RTPATH_MAX];
    int rc = pHlp->pfnCFGMQueryStringDef(pCfg, "IommuPath", &szPath[0], sizeof(szPath), "/dev/iommu");
    if (RT_FAILURE(rc))
        return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                   N_("Configuration error: Querying \"IommuPath\" failed"));

    pThis->IommuFd.iFdIommu = open(szPath, O_RDWR | O_CLOEXEC);
    if (pThis->IommuFd.iFdIommu == -1)
    {
        pThis->fVfioLegacy = true;
        pThis->VfioGroup.iFdVfioGroup     = -1;
        pThis->VfioGroup.iFdVfioContainer = -1;

        rc = pHlp->pfnCFGMQueryStringDef(pCfg, "VfioPath", &szPath[0], sizeof(szPath), "/dev/vfio/vfio");
        if (RT_FAILURE(rc))
            return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                       N_("Configuration error: Querying \"VfioPath\" failed, no access method configured"));

        pThis->VfioGroup.iFdVfioContainer = open(szPath, O_RDWR | O_CLOEXEC);
        if (pThis->VfioGroup.iFdVfioContainer == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Opening VFIO container path \"%s\" failed with %d"), szPath, errno);

        int rcLnx = ioctl(pThis->VfioGroup.iFdVfioContainer, VFIO_GET_API_VERSION);
        if (rcLnx == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Querying VFIO API version failed"));
        if (rcLnx != VFIO_API_VERSION)
            return PDMDevHlpVMSetError(pDevIns, VERR_VERSION_MISMATCH, RT_SRC_POS,
                                       N_("Returned VFIO API version %d doesn't match expected version %d"),
                                       rcLnx, VFIO_API_VERSION);

        rcLnx = ioctl(pThis->VfioGroup.iFdVfioContainer, VFIO_CHECK_EXTENSION, VFIO_TYPE1_IOMMU);
        if (rcLnx <= 0)
            return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                       N_("VFIO_TYPE1_IOMMU extension not supported"));

        /*
         * Which kernel module serves the container tells when the kernel looks
         * whether the device has interrupt remapping in front of it.  The
         * module vfio_iommu_type1 looks once, when the group gets its IOMMU
         * below, and goes by what its parameter is then.  It does not look
         * again when a function is opened, whatever the parameter is by then,
         * and group and container stay as they are for as long as the VM is
         * there.  So the parameter is looked at here, before anything of the
         * group is touched, and once more when the group has its IOMMU, for a
         * parameter which was switched on in between.  A VM does not start on
         * a host which has it set unless the configuration asks for that, also
         * not a VM which could start with its slot empty: the device it gets
         * later comes out of the group as it is set up now.
         *
         * Without that module the kernel has iommufd serve the container (a
         * kernel is built with the one or the other for it), and iommufd looks
         * each time a function is opened.  It is iommufd as well which serves
         * a container that is not the kernel's own node for this interface but
         * one of iommufd, whatever modules the kernel has.  Which of the two it
         * is is not looked for: the parameter of iommufd is looked at each time
         * a function is opened wherever sysfs has it, see pciVfioFunOpen().
         *
         * All of this goes by what the process sees of sysfs.  A process which
         * is shown the files of one module and not of the other can be told
         * wrong, and nothing here finds that out.
         */
        bool fUnsafeIrqs = false;
        int const rcRead = pciVfioReadUnsafeInterrupts(g_szPciVfioUnsafeIrqsType1, &fUnsafeIrqs);
        if (rcRead != VERR_FILE_NOT_FOUND)
        {
            pThis->fVfioType1 = true;
            rc = pciVfioCheckUnsafeInterrupts(pThis, g_szPciVfioUnsafeIrqsType1, rcRead, fUnsafeIrqs, true /*fStart*/);
            if (RT_FAILURE(rc))
                return rc;
        }
        else
            LogRel(("VFIO#%d: sysfs has no parameter allow_unsafe_interrupts of the kernel module vfio_iommu_type1, the "
                    "container is taken for one which iommufd serves\n", pThis->iInstance));

        /* Open the group. */
        rc = pHlp->pfnCFGMQueryString(pCfg, "VfioGroupPath", &szPath[0], sizeof(szPath));
        if (rc == VERR_CFGM_VALUE_NOT_FOUND)
        {
            /* Try to determine the IOMMU group from the first device being used. */
            PCFGMNODE pCfgFun = pHlp->pfnCFGMGetChildF(pCfg, "Fun%u", 0);
            if (!pCfgFun)
                return PDMDevHlpVMSetError(pDevIns, VERR_NOT_FOUND, RT_SRC_POS,
                                           N_("Configuration error: The device configuration misses function 0"));

            char szHostAddress[32]; /* Format is xxxx:xx:xx.x */
            rc = pHlp->pfnCFGMQueryString(pCfgFun, "HostAddress", &szHostAddress[0], sizeof(szHostAddress));
            if (RT_FAILURE(rc))
                return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                           N_("Configuration error: Querying \"HostAddress\" failed, no access method configured"));
            if (!pciVfioIsHostAddressValid(szHostAddress))
                return PDMDevHlpVMSetError(pDevIns, VERR_INVALID_PARAMETER, RT_SRC_POS,
                                           N_("Configuration error: \"HostAddress\" is not a PCI address of the form 0000:00:00.0"));

            char szIommuGroup[8];
            szIommuGroup[0] = '\0';
            size_t cchIommuGroup = 0;
            rc = RTLinuxSysFsGetLinkDest(&szIommuGroup[0], sizeof(szIommuGroup), &cchIommuGroup, "/sys/bus/pci/devices/%s/iommu_group", szHostAddress);
            if (RT_FAILURE(rc))
                return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                           N_("Configuration error: Resolving the IOMMU group of the PCI device failed"));

            /* The group is a number, anything else isn't a group this can work with. */
            for (size_t off = 0; off < cchIommuGroup || off == 0; off++)
                if (!RT_C_IS_DIGIT(szIommuGroup[off]))
                    return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                               N_("The IOMMU group of the PCI device is not usable for PCI passthrough"));

            rc = RTPathJoin(szPath, sizeof(szPath), "/dev/vfio", szIommuGroup);
            AssertRCReturn(rc, rc);
        }
        else  if (RT_FAILURE(rc))
            return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                       N_("Configuration error: Querying \"VfioGroupPath\" failed"));

        pThis->VfioGroup.iFdVfioGroup = open(szPath, O_RDWR | O_CLOEXEC);
        if (pThis->VfioGroup.iFdVfioGroup == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Opening VFIO group path \"%s\" failed with %d"), szPath, errno);

        /* Check whether the group is viable. */
        struct vfio_group_status GroupStatus;
        GroupStatus.argsz = sizeof(vfio_group_status);
        GroupStatus.flags = 0;
        rcLnx = ioctl(pThis->VfioGroup.iFdVfioGroup, VFIO_GROUP_GET_STATUS, &GroupStatus);
        if (rcLnx == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Querying VFIO status failed"));

        if (!(GroupStatus.flags & VFIO_GROUP_FLAGS_VIABLE))
            return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                       N_("The VFIO group is not usable for PCI passthrough (all devices in the group bound to VFIO?)"));

        rcLnx = ioctl(pThis->VfioGroup.iFdVfioGroup, VFIO_GROUP_SET_CONTAINER, &pThis->VfioGroup.iFdVfioContainer);
        if (rcLnx == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Attaching VFIO group to container failed"));

        rcLnx = ioctl(pThis->VfioGroup.iFdVfioContainer, VFIO_SET_IOMMU, VFIO_TYPE1_IOMMU);
        if (rcLnx == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Enabling IOMMU for container failed"));

        /* The kernel has looked by now, at some time after the parameter was read
           above.  One which was off then and is on now, or of which that cannot be
           told now, may have been on when the kernel looked. */
        if (   RT_SUCCESS(rcRead)
            && !fUnsafeIrqs)
        {
            rc = pciVfioCheckUnsafeInterruptsAgain(pThis, g_szPciVfioUnsafeIrqsType1, true /*fStart*/,
                                                   false /*fNotFoundOk*/);
            if (RT_FAILURE(rc))
                return rc;
        }
    }
    else
    {
        /* Allocate a new I/O address space on the IOMMU. */
        struct iommu_ioas_alloc IoasAlloc;
        IoasAlloc.size  = sizeof(IoasAlloc);
        IoasAlloc.flags = 0;
        int rcLnx = ioctl(pThis->IommuFd.iFdIommu, IOMMU_IOAS_ALLOC, &IoasAlloc);
        if (rcLnx == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Allocating I/O address space for VFIO device failed with %d"), errno);

        pThis->IommuFd.idIommuHwpt = IoasAlloc.out_ioas_id;
        pThis->fIoasAllocated      = true;
    }

    return VINF_SUCCESS;
}


/**
 * Tells whether a device of the host is an ordinary function, going by what
 * sysfs has of it: its config space is there and it has no function it
 * belongs to, which a virtual function has (SR-IOV).  A virtual function has
 * no BAR registers of its own, its memory is where the function it belongs to
 * has it.
 *
 * @returns true if sysfs tells so, false if it tells of a virtual function
 *          or tells nothing.
 * @param   pszSysDev   The directory of the device in sysfs, empty if not known.
 */
static bool pciVfioIsOrdinaryFunction(const char *pszSysDev)
{
    if (!*pszSysDev)
        return false;

    char szFile[192];
    RTStrPrintf(szFile, sizeof(szFile), "%s/config", pszSysDev);
    int iFd = open(szFile, O_RDONLY | O_CLOEXEC);
    if (iFd == -1)
        return false;
    close(iFd);

    RTStrPrintf(szFile, sizeof(szFile), "%s/physfn/config", pszSysDev);
    iFd = open(szFile, O_RDONLY | O_CLOEXEC);
    if (iFd == -1)
        return errno == ENOENT;
    close(iFd);
    return false;
}


/**
 * Opens the device of a function the way it is configured and brings it
 * together with the I/O address space of the VM.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   pCfg        The configuration node of the function.
 * @param   piFd        Where to return the file descriptor of the device, -1 on failure.
 */
static int pciVfioFunOpen(PVFIOPCI pThis, PVFIOPCIFUN pFun, PCFGMNODE pCfg, int *piFd)
{
    PCPDMDEVHLPR3 const pHlp = pThis->pDevIns->pHlpR3;
    *piFd = -1;

    bool fHostAddress = false;
    char szPath[RTPATH_MAX];
    int rc = pHlp->pfnCFGMQueryString(pCfg, "VfioPath", &szPath[0], sizeof(szPath));
    if (rc == VERR_CFGM_VALUE_NOT_FOUND)
    {
        rc = pHlp->pfnCFGMQueryString(pCfg, "HostAddress", &szPath[0], sizeof(szPath));
        if (RT_FAILURE(rc))
            return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                   N_("Configuration error: Querying \"HostAddress\" failed, no access method configured"));
        if (!pciVfioIsHostAddressValid(szPath))
            return pciVfioSetError(pThis, VERR_INVALID_PARAMETER, RT_SRC_POS,
                                   N_("Configuration error: \"HostAddress\" is not a PCI address of the form 0000:00:00.0"));
        fHostAddress = true;
    }
    else if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS,
                               N_("Configuration error: Querying \"VfioPath\" failed"));

    /*
     * No device from a host which is set to hand out devices without interrupt
     * remapping, unless the configuration asks for it.  The module iommufd
     * looks whether a device has interrupt remapping in front of it each time
     * the device is opened and brought together with it, and goes by what its
     * parameter is then, so the parameter is looked at here each time, before
     * the device is opened: the device is not touched where it is refused
     * here.  It is looked at once more further down, when the kernel has
     * handed the device out.
     * With the module vfio_iommu_type1 the kernel has looked when the VM was
     * built, and so has pciVfioConfigureAccess().  The parameter of iommufd is
     * looked at all the same where sysfs has it: the container may be one
     * which iommufd serves, see there.  Where sysfs has the parameter of the
     * other module and not this one, it is the other one alone which was gone
     * by, and the log says so.
     */
    bool fUnsafeIrqsLookAgain = false;
    {
        bool fUnsafeIrqs = false;
        int const rcRead = pciVfioReadUnsafeInterrupts(g_szPciVfioUnsafeIrqsIommufd, &fUnsafeIrqs);
        if (   !pThis->fVfioType1
            || rcRead != VERR_FILE_NOT_FOUND)
        {
            rc = pciVfioCheckUnsafeInterrupts(pThis, g_szPciVfioUnsafeIrqsIommufd, rcRead, fUnsafeIrqs, false /*fStart*/);
            if (RT_FAILURE(rc))
                return rc;
            fUnsafeIrqsLookAgain = RT_SUCCESS(rcRead) && !fUnsafeIrqs;
        }
        else
            LogRel(("VFIO#%d: sysfs has no parameter allow_unsafe_interrupts of the kernel module iommufd, the one of "
                    "vfio_iommu_type1 is all that was gone by\n", pThis->iInstance));
    }

    /*
     * Where sysfs has the device, as far as that is plain from how the device is
     * configured: under its PCI address, or under the name of its device node.
     */
    static const char s_szVfioDevDir[] = "/dev/vfio/devices/";
    char szSysDev[sizeof(pFun->szSysDev)];
    szSysDev[0] = '\0';
    if (   fHostAddress
        || (   pThis->fVfioLegacy
            && pciVfioIsHostAddressValid(szPath)))
        RTStrPrintf(szSysDev, sizeof(szSysDev), "/sys/bus/pci/devices/%s", szPath);
    else if (   !pThis->fVfioLegacy
             && !strncmp(szPath, s_szVfioDevDir, sizeof(s_szVfioDevDir) - 1))
    {
        const char *pszName = &szPath[sizeof(s_szVfioDevDir) - 1];
        size_t      cchName = 0;
        while (RT_C_IS_ALNUM(pszName[cchName]))
            cchName++;
        if (cchName > 0 && cchName < 32 && !pszName[cchName])
            RTStrPrintf(szSysDev, sizeof(szSysDev), "/sys/class/vfio-dev/%s/device", pszName);
    }

    int iFd;
    if (pThis->fVfioLegacy)
    {
        iFd = ioctl(pThis->VfioGroup.iFdVfioGroup, VFIO_GROUP_GET_DEVICE_FD, &szPath[0]);
        if (iFd == -1)
            return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                   N_("Failed to get device for VFIO device \"%s\" -> %d"), szPath, errno);

        /* Not for processes started by this one. */
        int const fFdFlags = fcntl(iFd, F_GETFD);
        if (   fFdFlags == -1
            || fcntl(iFd, F_SETFD, fFdFlags | FD_CLOEXEC) == -1)
        {
            rc = pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                 N_("Failed to set up the file descriptor of VFIO device \"%s\" -> %d"), szPath, errno);
            close(iFd);
            return rc;
        }
    }
    else
    {
        if (fHostAddress)
        {
            /* Determine the VFIO device from sysfs. */
            char szSysfsPath[128];
            rc = RTPathJoin(szSysfsPath, sizeof(szSysfsPath), "/sys/bus/pci/devices", szPath);
            AssertRCReturn(rc, rc);
            rc = RTPathAppend(szSysfsPath, sizeof(szSysfsPath), "vfio-dev");
            AssertRCReturn(rc, rc);

            RTDIR hDir = NIL_RTDIR;
            rc = RTDirOpen(&hDir, szSysfsPath);
            if (RT_FAILURE(rc))
                return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                       N_("Configuration error: The PCI device %s is not bound to a VFIO driver"), szPath);
            for (;;)
            {
                RTDIRENTRY Entry; /* The default name size is more than enough for the format vfioN */
                rc = RTDirRead(hDir, &Entry, NULL /*pcbDirEntry*/);
                if (RT_FAILURE(rc))
                    break;

                if (RTDirEntryIsStdDotLink(&Entry))
                    continue;

                if (!strncmp(Entry.szName, RT_STR_TUPLE("vfio")))
                {
                    rc = RTPathJoin(szPath, sizeof(szPath), "/dev/vfio/devices", Entry.szName);
                    break;
                }
            }

            int rc2 = RTDirClose(hDir);
            AssertRC(rc2); RT_NOREF(rc2);

            if (RT_FAILURE(rc))
                return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                       N_("Configuration error: Resolving the VFIO device failed"));
        }

        iFd = open(szPath, O_RDWR | O_CLOEXEC);
        if (iFd == -1)
            return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                   N_("Opening VFIO device \"%s\" failed with %d"), szPath, errno);

        /* Bind the IOMMU to the device. */
        struct vfio_device_bind_iommufd VfioBind; RT_ZERO(VfioBind);
        VfioBind.argsz   = sizeof(VfioBind);
        VfioBind.flags   = 0;
        VfioBind.iommufd = pThis->IommuFd.iFdIommu;
        int rcLnx = ioctl(iFd, VFIO_DEVICE_BIND_IOMMUFD, &VfioBind);
        if (rcLnx == -1)
        {
            rc = pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                 N_("Binding IOMMU device to opened VFIO device failed with %d"), errno);
            close(iFd);
            return rc;
        }

        /* And bind it to the device. */
        struct vfio_device_attach_iommufd_pt VfioAttachIommu;
        VfioAttachIommu.argsz = sizeof(VfioAttachIommu);
        VfioAttachIommu.flags = 0;
        VfioAttachIommu.pt_id = pThis->IommuFd.idIommuHwpt;
        rcLnx = ioctl(iFd, VFIO_DEVICE_ATTACH_IOMMUFD_PT, &VfioAttachIommu);
        if (rcLnx == -1)
        {
            rc = pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                 N_("Attaching IO address space to opened VFIO device failed with %d"), errno);
            close(iFd);
            return rc;
        }
        pFun->fIoasAttached = true;
    }

    /*
     * The kernel has looked by now, at some time after the parameter was read
     * above.  One which was off then and is on now, or of which that cannot be
     * told now, may have been on when the kernel looked: the device goes back
     * then, unless the configuration says to take it.  It has been opened by
     * then and is closed again, and nothing else of it was used.  A file which
     * is not there any more is no reason where a missing one was none above.
     */
    if (fUnsafeIrqsLookAgain)
    {
        rc = pciVfioCheckUnsafeInterruptsAgain(pThis, g_szPciVfioUnsafeIrqsIommufd, false /*fStart*/,
                                               pThis->fVfioType1 /*fNotFoundOk*/);
        if (RT_FAILURE(rc))
        {
            pFun->fIoasAttached = false;
            close(iFd);
            return rc;
        }
    }

    RTStrCopy(pFun->szSysDev, sizeof(pFun->szSysDev), szSysDev);
    pFun->fOrdinaryFn = !pFun->fSkipHostAddressCheck && pciVfioIsOrdinaryFunction(szSysDev);

    *piFd = iFd;
    return VINF_SUCCESS;
}


/**
 * Hands back to the host what the memory keeping the place of the device memory
 * of a function has taken up.
 *
 * @param   pFun        The function, out of service.
 */
static void pciVfioFunPlaceholdersDrop(PCVFIOPCIFUN pFun)
{
    if (pFun->fDevMemLeft)
        return;
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pFun->aBars); iBar++)
        if (pFun->aBars[iBar].pvMmio)
            madvise((void *)pFun->aBars[iBar].pvMmio, pFun->aBars[iBar].cbRegion, MADV_DONTNEED);
}


/**
 * Does on an EMT what is left to do for a function which went out of service:
 * the guest loses its mappings of the BARs and finds nothing where the function
 * was from then on.
 *
 * This takes the PCI lock, which an EMT holds while it is in an access of the
 * guest to the config space.  Such an access can have got past the point where
 * a function which is out of service is told from one which is in service, and
 * be about to change the command register and with it the mappings of the BARs,
 * which is what this does as well.  It waits until the access is done and goes
 * by what the access left.
 *
 * @returns VBox status code.
 * @param   pDevIns     The device instance.
 * @param   iPciFun     The function.
 */
static DECLCALLBACK(int) pciVfioFunGoneOnEmt(PPDMDEVINS pDevIns, uintptr_t iPciFun)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    AssertReturn(iPciFun < RT_ELEMENTS(pThis->aPciFuns), VERR_INVALID_PARAMETER);

    /* Nothing to do without a guest, see VFIOPCI::fVmOff, and nothing to do it with: when
       the construction of a VM fails, what was asked for while it went on gets its turn
       after the devices were destroyed. */
    if (ASMAtomicReadBool(&pThis->fVmOff))
        return VINF_SUCCESS;

    PVFIOPCIFUN   pFun    = &pThis->aPciFuns[iPciFun];
    PPDMPCIDEV    pPciDev = pDevIns->apPciDevs[iPciFun];
    PCPDMPCIHLPR3 pPciHlp = (PCPDMPCIHLPR3)pPciDev->Int.s.pvPciBusPtrR3;
    AssertPtrReturn(pPciHlp, VERR_INTERNAL_ERROR_3);

    /*
     * One EMT at a time, and not while another one puts a device into the slot or
     * prepares the slot for saving or loading the state of the VM.
     */
    int rc = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRCReturn(rc, rc);

    /* Nothing to do if a device was put in again before this got its turn. */
    if (pFun->fGone)
    {
        /* Not while another EMT is in a config space access of the guest, see above. */
        int const rcLock = pPciHlp->pfnLock(pDevIns, VERR_IGNORED);
        AssertRC(rcLock);

        /* The PCI bus removes the mappings when the decoding gets disabled.  The guest doesn't get to enable it again. */
        uint16_t const fCmdActive = VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER;
        uint16_t const u16Cmd     = PDMPciDevGetCommand(pPciDev);
        if (u16Cmd & fCmdActive)
        {
            VBOXSTRICTRC rcStrict = PDMDevHlpPCIConfigWrite(pDevIns, pPciDev, VBOX_PCI_COMMAND, sizeof(uint16_t), u16Cmd & ~fCmdActive);
            Assert(rcStrict == VINF_SUCCESS); RT_NOREF(rcStrict);
        }

        /* From here on the guest finds nothing where the function was. */
        ASMAtomicWriteBool(&pFun->fGoneForGuest, true);

        if (RT_SUCCESS(rcLock))
            pPciHlp->pfnUnlock(pDevIns);

        /* Whatever the guest managed to write into the memory which took the place of the BARs is of no use to anybody. */
        pciVfioFunPlaceholdersDrop(pFun);
    }

    RTCritSectLeave(&pThis->CritSectSlot);
    return VINF_SUCCESS;
}


static void pciVfioFunLetGo(PVFIOPCI pThis, PVFIOPCIFUN pFun, bool fHold);


/**
 * Ends the interrupts of a device which is held on to, as closing its file does
 * for one which is let go of at once.  The eventfds of the function are not
 * signalled by the device any more after this.  The notifications of the host
 * about the device stay as they are: the host gets the device when it asks for
 * it, see pciVfioWatcherThread().
 *
 * This waits for an EMT which has the device reset or which is writing its
 * command register, as closing the device file does, and the latter can wait
 * for the kernel in turn while that resets the bus of the device.
 *
 * @param   pFun        The function, with the device file in iFdHeld.
 *
 * @thread  The watcher thread, owning nothing.
 */
static void pciVfioFunHeldIrqsOff(PCVFIOPCIFUN pFun)
{
    for (uint32_t uVfioIrq = 0; uVfioIrq < RT_ELEMENTS(pFun->acIrqVectors); uVfioIrq++)
        if (pFun->acIrqVectors[uVfioIrq])
        {
            struct vfio_irq_set IrqSet;
            IrqSet.argsz = sizeof(IrqSet);
            IrqSet.flags = VFIO_IRQ_SET_DATA_NONE | VFIO_IRQ_SET_ACTION_TRIGGER;
            IrqSet.index = uVfioIrq;
            IrqSet.start = 0;
            IrqSet.count = 0;
            int const rcLnx = ioctl(pFun->iFdHeld, VFIO_DEVICE_SET_IRQS, &IrqSet);
            RT_NOREF(rcLnx); /* The kernel refuses it for a kind of interrupt which is not set up, so this tells nothing. */
        }
}


/**
 * Puts ordinary memory into the place of the device memory of a function
 * which is mapped into this process and through that into the guest.  The
 * addresses stay valid for everybody who refers to them, and the device is
 * not kept in use by a mapping any more.
 *
 * @returns Whether a mapping of device memory is left because it could not be
 *          replaced.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 */
static bool pciVfioFunDevMemLetGo(PVFIOPCI pThis, PCVFIOPCIFUN pFun)
{
    bool fDevMemLeft = false;
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pFun->aBars); iBar++)
    {
        PCVFIOPCIBAR pBar = &pFun->aBars[iBar];
        if (pBar->pvMmio)
        {
            void *pv = mmap((void *)pBar->pvMmio, pBar->cbRegion, PROT_READ | PROT_WRITE,
                            MAP_FIXED | MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1 /*fd*/, 0 /*offset*/);
            if (pv == MAP_FAILED)
            {
                LogRel(("VFIO#%d.%u: Failed to replace the mapping of BAR%u (%d), the device stays in use by it\n",
                        pThis->iInstance, pFun->uPciFun, iBar, errno));
                fDevMemLeft = true;
            }
        }
    }
    return fDevMemLeft;
}


/**
 * Takes a function out of service and lets go of the device, because the host
 * wants it back or because it reported an error it can't recover from.
 *
 * This can be called on any thread and in any VM state.  When it returns
 * nothing of the device is reachable any more: accesses of the guest are
 * answered like those to a device which isn't there, and the BARs mapped into
 * the guest are backed by ordinary memory, at the place where the device
 * memory used to be mapped in this process so everybody referring to it stays
 * valid.  The file descriptor of the device is replaced by one which refuses
 * everything, which leaves its number valid for whoever is using it right now.
 *
 * A device which is just being put into the hot-plug capable slot gets there
 * first, and whoever is checking that nothing of a device is left in the VM
 * gets done with it, see pciVfioSlotIsEmptyForState().
 *
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   pszWhy      The reason, for the log.
 * @param   fHold       Whether the device is held on to for a moment instead of
 *                      being let go of at once, which is for an error the host
 *                      reported and for the watcher thread to ask for, see
 *                      pciVfioFunLetGo().
 */
static void pciVfioFunSetGone(PVFIOPCI pThis, PVFIOPCIFUN pFun, const char *pszWhy, bool fHold)
{
    /* Being out of service and the device being let go of are one thing for whoever
       holds the critical section of the slot. */
    int const rcLock = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRC(rcLock);
    bool const fWasGone = ASMAtomicXchgBool(&pFun->fGone, true);
    if (!fWasGone)
    {
        LogRel(("VFIO#%d.%u: The function is taken out of service: %s\n", pThis->iInstance, pFun->uPciFun, pszWhy));
        pciVfioFunLetGo(pThis, pFun, fHold);

        /* The watcher thread has less to watch.  It is not to go on looking at the
           notifications of a function which is out of service: what a device tells which
           is put into the slot later is for the thread to take when it knows of that
           device, see pciVfioSlotAttachWorker(). */
        if (pThis->iFdWatcherWakeup != -1)
        {
            uint64_t const uOne      = 1;
            ssize_t const  cbWritten = write(pThis->iFdWatcherWakeup, &uOne, sizeof(uOne));
            RT_NOREF(cbWritten);
        }

        /* The rest is for an EMT to do, unless the VM is powered off: no guest is left
           to reach anything then, and a request which is made while the VM is being
           destroyed is served by nobody.  This is asked for with the critical section
           held, so it is asked for before the VM is powered off or not at all, and a
           request from before that is served before a VM which was powered off is
           destroyed.  For a VM whose construction fails see pciVfioFunGoneOnEmt(). */
        if (!ASMAtomicReadBool(&pThis->fVmOff))
        {
            int rc = PDMDevHlpVMReqCallNoWait(pThis->pDevIns, VMCPUID_ANY, (PFNRT)pciVfioFunGoneOnEmt, 2,
                                              pThis->pDevIns, (uintptr_t)pFun->uPciFun);
            if (RT_FAILURE(rc))
                LogRel(("VFIO#%d.%u: Failed to schedule the removal of the guest mappings (%Rrc)\n",
                        pThis->iInstance, pFun->uPciFun, rc));
        }
    }
    if (RT_SUCCESS(rcLock))
        RTCritSectLeave(&pThis->CritSectSlot);
}


/**
 * Lets go of the device of a function: ordinary memory takes the place of the
 * device memory mapped into this process, and the stand-in takes the place of
 * the device file.  See pciVfioFunSetGone() for the why and how.
 *
 * With fHold the device file is not closed by that but kept under a number of
 * its own, which nobody but the watcher thread uses: the device is held on to.
 * When the device file is closed, the kernel of the host puts back what the
 * device had when it was opened, the addresses in its BAR registers above all.
 * (It puts the addresses back as well when the command register is written
 * through the device file, which is for a guest to do.)  That is of use only
 * after the reset by which the kernel answers an error it takes for fatal: as a
 * rule it resets the bus of the device right after it has told of the error, or
 * waits for a link to come back which the port has taken down, either of which
 * takes a tenth of a second as a rule, and puts nothing back itself.  A device
 * which is closed before that or while it goes on is left without its
 * addresses, see pciVfioFunCheckHostAddresses().  So the watcher thread closes
 * the device file later, see pciVfioWatcherHolds().  The kernel doesn't tell
 * which kind an error is of, so a device is held on to as well after one the
 * kernel resets nothing for.
 *
 * What closing the device file does at once is left to the watcher thread for a
 * device which is held on to, as the first thing it does about it and without
 * the critical section of the slot, see pciVfioFunHeldKeepQuiet(): the
 * interrupts of the device are ended, and the device is told to keep off the
 * bus.  That waits for as long as the kernel has the device to itself.  The
 * device is in the I/O address space until it is closed.  Meanwhile nothing of
 * it gets to the guest, as the thread which passes interrupts on doesn't for a
 * function which is out of service, and what the device writes to the memory
 * of the guest until it is told, it writes where the guest had it write as
 * long as it had the device.
 *
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function, out of service.
 * @param   fHold       Whether to hold on to the device.  The caller is the watcher
 *                      thread and owns the critical section of the slot then.
 */
static void pciVfioFunLetGo(PVFIOPCI pThis, PVFIOPCIFUN pFun, bool fHold)
{
    /* The device memory mapped into this process and through that into the guest. */
    bool fDevMemLeft = pciVfioFunDevMemLetGo(pThis, pFun);

    /* For holding on to the device its file gets a second number before it loses the first. */
    bool fHeld = false;
    if (   fHold
        && pThis->cMsErrorHold
        && pFun->iFdHeld != -1
        && !pFun->fHeld)
    {
        Assert(RTCritSectIsOwner(&pThis->CritSectSlot));
        if (dup3(pFun->iFdVfio, pFun->iFdHeld, O_CLOEXEC) != -1)
            fHeld = true;
        else
            LogRel(("VFIO#%d.%u: Failed to hold on to the device (%d), it is let go of at once\n",
                    pThis->iInstance, pFun->uPciFun, errno));
    }

    /* The device itself.  Unless it is held on to, this also takes it out of the I/O address space and ends its interrupts. */
    int      rcLnx;
    unsigned cTries = 0;
    do
        rcLnx = dup3(pFun->iFdInert, pFun->iFdVfio, O_CLOEXEC);
    while (   rcLnx == -1
           && (errno == EINTR || errno == EBUSY)
           && ++cTries < 100);
    if (rcLnx == -1)
    {
        LogRel(("VFIO#%d.%u: Failed to let go of the device (%d), it stays in use\n", pThis->iInstance, pFun->uPciFun, errno));
        fDevMemLeft = true;

        /* Nothing to hold on to then. */
        if (fHeld)
        {
            rcLnx = dup3(pFun->iFdInert, pFun->iFdHeld, O_CLOEXEC);
            RT_NOREF(rcLnx);
            fHeld = false;
        }
    }
    ASMAtomicWriteBool(&pFun->fDevMemLeft, fDevMemLeft);
    pFun->fIoasAttached = false;

    if (fHeld)
    {
        pFun->msHeldSince = 0;
        ASMAtomicWriteBool(&pFun->fHeld, true);
        LogRel(("VFIO#%d.%u: The device is held on to for a moment before it is let go of, for the host to reset it first\n",
                pThis->iInstance, pFun->uPciFun));
    }
}


/**
 * Checks whether nothing of the device is in service.
 *
 * @returns true if all functions are out of service, false if one is in service at least.
 * @param   pThis       The VFIO PCI device instance.
 */
static bool pciVfioIsOutOfService(PVFIOPCI pThis)
{
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (   pThis->aPciFuns[iPciFun].iFdVfio != -1
            && !pThis->aPciFuns[iPciFun].fGone)
            return false;
    return true;
}


/**
 * Checks whether nothing of the device is left in the VM, which is what saving
 * the state of the VM and loading one need: the memory which can be mapped into
 * the guest is read when the state is saved and written to when it is loaded,
 * and that must not be the memory of a device.
 *
 * A device which is held on to after an error, see pciVfioFunLetGo(), is not in
 * the way of that: none of its memory is mapped anywhere and the guest has no
 * way to it.  It is in the I/O address space still, and is told to keep off the
 * bus right after the error and every tenth of a second from then on, as a
 * request of an EMT which was on its way can switch it on again, also after
 * the kernel is done with a reset.  What it writes by itself in between goes
 * where the guest had it write: to the buffers of a driver which has lost its
 * device.
 *
 * @returns true if nothing of the device is left, false if something is.
 * @param   pThis       The VFIO PCI device instance.
 */
static bool pciVfioSlotIsEmptyForState(PVFIOPCI pThis)
{
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (   pThis->aPciFuns[iPciFun].iFdVfio != -1
            && (   !pThis->aPciFuns[iPciFun].fGone
                || pThis->aPciFuns[iPciFun].fDevMemLeft))
            return false;
    return true;
}


/**
 * Checks whether a function still answers, which it doesn't after it was unplugged.
 *
 * This asks for a register which the kernel of the host passes on to the device,
 * the revision and the class of the device.  The kernel answers for the IDs of
 * a device by itself, whatever has become of the device, so these don't tell.
 *
 * @returns true if the function answers, false if not.
 * @param   pFun        The function.
 */
static bool pciVfioFunAnswers(PCVFIOPCIFUN pFun)
{
    uint32_t u32ClassRev = UINT32_MAX;
    int rc = pciVfioCfgSpaceReadU32(pFun, VBOX_PCI_REVISION_ID, &u32ClassRev);
    return RT_SUCCESS(rc) && u32ClassRev != UINT32_MAX;
}


/**
 * Asks the guest to let go of the device in the hot-plug capable slot by pressing
 * the attention button of the slot, unless that was done a moment ago.
 *
 * The port drops a press while the device in the slot is one the guest was not
 * told of yet, which is a device put in after the caller found the link up.
 * Such a press does not count as one: whoever has a reason to ask the guest
 * about the device which is in the slot then does not wait for it.
 *
 * @param   pThis       The VFIO PCI device instance, in a hot-plug capable slot.
 */
static void pciVfioSlotAskGuest(PVFIOPCI pThis)
{
    /* The time of the last press is read before the clock: no press is later than
       the clock is then, and one which another thread takes down after this makes
       the exchange below fail. */
    uint64_t const msLast = ASMAtomicReadU64(&pThis->msAttnPressed);
    uint64_t const msNow  = RT_MAX(RTTimeMilliTS(), 1);
    if (   (   !msLast
            || msNow - msLast >= VFIO_PCI_ATTN_BUTTON_HOLDOFF_MS)
        && ASMAtomicCmpXchgU64(&pThis->msAttnPressed, msNow, msLast)
        && !devpciR3HotPlugSlotPressAttentionButton(pThis->pDevInsPort))
        ASMAtomicCmpXchgU64(&pThis->msAttnPressed, msLast, msNow);
}


/**
 * Takes all functions of the device out of service and the device out of the
 * hot-plug capable slot it is in, see pciVfioFunSetGone().  The guest is told that
 * the slot is empty.
 *
 * This is one thing for whoever puts a device into the slot: the slot is not
 * found empty before the guest was told so, and nobody is in the middle of a
 * config space access to the device when the next one is put in.
 *
 * @param   pThis       The VFIO PCI device instance, in a hot-plug capable slot.
 * @param   pszWhy      The reason, for the log.
 * @param   puSlotGen   VFIOPCI::uSlotGen of the device this is about.  Nothing is
 *                      done if another one was put into the slot meanwhile.  NULL
 *                      for whatever is in the slot.
 * @param   fHold       Whether the device is held on to for a moment instead of
 *                      being let go of at once, see pciVfioFunSetGone().
 */
static void pciVfioSlotEmpty(PVFIOPCI pThis, const char *pszWhy, uint32_t const *puSlotGen, bool fHold)
{
    int const rcLock = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRC(rcLock);
    if (   !puSlotGen
        || *puSlotGen == ASMAtomicReadU32(&pThis->uSlotGen))
    {
        for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
            if (pThis->aPciFuns[iPciFun].iFdVfio != -1)
                pciVfioFunSetGone(pThis, &pThis->aPciFuns[iPciFun], pszWhy, fHold);
        devpciR3HotPlugSlotSetPresence(pThis->pDevInsPort, false /*fPresent*/);
    }
    if (RT_SUCCESS(rcLock))
        RTCritSectLeave(&pThis->CritSectSlot);
}


/**
 * Checks whether a device which is held on to answers.  One which is being reset
 * or whose link is down doesn't, and what the kernel puts back into a device
 * when its file is closed is lost on such a device.
 *
 * This asks for a register which the kernel passes on to the device, the
 * revision and the class.  The kernel answers for the IDs of a device by itself,
 * whatever has become of the device, and for one bit of the command register.
 *
 * The kernel has whoever wants something of the config space of a device wait
 * while it has the device to itself, as it has while it resets the bus of the
 * device after an error.  So this can take as long as such a reset.  The kernel
 * doesn't do that while it waits for a link to come back which the port has
 * taken down by itself (downstream port containment); the device doesn't answer
 * then.
 *
 * @returns true if the device answers, false if not.
 * @param   pFun        The function, with the device file in iFdHeld.
 *
 * @thread  The watcher thread, owning nothing.
 */
static bool pciVfioFunHeldAnswers(PCVFIOPCIFUN pFun)
{
    uint32_t      u32ClassRev = UINT32_MAX;
    ssize_t const cb          = pread(pFun->iFdHeld, &u32ClassRev, sizeof(u32ClassRev), pFun->offPciCfg + VBOX_PCI_REVISION_ID);
    return cb == (ssize_t)sizeof(u32ClassRev)
        && u32ClassRev != UINT32_MAX;
}


/**
 * Keeps a device which is held on to quiet: its interrupts stay ended, and it
 * neither decodes its addresses nor acts as a bus master, so it does nothing to
 * the memory of the guest, which it still has in its I/O address space.  A
 * device the host has reset is like that already.
 *
 * This is done again and again while the device is held on to, see
 * pciVfioWatcherHolds().  What an EMT had on its way into the kernel when the
 * function went out of service is done to the device still, and can be done
 * after this was: the guest writing the command register, or switching an
 * interrupt on.  Closing the device file, which comes last, undoes it for a
 * device which is let go of at once.
 *
 * @returns true if the device answers, false if not, see pciVfioFunHeldAnswers().
 *          A device which doesn't answer is not told anything.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function, with the device file in iFdHeld.
 *
 * @thread  The watcher thread, owning nothing.
 */
static bool pciVfioFunHeldKeepQuiet(PVFIOPCI pThis, PCVFIOPCIFUN pFun)
{
    pciVfioFunHeldIrqsOff(pFun);

    if (!pciVfioFunHeldAnswers(pFun))
        return false;

    uint16_t const fCmdActive = VBOX_PCI_COMMAND_IO | VBOX_PCI_COMMAND_MEMORY | VBOX_PCI_COMMAND_MASTER;
    uint16_t       u16Cmd     = 0;
    ssize_t        cb         = pread(pFun->iFdHeld, &u16Cmd, sizeof(u16Cmd), pFun->offPciCfg + VBOX_PCI_COMMAND);
    if (cb != (ssize_t)sizeof(u16Cmd))
        LogRelMax(8, ("VFIO#%d.%u: The command register of the device which is held on to can't be read (%d)\n",
                      pThis->iInstance, pFun->uPciFun, errno));
    else if (u16Cmd & fCmdActive)
    {
        u16Cmd &= ~fCmdActive;
        cb = pwrite(pFun->iFdHeld, &u16Cmd, sizeof(u16Cmd), pFun->offPciCfg + VBOX_PCI_COMMAND);
        if (cb != (ssize_t)sizeof(u16Cmd))
            LogRelMax(8, ("VFIO#%d.%u: The command register of the device which is held on to can't be written (%d)\n",
                          pThis->iInstance, pFun->uPciFun, errno));
    }
    return true;
}


/**
 * Lets go of a device which was held on to: the stand-in takes the place of the
 * device file, which closes the device file.  The kernel of the host puts back
 * what the device had when it was opened, and resets the function if it can,
 * so this takes as long as that.
 *
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function, with the device file in iFdHeld.
 * @param   pszWhy      The reason, for the log.
 *
 * @thread  The watcher thread, owning nothing.
 */
static void pciVfioFunHoldEnd(PVFIOPCI pThis, PVFIOPCIFUN pFun, const char *pszWhy)
{
    uint64_t const cMsHeld = pFun->msHeldSince ? RTTimeMilliTS() - pFun->msHeldSince : 0;
    int            rcLnx;
    unsigned       cTries = 0;
    do
        rcLnx = dup3(pFun->iFdInert, pFun->iFdHeld, O_CLOEXEC);
    while (   rcLnx == -1
           && (errno == EINTR || errno == EBUSY)
           && ++cTries < 100);
    if (rcLnx == -1)
    {
        LogRel(("VFIO#%d.%u: Failed to let go of the device which was held on to (%d), it stays in use\n",
                pThis->iInstance, pFun->uPciFun, errno));
        ASMAtomicWriteBool(&pFun->fDevMemLeft, true);
    }
    else
        LogRel(("VFIO#%d.%u: The device which was held on to is let go of %RU64 ms after it was told to keep quiet: %s\n",
                pThis->iInstance, pFun->uPciFun, cMsHeld, pszWhy));

    /* Whoever puts a device into the slot finds this one closed when it is not held on to any more. */
    int const rcLock = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRC(rcLock);
    ASMAtomicWriteBool(&pFun->fHeld, false);
    if (RT_SUCCESS(rcLock))
        RTCritSectLeave(&pThis->CritSectSlot);
}


/**
 * Lets go of all which is held on to, see pciVfioFunHoldEnd().
 *
 * @param   pThis       The VFIO PCI device instance.
 * @param   pszWhy      The reason, for the log.
 *
 * @thread  The watcher thread, owning nothing.
 */
static void pciVfioHoldEndAll(PVFIOPCI pThis, const char *pszWhy)
{
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (ASMAtomicReadBool(&pThis->aPciFuns[iPciFun].fHeld))
            pciVfioFunHoldEnd(pThis, &pThis->aPciFuns[iPciFun], pszWhy);
}


/**
 * Does what there is to do about the devices which are held on to after an
 * error the host reported of them, see pciVfioFunLetGo(): each is kept quiet,
 * and is let go of when its time is up and it answers, or when it has not
 * answered for too long.
 *
 * @returns How long it is until there is something to do again, in
 *          milliseconds, -1 if nothing is held on to.
 * @param   pThis       The VFIO PCI device instance.
 * @param   fStopping   Whether the watcher thread is about to end.  A device is
 *                      let go of when its time is up then, whether it answers
 *                      or not.
 *
 * @thread  The watcher thread, owning nothing.
 */
static int pciVfioWatcherHolds(PVFIOPCI pThis, bool fStopping)
{
    int cMsWait = -1;
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        PVFIOPCIFUN pFun = &pThis->aPciFuns[iPciFun];
        if (!ASMAtomicReadBool(&pFun->fHeld))
            continue;

        /* The time counts from when the device was told to keep quiet for the first time:
           that has waited for the kernel if it was resetting the bus of the device at that
           moment. */
        bool const fAnswers = pciVfioFunHeldKeepQuiet(pThis, pFun);
        if (!pFun->msHeldSince)
            pFun->msHeldSince = RT_MAX(RTTimeMilliTS(), 1);

        uint64_t const cMsHeld = RTTimeMilliTS() - pFun->msHeldSince;
        uint32_t       cMsLeft;
        if (cMsHeld < pThis->cMsErrorHold)
            cMsLeft = RT_MIN(pThis->cMsErrorHold - (uint32_t)cMsHeld, VFIO_PCI_ERROR_HOLD_ASK_MS);
        else if (fAnswers)
        {
            pciVfioFunHoldEnd(pThis, pFun, "its time is up");
            continue;
        }
        else if (   fStopping
                 || cMsHeld >= pThis->cMsErrorHoldMax)
        {
            pciVfioFunHoldEnd(pThis, pFun, "it doesn't answer, what the host puts back into it may be lost on it");
            continue;
        }
        else
            cMsLeft = VFIO_PCI_ERROR_HOLD_ASK_MS;
        if (   cMsWait < 0
            || (uint32_t)cMsWait > cMsLeft)
            cMsWait = (int)cMsLeft;
    }
    return cMsWait;
}


/**
 * The thread watching out for the host wanting a function back or reporting an
 * error on it.
 *
 * This is not a PDM thread as it has to do its job whatever state the VM is in:
 * the host waits for the device to be let go of.
 *
 * @returns VBox status code.
 * @param   hThreadSelf The thread handle.
 * @param   pvUser      The VFIO PCI device instance.
 */
static DECLCALLBACK(int) pciVfioWatcherThread(RTTHREAD hThreadSelf, void *pvUser)
{
    PVFIOPCI pThis = (PVFIOPCI)pvUser;
    RT_NOREF(hThreadSelf);

    /* When the time the guest got for letting go of the device is up, 0 if it wasn't asked,
       and which device that is about. */
    uint64_t msLetGoDeadline = 0;
    uint32_t uSlotGenLetGo   = 0;
    /* How long it is until there is something to do about a device which is held on to, -1 if none is. */
    int      cMsHoldWait     = -1;

    /*
     * Not before the constructor is done with the instance: whether the device is in
     * the slot of a port is the last thing it finds out, and what is done about a
     * notification depends on that.  A notification which comes meanwhile waits in
     * its eventfd.
     */
    while (   !ASMAtomicReadBool(&pThis->fWatcherGo)
           && !ASMAtomicReadBool(&pThis->fWatcherStop))
    {
        struct pollfd Fd;
        Fd.fd      = pThis->iFdWatcherWakeup;
        Fd.events  = POLLIN;
        Fd.revents = 0;
        int const rcLnx = poll(&Fd, 1, -1);
        if (   rcLnx == -1
            && errno != EINTR)
            RTThreadSleep(10); /* Nothing to wait with, so the flags are looked at now and then. */
        if (   rcLnx > 0
            && (Fd.revents & POLLIN))
        {
            uint64_t      u64Ign = 0;
            ssize_t const cbRead = read(Fd.fd, &u64Ign, sizeof(u64Ign));
            RT_NOREF(cbRead);
        }
    }

    while (!ASMAtomicReadBool(&pThis->fWatcherStop))
    {
        /* The wakeup eventfd and what there is to watch of the functions which are still in service.
           Of one whose device is held on to it is the host wanting the device back. */
        struct pollfd aFds[1 + RT_ELEMENTS(pThis->aPciFuns) * 2];
        uint8_t       aiPciFuns[RT_ELEMENTS(aFds)];
        bool          afRequest[RT_ELEMENTS(aFds)];
        nfds_t        cFds = 0;
        aFds[cFds].fd      = pThis->iFdWatcherWakeup;
        aFds[cFds].events  = POLLIN;
        aFds[cFds].revents = 0;
        aiPciFuns[cFds]    = 0;
        afRequest[cFds]    = false;
        cFds++;
        for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        {
            PCVFIOPCIFUN pFun  = &pThis->aPciFuns[iPciFun];
            bool const   fHeld = pFun->fHeld;
            if (   pFun->fGone
                && !fHeld)
                continue;
            if (pFun->iFdEvtReq != -1)
            {
                aFds[cFds].fd      = pFun->iFdEvtReq;
                aFds[cFds].events  = POLLIN;
                aFds[cFds].revents = 0;
                aiPciFuns[cFds]    = iPciFun;
                afRequest[cFds]    = true;
                cFds++;
            }
            if (   pFun->iFdEvtErr != -1
                && !fHeld)
            {
                aFds[cFds].fd      = pFun->iFdEvtErr;
                aFds[cFds].events  = POLLIN;
                aFds[cFds].revents = 0;
                aiPciFuns[cFds]    = iPciFun;
                afRequest[cFds]    = false;
                cFds++;
            }
        }

        /* While the guest is given time, the link to the slot is looked at now and then. */
        int cMsPoll = msLetGoDeadline ? 50 : -1;
        if (   cMsHoldWait >= 0
            && (   cMsPoll < 0
                || cMsPoll > cMsHoldWait))
            cMsPoll = cMsHoldWait;
        int rcLnx = poll(&aFds[0], cFds, cMsPoll);
        if (rcLnx == -1)
        {
            if (errno == EINTR)
                continue;
            LogRel(("VFIO#%d: Watching for the host wanting the device back failed with %d\n", pThis->iInstance, errno));
            break;
        }

        /* Woken up: there is something new to watch or it is time to stop. */
        if (aFds[0].revents & POLLIN)
        {
            uint64_t      u64Ign = 0;
            ssize_t const cbRead = read(aFds[0].fd, &u64Ign, sizeof(u64Ign));
            RT_NOREF(cbRead);
        }

        for (nfds_t i = 1; i < cFds; i++)
            if (aFds[i].revents & POLLIN)
            {
                /* Taking the notification and noting down which device it is about are one
                   thing for whoever puts a device into the slot.  That is done with the
                   critical section of the slot held, from before what the device before has
                   left in the eventfds is taken out of them until the device is in service,
                   see pciVfioSlotAttachWorker().  So what is taken here before that is about
                   the device before and goes with its number, and what is taken after it is
                   about the device in the slot and goes with that number.  What is decided
                   here is done if that device is still the one in the slot when this thread
                   gets to it, see pciVfioSlotEmpty().  This is not done for a function whose
                   device is held on to: no device is put into the slot while one is, and the
                   host is not kept waiting for the critical section then. */
                PVFIOPCIFUN const pFun     = &pThis->aPciFuns[aiPciFuns[i]];
                bool const        fHeldNow = ASMAtomicReadBool(&pFun->fHeld);
                int               rcLock   = VERR_IGNORED;
                if (!fHeldNow)
                {
                    rcLock = RTCritSectEnter(&pThis->CritSectSlot);
                    AssertRC(rcLock);
                }
                uint64_t          u64Ign   = 0;
                ssize_t const     cbRead   = read(aFds[i].fd, &u64Ign, sizeof(u64Ign));
                uint32_t const    uSlotGen = ASMAtomicReadU32(&pThis->uSlotGen);
                if (RT_SUCCESS(rcLock))
                    RTCritSectLeave(&pThis->CritSectSlot);
                if (cbRead != (ssize_t)sizeof(u64Ign))
                    continue;
                if (ASMAtomicReadBool(&pFun->fHeld))
                {
                    /* The device is held on to after an error, and the host gets it, all of it, without
                       its time being up when it wants it back.  It asks when the driver is taken from
                       the device, which it doesn't get to while the bus of the device is being reset. */
                    if (afRequest[i])
                        pciVfioHoldEndAll(pThis, "the host wants the device back");
                }
                else if (!pThis->pDevInsPort)
                    /* Nobody to ask and nobody to tell. */
                    pciVfioFunSetGone(pThis, pFun,
                                      afRequest[i] ? "the host wants the device back" : "the host reported an error of the device",
                                      !afRequest[i] /*fHold*/);
                else if (!afRequest[i])
                    pciVfioSlotEmpty(pThis, "the host reported an error of the device", &uSlotGen, true /*fHold*/);
                else if (   !pciVfioFunAnswers(pFun)
                         || !devpciR3HotPlugSlotIsLinkUp(pThis->pDevInsPort)
                         || ASMAtomicReadBool(&pThis->fVmOff))
                    /* Unplugged, nothing the guest would have to let go of, or no guest any more. */
                    pciVfioSlotEmpty(pThis, "the host wants the device back", &uSlotGen, false /*fHold*/);
                else
                {
                    /* The guest gets asked, and time to answer.  The host asks again and again meanwhile. */
                    pciVfioSlotAskGuest(pThis);
                    if (!msLetGoDeadline)
                    {
                        msLetGoDeadline = RT_MAX(RTTimeMilliTS() + pThis->cMsGuestRelease, 1);
                        uSlotGenLetGo   = uSlotGen;
                    }
                }
            }

        /* The guest has let go of the device when the link to the slot is down, and nobody is
           waited for once the VM is powered off.  The device the guest was asked about may be
           gone by now and another one may be in the slot, which is not what the host wants back. */
        if (   msLetGoDeadline
            && (   !devpciR3HotPlugSlotIsLinkUp(pThis->pDevInsPort)
                || ASMAtomicReadBool(&pThis->fVmOff)
                || RTTimeMilliTS() >= msLetGoDeadline))
        {
            pciVfioSlotEmpty(pThis, "the host wants the device back", &uSlotGenLetGo, false /*fHold*/);
            msLetGoDeadline = 0;
        }

        /* The devices which are held on to after an error. */
        cMsHoldWait = pciVfioWatcherHolds(pThis, false /*fStopping*/);
    }

    /* A device which is still held on to is let go of when its time is up, so the host has
       the time for its reset also when the VM is powered off right after the error.  An
       error which comes from here on finds nobody: the destructor closes that device. */
    for (;;)
    {
        cMsHoldWait = pciVfioWatcherHolds(pThis, true /*fStopping*/);
        if (cMsHoldWait < 0)
            break;

        /* The host gets a device it wants back meanwhile. */
        struct pollfd aFdsReq[RT_ELEMENTS(pThis->aPciFuns)];
        nfds_t        cFdsReq = 0;
        for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
            if (   ASMAtomicReadBool(&pThis->aPciFuns[iPciFun].fHeld)
                && pThis->aPciFuns[iPciFun].iFdEvtReq != -1)
            {
                aFdsReq[cFdsReq].fd      = pThis->aPciFuns[iPciFun].iFdEvtReq;
                aFdsReq[cFdsReq].events  = POLLIN;
                aFdsReq[cFdsReq].revents = 0;
                cFdsReq++;
            }
        if (poll(&aFdsReq[0], cFdsReq, RT_MIN(cMsHoldWait, 50)) > 0)
            pciVfioHoldEndAll(pThis, "the host wants the device back");
    }

    return VINF_SUCCESS;
}


/**
 * Sets up an eventfd for one of the notifications of the host about a function:
 * the request to give the device back or an error of the device.
 *
 * These are optional, the function is used without if the host doesn't offer one.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   uIrqIndex   VFIO_PCI_REQ_IRQ_INDEX or VFIO_PCI_ERR_IRQ_INDEX.
 * @param   piFdEvt     The eventfd, -1 if there is none yet.  One which is there is used
 *                      again, as the watcher thread may be looking at it.  Stays -1 if
 *                      the host doesn't offer the notification.
 */
static int pciVfioNotifierSetup(PVFIOPCI pThis, PCVFIOPCIFUN pFun, uint32_t uIrqIndex, int *piFdEvt)
{
    struct vfio_irq_info IrqInfo;
    RT_ZERO(IrqInfo);
    IrqInfo.argsz = sizeof(IrqInfo);
    IrqInfo.index = uIrqIndex;
    int rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_GET_IRQ_INFO, &IrqInfo);
    if (   rcLnx == -1
        || IrqInfo.count < 1
        || !(IrqInfo.flags & VFIO_IRQ_INFO_EVENTFD))
    {
        LogRel(("VFIO#%d.%u: The host doesn't offer notification %u for the function\n",
                pThis->iInstance, pFun->uPciFun, uIrqIndex));
        return VINF_SUCCESS;
    }

    int iFdEvt = *piFdEvt;
    int rc     = VINF_SUCCESS;
    if (iFdEvt == -1)
    {
        rc = pciVfioLnxEventfd2(0 /*uValInit*/, LNX_EFD_CLOEXEC | LNX_EFD_NONBLOCK, &iFdEvt);
        if (RT_FAILURE(rc))
            return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                   N_("Failed to create the event file descriptor for notification %u"), uIrqIndex);
    }
    else
    {
        /* Whatever the device which was there before has left in it. */
        uint64_t      u64Ign = 0;
        ssize_t const cbRead = read(iFdEvt, &u64Ign, sizeof(u64Ign));
        RT_NOREF(cbRead);
    }

    struct
    {
        struct vfio_irq_set IrqSet;
        int32_t             iFdEvt;
    } Req;
    AssertCompile(sizeof(Req) == sizeof(struct vfio_irq_set) + sizeof(int32_t));
    Req.IrqSet.argsz = sizeof(Req);
    Req.IrqSet.flags = VFIO_IRQ_SET_DATA_EVENTFD | VFIO_IRQ_SET_ACTION_TRIGGER;
    Req.IrqSet.index = uIrqIndex;
    Req.IrqSet.start = 0;
    Req.IrqSet.count = 1;
    Req.iFdEvt       = iFdEvt;
    rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_SET_IRQS, &Req);
    if (rcLnx == -1)
    {
        rc = RTErrConvertFromErrno(errno);
        if (*piFdEvt == -1)
            close(iFdEvt);
        return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                   N_("Failed to set up notification %u of the VFIO device (%Rrc)"), uIrqIndex, rc);
    }

    *piFdEvt = iFdEvt;
    return VINF_SUCCESS;
}


/**
 * Resets all functions of the device by resetting the bus they are on.
 *
 * The host kernel only does this if everything affected by it is ours.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 */
static int pciVfioBusReset(PVFIOPCI pThis)
{
    /* Any function will do for asking. */
    PCVFIOPCIFUN pFun = NULL;
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns) && !pFun; iPciFun++)
        if (   pThis->aPciFuns[iPciFun].iFdVfio != -1
            && !pThis->aPciFuns[iPciFun].fGone)
            pFun = &pThis->aPciFuns[iPciFun];
    if (!pFun) /* All of them went out of service meanwhile. */
        return VERR_INVALID_STATE;

    struct
    {
        struct vfio_pci_hot_reset   Hdr;
        int32_t                     iFdGroup;
    } Req;
    AssertCompile(sizeof(Req) == sizeof(struct vfio_pci_hot_reset) + sizeof(int32_t));
    RT_ZERO(Req);
    if (pThis->fVfioLegacy)
    {
        /* The group is the proof of owning what is affected. */
        Req.Hdr.argsz = sizeof(Req);
        Req.Hdr.count = 1;
        Req.iFdGroup  = pThis->VfioGroup.iFdVfioGroup;
    }
    else
    {
        /* The kernel goes by the IOMMUFD context the functions are bound to. */
        Req.Hdr.argsz = sizeof(Req.Hdr);
        Req.Hdr.count = 0;
    }

    int rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_PCI_HOT_RESET, &Req);
    if (rcLnx == -1)
        return RTErrConvertFromErrno(errno);
    return VINF_SUCCESS;
}


/**
 * @interface_method_impl{PDMDEVREG,pfnReset}
 */
static DECLCALLBACK(void) pciVfioReset(PPDMDEVINS pDevIns)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);

    /*
     * Make the functions keep quiet first: no bus mastering, no decoding and no
     * interrupts.  This is what they are left with should the reset not work.
     */
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        PVFIOPCIFUN pFun = &pThis->aPciFuns[iPciFun];
        if (   pFun->iFdVfio == -1
            || pFun->fGone)
            continue;
        PPDMPCIDEV pPciDev = pDevIns->apPciDevs[iPciFun];

        /*
         * The device comes out of the reset with MSI and MSI-X disabled and all MSI-X
         * vectors masked, this is the state the guest gets to see.
         */
        if (pFun->offMsixCtrl)
        {
            PDMPciDevSetWord(pPciDev, pFun->offMsixCtrl,
                               PDMPciDevGetWord(pPciDev, pFun->offMsixCtrl)
                             & ~(VBOX_PCI_MSIX_FLAGS_ENABLE | VBOX_PCI_MSIX_FLAGS_FUNCMASK));
            for (uint32_t i = 0; i < pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX]; i++)
                pFun->paMsixTbl[i].u32VecCtrl = RT_BIT_32(0);
            RT_BZERO((void *)pFun->pbmMsixPba, pFun->cbMsixPba);
        }
        if (pFun->offMsiCtrl)
        {
            PDMPciDevSetWord(pPciDev, pFun->offMsiCtrl,
                               PDMPciDevGetWord(pPciDev, pFun->offMsiCtrl)
                             & ~(VBOX_PCI_MSI_FLAGS_ENABLE | VBOX_PCI_MSI_FLAGS_QSIZE));
            if (pFun->fMsiMaskable)
            {
                PDMPciDevSetDWord(pPciDev, pciVfioMsiGetDataOff(pFun) + 4, 0); /* Mask */
                PDMPciDevSetDWord(pPciDev, pciVfioMsiGetDataOff(pFun) + 8, 0); /* Pending */
            }
        }

        /* The command register: the guest loses its mappings of the BARs, then the device stops decoding. */
        pciVfioCfgEmulatedRegWrite(pThis, pFun, pPciDev, VBOX_PCI_COMMAND, 0);

        /* No interrupts while the device is being reset. */
        pciVfioIrqReconfigure(pThis, pFun, UINT8_MAX /*uVfioIrq*/, 0 /*cVectors*/);
    }

    /*
     * Reset the functions.  Where a function can't be reset on its own, which is
     * common for devices with several functions, the bus they are on gets reset.
     *
     * The host refuses a reset while it is busy with the device itself, which it is
     * for as long as it waits for the device to be given back.  A reset of the bus
     * is refused then as well, so it is not asked for.  What was not reset of the
     * device keeps its state then, apart from being disabled, as it does when no
     * reset is to be had at all.
     */
    bool fBusReset = false;
    bool fHostBusy = false;
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        PVFIOPCIFUN pFun = &pThis->aPciFuns[iPciFun];
        if (   pFun->iFdVfio != -1
            && !pFun->fGone
            && ioctl(pFun->iFdVfio, VFIO_DEVICE_RESET, NULL) == -1)
        {
            int const iErrno = errno;
            if (pFun->fGone)
            { /* It went out of service meanwhile and this was its stand-in refusing. */ }
            else if (iErrno == EAGAIN)
                fHostBusy = true;
            else
            {
                LogRelMax(16, ("VFIO#%d.%u: The function can't be reset on its own (%d)\n", pThis->iInstance, pFun->uPciFun, iErrno));
                fBusReset = true;
            }
        }
    }
    if (   fBusReset
        && !fHostBusy)
    {
        int rc = pciVfioBusReset(pThis);
        if (rc == VERR_TRY_AGAIN)
            fHostBusy = true;
        else if (   RT_FAILURE(rc)
                 && !pciVfioIsOutOfService(pThis))
            LogRelMax(16, ("VFIO#%d: The device could not be reset (%Rrc).  It keeps its state apart from being disabled "
                           "until the guest sets it up again\n", pThis->iInstance, rc));
    }
    if (fHostBusy)
        LogRelMax(16, ("VFIO#%d: The host is busy with the device and refuses a reset.  What was not reset of it keeps "
                       "its state apart from being disabled\n", pThis->iInstance));

    /*
     * Whatever the reset has done to the command register of a function, the guest
     * sees a cleared one and that is what the device is to have.  Interrupts start
     * out as INTx.
     */
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        PVFIOPCIFUN pFun = &pThis->aPciFuns[iPciFun];
        if (   pFun->iFdVfio == -1
            || pFun->fGone)
            continue;
        PPDMPCIDEV pPciDev = pDevIns->apPciDevs[iPciFun];

        int rc = pciVfioCfgSpaceWriteU16(pFun, VBOX_PCI_COMMAND, 0);
        if (   RT_FAILURE(rc)
            && !pFun->fGone)
            LogRelMax(16, ("VFIO#%d.%u: Failed to clear the command register of the device after the reset (%Rrc)\n",
                           pThis->iInstance, pFun->uPciFun, rc));

        pciVfioIrqUpdate(pThis, pFun, PDMPciDevGetCommand(pPciDev),
                         pciVfioGetMsiCtrl(pFun, pPciDev), pciVfioGetMsixCtrl(pFun, pPciDev));
    }
}


/**
 * @callback_method_impl{FNDEVPCIHPSLOTLINK,
 *      The link between the root port and the hot-plug capable slot the device is
 *      in changed its state.}
 */
static DECLCALLBACK(void) pciVfioSlotLinkChanged(PPDMDEVINS pDevIns, bool fLinkUp)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);

    if (!fLinkUp)
    {
        /*
         * The guest switched the slot off or disabled the link, or the device was
         * taken out of the slot.  The guest doesn't get at the device until the link
         * is up again, and it expects a device which was reset then.  So what is in
         * service of the device, which is nothing if it was taken out, is disabled
         * and reset now.
         */
        pciVfioReset(pDevIns);
        ASMAtomicWriteU64(&pThis->msAttnPressed, 0);
    }
    LogRelMax(256, ("VFIO#%d: The link to the device is %s\n", pThis->iInstance, fLinkUp ? "up" : "down"));
}


/**
 * @interface_method_impl{PDMIPCIPASSTHROUGHPORT,pfnDetach}
 */
static DECLCALLBACK(int) pciVfioPortDetach(PPDMIPCIPASSTHROUGHPORT pInterface, RTMSINTERVAL cMsWait, bool fForce)
{
    PVFIOPCI pThis = RT_FROM_MEMBER(pInterface, VFIOPCI, IPassthroughPort);
    if (!pThis->pDevInsPort)
        return VERR_NOT_SUPPORTED;

    /* The guest is asked and given time, unless there is none any more. */
    uint64_t const msStart = RTTimeMilliTS();
    while (   devpciR3HotPlugSlotIsLinkUp(pThis->pDevInsPort)
           && !pciVfioIsOutOfService(pThis)
           && !ASMAtomicReadBool(&pThis->fVmOff))
    {
        pciVfioSlotAskGuest(pThis);
        if (RTTimeMilliTS() - msStart >= cMsWait)
        {
            if (!fForce)
                return VERR_TIMEOUT;
            break;
        }
        RTThreadSleep(10);
    }

    pciVfioSlotEmpty(pThis, "it was detached", NULL /*puSlotGen*/, false /*fHold*/);
    return VINF_SUCCESS;
}


/**
 * Checks that the host has the memory of the device behind a function set up.
 *
 * A BAR register read through VFIO before anything was written to it has the
 * address the device itself has there, above the bits which tell the kind of
 * the register.  A device none of whose BAR registers has an address has lost
 * them: a reset of its bus clears them, and they stay cleared where nothing
 * puts back what the device had.  The kernel puts it back for a device somebody
 * has opened when the device is closed, and for one it has put to sleep when
 * that wakes up.  It does not for a device which is awake with nobody having
 * it, which is what a device is for a moment after it was let go of, and what
 * the kernel keeps it as while it deals with an error.  The reset the kernel
 * does about an error it takes for fatal finds a device like that when the
 * device is let go of before the reset.  This code holds on to a device for
 * that reason, see pciVfioFunLetGo(); a process which ends at that moment lets
 * go of it all the same.  The kernel hands out the regions of a device without
 * its addresses nevertheless and switches the decoding of its memory on, and
 * what a guest finds in the regions then is not the device.
 *
 * This is told of a device only where it can not be taken for something else.
 * On a host where no memory of a device is at the address zero, which is so
 * on x86.  Of a device the host tells to be an ordinary function, see
 * pciVfioIsOrdinaryFunction(): a virtual function (SR-IOV) has no addresses in
 * its BAR registers at any time.  Everywhere else nothing is checked.
 *
 * What is left: a device which never has addresses in its BAR registers and
 * is no virtual function would be refused.  One with the Enhanced Allocation
 * capability is like that, which has its addresses there and which the kernel
 * doesn't show to who has the device opened, and so is one all of whose BARs
 * the kernel has at fixed places.  No such device is known to be passed
 * through on an x86 host.  For one, the SkipHostAddressCheck setting of the
 * function switches this check off.
 *
 * @returns VBox status code, VERR_IO_NOT_READY if the device has no addresses.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function, with the device file in place, its config
 *                      space located and its BARs known.
 */
static int pciVfioFunCheckHostAddresses(PVFIOPCI pThis, PVFIOPCIFUN pFun)
{
#if defined(RT_ARCH_AMD64) || defined(RT_ARCH_X86)
    if (!pFun->fOrdinaryFn)
        return VINF_SUCCESS;

    uint32_t cBars = 0;
    for (uint32_t iBar = 0; iBar <= VFIO_PCI_BAR5_REGION_INDEX; iBar++)
    {
        if (!pFun->aBars[iBar].bType)
            continue;

        /* What is not read counts as an address: nothing is refused for that. */
        uint32_t u32PciBar = UINT32_MAX;
        int rc = pciVfioCfgSpaceReadU32(pFun, VBOX_PCI_BASE_ADDRESS_0 + iBar * sizeof(uint32_t), &u32PciBar);
        if (RT_FAILURE(rc))
            return pciVfioSetError(pThis, rc, RT_SRC_POS, N_("Failed to read BAR%u of the device with %Rrc"), iBar, rc);
        if (u32PciBar & RT_BIT_32(0))
        {
            /* I/O ports. */
            if (u32PciBar & ~UINT32_C(0x3))
                return VINF_SUCCESS;
        }
        else
        {
            if (u32PciBar & ~UINT32_C(0xf))
                return VINF_SUCCESS;
            /* An address of 4 GiB and more has the next register for its upper half. */
            if (   (u32PciBar & (RT_BIT_32(2) | RT_BIT_32(1))) == PCI_ADDRESS_SPACE_BAR64
                && iBar < VFIO_PCI_BAR5_REGION_INDEX)
            {
                uint32_t u32PciBarHigh = UINT32_MAX;
                rc = pciVfioCfgSpaceReadU32(pFun, VBOX_PCI_BASE_ADDRESS_0 + (iBar + 1) * sizeof(uint32_t), &u32PciBarHigh);
                if (RT_FAILURE(rc))
                    return pciVfioSetError(pThis, rc, RT_SRC_POS, N_("Failed to read BAR%u of the device with %Rrc"),
                                           iBar + 1, rc);
                if (u32PciBarHigh)
                    return VINF_SUCCESS;
            }
        }
        cBars++;
    }
    if (!cBars)
        return VINF_SUCCESS;

    return pciVfioSetError(pThis, VERR_IO_NOT_READY, RT_SRC_POS,
                           N_("Function %u of the PCI device has lost its addresses on the host: none of its BAR registers "
                              "has one. A reset of its bus leaves a device like that when nothing sets the device up again "
                              "afterwards. To have the host set it up again, remove the device there and have the bus "
                              "scanned again: as root, write 1 to %s/remove, the same for the other functions of the "
                              "device, and then 1 to /sys/bus/pci/rescan. After that the device has to be bound to vfio-pci "
                              "again"),
                           pFun->uPciFun, pFun->szSysDev);
#else
    RT_NOREF(pThis, pFun);
    return VINF_SUCCESS;
#endif
}


/**
 * Checks that the device behind a function is like the one the VM was built
 * for, and takes note of where its regions are in the device file.
 *
 * @returns VBox status code, VERR_MISMATCH if the device is another kind of device.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function, with the device file in place.
 */
static int pciVfioFunCheckLayout(PVFIOPCI pThis, PVFIOPCIFUN pFun)
{
    struct vfio_device_info DevInfo;
    RT_ZERO(DevInfo);
    DevInfo.argsz = sizeof(DevInfo);
    if (ioctl(pFun->iFdVfio, VFIO_DEVICE_GET_INFO, &DevInfo) == -1)
        return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                               N_("Getting device information of opened VFIO device failed with %d"), errno);
    if (!(DevInfo.flags & VFIO_DEVICE_FLAGS_PCI))
        return pciVfioSetError(pThis, VERR_NOT_SUPPORTED, RT_SRC_POS,
                               N_("VFIO device is not a PCI/PCI Express device. This configuration is not supported"));

    /* The config space. */
    const char             *pszWhat = NULL;
    struct vfio_region_info RegionInfo;
    int rc = pciVfioQueryRegionInfo(pThis, pFun, VFIO_PCI_CONFIG_REGION_INDEX, &RegionInfo);
    if (RT_FAILURE(rc))
        return rc;
    if (      (RegionInfo.flags & (VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE))
           != (VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE)
        || RegionInfo.size != pFun->Layout.cbPciCfg)
        pszWhat = "config spaces";
    pFun->offPciCfg = RegionInfo.offset;

    /* The BARs: kind, size, address space and whether they can be mapped, see pciVfioSetupBar(). */
    uint8_t iBarMsix = UINT8_MAX;
    AssertCompile(VFIO_PCI_BAR0_REGION_INDEX == 0 && VFIO_PCI_BAR5_REGION_INDEX == 5);
    for (uint32_t iBar = 0; iBar <= VFIO_PCI_BAR5_REGION_INDEX && !pszWhat; iBar++)
    {
        PVFIOPCIBAR pBar = &pFun->aBars[iBar];
        rc = pciVfioQueryRegionInfo(pThis, pFun, iBar, &RegionInfo);
        if (RT_FAILURE(rc))
            return rc;
        if (   !RegionInfo.flags
            || !RegionInfo.size)
        {
            if (pBar->bType != 0)
                pszWhat = "BARs";
            continue;
        }

        uint32_t u32PciBar = 0;
        rc = pciVfioCfgSpaceReadU32(pFun, VBOX_PCI_BASE_ADDRESS_0 + iBar * sizeof(uint32_t), &u32PciBar);
        if (RT_FAILURE(rc))
            return pciVfioSetError(pThis, rc, RT_SRC_POS, N_("Failed to read BAR%u of the device with %Rrc"), iBar, rc);
        if (u32PciBar & RT_BIT_32(0))
        {
            if (   pBar->bType != 1
                || pBar->cbRegion != RegionInfo.size)
                pszWhat = "BARs";
        }
        else
        {
            uint32_t const fVfioMappable = VFIO_REGION_INFO_FLAG_MMAP | VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE;
            bool const     fMappable     =    (RegionInfo.flags & fVfioMappable) == fVfioMappable
                                           && !(RegionInfo.size & GUEST_PAGE_OFFSET_MASK);
            uint32_t       enmAddrSpace  = PCI_ADDRESS_SPACE_MEM;
            if ((u32PciBar & (RT_BIT_32(2) | RT_BIT_32(1))) == PCI_ADDRESS_SPACE_BAR64)
                enmAddrSpace |= PCI_ADDRESS_SPACE_BAR64;
            if (u32PciBar & PCI_ADDRESS_SPACE_MEM_PREFETCH)
                enmAddrSpace |= PCI_ADDRESS_SPACE_MEM_PREFETCH;
            if (RegionInfo.flags & VFIO_REGION_INFO_FLAG_CAPS)
            {
                bool fMsix = false;
                rc = pciVfioBarContainsMsix(pThis, pFun, iBar, RegionInfo.argsz, &fMsix);
                if (RT_FAILURE(rc))
                    return rc;
                if (fMsix)
                    iBarMsix = (uint8_t)iBar;
            }
            if (   pBar->bType != 2
                || pBar->cbRegion != RegionInfo.size
                || (uint32_t)pBar->enmAddrSpace != enmAddrSpace
                || fMappable != (pBar->pvMmio != NULL))
                pszWhat = "BARs";
        }
        pBar->offVfio = RegionInfo.offset;
    }
    if (   !pszWhat
        && iBarMsix != pFun->Layout.iBarMsix)
        pszWhat = "MSI-X tables";

    /* The ROM, see pciVfioSetupRom(). */
    if (!pszWhat)
    {
        rc = pciVfioQueryRegionInfo(pThis, pFun, VFIO_PCI_ROM_REGION_INDEX, &RegionInfo);
        if (RT_FAILURE(rc))
            return rc;
        if ((RegionInfo.flags == 0 && RegionInfo.size == 0 ? 0 : RegionInfo.size) != pFun->Layout.cbRom)
            pszWhat = "ROMs";
        pFun->offRom = RegionInfo.offset;
    }

    /* The legacy VGA ranges if the VM has them for the function, see pciVfioSetupVga(). */
    if (   !pszWhat
        && pFun->fVga)
    {
        rc = pciVfioQueryVgaRegionInfo(pThis, pFun, &RegionInfo);
        if (RT_FAILURE(rc))
            return rc;
        if (   !RegionInfo.flags
            || !RegionInfo.size)
            pszWhat = "legacy VGA ranges";
        else
            pFun->offVga = RegionInfo.offset;
    }

    /* The interrupts. */
    AssertCompile(VFIO_PCI_INTX_IRQ_INDEX == 0 && VFIO_PCI_MSIX_IRQ_INDEX == 2);
    for (uint32_t uIrq = VFIO_PCI_INTX_IRQ_INDEX; uIrq <= VFIO_PCI_MSIX_IRQ_INDEX && !pszWhat; uIrq++)
    {
        uint32_t cVectors = 0;
        rc = pciVfioQueryIrqInfo(pThis, pFun, uIrq, &cVectors);
        if (RT_FAILURE(rc))
            return rc;
        if (cVectors != pFun->Layout.acIrqVectors[uIrq])
            pszWhat = "interrupts";
    }

    if (pszWhat)
        return pciVfioSetError(pThis, VERR_MISMATCH, RT_SRC_POS,
                               N_("The PCI device is not like the one the VM was started with: the %s differ"), pszWhat);
    return VINF_SUCCESS;
}


/**
 * Puts the device of a function into the place of the stand-in and sets up for
 * it what the constructor has set up for the device the VM was started with.
 *
 * The function stays out of service, so the guest and the threads of the device
 * don't get in the way.  On failure the caller lets go of the device again, see
 * pciVfioFunLetGo().
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function, out of service.
 * @param   pPciDev     The PCI device of the function.
 */
static int pciVfioFunAttach(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev)
{
    PPDMDEVINS const pDevIns = pThis->pDevIns;
    PCFGMNODE const  pCfgFun = pDevIns->pHlpR3->pfnCFGMGetChildF(pDevIns->pCfg, "Fun%u", pFun->uPciFun);
    AssertReturn(pCfgFun, VERR_INTERNAL_ERROR_3);

    /*
     * The device file takes the place of the stand-in, under the number everybody knows.
     */
    int iFdNew = -1;
    int rc = pciVfioFunOpen(pThis, pFun, pCfgFun, &iFdNew);
    if (RT_FAILURE(rc))
        return rc;
    if (dup3(iFdNew, pFun->iFdVfio, O_CLOEXEC) == -1)
    {
        rc = pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                             N_("Failed to put the VFIO device into the place of its stand-in (%d)"), errno);
        close(iFdNew);
        pFun->fIoasAttached = false;
        return rc;
    }
    close(iFdNew);

    /*
     * It has to be like the device the VM was built for.
     */
    rc = pciVfioFunCheckLayout(pThis, pFun);
    if (RT_FAILURE(rc))
        return rc;

    /*
     * And the host has to have it set up.
     */
    rc = pciVfioFunCheckHostAddresses(pThis, pFun);
    if (RT_FAILURE(rc))
        return rc;

    /*
     * Nothing is left of the interrupt setup of the device which was there before
     * but what this end thinks of it.
     */
    rc = pciVfioIrqPollerSwitchMode(pThis, pFun, UINT8_MAX);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS, N_("The interrupt thread of the function didn't react (%Rrc)"), rc);
    pFun->uIrqMode    = UINT8_MAX;
    pFun->cIrqVectors = 0;

    /*
     * What the guest gets to see of the config space is put together anew, the
     * registers the PCI bus takes care of excepted.
     */
    RT_ZERO(pFun->abPciCfgIntercept);
    pFun->offMsiCtrl   = 0;
    pFun->fMsi64Bit    = false;
    pFun->fMsiMaskable = false;
    pFun->offMsixCtrl  = 0;
    pFun->offMsixTbl   = 0;
    pFun->cbMsixTbl    = 0;
    pFun->offMsixPba   = 0;
    pFun->cbMsixPba    = 0;
    /* The table and the pending bit array for the guest stay where they are and are started
       over when the capability is found again, see pciVfioMsixStateAlloc(). */
    memset(&pPciDev->abConfig[0x40], 0, sizeof(pPciDev->abConfig) - 0x40);

    rc = pciVfioCfgSpaceSetup(pFun, pPciDev);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS, N_("Failed to read the PCI header of the device (%Rrc)"), rc);
    rc = pciVfioCfgSpaceParseCapabilities(pThis, pFun, pPciDev);
    if (   RT_SUCCESS(rc)
        && pFun->cbPciCfg == 4096)
        rc = pciVfioCfgSpaceParseExtCapabilities(pThis, pFun, pPciDev);
    if (RT_FAILURE(rc))
        return rc;
    if (   (pFun->offMsixCtrl != 0) != pFun->Layout.fMsix
        || pFun->offMsixTbl != pFun->Layout.offMsixTbl
        || pFun->cbMsixTbl  != pFun->Layout.cbMsixTbl
        || pFun->offMsixPba != pFun->Layout.offMsixPba
        || pFun->cbMsixPba  != pFun->Layout.cbMsixPba)
        return pciVfioSetError(pThis, VERR_MISMATCH, RT_SRC_POS,
                               N_("The PCI device is not like the one the VM was started with: the %s differ"), "MSI-X tables");
    rc = pciVfioQuirkApply(pThis, pFun);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS, N_("Applying quirk for device failed"));

    /*
     * The device memory goes where the guest has its mappings, which is where
     * ordinary memory has kept the place.
     */
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pFun->aBars); iBar++)
    {
        PCVFIOPCIBAR pBar = &pFun->aBars[iBar];
        if (pBar->pvMmio)
        {
            void *pv = mmap((void *)pBar->pvMmio, pBar->cbRegion, PROT_READ | PROT_WRITE, MAP_FIXED | MAP_FILE | MAP_SHARED,
                            pFun->iFdVfio, pBar->offVfio);
            if (pv == MAP_FAILED)
                return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Mapping BAR%u at offset %#RX64 with size %RX64 failed with %d"),
                                       iBar, pBar->offVfio, pBar->cbRegion, errno);
        }
    }

    /* The ROM is a copy. */
    if (pFun->cbRom)
    {
        ssize_t const cbRead = pread(pFun->iFdVfio, pFun->pvRom, pFun->cbRom, pFun->offRom);
        if (cbRead != (ssize_t)pFun->cbRom)
            return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                   N_("Failed to read %zu bytes of ROM from the device"), pFun->cbRom);
    }

    /*
     * The notifications of the host about the device.
     */
    rc = pciVfioNotifierSetup(pThis, pFun, VFIO_PCI_REQ_IRQ_INDEX, &pFun->iFdEvtReq);
    if (RT_SUCCESS(rc))
        rc = pciVfioNotifierSetup(pThis, pFun, VFIO_PCI_ERR_IRQ_INDEX, &pFun->iFdEvtErr);
    return rc;
}


/**
 * Puts a device into the empty hot-plug capable slot.
 *
 * @returns VBox status code.
 * @param   pDevIns     The device instance.
 *
 * @thread  EMT, owning the critical section of the slot.
 */
static int pciVfioSlotAttachWorker(PPDMDEVINS pDevIns)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    Assert(RTCritSectIsOwner(&pThis->CritSectSlot));

    /*
     * The slot has to be empty, with nothing left to do for the device which was
     * in it.
     */
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (   pThis->aPciFuns[iPciFun].iFdVfio != -1
            && !pThis->aPciFuns[iPciFun].fGone)
            return VERR_ALREADY_EXISTS;

    /*
     * Not while the device which was in the slot is held on to after an error the
     * host reported of it, see pciVfioFunLetGo().  It is that device which would
     * be put in, and what the host puts back into it comes when it is let go of.
     * The watcher thread does that in its time.
     */
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (ASMAtomicReadBool(&pThis->aPciFuns[iPciFun].fHeld))
        {
            LogRel(("VFIO#%d: No device is put into the slot while the one which was in it is held on to after an error of it\n",
                    pThis->iInstance));
            return VERR_RESOURCE_IN_USE;
        }

    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (   pThis->aPciFuns[iPciFun].iFdVfio != -1
            && !pThis->aPciFuns[iPciFun].fGoneForGuest)
            pciVfioFunGoneOnEmt(pDevIns, iPciFun);

    /*
     * What comes is another device for the watcher thread from here on, see
     * VFIOPCI::uSlotGen, which is before it can tell anything: a notification
     * about it counts from its first moment, and the thread gets to it when this
     * is done, as it takes a notification with the critical section of the slot
     * held and needs it for what it does about one.  What the device before has
     * left in the eventfds goes first, so that none of it is taken for a
     * notification about this one.  That device is closed as a rule, and
     * nothing more comes of it then.
     */
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        int const aiFdEvts[2] = { pThis->aPciFuns[iPciFun].iFdEvtReq, pThis->aPciFuns[iPciFun].iFdEvtErr };
        for (unsigned i = 0; i < RT_ELEMENTS(aiFdEvts); i++)
            if (aiFdEvts[i] != -1)
            {
                uint64_t      u64Ign = 0;
                ssize_t const cbRead = read(aiFdEvts[i], &u64Ign, sizeof(u64Ign));
                RT_NOREF(cbRead);
            }
    }
    ASMAtomicIncU32(&pThis->uSlotGen);

    /*
     * All functions or none.
     */
    int rc = VINF_SUCCESS;
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns) && RT_SUCCESS(rc); iPciFun++)
        if (pThis->aPciFuns[iPciFun].iFdVfio != -1)
            rc = pciVfioFunAttach(pThis, &pThis->aPciFuns[iPciFun], pDevIns->apPciDevs[iPciFun]);
    if (RT_FAILURE(rc))
    {
        for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
            if (pThis->aPciFuns[iPciFun].iFdVfio != -1)
                pciVfioFunLetGo(pThis, &pThis->aPciFuns[iPciFun], false /*fHold*/);
        LogRel(("VFIO#%d: No device was put into the slot (%Rrc)\n", pThis->iInstance, rc));
        return rc;
    }

    /*
     * Back in service.  The device starts out disabled and reset, like it does
     * after a reset of the VM.  The guest gets at it once it has the link up.
     */
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (pThis->aPciFuns[iPciFun].iFdVfio != -1)
        {
            ASMAtomicWriteBool(&pThis->aPciFuns[iPciFun].fDevMemLeft, false);
            ASMAtomicWriteBool(&pThis->aPciFuns[iPciFun].fGoneForGuest, false);
            ASMAtomicWriteBool(&pThis->aPciFuns[iPciFun].fGone, false);
        }
    pciVfioReset(pDevIns);
    ASMAtomicWriteU64(&pThis->msAttnPressed, 0);

    /* The watcher thread has functions to watch again. */
    uint64_t const uOne      = 1;
    ssize_t const  cbWritten = write(pThis->iFdWatcherWakeup, &uOne, sizeof(uOne));
    RT_NOREF(cbWritten);

    LogRel(("VFIO#%d: A device was put into the slot\n", pThis->iInstance));
    devpciR3HotPlugSlotSetPresence(pThis->pDevInsPort, true /*fPresent*/);
    return VINF_SUCCESS;
}


/**
 * Puts a device into the empty hot-plug capable slot, on an EMT so nothing of
 * the VM gets in the way.
 *
 * @returns VBox status code.
 * @param   pDevIns     The device instance.
 */
static DECLCALLBACK(int) pciVfioSlotAttachOnEmt(PPDMDEVINS pDevIns)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);

    int rc = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRCReturn(rc, rc);

    /*
     * The slot has to stay empty while the state of the VM is being saved or
     * loaded, see pciVfioSavePrep() and pciVfioLoadPrep().  The state of the VM
     * tells: it is changed before the callbacks of the saved state get called,
     * and these wait for what is going on here.
     */
    VMSTATE const enmVMState = PDMDevHlpVMState(pDevIns);
    if (   enmVMState == VMSTATE_RUNNING
        || enmVMState == VMSTATE_SUSPENDED)
        rc = pciVfioSlotAttachWorker(pDevIns);
    else
    {
        LogRel(("VFIO#%d: No device is put into the slot unless the VM is running or suspended (VM state %d)\n",
                pThis->iInstance, enmVMState));
        rc = VERR_VM_INVALID_VM_STATE;
    }

    RTCritSectLeave(&pThis->CritSectSlot);
    return rc;
}


/**
 * @interface_method_impl{PDMIPCIPASSTHROUGHPORT,pfnAttach}
 */
static DECLCALLBACK(int) pciVfioPortAttach(PPDMIPCIPASSTHROUGHPORT pInterface)
{
    PVFIOPCI pThis = RT_FROM_MEMBER(pInterface, VFIOPCI, IPassthroughPort);
    if (!pThis->pDevInsPort)
        return VERR_NOT_SUPPORTED;

    /* On an EMT, so nothing of the VM gets in the way.  See pciVfioFunCheckLayout() for what the device has to be like. */
    return PDMDevHlpVMReqPriorityCallWait(pThis->pDevIns, VMCPUID_ANY, (PFNRT)pciVfioSlotAttachOnEmt, 1, pThis->pDevIns);
}


/**
 * Notes down that there is no guest any more, see VFIOPCI::fVmOff.
 *
 * The watcher thread goes on with what it does for the host, which waits for its
 * device in every state of the VM, and leaves out what it did for the guest.
 *
 * @param   pThis       The VFIO PCI device instance.
 */
static void pciVfioSetVmOff(PVFIOPCI pThis)
{
    if (RTCritSectIsInitialized(&pThis->CritSectSlot))
    {
        int const rcLock = RTCritSectEnter(&pThis->CritSectSlot);
        AssertRC(rcLock);
        ASMAtomicWriteBool(&pThis->fVmOff, true);
        if (RT_SUCCESS(rcLock))
            RTCritSectLeave(&pThis->CritSectSlot);
    }
    else
        ASMAtomicWriteBool(&pThis->fVmOff, true);
}


/**
 * @interface_method_impl{PDMDEVREG,pfnPowerOff}
 */
static DECLCALLBACK(void) pciVfioPowerOff(PPDMDEVINS pDevIns)
{
    pciVfioSetVmOff(PDMDEVINS_2_DATA(pDevIns, PVFIOPCI));
}


/**
 * @interface_method_impl{PDMDEVREG,pfnDestruct}
 */
static DECLCALLBACK(int) pciVfioDestruct(PPDMDEVINS pDevIns)
{
    PDMDEV_CHECK_VERSIONS_RETURN_QUIET(pDevIns);
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);

    /* A VM whose construction failed is destroyed without having been powered off. */
    pciVfioSetVmOff(pThis);

    /* Nobody is to take functions out of service from here on. */
    if (pThis->hThrdWatcher != NIL_RTTHREAD)
    {
        ASMAtomicWriteBool(&pThis->fWatcherStop, true);
        uint64_t const uOne      = 1;
        ssize_t const  cbWritten = write(pThis->iFdWatcherWakeup, &uOne, sizeof(uOne));
        RT_NOREF(cbWritten);
        /* The thread lets go of what it holds on to first, in the time that takes, and the
           kernel has it wait for as long as it keeps a device to itself.  Nothing of this
           instance is taken away under the thread, so this waits for as long as that takes
           and says so in the log, every time at first and every tenth time later. */
        int rc = VERR_TIMEOUT;
        for (unsigned cTries = 1; rc == VERR_TIMEOUT; cTries++)
        {
            rc = RTThreadWait(pThis->hThrdWatcher, VFIO_PCI_DESTRUCT_WAIT_MS, NULL);
            if (   rc == VERR_TIMEOUT
                && (   cTries <= 10
                    || cTries % 10 == 0))
                LogRel(("VFIO#%d: Waiting for the watcher thread, which the host keeps busy with a device\n", pThis->iInstance));
        }
        AssertLogRelRC(rc);
        pThis->hThrdWatcher = NIL_RTTHREAD;
    }
    if (pThis->iFdWatcherWakeup != -1)
        close(pThis->iFdWatcherWakeup);
    pThis->iFdWatcherWakeup = -1;

    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        PVFIOPCIFUN pFun = &pThis->aPciFuns[iPciFun];

        if (pFun->iFdVfio != -1)
        {
            /* The device memory which is mapped into this process keeps the device in use
               as its file does.  Ordinary memory takes its place, as for a function which
               goes out of service: the addresses stay valid for a VM which is destroyed
               after its devices, and the host has the device when its file is closed. */
            if (   !pFun->fGone
                || pFun->fDevMemLeft)
                pciVfioFunDevMemLetGo(pThis, pFun);

            /* Detach the address space if the function got attached to one. */
            if (pFun->fIoasAttached)
            {
                struct vfio_device_detach_iommufd_pt VfioDetach;
                VfioDetach.argsz   = sizeof(VfioDetach);
                VfioDetach.flags   = 0;
                int rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_DETACH_IOMMUFD_PT, &VfioDetach);
                if (rcLnx == -1)
                    LogRel(("VFIO#%d.%u: Failed to detach IOMMU page table with %d\n", pThis->iInstance, pFun->uPciFun, errno));
                pFun->fIoasAttached = false;
            }

            close(pFun->iFdVfio);
            pFun->iFdVfio = -1;
        }

        for (uint32_t i = 0; i < pFun->cFdEvts; i++)
            if (pFun->paFdEvts[i] != -1)
                close(pFun->paFdEvts[i]);
        RTMemFree(pFun->paFdEvts);
        pFun->paFdEvts = NULL;
        pFun->cFdEvts  = 0;

        RTMemFree(pFun->paMsixTbl);
        pFun->paMsixTbl = NULL;
        RTMemFree((void *)pFun->pbmMsixPba);
        pFun->pbmMsixPba = NULL;
        pFun->cbMsixTblAlloc = 0;
        pFun->cbMsixPbaAlloc = 0;

        if (pFun->iFdWakeup != -1)
            close(pFun->iFdWakeup);
        if (pFun->iFdEvtReq != -1)
            close(pFun->iFdEvtReq);
        pFun->iFdEvtReq = -1;
        if (pFun->iFdEvtErr != -1)
            close(pFun->iFdEvtErr);
        pFun->iFdEvtErr = -1;
        /* The watcher thread has let go of what was held on to before it ended, see above;
           this is for a thread which could not be waited for at all. */
        if (pFun->iFdHeld != -1)
            close(pFun->iFdHeld);
        pFun->iFdHeld = -1;
        if (pFun->iFdInert != -1)
            close(pFun->iFdInert);
        pFun->iFdInert = -1;
    }

    /* No device is left which could use the guest memory. */
    if (pThis->fGuestRamMapped)
        pciVfioIommuUnmapAll(pThis);

    if (pThis->fVfioLegacy)
    {
        if (pThis->VfioGroup.iFdVfioContainer != -1)
            close(pThis->VfioGroup.iFdVfioContainer);
        pThis->VfioGroup.iFdVfioContainer = -1;
        if (pThis->VfioGroup.iFdVfioGroup != -1)
            close(pThis->VfioGroup.iFdVfioGroup);
        pThis->VfioGroup.iFdVfioGroup = -1;
    }
    else
    {
        if (pThis->IommuFd.iFdIommu != -1)
        {
            if (pThis->fIoasAllocated)
            {
                struct iommu_destroy HwptDestroy;
                HwptDestroy.size = sizeof(HwptDestroy);
                HwptDestroy.id   = pThis->IommuFd.idIommuHwpt;
                int rcLnx = ioctl(pThis->IommuFd.iFdIommu, IOMMU_DESTROY, &HwptDestroy);
                if (rcLnx == -1)
                    LogRel(("VFIO#%d: Failed to destroy I/O address space with %d\n", pThis->iInstance, errno));
                pThis->fIoasAllocated = false;
            }

            close(pThis->IommuFd.iFdIommu);
            pThis->IommuFd.iFdIommu = -1;
        }
    }

    if (RTCritSectIsInitialized(&pThis->CritSectSlot))
        RTCritSectDelete(&pThis->CritSectSlot);

    return VINF_SUCCESS;
}


static int pciVfioFunQueryLayout(PVFIOPCI pThis, uint32_t iPciFun, PPCIVFIOFUNLAYOUT pLayout);


/**
 * Refuses to have the state of the VM saved or teleported.
 *
 * @returns VERR_NOT_SUPPORTED.
 * @param   pDevIns     The device instance.
 */
static int pciVfioRefuseSavingState(PPDMDEVINS pDevIns)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    LogRel(("VFIO#%d: The state of the VM can't be saved with a PCI device of the host passed through to it\n",
            pThis->iInstance));
    int rc;
    if (pThis->pDevInsPort)
        rc = PDMDevHlpVMSetRuntimeError(pDevIns, 0 /*fFlags*/, "PciVfioNoSavedState",
                                        N_("The state of the VM can't be saved or teleported while a PCI device of the "
                                           "host is passed through to it. Take the device out of the VM first, or "
                                           "power the VM off instead"));
    else
        rc = PDMDevHlpVMSetRuntimeError(pDevIns, 0 /*fFlags*/, "PciVfioNoSavedState",
                                        N_("The state of the VM can't be saved or teleported while a PCI device of the "
                                           "host is passed through to it. Power the VM off instead, or remove the device "
                                           "from the VM first"));
    AssertRC(rc); RT_NOREF(rc);
    return VERR_NOT_SUPPORTED;
}


/**
 * Completes on an EMT what is left to do for the functions after the device was
 * taken out of the hot-plug capable slot, for saving the state of the VM or
 * loading one: the guest loses its mappings of the BARs, see
 * pciVfioFunGoneOnEmt(), and nothing of the device stays behind in the config
 * space of the functions.  The PCI bus saves the config space and compares what
 * is there with what it loads.  It has the same to go by this way whether the
 * VM was started with the device or without, see pciVfioFunConstructEmpty().
 *
 * The threads delivering the interrupts of the functions are not running while
 * a state is saved or loaded, so nobody is looking at the config space.
 *
 * @param   pThis       The VFIO PCI device instance, with nothing in the slot.
 *
 * @thread  EMT, owning the critical section of the slot.
 */
static void pciVfioSlotEmptyComplete(PVFIOPCI pThis)
{
    PPDMDEVINS const pDevIns = pThis->pDevIns;
    Assert(RTCritSectIsOwner(&pThis->CritSectSlot));

    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        PCVFIOPCIFUN pFun = &pThis->aPciFuns[iPciFun];
        if (pFun->iFdVfio == -1)
            continue;
        PPDMPCIDEV pPciDev = pDevIns->apPciDevs[iPciFun];

        if (!pFun->fGoneForGuest)
            pciVfioFunGoneOnEmt(pDevIns, iPciFun);

        /* What pciVfioFunAttach() takes from a device and puts together for it. */
        for (uint32_t i = 0; i < RT_ELEMENTS(s_aCfgSpaceDesc); i++)
            if (s_aCfgSpaceDesc[i].fInitFromDev)
                memset(&pPciDev->abConfig[s_aCfgSpaceDesc[i].offReg], 0, s_aCfgSpaceDesc[i].cbReg);
        PDMPciDevSetVendorId(pPciDev, UINT16_MAX);
        PDMPciDevSetDeviceId(pPciDev, UINT16_MAX);
        PDMPciDevSetCapabilityList(pPciDev, 0);
        memset(&pPciDev->abConfig[0x40], 0, sizeof(pPciDev->abConfig) - 0x40);
    }
}


/**
 * Checks whether the state of the VM can be saved or teleported as far as this
 * device goes: only with a hot-plug capable slot which is empty.  Without such a
 * slot the device is part of the VM for good.
 *
 * @returns VBox status code.
 * @param   pDevIns     The device instance.
 * @param   fFinal      Whether the state gets saved right away, with the VM suspended and
 *                      this being called on an EMT.
 */
static int pciVfioSaveCheck(PPDMDEVINS pDevIns, bool fFinal)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    if (!pThis->pDevInsPort)
        return pciVfioRefuseSavingState(pDevIns);

    /*
     * A device which is being put into the slot right now gets there first.  None
     * is put in from here on until the state is saved, see pciVfioSlotAttachOnEmt().
     */
    int rc = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRCReturn(rc, rc);
    bool const fEmpty = pciVfioSlotIsEmptyForState(pThis);
    if (fEmpty && fFinal)
        pciVfioSlotEmptyComplete(pThis);
    RTCritSectLeave(&pThis->CritSectSlot);

    /*
     * Refusing tells the VM, and a thread which is no EMT has an EMT do that and
     * waits for it, which is how this is called while the VM keeps running.  The
     * EMT may have something of this device to do first which takes the lock of
     * the slot, so the lock is not held here.
     */
    if (!fEmpty)
        rc = pciVfioRefuseSavingState(pDevIns);
    return rc;
}


/**
 * @callback_method_impl{FNSSMDEVLIVEPREP,
 *      The state of a device of the host can't be moved to another host.  This is
 *      called before anything of the VM is looked at while it keeps running.}
 */
static DECLCALLBACK(int) pciVfioLivePrep(PPDMDEVINS pDevIns, PSSMHANDLE pSSM)
{
    RT_NOREF(pSSM);
    return pciVfioSaveCheck(pDevIns, false /*fFinal*/);
}


/**
 * @callback_method_impl{FNSSMDEVSAVEPREP, The state of a device of the host can't be saved.}
 */
static DECLCALLBACK(int) pciVfioSavePrep(PPDMDEVINS pDevIns, PSSMHANDLE pSSM)
{
    RT_NOREF(pSSM);
    return pciVfioSaveCheck(pDevIns, true /*fFinal*/);
}


/**
 * @callback_method_impl{FNSSMDEVSAVEEXEC,
 *      Saves what the VM is built from for each function\, so the state is only
 *      loaded into a VM which is built the same way.  There is no device in the
 *      slot\, see pciVfioSavePrep().}
 */
static DECLCALLBACK(int) pciVfioSaveExec(PPDMDEVINS pDevIns, PSSMHANDLE pSSM)
{
    PVFIOPCI      pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCPDMDEVHLPR3 pHlp  = pDevIns->pHlpR3;

    for (uint32_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        PCIVFIOFUNLAYOUT Layout;
        if (RT_FAILURE(pciVfioFunQueryLayout(pThis, iPciFun, &Layout)))
            continue;

        pHlp->pfnSSMPutU32(pSSM, iPciFun);
        pHlp->pfnSSMPutU32(pSSM, Layout.cbPciCfg);
        for (uint32_t iBar = 0; iBar < RT_ELEMENTS(Layout.aBars); iBar++)
        {
            pHlp->pfnSSMPutU64(pSSM, Layout.aBars[iBar].cb);
            pHlp->pfnSSMPutBool(pSSM, Layout.aBars[iBar].fIoPorts);
            pHlp->pfnSSMPutBool(pSSM, Layout.aBars[iBar].f64Bit);
            pHlp->pfnSSMPutBool(pSSM, Layout.aBars[iBar].fPrefetchable);
            pHlp->pfnSSMPutBool(pSSM, Layout.aBars[iBar].fMappable);
        }
        pHlp->pfnSSMPutU64(pSSM, Layout.cbRom);
        pHlp->pfnSSMPutBool(pSSM, Layout.fVga);
        pHlp->pfnSSMPutBool(pSSM, Layout.fMsix);
        pHlp->pfnSSMPutU8(pSSM, Layout.iBarMsix);
        for (uint32_t i = 0; i < RT_ELEMENTS(Layout.acIrqVectors); i++)
            pHlp->pfnSSMPutU32(pSSM, Layout.acIrqVectors[i]);
        pHlp->pfnSSMPutU32(pSSM, Layout.offMsixTbl);
        pHlp->pfnSSMPutU32(pSSM, Layout.offMsixPba);
    }
    return pHlp->pfnSSMPutU32(pSSM, UINT32_MAX); /* terminator */
}


/**
 * @callback_method_impl{FNSSMDEVSAVEDONE,
 *      Saving the state has read through the memory keeping the place of the
 *      device memory\, which makes the host keep track of it.}
 */
static DECLCALLBACK(int) pciVfioSaveDone(PPDMDEVINS pDevIns, PSSMHANDLE pSSM)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    RT_NOREF(pSSM);

    /* This is called for a state which was not saved too. */
    if (pThis->pDevInsPort)
    {
        int rc = RTCritSectEnter(&pThis->CritSectSlot);
        AssertRCReturn(rc, rc);
        if (pciVfioSlotIsEmptyForState(pThis))
            for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
                if (pThis->aPciFuns[iPciFun].iFdVfio != -1)
                    pciVfioFunPlaceholdersDrop(&pThis->aPciFuns[iPciFun]);
        RTCritSectLeave(&pThis->CritSectSlot);
    }
    return VINF_SUCCESS;
}


/**
 * Compares what two VMs are built from for a function.
 *
 * @returns What differs, NULL if nothing does.
 * @param   pLayout1    The one layout.
 * @param   pLayout2    The other layout.
 */
static const char *pciVfioLayoutDiff(PCPCIVFIOFUNLAYOUT pLayout1, PCPCIVFIOFUNLAYOUT pLayout2)
{
    if (pLayout1->cbPciCfg != pLayout2->cbPciCfg)
        return "config spaces";
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pLayout1->aBars); iBar++)
        if (   pLayout1->aBars[iBar].cb            != pLayout2->aBars[iBar].cb
            || pLayout1->aBars[iBar].fIoPorts      != pLayout2->aBars[iBar].fIoPorts
            || pLayout1->aBars[iBar].f64Bit        != pLayout2->aBars[iBar].f64Bit
            || pLayout1->aBars[iBar].fPrefetchable != pLayout2->aBars[iBar].fPrefetchable
            || pLayout1->aBars[iBar].fMappable     != pLayout2->aBars[iBar].fMappable)
            return "BARs";
    if (   pLayout1->fMsix      != pLayout2->fMsix
        || pLayout1->iBarMsix   != pLayout2->iBarMsix
        || pLayout1->offMsixTbl != pLayout2->offMsixTbl
        || pLayout1->offMsixPba != pLayout2->offMsixPba)
        return "MSI-X tables";
    if (pLayout1->cbRom != pLayout2->cbRom)
        return "ROMs";
    if (pLayout1->fVga != pLayout2->fVga)
        return "legacy VGA ranges";
    for (uint32_t i = 0; i < RT_ELEMENTS(pLayout1->acIrqVectors); i++)
        if (pLayout1->acIrqVectors[i] != pLayout2->acIrqVectors[i])
            return "interrupts";
    return NULL;
}


/**
 * @callback_method_impl{FNSSMDEVLOADPREP,
 *      A state is loaded into a VM with nothing in the hot-plug capable slot\, as
 *      that is what it was saved with.}
 */
static DECLCALLBACK(int) pciVfioLoadPrep(PPDMDEVINS pDevIns, PSSMHANDLE pSSM)
{
    PVFIOPCI      pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCPDMDEVHLPR3 pHlp  = pDevIns->pHlpR3;

    /* Without such a slot the device is part of the VM for good, and no state gets saved with that. */
    if (!pThis->pDevInsPort)
        return pHlp->pfnSSMSetLoadError(pSSM, VERR_SSM_LOAD_CONFIG_MISMATCH, RT_SRC_POS,
                                        N_("The saved state was made without the PCI device of the host which is "
                                           "passed through to the VM now. Remove the device from the VM or discard "
                                           "the saved state"));

    /*
     * Loading writes to all the memory the guest can have mapped, and this must not
     * be the memory of a device.  The guest which is loaded doesn't know of a device
     * in the slot either.  So a device goes out of the slot here, like one the host
     * takes back, and is put in again when loading is done, see pciVfioLoadDone().
     */
    int rc = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRCReturn(rc, rc);
    pThis->fLoadUnitSeen = false;
    pThis->fLoadReattach = false;
    if (!pciVfioIsOutOfService(pThis))
    {
        pciVfioSlotEmpty(pThis, "a saved state is going to be loaded", NULL /*puSlotGen*/, false /*fHold*/);
        pThis->fLoadReattach = true;
    }
    if (pciVfioSlotIsEmptyForState(pThis))
        pciVfioSlotEmptyComplete(pThis);
    else
        rc = pHlp->pfnSSMSetLoadError(pSSM, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                      N_("The saved state can't be loaded as the PCI device of the host which is "
                                         "passed through to the VM could not be taken out of it"));
    RTCritSectLeave(&pThis->CritSectSlot);
    return rc;
}


/**
 * @callback_method_impl{FNSSMDEVLOADEXEC,
 *      Checks that the state was saved by a VM which is built from the same
 *      layout as this one.}
 */
static DECLCALLBACK(int) pciVfioLoadExec(PPDMDEVINS pDevIns, PSSMHANDLE pSSM, uint32_t uVersion, uint32_t uPass)
{
    PVFIOPCI      pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCPDMDEVHLPR3 pHlp  = pDevIns->pHlpR3;

    Assert(uPass == SSM_PASS_FINAL); RT_NOREF(uPass);
    if (uVersion != VFIO_PCI_SAVED_STATE_VERSION)
        return VERR_SSM_UNSUPPORTED_DATA_UNIT_VERSION;

    uint32_t fFunsSaved = 0;
    for (;;)
    {
        uint32_t iPciFun = 0;
        int rc = pHlp->pfnSSMGetU32(pSSM, &iPciFun);
        AssertRCReturn(rc, rc);
        if (iPciFun == UINT32_MAX)
            break;
        if (   iPciFun >= RT_ELEMENTS(pThis->aPciFuns)
            || (fFunsSaved & RT_BIT_32(iPciFun)))
            return pHlp->pfnSSMSetLoadError(pSSM, VERR_SSM_DATA_UNIT_FORMAT_CHANGED, RT_SRC_POS,
                                            "iPciFun=%#RX32 fFunsSaved=%#RX32", iPciFun, fFunsSaved);
        fFunsSaved |= RT_BIT_32(iPciFun);

        PCIVFIOFUNLAYOUT Saved;
        RT_ZERO(Saved);
        pHlp->pfnSSMGetU32(pSSM, &Saved.cbPciCfg);
        for (uint32_t iBar = 0; iBar < RT_ELEMENTS(Saved.aBars); iBar++)
        {
            pHlp->pfnSSMGetU64(pSSM, &Saved.aBars[iBar].cb);
            pHlp->pfnSSMGetBool(pSSM, &Saved.aBars[iBar].fIoPorts);
            pHlp->pfnSSMGetBool(pSSM, &Saved.aBars[iBar].f64Bit);
            pHlp->pfnSSMGetBool(pSSM, &Saved.aBars[iBar].fPrefetchable);
            pHlp->pfnSSMGetBool(pSSM, &Saved.aBars[iBar].fMappable);
        }
        pHlp->pfnSSMGetU64(pSSM, &Saved.cbRom);
        pHlp->pfnSSMGetBool(pSSM, &Saved.fVga);
        pHlp->pfnSSMGetBool(pSSM, &Saved.fMsix);
        pHlp->pfnSSMGetU8(pSSM, &Saved.iBarMsix);
        for (uint32_t i = 0; i < RT_ELEMENTS(Saved.acIrqVectors); i++)
            pHlp->pfnSSMGetU32(pSSM, &Saved.acIrqVectors[i]);
        pHlp->pfnSSMGetU32(pSSM, &Saved.offMsixTbl);
        rc = pHlp->pfnSSMGetU32(pSSM, &Saved.offMsixPba);
        AssertRCReturn(rc, rc);

        PCIVFIOFUNLAYOUT Layout;
        rc = pciVfioFunQueryLayout(pThis, iPciFun, &Layout);
        if (RT_FAILURE(rc))
            return pHlp->pfnSSMSetCfgError(pSSM, RT_SRC_POS,
                                           N_("The state was saved with function %u of a passed through PCI device, "
                                              "which the VM doesn't have"), iPciFun);
        const char * const pszWhat = pciVfioLayoutDiff(&Saved, &Layout);
        if (pszWhat)
            return pHlp->pfnSSMSetCfgError(pSSM, RT_SRC_POS,
                                           N_("The state was saved with another kind of PCI device passed through as "
                                              "function %u: the %s differ"), iPciFun, pszWhat);
    }

    for (uint32_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (   pThis->aPciFuns[iPciFun].iFdVfio != -1
            && !(fFunsSaved & RT_BIT_32(iPciFun)))
            return pHlp->pfnSSMSetCfgError(pSSM, RT_SRC_POS,
                                           N_("The state was saved without function %u of the passed through PCI device"),
                                           iPciFun);

    pThis->fLoadUnitSeen = true;
    return VINF_SUCCESS;
}


/**
 * @callback_method_impl{FNSSMDEVLOADDONE,
 *      Puts the device back into the slot if it was taken out for loading the
 *      state.  The guest is told that a device was plugged in.}
 */
static DECLCALLBACK(int) pciVfioLoadDone(PPDMDEVINS pDevIns, PSSMHANDLE pSSM)
{
    PVFIOPCI      pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCPDMDEVHLPR3 pHlp  = pDevIns->pHlpR3;

    /* Nothing to do here if loading was refused or failed, this gets called nevertheless. */
    if (   !pThis->pDevInsPort
        || RT_FAILURE(pHlp->pfnSSMHandleGetStatus(pSSM)))
        return VINF_SUCCESS;

    int rc = RTCritSectEnter(&pThis->CritSectSlot);
    AssertRCReturn(rc, rc);
    bool const fReattach = pThis->fLoadReattach;
    pThis->fLoadReattach = false;

    /* A state without the unit of this device was saved by a VM which didn't have the device at all. */
    if (!pThis->fLoadUnitSeen)
        rc = pHlp->pfnSSMSetLoadError(pSSM, VERR_SSM_LOAD_CONFIG_MISMATCH, RT_SRC_POS,
                                      N_("The saved state was made without the PCI device of the host which is "
                                         "configured for the VM now. Remove the device from the VM or discard "
                                         "the saved state"));

    /* The PCI bus takes what it knows about the interrupt capabilities of a function from the
       state.  It knows nothing about those of our functions, they are dealt with here. */
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns) && RT_SUCCESS(rc); iPciFun++)
        if (   pThis->aPciFuns[iPciFun].iFdVfio != -1
            && (   pDevIns->apPciDevs[iPciFun]->Int.s.u8MsiCapOffset
                || pDevIns->apPciDevs[iPciFun]->Int.s.u8MsiCapSize
                || pDevIns->apPciDevs[iPciFun]->Int.s.u8MsixCapOffset
                || pDevIns->apPciDevs[iPciFun]->Int.s.u8MsixCapSize))
            rc = pHlp->pfnSSMSetLoadError(pSSM, VERR_SSM_LOAD_CONFIG_MISMATCH, RT_SRC_POS,
                                          N_("The saved state has interrupt capabilities for function %u of the passed "
                                             "through PCI device which belong to another kind of device"), iPciFun);

    if (RT_SUCCESS(rc))
    {
        /* The slot is as empty as before for the guest, whatever was loaded for the functions,
           and what loading has written to the memory keeping the place of the device memory
           is of no use to anybody. */
        pciVfioSlotEmptyComplete(pThis);
        for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
            if (pThis->aPciFuns[iPciFun].iFdVfio != -1)
                pciVfioFunPlaceholdersDrop(&pThis->aPciFuns[iPciFun]);

        if (fReattach)
        {
            int rc2 = pciVfioSlotAttachWorker(pDevIns);
            if (RT_FAILURE(rc2))
                LogRel(("VFIO#%d: The device was not put back into the slot after the saved state was loaded (%Rrc)\n",
                        pThis->iInstance, rc2));
        }
    }

    RTCritSectLeave(&pThis->CritSectSlot);
    return rc;
}


/**
 * @interface_method_impl{PDMDEVREG,pfnInitComplete}
 */
static DECLCALLBACK(int) pciVfioInitComplete(PPDMDEVINS pDevIns)
{
    PVFIOPCI pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);

    /*
     * Make the guest memory available to the device.  This is done once and before
     * the guest runs: all of it or the VM doesn't start.  The guest can't enable
     * bus mastering without it, see pciVfioCfgEmulatedRegWrite().
     */
    int rc = pciVfioIommuGuestRamMap(pThis, pDevIns);
    if (RT_FAILURE(rc))
        return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                   N_("Failed to make the guest memory available to the passed through PCI device. "
                                      "The amount of memory the user running the VM may lock might be too low"));
    return VINF_SUCCESS;
}


/**
 * Returns what the VM is built from for a function, in the form in which it
 * can be configured for starting the VM without the device, see
 * pciVfioFunLayoutFromCfg().
 *
 * @returns VBox status code.
 * @retval  VERR_NOT_FOUND if the function is not configured.
 * @param   pThis       The VFIO PCI device instance.
 * @param   iPciFun     The function.
 * @param   pLayout     Where to return the layout.
 *
 * @thread  Any.
 */
static int pciVfioFunQueryLayout(PVFIOPCI pThis, uint32_t iPciFun, PPCIVFIOFUNLAYOUT pLayout)
{
    if (iPciFun >= RT_ELEMENTS(pThis->aPciFuns))
        return VERR_NOT_FOUND;
    PCVFIOPCIFUN pFun = &pThis->aPciFuns[iPciFun];
    if (pFun->iFdVfio == -1)
        return VERR_NOT_FOUND;

    RT_ZERO(*pLayout);
    pLayout->cbPciCfg = (uint32_t)pFun->Layout.cbPciCfg;
    AssertCompile(RT_ELEMENTS(pLayout->aBars) <= RT_ELEMENTS(pFun->aBars));
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pLayout->aBars); iBar++)
    {
        PCVFIOPCIBAR pBar = &pFun->aBars[iBar];
        if (pBar->bType == 0)
            continue;
        pLayout->aBars[iBar].cb       = pBar->cbRegion;
        pLayout->aBars[iBar].fIoPorts = pBar->bType == 1;
        if (pBar->bType == 2)
        {
            pLayout->aBars[iBar].f64Bit        = RT_BOOL((uint32_t)pBar->enmAddrSpace & PCI_ADDRESS_SPACE_BAR64);
            pLayout->aBars[iBar].fPrefetchable = RT_BOOL((uint32_t)pBar->enmAddrSpace & PCI_ADDRESS_SPACE_MEM_PREFETCH);
            pLayout->aBars[iBar].fMappable     = pBar->pvMmio != NULL;
        }
    }
    pLayout->cbRom    = pFun->Layout.cbRom;
    pLayout->fVga     = pFun->fVga;
    pLayout->fMsix    = pFun->Layout.fMsix;
    pLayout->iBarMsix = pFun->Layout.iBarMsix;
    AssertCompile(sizeof(pLayout->acIrqVectors) == sizeof(pFun->Layout.acIrqVectors));
    memcpy(pLayout->acIrqVectors, pFun->Layout.acIrqVectors, sizeof(pLayout->acIrqVectors));
    pLayout->offMsixTbl = pFun->Layout.offMsixTbl;
    pLayout->offMsixPba = pFun->Layout.offMsixPba;
    return VINF_SUCCESS;
}


/**
 * @interface_method_impl{PDMIPCIPASSTHROUGHPORT,pfnQueryLayout}
 */
static DECLCALLBACK(int) pciVfioPortQueryLayout(PPDMIPCIPASSTHROUGHPORT pInterface, uint32_t iFunction,
                                                PFNPDMPCIPASSTHROUGHLAYOUTVALUE pfnValue, void *pvUser)
{
    PVFIOPCI pThis = RT_FROM_MEMBER(pInterface, VFIOPCI, IPassthroughPort);
    AssertPtrReturn(pfnValue, VERR_INVALID_POINTER);

    PCIVFIOFUNLAYOUT Layout;
    int rc = pciVfioFunQueryLayout(pThis, iFunction, &Layout);
    if (RT_FAILURE(rc))
        return rc;

    /*
     * The values under the names pciVfioFunLayoutFromCfg() reads them by.  A BAR
     * which isn't there has no values.
     */
    rc = pfnValue(pvUser, "ConfigSpaceSize", Layout.cbPciCfg);
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(Layout.aBars) && RT_SUCCESS(rc); iBar++)
        if (Layout.aBars[iBar].cb)
        {
            static const char * const s_apszBarValues[] = { "Size", "IoPorts", "64Bit", "Prefetchable", "Mappable" };
            uint64_t const            auBarValues[]     =
            {
                Layout.aBars[iBar].cb,
                Layout.aBars[iBar].fIoPorts,
                Layout.aBars[iBar].f64Bit,
                Layout.aBars[iBar].fPrefetchable,
                Layout.aBars[iBar].fMappable
            };
            AssertCompile(RT_ELEMENTS(s_apszBarValues) == RT_ELEMENTS(auBarValues));
            for (uint32_t i = 0; i < RT_ELEMENTS(s_apszBarValues) && RT_SUCCESS(rc); i++)
            {
                char szName[32];
                RTStrPrintf(szName, sizeof(szName), "Bar%u%s", iBar, s_apszBarValues[i]);
                rc = pfnValue(pvUser, szName, auBarValues[i]);
            }
        }
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "RomSize", Layout.cbRom);
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "Vga", Layout.fVga);
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "Msix", Layout.fMsix);
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "MsixBar", Layout.iBarMsix);
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "IntxVectors", Layout.acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX]);
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "MsiVectors", Layout.acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX]);
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "MsixVectors", Layout.acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX]);
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "MsixTableOffset", Layout.offMsixTbl);
    if (RT_SUCCESS(rc))
        rc = pfnValue(pvUser, "MsixPbaOffset", Layout.offMsixPba);
    return rc;
}


/**
 * @interface_method_impl{PDMIPCIPASSTHROUGHPORT,pfnQueryState}
 */
static DECLCALLBACK(int) pciVfioPortQueryState(PPDMIPCIPASSTHROUGHPORT pInterface, bool *pfHotPlug, bool *pfPresent, bool *pfInUse)
{
    PVFIOPCI pThis = RT_FROM_MEMBER(pInterface, VFIOPCI, IPassthroughPort);

    /* A device which is being put into the slot or taken out of it shows as not being there. */
    bool const fPresent = !pciVfioIsOutOfService(pThis);
    *pfHotPlug = pThis->pDevInsPort != NULL;
    *pfPresent = fPresent;
    *pfInUse   =    fPresent
                 && (   !pThis->pDevInsPort
                     || devpciR3HotPlugSlotIsLinkUp(pThis->pDevInsPort));
    return VINF_SUCCESS;
}


/**
 * @interface_method_impl{PDMIBASE,pfnQueryInterface}
 */
static DECLCALLBACK(void *) pciVfioQueryInterface(PPDMIBASE pInterface, const char *pszIID)
{
    PPDMDEVINS pDevIns = RT_FROM_MEMBER(pInterface, PDMDEVINS, IBase);
    PVFIOPCI   pThis   = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PDMIBASE_RETURN_INTERFACE(pszIID, PDMIBASE, &pDevIns->IBase);
    PDMIBASE_RETURN_INTERFACE(pszIID, PDMIPCIPASSTHROUGHPORT, &pThis->IPassthroughPort);
    return NULL;
}


/**
 * Reads what the VM is to be built from for a function from the configuration,
 * for a device which isn't there when the VM starts, and checks that it makes
 * sense.  This is what pciVfioPortQueryLayout() tells for a VM which was
 * started with the device.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   pCfgLayout  The "Layout" node of the configuration of the function.
 * @param   pLayout     Where to return the layout.
 */
static int pciVfioFunLayoutFromCfg(PVFIOPCI pThis, PCVFIOPCIFUN pFun, PCFGMNODE pCfgLayout, PPCIVFIOFUNLAYOUT pLayout)
{
    PCPDMDEVHLPR3 const pHlp = pThis->pDevIns->pHlpR3;
    RT_ZERO(*pLayout);

    uint64_t u64 = 0;
    bool     f   = false;
    int rc = pHlp->pfnCFGMQueryU64Def(pCfgLayout, "ConfigSpaceSize", &u64, 256);
    pLayout->cbPciCfg = (uint32_t)RT_MIN(u64, UINT32_MAX);
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pLayout->aBars) && RT_SUCCESS(rc); iBar++)
    {
        char szName[32];
        RTStrPrintf(szName, sizeof(szName), "Bar%uSize", iBar);
        rc = pHlp->pfnCFGMQueryU64Def(pCfgLayout, szName, &pLayout->aBars[iBar].cb, 0);
        if (RT_SUCCESS(rc))
        {
            RTStrPrintf(szName, sizeof(szName), "Bar%uIoPorts", iBar);
            rc = pHlp->pfnCFGMQueryBoolDef(pCfgLayout, szName, &pLayout->aBars[iBar].fIoPorts, false);
        }
        if (RT_SUCCESS(rc))
        {
            RTStrPrintf(szName, sizeof(szName), "Bar%u64Bit", iBar);
            rc = pHlp->pfnCFGMQueryBoolDef(pCfgLayout, szName, &pLayout->aBars[iBar].f64Bit, false);
        }
        if (RT_SUCCESS(rc))
        {
            RTStrPrintf(szName, sizeof(szName), "Bar%uPrefetchable", iBar);
            rc = pHlp->pfnCFGMQueryBoolDef(pCfgLayout, szName, &pLayout->aBars[iBar].fPrefetchable, false);
        }
        if (RT_SUCCESS(rc))
        {
            RTStrPrintf(szName, sizeof(szName), "Bar%uMappable", iBar);
            rc = pHlp->pfnCFGMQueryBoolDef(pCfgLayout, szName, &pLayout->aBars[iBar].fMappable, false);
        }
    }
    if (RT_SUCCESS(rc))
        rc = pHlp->pfnCFGMQueryU64Def(pCfgLayout, "RomSize", &pLayout->cbRom, 0);
    if (RT_SUCCESS(rc))
        rc = pHlp->pfnCFGMQueryBoolDef(pCfgLayout, "Vga", &pLayout->fVga, false);
    if (RT_SUCCESS(rc))
        rc = pHlp->pfnCFGMQueryBoolDef(pCfgLayout, "Msix", &f, false);
    pLayout->fMsix = f;
    if (RT_SUCCESS(rc))
        rc = pHlp->pfnCFGMQueryU64Def(pCfgLayout, "MsixBar", &u64, UINT8_MAX);
    pLayout->iBarMsix = (uint8_t)RT_MIN(u64, UINT8_MAX);
    static const char * const s_apszIrqs[] = { "IntxVectors", "MsiVectors", "MsixVectors" };
    AssertCompile(RT_ELEMENTS(s_apszIrqs) == RT_ELEMENTS(pLayout->acIrqVectors));
    for (uint32_t i = 0; i < RT_ELEMENTS(s_apszIrqs) && RT_SUCCESS(rc); i++)
    {
        rc = pHlp->pfnCFGMQueryU64Def(pCfgLayout, s_apszIrqs[i], &u64, 0);
        pLayout->acIrqVectors[i] = (uint32_t)RT_MIN(u64, UINT32_MAX);
    }
    if (RT_SUCCESS(rc))
        rc = pHlp->pfnCFGMQueryU64Def(pCfgLayout, "MsixTableOffset", &u64, 0);
    pLayout->offMsixTbl = (uint32_t)RT_MIN(u64, UINT32_MAX);
    if (RT_SUCCESS(rc))
        rc = pHlp->pfnCFGMQueryU64Def(pCfgLayout, "MsixPbaOffset", &u64, 0);
    pLayout->offMsixPba = (uint32_t)RT_MIN(u64, UINT32_MAX);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS,
                               N_("Configuration error: Failed to read the layout of function %u (%Rrc)"), pFun->uPciFun, rc);

    /*
     * The same rules the constructor has for a device which is there, and what
     * the VMM requires of the ranges.
     */
    const char *pszWhat = NULL;
    if (   pLayout->cbPciCfg != 256
        && pLayout->cbPciCfg != 4096)
        pszWhat = "ConfigSpaceSize";
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pLayout->aBars) && !pszWhat; iBar++)
    {
        uint64_t const cb = pLayout->aBars[iBar].cb;
        if (!cb)
            continue;
        if (   !RT_IS_POWER_OF_TWO(cb)
            || (pLayout->aBars[iBar].fIoPorts
                ? cb < 4 || cb > _32K
                :    cb < 16
                  || cb > (pLayout->aBars[iBar].f64Bit ? UINT64_C(0x1000000000) : _2G)
                  || (pLayout->aBars[iBar].fMappable && (cb & GUEST_PAGE_OFFSET_MASK)))
            || (   !pLayout->aBars[iBar].fIoPorts
                && pLayout->aBars[iBar].f64Bit
                && (   iBar + 1 >= RT_ELEMENTS(pLayout->aBars)
                    || pLayout->aBars[iBar + 1].cb != 0)))
            pszWhat = "BARs";
    }
    if (   !pszWhat
        && pLayout->cbRom
        && (   !RT_IS_POWER_OF_TWO(pLayout->cbRom)
            || (pLayout->cbRom & GUEST_PAGE_OFFSET_MASK)
            || pLayout->cbRom > _256M))
        pszWhat = "RomSize";
    if (   !pszWhat
        && (   pLayout->acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX] > 1
            || pLayout->acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX]  > VBOX_MSI_MAX_ENTRIES
            || pLayout->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX] > VBOX_MSIX_MAX_ENTRIES))
        pszWhat = "interrupt vectors";
    if (   !pszWhat
        && pLayout->fMsix)
    {
        /* See pciVfioTrySetupMsix(). */
        uint32_t const cVectors = pLayout->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX];
        uint32_t const cbTbl    = cVectors * sizeof(MSIXTBLENTRY);
        uint32_t const cbPba    = RT_ALIGN_32(cVectors, 64) / 8;
        uint8_t const  iBar     = pLayout->iBarMsix;
        if (   iBar >= RT_ELEMENTS(pLayout->aBars)
            || !pLayout->aBars[iBar].cb
            || pLayout->aBars[iBar].fIoPorts
            || !cVectors
            || (pLayout->offMsixTbl & 7)
            || (pLayout->offMsixPba & 7)
            || (uint64_t)pLayout->offMsixTbl + cbTbl > pLayout->aBars[iBar].cb
            || (uint64_t)pLayout->offMsixPba + cbPba > pLayout->aBars[iBar].cb
            || (   pLayout->offMsixTbl < (uint64_t)pLayout->offMsixPba + cbPba
                && pLayout->offMsixPba < (uint64_t)pLayout->offMsixTbl + cbTbl))
            pszWhat = "MSI-X";
    }
    if (pszWhat)
        return pciVfioSetError(pThis, VERR_INVALID_PARAMETER, RT_SRC_POS,
                               N_("Configuration error: The layout of function %u is not a possible one (%s)"),
                               pFun->uPciFun, pszWhat);
    return VINF_SUCCESS;
}


/**
 * Builds the VM for a function whose device isn't there, from the layout the
 * configuration has for it.  The function starts out of service, with the
 * stand-in in the place of the device file and ordinary memory where the
 * device memory goes, like a function whose device was taken away.  See
 * pciVfioFunAttach() for how a device gets in.
 *
 * @returns VBox status code.
 * @param   pThis       The VFIO PCI device instance.
 * @param   pFun        The function.
 * @param   pPciDev     The PCI device of the function.
 * @param   pLayout     What to build the VM from.
 * @param   iPciDevNo   The PCI device number to register with.
 * @param   fExposeVga  Whether the legacy VGA ranges are to be exposed if the function has them.
 */
static int pciVfioFunConstructEmpty(PVFIOPCI pThis, PVFIOPCIFUN pFun, PPDMPCIDEV pPciDev, PCPCIVFIOFUNLAYOUT pLayout,
                                    uint32_t iPciDevNo, bool fExposeVga)
{
    PPDMDEVINS const pDevIns = pThis->pDevIns;

    /* What the constructor takes from the device otherwise. */
    pFun->cbPciCfg          = pLayout->cbPciCfg;
    pFun->cbRom             = (size_t)pLayout->cbRom;
    pFun->iBarMsix          = pLayout->iBarMsix;
    AssertCompile(sizeof(pFun->acIrqVectors) == sizeof(pLayout->acIrqVectors));
    memcpy(pFun->acIrqVectors, pLayout->acIrqVectors, sizeof(pFun->acIrqVectors));
    pFun->Layout.cbPciCfg   = pFun->cbPciCfg;
    pFun->Layout.cbRom      = pFun->cbRom;
    memcpy(pFun->Layout.acIrqVectors, pLayout->acIrqVectors, sizeof(pFun->Layout.acIrqVectors));
    pFun->Layout.iBarMsix   = pLayout->iBarMsix;
    pFun->Layout.fMsix      = pLayout->fMsix;
    if (pLayout->fMsix)
    {
        pFun->Layout.offMsixTbl = pLayout->offMsixTbl;
        pFun->Layout.cbMsixTbl  = pLayout->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX] * sizeof(MSIXTBLENTRY);
        pFun->Layout.offMsixPba = pLayout->offMsixPba;
        pFun->Layout.cbMsixPba  = RT_ALIGN_32(pLayout->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX], 64) / 8;

        /* The table and the pending bit array for the guest are there from the start, for
           whatever is put in later, see pciVfioMsixStateAlloc(). */
        int const rcAlloc = pciVfioMsixStateAlloc(pFun, pFun->Layout.cbMsixTbl, pFun->Layout.cbMsixPba);
        if (RT_FAILURE(rcAlloc))
            return pciVfioSetError(pThis, rcAlloc, RT_SRC_POS,
                                   N_("Failed to allocate the MSI-X state of function %u"), pFun->uPciFun);
    }

    /*
     * The stand-in for the device file, and a file descriptor number for the
     * function which refers to it until a device is put in.
     */
    int rc = pciVfioLnxEventfd2(0 /*uValInit*/, LNX_EFD_CLOEXEC, &pFun->iFdInert);
    if (RT_FAILURE(rc))
        return pciVfioSetError(pThis, rc, RT_SRC_POS, N_("Failed to create the file descriptor standing in for a removed device"));
    pFun->iFdVfio = fcntl(pFun->iFdInert, F_DUPFD_CLOEXEC, 0);
    if (pFun->iFdVfio == -1)
        return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                               N_("Failed to create the file descriptor standing in for a removed device"));
    pFun->iFdHeld = fcntl(pFun->iFdInert, F_DUPFD_CLOEXEC, 0);
    if (pFun->iFdHeld == -1)
        return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                               N_("Failed to create the file descriptor for holding on to a device"));
    ASMAtomicWriteBool(&pFun->fGone, true);
    ASMAtomicWriteBool(&pFun->fGoneForGuest, true);

    /*
     * The PCI device.  The guest sees nothing of it before a device is put in,
     * which is when the config space is put together.
     */
    PDMPciDevSetVendorId(pPciDev, UINT16_MAX);
    PDMPciDevSetDeviceId(pPciDev, UINT16_MAX);
    PDMPciDevSetInterruptPin(pPciDev, pLayout->acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX] ? 0x01 /* A */ : 0);
    rc = PDMDevHlpPCIRegisterEx(pDevIns, pPciDev, 0 /*fFlags*/, iPciDevNo, pFun->uPciFun, pFun->szName);
    if (RT_FAILURE(rc))
        return rc;
    rc = PDMDevHlpPCIInterceptConfigAccesses(pDevIns, pPciDev, pciVfioConfigRead, pciVfioConfigWrite);
    if (RT_FAILURE(rc))
        return rc;

    /*
     * The BARs, see pciVfioSetupBar().  Ordinary memory keeps the place for the
     * device memory of those which get mapped.
     */
    for (uint32_t iBar = 0; iBar < RT_ELEMENTS(pLayout->aBars); iBar++)
    {
        PVFIOPCIBAR pBar = &pFun->aBars[iBar];
        pBar->iPciFun = (uint8_t)pFun->uPciFun;
        if (!pLayout->aBars[iBar].cb)
            continue;

        pBar->cbRegion = pLayout->aBars[iBar].cb;
        if (pLayout->aBars[iBar].fIoPorts)
        {
            pBar->bType = 1;
            rc = PDMDevHlpPCIIORegionCreateIoEx(pDevIns, pPciDev, iBar, pBar->cbRegion,
                                                pciVfioPioWrite, pciVfioPioRead, pBar,
                                                "PIO", NULL /*paExtDescs*/, &pBar->hIoPort);
            AssertRCReturn(rc, PDMDEV_SET_ERROR(pDevIns, rc, N_("Cannot register PCI I/O region")));
        }
        else
        {
            pBar->bType  = 2;
            pBar->pvMmio = NULL;
            if (pLayout->aBars[iBar].fMappable)
            {
                void *pvMmio = mmap(NULL, pBar->cbRegion, PROT_READ | PROT_WRITE,
                                    MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1 /*fd*/, 0 /*offset*/);
                if (pvMmio == MAP_FAILED)
                    return pciVfioSetError(pThis, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                           N_("Reserving %RX64 bytes of address space for BAR%u failed with %d"),
                                           pBar->cbRegion, iBar, errno);
                pBar->pvMmio = pvMmio;
            }

            uint32_t enmAddrSpace = PCI_ADDRESS_SPACE_MEM;
            if (pLayout->aBars[iBar].f64Bit)
                enmAddrSpace |= PCI_ADDRESS_SPACE_BAR64;
            if (pLayout->aBars[iBar].fPrefetchable)
                enmAddrSpace |= PCI_ADDRESS_SPACE_MEM_PREFETCH;
            pBar->fInterceptMmio = pFun->fInterceptMmio || !pBar->pvMmio;
            pBar->enmAddrSpace   = (PCIADDRESSSPACE)enmAddrSpace;
        }
    }

    /* The legacy VGA ranges and the ROM, which is empty until a device is put in. */
    if (   fExposeVga
        && pLayout->fVga)
    {
        rc = pciVfioVgaCreateRanges(pFun, pDevIns);
        if (RT_FAILURE(rc))
            return rc;
        pFun->fVga = true;
    }
    if (pFun->cbRom)
    {
        rc = pciVfioRomCreate(pThis, pFun, pPciDev);
        if (RT_FAILURE(rc))
            return rc;
    }

    /* The eventfds for the interrupts, one for each vector of the interrupt type with the most vectors. */
    uint32_t const cMaxVectors = RT_MAX(RT_MAX(pFun->acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX],
                                               pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX]),
                                        pFun->acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX]);
    if (cMaxVectors)
    {
        pFun->paFdEvts = (int *)RTMemAlloc(cMaxVectors * sizeof(pFun->paFdEvts[0]));
        if (!pFun->paFdEvts)
            return pciVfioSetError(pThis, VERR_NO_MEMORY, RT_SRC_POS,
                                   N_("Failed to allocate memory for %u event file descriptors for interrupts"), cMaxVectors);
        for (uint32_t i = 0; i < cMaxVectors; i++)
            pFun->paFdEvts[i] = -1;
        pFun->cFdEvts = cMaxVectors;
        for (uint32_t i = 0; i < cMaxVectors; i++)
        {
            rc = pciVfioLnxEventfd2(0 /*uValInit*/, LNX_EFD_CLOEXEC | LNX_EFD_NONBLOCK, &pFun->paFdEvts[i]);
            if (RT_FAILURE(rc))
                return pciVfioSetError(pThis, rc, RT_SRC_POS,
                                       N_("Failed to create event file descriptor %u out of %u for interrupts"), i, cMaxVectors);
        }
    }

    /* The memory BARs, with the pages of the MSI-X table and pending bits trapped. */
    for (uint8_t iBar = 0; iBar < RT_ELEMENTS(pFun->aBars); iBar++)
        if (pFun->aBars[iBar].bType == 2)
        {
            rc = pciVfioBarSetupMmio(pThis, pFun, pPciDev, iBar);
            if (RT_FAILURE(rc))
                return rc;
        }

    /* The interrupt poller and what wakes it up. */
    rc = pciVfioLnxEventfd2(0 /*uValInit*/, LNX_EFD_CLOEXEC, &pFun->iFdWakeup);
    if (RT_FAILURE(rc))
        return rc;
    rc = PDMDevHlpThreadCreate(pDevIns, &pFun->pThrdIrq, pFun, pciVfioIrqPoller, pciVfioIrqPollerWakeup,
                               0 /* cbStack */, RTTHREADTYPE_IO, pFun->szName);
    AssertLogRelRCReturn(rc, rc);

    LogRel(("VFIO#%d.%u: The device isn't there or is not taken (see above), the VM is built for it from the configured layout\n",
            pThis->iInstance, pFun->uPciFun));
    return VINF_SUCCESS;
}


/**
 * @interface_method_impl{PDMDEVREG,pfnConstruct}
 */
static DECLCALLBACK(int) pciVfioConstruct(PPDMDEVINS pDevIns, int iInstance, PCFGMNODE pCfg)
{
    PDMDEV_CHECK_VERSIONS_RETURN(pDevIns);

    PVFIOPCI      pThis = PDMDEVINS_2_DATA(pDevIns, PVFIOPCI);
    PCPDMDEVHLPR3 pHlp  = pDevIns->pHlpR3;

    pThis->pDevIns          = pDevIns;
    pThis->iInstance        = iInstance;
    pThis->IommuFd.iFdIommu = -1;
    pThis->fVfioLegacy      = false;
    pThis->fVfioType1            = false;
    pThis->fAllowUnsafeInterrupts = false;
    pThis->fGuestRamMapped  = false;
    pThis->fIoasAllocated   = false;
    pThis->fSetupErrorsToLog     = false;
    pThis->hThrdWatcher     = NIL_RTTHREAD;
    pThis->iFdWatcherWakeup = -1;
    pThis->fWatcherStop     = false;
    pThis->fWatcherGo       = false;
    pThis->fVmOff           = false;
    pThis->pDevInsPort      = NULL;
    pThis->cMsGuestRelease  = 15 * RT_MS_1SEC;
    pThis->cMsErrorHold     = VFIO_PCI_ERROR_HOLD_MS_DEFAULT;
    pThis->cMsErrorHoldMax  = VFIO_PCI_ERROR_HOLD_MAX_MS_DEFAULT;
    pThis->msAttnPressed    = 0;
    pThis->fLoadReattach    = false;
    pThis->fLoadUnitSeen    = false;

    pDevIns->IBase.pfnQueryInterface       = pciVfioQueryInterface;
    pThis->IPassthroughPort.pfnQueryState  = pciVfioPortQueryState;
    pThis->IPassthroughPort.pfnAttach      = pciVfioPortAttach;
    pThis->IPassthroughPort.pfnDetach      = pciVfioPortDetach;
    pThis->IPassthroughPort.pfnQueryLayout = pciVfioPortQueryLayout;

    for (uint8_t i = 0; i < RT_ELEMENTS(pThis->aPciFuns); i++)
    {
        PVFIOPCIFUN pFun = &pThis->aPciFuns[i];

        pFun->uPciFun        = UINT32_MAX;
        pFun->iFdVfio        = -1;
        pFun->fIoasAttached  = false;
        pFun->fGone          = false;
        pFun->fGoneForGuest  = false;
        pFun->fDevMemLeft    = false;
        pFun->iFdInert       = -1;
        pFun->iFdEvtReq      = -1;
        pFun->iFdEvtErr      = -1;
        pFun->iFdHeld        = -1;
        pFun->fHeld          = false;
        pFun->msHeldSince    = 0;
        pFun->iFdWakeup      = -1;
        pFun->fVga           = false;
        pFun->fInterceptMmio = false;
        pFun->iBarMsix       = UINT8_MAX;
        pFun->offMsiCtrl     = 0;
        pFun->uIrqMode       = UINT8_MAX;
        pFun->uIrqModeCur    = UINT8_MAX;
        pFun->uIrqModeNew    = UINT8_MAX;
    }

    int rc = PDMDevHlpSetDeviceCritSect(pDevIns, PDMDevHlpCritSectGetNop(pDevIns));
    if (RT_FAILURE(rc))
        return rc;

    /* A critical section for what is done about the hot-plug capable slot.  The destructor checks whether it is there. */
    rc = RTCritSectInit(&pThis->CritSectSlot);
    if (RT_FAILURE(rc))
        return rc;

    /* The state of a device isn't saved.  The unit is there for refusing to, and for what
       saving and loading the state with an empty hot-plug capable slot takes. */
    rc = PDMDevHlpSSMRegisterEx(pDevIns, VFIO_PCI_SAVED_STATE_VERSION, 512 /*cbGuess*/, NULL /*pszBefore*/,
                                pciVfioLivePrep, NULL /*pfnLiveExec*/, NULL /*pfnLiveVote*/,
                                pciVfioSavePrep, pciVfioSaveExec, pciVfioSaveDone,
                                pciVfioLoadPrep, pciVfioLoadExec, pciVfioLoadDone);
    if (RT_FAILURE(rc))
        return rc;

    /* The management finds the interfaces of the device at LUN 0, see pciVfioQueryInterface().
       There is no driver for it to be attached. */
    PPDMIBASE pDrvBase = NULL;
    rc = PDMDevHlpDriverAttach(pDevIns, 0 /*iLun*/, &pDevIns->IBase, &pDrvBase, "Management Port");
    if (   RT_FAILURE(rc)
        && rc != VERR_PDM_NO_ATTACHED_DRIVER)
        return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                   N_("Failed to set up the LUN for the management of the passed through PCI device"));

    /*
     * Validate configuration.
     */
    if (!pHlp->pfnCFGMAreValuesValid(pCfg,
                                     "IommuPath\0"
                                     "VfioPath\0"
                                     "VfioGroupPath\0"
                                     "GuestReleaseTimeoutMs\0"
                                     "ErrorHoldMs\0"
                                     "ErrorHoldMaxMs\0"
                                     "AllowUnsafeInterrupts\0"
                                     "Fun*\0"
                                    ))
        return VERR_PDM_DEVINS_UNKNOWN_CFG_VALUES;

    /*
     * The guest memory gets mapped for the device once and has to stay where it is
     * for as long as the VM exists.  This is the case with the native execution
     * engine (KVM), where each RAM range is allocated in one piece and kept, and it
     * is not with the others, where pages are allocated and freed as the VM runs.
     */
    if (PDMDevHlpGetMainExecutionEngine(pDevIns) != VM_EXEC_ENGINE_NATIVE_API)
        return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                   N_("PCI passthrough requires the native execution engine (KVM), which this VM doesn't use. "
                                      "Select it with 'VBoxManage modifyvm --vm-execution-engine native-api'"));

    /* How long the guest gets for letting go of the device when the host wants it back. */
    uint64_t cMsGuestRelease = 0;
    rc = pHlp->pfnCFGMQueryU64Def(pCfg, "GuestReleaseTimeoutMs", &cMsGuestRelease, pThis->cMsGuestRelease);
    if (   RT_FAILURE(rc)
        || cMsGuestRelease > 5 * RT_MS_1MIN)
        return PDMDevHlpVMSetError(pDevIns, RT_FAILURE(rc) ? rc : VERR_OUT_OF_RANGE, RT_SRC_POS,
                                   N_("Configuration error: \"GuestReleaseTimeoutMs\" is not a number of milliseconds up to five minutes"));
    pThis->cMsGuestRelease = (uint32_t)cMsGuestRelease;

    /* How long a device the host reported an error of is held on to before it is let go of, and
       how long at most when it doesn't answer.  The destructor waits for the first to be up. */
    uint64_t cMsErrorHold = 0;
    rc = pHlp->pfnCFGMQueryU64Def(pCfg, "ErrorHoldMs", &cMsErrorHold, VFIO_PCI_ERROR_HOLD_MS_DEFAULT);
    if (   RT_FAILURE(rc)
        || cMsErrorHold > 10 * RT_MS_1SEC)
        return PDMDevHlpVMSetError(pDevIns, RT_FAILURE(rc) ? rc : VERR_OUT_OF_RANGE, RT_SRC_POS,
                                   N_("Configuration error: \"ErrorHoldMs\" is not a number of milliseconds up to ten seconds"));
    uint64_t cMsErrorHoldMax = 0;
    rc = pHlp->pfnCFGMQueryU64Def(pCfg, "ErrorHoldMaxMs", &cMsErrorHoldMax,
                                  RT_MAX(cMsErrorHold, VFIO_PCI_ERROR_HOLD_MAX_MS_DEFAULT));
    if (   RT_FAILURE(rc)
        || cMsErrorHoldMax < cMsErrorHold
        || cMsErrorHoldMax > 5 * RT_MS_1MIN)
        return PDMDevHlpVMSetError(pDevIns, RT_FAILURE(rc) ? rc : VERR_OUT_OF_RANGE, RT_SRC_POS,
                                   N_("Configuration error: \"ErrorHoldMaxMs\" is not a number of milliseconds from \"ErrorHoldMs\" up to five minutes"));
    pThis->cMsErrorHold    = (uint32_t)cMsErrorHold;
    pThis->cMsErrorHoldMax = (uint32_t)cMsErrorHoldMax;

    /* Whether a device is taken from a host which is set to hand out devices without interrupt remapping. */
    rc = pHlp->pfnCFGMQueryBoolDef(pCfg, "AllowUnsafeInterrupts", &pThis->fAllowUnsafeInterrupts, false);
    if (RT_FAILURE(rc))
        return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                   N_("Configuration error: Querying \"AllowUnsafeInterrupts\" failed"));

    rc = pciVfioConfigureAccess(pDevIns, pThis, pHlp, pCfg);
    if (RT_FAILURE(rc))
        return rc;

    /* Initialize available functions. */
    uint32_t iPciDevNo    = PDMPCIDEVREG_DEV_NO_FIRST_UNUSED;
    bool     fMultiFn     = false;
    uint32_t cFunsPresent = 0;
    uint32_t cFunsAbsent  = 0;
    bool     fFunsRefused = false;
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
    {
        PVFIOPCIFUN pFun    = &pThis->aPciFuns[iPciFun];
        PPDMPCIDEV  pPciDev = pDevIns->apPciDevs[iPciFun];
        PDMPCIDEV_ASSERT_VALID(pDevIns, pPciDev);

        /* Query per port configuration options if available. */
        PCFGMNODE pCfgFun = pHlp->pfnCFGMGetChildF(pCfg, "Fun%u", iPciFun);
        if (!pCfgFun)
            continue;

        if (iPciFun > 0)
            fMultiFn = true;

        pFun->uPciFun = iPciFun;
        RTStrPrintf(pFun->szName, sizeof(pFun->szName), "VFIO#%u.%u", pThis->iInstance, iPciFun);

        /*
         * Validate configuration.
         */
        if (!pHlp->pfnCFGMAreValuesValid(pCfgFun,
                                         "VfioPath\0"
                                         "ExposeVga\0"
                                         "InterceptMmio\0"
                                         "HostAddress\0"
                                         "SkipHostAddressCheck\0"
                                        ))
            return VERR_PDM_DEVINS_UNKNOWN_CFG_VALUES;

        rc = pHlp->pfnCFGMQueryBoolDef(pCfgFun, "InterceptMmio", &pFun->fInterceptMmio, false);
        if (RT_FAILURE(rc))
            return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                       N_("Configuration error: Querying \"InterceptMmio\" failed"));

        bool fVga = false;
        rc = pHlp->pfnCFGMQueryBoolDef(pCfgFun, "ExposeVga", &fVga, false);
        if (RT_FAILURE(rc))
            return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                       N_("Configuration error: Querying \"ExposeVga\" failed"));

        rc = pHlp->pfnCFGMQueryBoolDef(pCfgFun, "SkipHostAddressCheck", &pFun->fSkipHostAddressCheck, false);
        if (RT_FAILURE(rc))
            return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                       N_("Configuration error: Querying \"SkipHostAddressCheck\" failed"));

        /*
         * A device which isn't there can be put in later if it is in a hot-plug capable
         * slot and if the configuration says what to build the VM from.
         */
        PCFGMNODE const pCfgLayout = pHlp->pfnCFGMGetChildF(pCfgFun, "Layout");
        pThis->fSetupErrorsToLog = pCfgLayout != NULL;
        rc = pciVfioFunOpen(pThis, pFun, pCfgFun, &pFun->iFdVfio);
        pThis->fSetupErrorsToLog = false;
        if (RT_FAILURE(rc))
        {
            if (!pCfgLayout)
                return rc;
            if (rc == VERR_PERMISSION_DENIED)
                fFunsRefused = true;

            PCIVFIOFUNLAYOUT Layout;
            rc = pciVfioFunLayoutFromCfg(pThis, pFun, pCfgLayout, &Layout);
            if (RT_SUCCESS(rc))
                rc = pciVfioFunConstructEmpty(pThis, pFun, pPciDev, &Layout, iPciDevNo, fVga);
            if (RT_FAILURE(rc))
                return rc;
            cFunsAbsent++;
            iPciDevNo = PDMPCIDEVREG_DEV_NO_SAME_AS_PREV;
            continue;
        }
        cFunsPresent++;

        struct vfio_device_info DevInfo;
        DevInfo.argsz = sizeof(DevInfo);
        int rcLnx = ioctl(pFun->iFdVfio, VFIO_DEVICE_GET_INFO, &DevInfo);
        if (rcLnx == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Getting device information of opened VFIO device failed with %d"), errno);

        LogRel(("VFIO#%d.%u: Info flags:       %#RX32\n"
                "VFIO#%d.%u: Info num_regions: %#RU32\n"
                "VFIO#%d.%u: Info num_irqs:    %#RU32\n"
                "VFIO#%d.%u: Info cap_offset:  %#RX32\n",
                iInstance, iPciFun, DevInfo.flags,
                iInstance, iPciFun, DevInfo.num_regions,
                iInstance, iPciFun, DevInfo.num_irqs,
                iInstance, iPciFun, DevInfo.cap_offset));

        if (!(DevInfo.flags & VFIO_DEVICE_FLAGS_PCI))
            return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                       N_("VFIO device is not a PCI/PCI Express device. This configuration is not supported"));
        if (!(DevInfo.flags & VFIO_DEVICE_FLAGS_RESET))
            LogRel(("VFIO#%d.%u: The function can't be reset on its own, a reset is going to affect everything on its bus\n",
                    iInstance, iPciFun));

        /* Setup access to the PCI config space first. */
        struct vfio_region_info RegionInfo;
        rc = pciVfioQueryRegionInfo(pThis, pFun, VFIO_PCI_CONFIG_REGION_INDEX, &RegionInfo);
        if (RT_FAILURE(rc))
            return rc;

        if (   (RegionInfo.flags & (VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE))
            != (VFIO_REGION_INFO_FLAG_READ | VFIO_REGION_INFO_FLAG_WRITE))
            return PDMDevHlpVMSetError(pDevIns, VERR_INVALID_STATE, RT_SRC_POS,
                                       N_("The PCI config region is not marked as read/write as expected"));

        pFun->offPciCfg = RegionInfo.offset;
        pFun->cbPciCfg  = RegionInfo.size;

        /* Setup the PCI config space. */
        rc = pciVfioCfgSpaceSetup(pFun, pPciDev);
        if (RT_FAILURE(rc))
            return rc;

        LogRel(("VFIO#%d.%u: Attached PCI device %04x:%04x\n", iInstance, iPciFun,
                PDMPciDevGetVendorId(pPciDev), PDMPciDevGetDeviceId(pPciDev)));

        /* Attach the device. */
        rc = PDMDevHlpPCIRegisterEx(pDevIns, pPciDev, 0 /*fFlags*/, iPciDevNo, iPciFun, pFun->szName);
        if (RT_FAILURE(rc))
            return rc;

        rc = PDMDevHlpPCIInterceptConfigAccesses(pDevIns, pPciDev, pciVfioConfigRead, pciVfioConfigWrite);
        if (RT_FAILURE(rc))
            return rc;

        /* Set up BAR0 through BAR5. */
        static uint32_t s_aVfioPciRegions[] =
        {
            VFIO_PCI_BAR0_REGION_INDEX,
            VFIO_PCI_BAR1_REGION_INDEX,
            VFIO_PCI_BAR2_REGION_INDEX,
            VFIO_PCI_BAR3_REGION_INDEX,
            VFIO_PCI_BAR4_REGION_INDEX,
            VFIO_PCI_BAR5_REGION_INDEX
        };

        for (uint32_t i = 0; i < RT_ELEMENTS(s_aVfioPciRegions); i++)
        {
            rc = pciVfioSetupBar(pThis, pFun, pDevIns, pPciDev, i, s_aVfioPciRegions[i]);
            if (RT_FAILURE(rc))
                return rc;
        }

        /* A device which the host does not have set up is of no use to a guest. */
        rc = pciVfioFunCheckHostAddresses(pThis, pFun);
        if (RT_FAILURE(rc))
            return rc;

        uint8_t bClassBase = PDMPciDevGetByte(pPciDev, VBOX_PCI_CLASS_BASE);
        uint8_t bClassSub  = PDMPciDevGetByte(pPciDev, VBOX_PCI_CLASS_SUB);
        if (   fVga
            && bClassBase == VBOX_PCI_CLASS_DISPLAY
            && bClassSub  == VBOX_PCI_SUB_DISPLAY_VGA)
        {
            rc = pciVfioSetupVga(pThis, pFun, pDevIns);
            if (RT_FAILURE(rc))
                return rc;
        }
        else
            pFun->fVga = false;

        rc = pciVfioSetupRom(pThis, pFun, pPciDev, pDevIns);
        if (RT_FAILURE(rc))
            return rc;

        /* Query the supported interrupt types now. */
        static uint32_t s_aVfioPciIrqs[] =
        {
            VFIO_PCI_INTX_IRQ_INDEX,
            VFIO_PCI_MSI_IRQ_INDEX,
            VFIO_PCI_MSIX_IRQ_INDEX
        };

        for (uint32_t i = 0; i < RT_ELEMENTS(s_aVfioPciIrqs); i++)
        {
            uint32_t const uIrq = s_aVfioPciIrqs[i];
            rc = pciVfioQueryIrqInfo(pThis, pFun, uIrq, &pFun->acIrqVectors[i]);
            if (RT_FAILURE(rc))
                return rc;
        }

        /* The numbers come from the device, make sure they are something we can deal with. */
        if (   pFun->acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX] > 1
            || pFun->acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX]  > VBOX_MSI_MAX_ENTRIES
            || pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX] > VBOX_MSIX_MAX_ENTRIES)
            return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                       N_("The device has more interrupt vectors than supported (INTx: %u, MSI: %u, MSI-X: %u)"),
                                       pFun->acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX], pFun->acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX],
                                       pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX]);

        /*
         * Pre create the event file descriptors to not risk running out of file descriptors
         * while the VM is running.
         */
        uint32_t const cMaxVectors = RT_MAX(RT_MAX(pFun->acIrqVectors[VFIO_PCI_MSI_IRQ_INDEX],
                                                   pFun->acIrqVectors[VFIO_PCI_MSIX_IRQ_INDEX]),
                                            pFun->acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX]);
        if (cMaxVectors)
        {
            pFun->paFdEvts = (int *)RTMemAlloc(cMaxVectors * sizeof(pFun->paFdEvts[0]));
            if (!pFun->paFdEvts)
                return PDMDevHlpVMSetError(pDevIns, VERR_NO_MEMORY, RT_SRC_POS,
                                           N_("Failed to allocate memory for %u event file descriptors for interrupts"),
                                           cMaxVectors);
            for (uint32_t i = 0; i < cMaxVectors; i++)
                pFun->paFdEvts[i] = -1;
            pFun->cFdEvts = cMaxVectors;
        }

        for (uint32_t i = 0; i < cMaxVectors; i++)
        {
            rc = pciVfioLnxEventfd2(0 /*uValInit*/, LNX_EFD_CLOEXEC | LNX_EFD_NONBLOCK, &pFun->paFdEvts[i]);
            if (RT_FAILURE(rc))
                return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                           N_("Failed to create event file descriptor %u out of %u for interrupts"),
                                           i, cMaxVectors);
        }

        /* Parse the capability lists now. */
        rc = pciVfioCfgSpaceParseCapabilities(pThis, pFun, pPciDev);
        if (RT_FAILURE(rc))
            return rc;

        if (pFun->cbPciCfg == 4096)
        {
            rc = pciVfioCfgSpaceParseExtCapabilities(pThis, pFun, pPciDev);
            if (RT_FAILURE(rc))
                return rc;
        }

        /* What the VM is built from: the memory BARs are split by it, and a device which gets
           put in later is compared with it. */
        pFun->Layout.cbPciCfg   = pFun->cbPciCfg;
        pFun->Layout.cbRom      = pFun->cbRom;
        AssertCompile(sizeof(pFun->Layout.acIrqVectors) == sizeof(pFun->acIrqVectors));
        memcpy(pFun->Layout.acIrqVectors, pFun->acIrqVectors, sizeof(pFun->Layout.acIrqVectors));
        pFun->Layout.iBarMsix   = pFun->iBarMsix;
        pFun->Layout.fMsix      = pFun->offMsixCtrl != 0;
        pFun->Layout.offMsixTbl = pFun->offMsixTbl;
        pFun->Layout.cbMsixTbl  = pFun->cbMsixTbl;
        pFun->Layout.offMsixPba = pFun->offMsixPba;
        pFun->Layout.cbMsixPba  = pFun->cbMsixPba;

        /* Create the MMIO region mappings now. */
        for (uint8_t i = 0; i < RT_ELEMENTS(pFun->aBars); i++)
        {
            /* PIO regions were created before. */
            if (pFun->aBars[i].bType == 2)
            {
                rc = pciVfioBarSetupMmio(pThis, pFun, pPciDev, i);
                if (RT_FAILURE(rc))
                    return rc;
            }
        }

        /* Create wakeup eventfd for IRQ poller. */
        rc = pciVfioLnxEventfd2(0 /*uValInit*/, LNX_EFD_CLOEXEC, &pFun->iFdWakeup);
        if (RT_FAILURE(rc))
            return rc;

        /* Spin up the interrupt poller. */
        char szDev[64];
        RT_ZERO(szDev);
        RTStrPrintf(szDev, sizeof(szDev), "VFIO#%u.%u", iInstance, iPciFun);
        rc = PDMDevHlpThreadCreate(pDevIns, &pFun->pThrdIrq, pFun, pciVfioIrqPoller, pciVfioIrqPollerWakeup,
                                   0 /* cbStack */, RTTHREADTYPE_IO, szDev);
        AssertLogRelRCReturn(rc, rc);

        /* SR-IOV devices don't offer INTx. */
        if (pFun->acIrqVectors[VFIO_PCI_INTX_IRQ_INDEX])
        {
            PDMPciDevSetInterruptPin(pPciDev, 0x01); /* A */

            rc = pciVfioIrqReconfigure(pThis, pFun, VFIO_PCI_INTX_IRQ_INDEX, 1 /*cVectors*/);
            if (RT_FAILURE(rc))
                return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                           N_("Failed to set initial interrupt mode to INTx"));
        }
        else
            PDMPciDevSetInterruptPin(pPciDev, 0);

        /* Apply any quirks for the function. */
        rc = pciVfioQuirkApply(pThis, pFun);
        if (RT_FAILURE(rc))
            return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS, N_("Applying quirk for device failed"));

        /*
         * For the host taking the device back while the VM exists: what takes the place
         * of the device file then, and the notifications telling that it is time.
         */
        rc = pciVfioLnxEventfd2(0 /*uValInit*/, LNX_EFD_CLOEXEC, &pFun->iFdInert);
        if (RT_FAILURE(rc))
            return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                       N_("Failed to create the file descriptor standing in for a removed device"));
        pFun->iFdHeld = fcntl(pFun->iFdInert, F_DUPFD_CLOEXEC, 0);
        if (pFun->iFdHeld == -1)
            return PDMDevHlpVMSetError(pDevIns, RTErrConvertFromErrno(errno), RT_SRC_POS,
                                       N_("Failed to create the file descriptor for holding on to a device"));
        rc = pciVfioNotifierSetup(pThis, pFun, VFIO_PCI_REQ_IRQ_INDEX, &pFun->iFdEvtReq);
        if (RT_SUCCESS(rc))
            rc = pciVfioNotifierSetup(pThis, pFun, VFIO_PCI_ERR_IRQ_INDEX, &pFun->iFdEvtErr);
        if (RT_FAILURE(rc))
            return rc;
        if (pFun->iFdEvtReq == -1)
            LogRel(("VFIO#%d.%u: The host can't tell when it wants the device back, removing it while the VM exists is going to block on the host\n",
                    iInstance, iPciFun));

        /* Subsequent function should use the same major as the previous one. */
        iPciDevNo = PDMPCIDEVREG_DEV_NO_SAME_AS_PREV;
    }

    /* One device, which is there or not. */
    if (cFunsPresent && cFunsAbsent)
        return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                   N_("Some functions of the PCI device to pass through are there and others are not"));

    /* The thread watching the notifications of the host about the functions. */
    rc = pciVfioLnxEventfd2(0 /*uValInit*/, LNX_EFD_CLOEXEC, &pThis->iFdWatcherWakeup);
    if (RT_FAILURE(rc))
        return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS, N_("Failed to create the event file descriptor of the watcher thread"));
    rc = RTThreadCreateF(&pThis->hThrdWatcher, pciVfioWatcherThread, pThis, 0 /*cbStack*/, RTTHREADTYPE_IO,
                         RTTHREADFLAGS_WAITABLE, "VFIO#%uW", iInstance);
    if (RT_FAILURE(rc))
    {
        pThis->hThrdWatcher = NIL_RTTHREAD;
        return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS, N_("Failed to create the watcher thread"));
    }

    /*
     * Behind a root port with a hot-plug capable slot the device is what is in the
     * slot.  This is the last thing which can fail, as the port keeps what it is told.
     */
    for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        if (pThis->aPciFuns[iPciFun].iFdVfio != -1)
        {
            PPDMDEVINS const pDevInsPort = devpciR3HotPlugSlotFind(pDevIns, pDevIns->apPciDevs[iPciFun]);
            if (pDevInsPort)
            {
                rc = devpciR3HotPlugSlotRegisterClient(pDevInsPort, pDevIns, pciVfioSlotLinkChanged, cFunsAbsent == 0 /*fPresent*/);
                if (RT_FAILURE(rc))
                    return PDMDevHlpVMSetError(pDevIns, rc, RT_SRC_POS,
                                               N_("The hot-plug capable slot the passed through PCI device is configured "
                                                  "to be in is taken by another device"));
                pThis->pDevInsPort = pDevInsPort;
                LogRel(("VFIO#%d: The device is in the hot-plug capable slot of PCI bridge #%u\n", iInstance, pDevInsPort->iInstance));
            }
            break;
        }

    if (   cFunsAbsent
        && !pThis->pDevInsPort)
    {
        if (fFunsRefused)
            return PDMDevHlpVMSetError(pDevIns, VERR_PERMISSION_DENIED, RT_SRC_POS,
                                       N_("The PCI device to pass through is not taken from this host, the log says why. "
                                          "The VM can start without it only if it is configured to be in a hot-plug "
                                          "capable slot"));
        return PDMDevHlpVMSetError(pDevIns, VERR_NOT_SUPPORTED, RT_SRC_POS,
                                   N_("The PCI device to pass through isn't there. The VM can start without it only "
                                      "if it is configured to be in a hot-plug capable slot"));
    }

    /* Need to fixup the header type for all functions. */
    if (fMultiFn)
    {
        for (uint8_t iPciFun = 0; iPciFun < RT_ELEMENTS(pThis->aPciFuns); iPciFun++)
        {
            PPDMPCIDEV  pPciDev = pDevIns->apPciDevs[iPciFun];

            uint8_t const u8HdrType = PDMPciDevGetHeaderType(pPciDev);
            PDMPciDevSetHeaderType(pPciDev, u8HdrType | RT_BIT(7));
        }
    }

    /* The watcher thread starts its work, with everything in place it goes by. */
    ASMAtomicWriteBool(&pThis->fWatcherGo, true);
    uint64_t const uOne      = 1;
    ssize_t const  cbWritten = write(pThis->iFdWatcherWakeup, &uOne, sizeof(uOne));
    RT_NOREF(cbWritten);

    pThis->fSetupErrorsToLog = true;
    return rc;
}


/**
 * The device registration structure.
 */
const PDMDEVREG g_DevicePciVfio =
{
    /* .u32Version = */             PDM_DEVREG_VERSION,
    /* .uReserved0 = */             0,
    /* .szName = */                 "pci-vfio",
    /* .fFlags = */                 PDM_DEVREG_FLAGS_DEFAULT_BITS | PDM_DEVREG_FLAGS_NEW_STYLE,
    /* .fClass = */                 PDM_DEVREG_CLASS_HOST_DEV,
    /* .cMaxInstances = */          ~0U,
    /* .uSharedVersion = */         42,
    /* .cbInstanceShared = */       sizeof(VFIOPCI),
    /* .cbInstanceCC = */           0,
    /* .cbInstanceRC = */           0,
    /* .cMaxPciDevices = */         8,
    /* .cMaxMsixVectors = */        VBOX_MSIX_MAX_ENTRIES,
    /* .pszDescription = */         "PCI passthrough through VFIO",
#if defined(IN_RING3)
    /* .pszRCMod = */               "",
    /* .pszR0Mod = */               "",
    /* .pfnConstruct = */           pciVfioConstruct,
    /* .pfnDestruct = */            pciVfioDestruct,
    /* .pfnRelocate = */            NULL,
    /* .pfnMemSetup = */            NULL,
    /* .pfnPowerOn = */             NULL,
    /* .pfnReset = */               pciVfioReset,
    /* .pfnSuspend = */             NULL,
    /* .pfnResume = */              NULL,
    /* .pfnAttach = */              NULL,
    /* .pfnDetach = */              NULL,
    /* .pfnQueryInterface = */      NULL,
    /* .pfnInitComplete = */        pciVfioInitComplete,
    /* .pfnPowerOff = */            pciVfioPowerOff,
    /* .pfnSoftReset = */           NULL,
    /* .pfnReserved0 = */           NULL,
    /* .pfnReserved1 = */           NULL,
    /* .pfnReserved2 = */           NULL,
    /* .pfnReserved3 = */           NULL,
    /* .pfnReserved4 = */           NULL,
    /* .pfnReserved5 = */           NULL,
    /* .pfnReserved6 = */           NULL,
    /* .pfnReserved7 = */           NULL,
#elif defined(IN_RING0)
    /* .pfnEarlyConstruct = */      NULL,
    /* .pfnConstruct = */           NULL,
    /* .pfnDestruct = */            NULL,
    /* .pfnFinalDestruct = */       NULL,
    /* .pfnRequest = */             NULL,
    /* .pfnReserved0 = */           NULL,
    /* .pfnReserved1 = */           NULL,
    /* .pfnReserved2 = */           NULL,
    /* .pfnReserved3 = */           NULL,
    /* .pfnReserved4 = */           NULL,
    /* .pfnReserved5 = */           NULL,
    /* .pfnReserved6 = */           NULL,
    /* .pfnReserved7 = */           NULL,
#elif defined(IN_RC)
    /* .pfnConstruct = */           NULL,
    /* .pfnReserved0 = */           NULL,
    /* .pfnReserved1 = */           NULL,
    /* .pfnReserved2 = */           NULL,
    /* .pfnReserved3 = */           NULL,
    /* .pfnReserved4 = */           NULL,
    /* .pfnReserved5 = */           NULL,
    /* .pfnReserved6 = */           NULL,
    /* .pfnReserved7 = */           NULL,
#else
# error "Not in IN_RING3, IN_RING0 or IN_RC!"
#endif
    /* .u32VersionEnd = */          PDM_DEVREG_VERSION
};

#endif /* !VBOX_DEVICE_STRUCT_TESTCASE */

