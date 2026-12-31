# Status

Updated: 2026-12-31

## Where things are

| Item | Value |
|------|-------|
| Upstream base | `main` @ `9bdaee97`, merged on 2026-12-21 (`86d19210` from 2026-12-11 until then). For the 7.2 line `VBox-7.2` @ `a6196b10`, which is upstream's release 7.2.24 of 2026-12-15, merged on 2026-12-21 (`3ae61806` until then); for the 7.1 line `VBox-7.1` @ `e307f442`, where upstream left it, with the changes of the release which have code there picked on top. The branches have all of it since 2026-12-21, the one for 7.1 with the KVM backend excepted, which waits for its run of the simulation, see "What upstream has since 2026-12-12, not merged" and "Release 7.2.24 of upstream" |
| Branch of the merge request | `pci-passthrough-hotplug-v1` @ `67b9f7f8`: 66 commits of this work. 65 of them (the last `3bd46195`) are below the two merges of upstream's `main`, of 2026-12-11 and of 2026-12-21, see "What upstream has since October, merged" and "Release 7.2.24 of upstream". One is on top of them, written on 2026-12-21 and on the branch since 2026-12-22: the device takes no function from a host which is set to go on without interrupt remapping, see the list of what is left under "A reading of the whole device for security". The last six of the 65 are of 2026-12-14 and about the root port, which tells the guest of one thing after the other and shows a device only when the guest has taken note of the last one going, see "The port tells of one thing after the other" under "The host going to sleep with a device in a VM". The six before them are of 2026-12-05 and came of two readers going through the whole device before the hardware test, see "A reading of the whole device for security". The one before them is of 2026-12-04: once a VM is powered off nobody is told or asked about the slot and nothing is asked of an EMT, and the destructor waits for the watcher thread for as long as it takes, see "The end of a VM, and a device which goes at that moment". The one before it is of 2026-11-28 and in the testcase only: its random test of the slot runs a second time, with a device held on to after an error. The two before it are of 2026-11-27: a device the host reported an error of is held on to until the host has reset it, where it was let go of at once, and a device which was pulled is told by a register the host passes on to it. The one before them is of the same day: a device which has lost its addresses on the host, as a reset of its bus can leave it, is refused when it is opened, with words for what gets them back. For the three see "A drive which Windows does not start after an error the host takes for fatal". The two before them are of the same day: a kernel which gives no legacy VGA ranges for a device is told as that, and the testcase has a graphics device with these ranges in the slot, see "A graphics card with its legacy VGA ranges in the slot". The two before them are of 2026-11-26 and in Main, which is code of upstream: the VM process ends and VirtualBox knows that the VM is off when a frontend is told to end with a device of the host in the VM, see "Who waits for whom, in Main and in the root port". The five before them are of 2026-11-25 and came of a second reading of four commits and of the reading of what came of that, see "A second reader for four later commits": the PCI lock where a function goes away for the guest and the lock of the slot where a live state is refused, each with a test, and what the log and some comments say. The one before them is in the testcase only, which waits for the slot to be told that it is empty, see "A check of the testcase which came too early". The one before it has the device not ask a function which is out of service, in since 2026-11-24, see "VMs with the sanitizers". The one before it is INTx, in since 2026-11-22, see "INTx (WP8)". The two before that are for hosts with KVM and not about the device (a timer notification which was missed, level-triggered interrupts after a saved state was loaded), in since 2026-11-19, see runs 227 to 233 |
| Branch the runs were made on | `scratch/timer-wakeup` @ `f563e7f8`, the commit which is the head of the merge request; before the two commits `scratch/quiet-reset` @ `dd43ddf3` |
| Branches for the maintenance lines | `pci-passthrough-hotplug-7.2` and `-7.1`: the work on those lines, built and tested, without an execution engine for it. `pci-passthrough-hotplug-7.2-kvm` and `-7.1-kvm`: the same with the KVM backend of Cyberus Technology, on which the simulation runs the device. See "The maintenance branches" |
| Old code branch | `pci-passthrough-hotplug` @ `c5cc9847`, no longer moved |
| Notes and CI branch | `meta` (this branch, default branch of the fork) |
| Merge request | [#1](https://github.com/MarquisDeGris/virtualbox/pull/1), inside this fork, marked ready for the hardware test: WP0 to WP7 |
| Merge requests for the released lines | [#2](https://github.com/MarquisDeGris/virtualbox/pull/2): `pci-passthrough-hotplug-7.2-kvm` against `VBox-7.2`. [#3](https://github.com/MarquisDeGris/virtualbox/pull/3): `backports-7.1` against `VBox-7.1`, nothing of the passthrough work, what the 7.2 line received and 7.1 did not. [#4](https://github.com/MarquisDeGris/virtualbox/pull/4): `pci-passthrough-hotplug-7.1-kvm` against `VBox-7.1` |
| Merge requests for requests of the upstream tracker | [#5](https://github.com/MarquisDeGris/virtualbox/pull/5): `feat/modifyvm-graphics-order` against `main`. [#6](https://github.com/MarquisDeGris/virtualbox/pull/6): `feat/doc-3d-object-memory` against `main`. [#8](https://github.com/MarquisDeGris/virtualbox/pull/8): `feat/nvram-firmware-setup` against `main`. [#9](https://github.com/MarquisDeGris/virtualbox/pull/9): `fix/doc-modifymedium-compact` against `main`, for a report and not a request. [#10](https://github.com/MarquisDeGris/virtualbox/pull/10): `feat/gim-kvm-clock-option` against `main`. [#11](https://github.com/MarquisDeGris/virtualbox/pull/11): `feat/autorun-x-terminal-emulator` against `main`. [#12](https://github.com/MarquisDeGris/virtualbox/pull/12): `feat/doc-log-time-stamps` against `main`. [#13](https://github.com/MarquisDeGris/virtualbox/pull/13): `feat/guestinfo-net-ipv6` against `main`, since 2026-12-21. [#14](https://github.com/MarquisDeGris/virtualbox/pull/14): `doc/usb-port-count` against `main`, and [#15](https://github.com/MarquisDeGris/virtualbox/pull/15): `doc/dbgf-plug-in` against `main`, both texts and both since 2026-12-21. [#16](https://github.com/MarquisDeGris/virtualbox/pull/16): `fix/vmsvga-timestamp-query-reuse` against `main`, for a report of another reporter, since 2026-12-22. Nothing of the passthrough work in any of them. See "Requests from the tracker of upstream" |
| Issues in the tracker of upstream | [999](https://github.com/VirtualBox/virtualbox/issues/999): the work, since 2026-11-23. [1008](https://github.com/VirtualBox/virtualbox/issues/1008): two things read in the interrupt code of `main`, not tried. [1009](https://github.com/VirtualBox/virtualbox/issues/1009): two defects of Main, shown with `main` as it is, with the two commits which put them right. Both since 2026-11-26. [1012](https://github.com/VirtualBox/virtualbox/issues/1012): the timers of the KVM backend of `main`, which make a Linux guest without `kvm-clock` slow, shown with `main` as it is, since 2026-11-27. [1013](https://github.com/VirtualBox/virtualbox/issues/1013): what a VM with `ExposeVga` says on a host whose kernel gives no legacy VGA ranges away, shown with `main` as it is, since 2026-11-27. [1035](https://github.com/VirtualBox/virtualbox/issues/1035): where the EFI firmware puts BARs of 64 bits, against the window the ACPI tables give the root bus, and [1036](https://github.com/VirtualBox/virtualbox/issues/1036): the set-up of the PCI buses for BIOS firmware, which does not reach the bridges; both shown with `main` as it is, since 2026-12-06 |
| Throwaway branches | `scratch/*` (tests against the unmodified device, used as evidence) |

## Current step

WP2 (hardening), WP3 (removal of the device on the host), WP4 (saved state:
refused while the device is in the VM, possible while the hot-plug slot is
empty), WP5 (hot-plug slot in the root port, ACPI), WP6 (the passthrough
device in the slot) and WP7 (the management in Main and `VBoxManage`) are
done: the guest is asked before a device is taken out of the slot, a device
can be put into the empty slot while the VM runs, the VM can start with an
empty slot, its state can be saved and loaded while the slot is empty, and
`VBoxManage controlvm` puts a device in and takes it out. The testcase has
56 tests and three random tests and runs clean with AddressSanitizer,
LeakSanitizer and UndefinedBehaviorSanitizer (runs 232 and 233, and
runs 262 and 263 on the branches for the released lines). Main and
`VBoxManage` are built, and since 2026-11-17 a simulation runs all of it
with a Linux guest and an emulated device behind an emulated IOMMU: 80
checks, all pass (run 232; run 224, which fails if one does, for the head
before the last two commits), see the next section. Windows Server has
been through the hot-plug capable slot while it is empty: 27 checks, all
pass (runs 230 to 232). The hardware test, which needs a person with the
hardware, has not been done; the merge request is marked ready for it,
see "Ready for the hardware test" below.

Since 2026-11-19 the work goes on with what comes after the hardware
test without waiting for it: there is time for development now and
there will not be later. Nothing is written down as tested on hardware
because of that. First of it: the same work on the maintenance lines 7.2
and 7.1, see "The maintenance branches". On those lines the simulation
runs with the KVM backend of Cyberus Technology, and every check of it
passes on both (runs 253 and 254, 150 checks each, and on 7.1 run 258
with 155 and run 259 with 172, on 7.2 run 261 with 172): the Linux guest
with the device, and Windows, which takes a drive of the host in the
hot-plug capable slot, lets go of it and takes it again. In one earlier
run Windows stopped after letting go of the drive, which is not
understood yet (run 251). The branches for 7.1 also have what the 7.2
line received after upstream ended its support for 7.1, see "The 7.1
line and what the 7.2 line received after it"; that is on a branch of
its own as well, `backports-7.1`.

### Installation and the simulation, from 16 November

A check of what was delivered found two gaps. Nothing said how to build
and install the branch and how to prepare the host: that is
[INSTALL.md](INSTALL.md) now. And the README still called the work a draft
in an early state.

The system simulation (T4), which had been dropped on 2026-11-15, is being
set up after all: it is the one thing without hardware which shows the
code at work instead of compiled, with the real VMM, a real kernel
interface, a guest operating system, Main and `VBoxManage`. The flavor
`sim` of the workflow runs the VirtualBox it has built with a small Linux
guest (`sim/` on this branch):

1. On the runner itself, which has KVM and no IOMMU: a VM without anything
   of this work, and a VM with an empty hot-plug capable slot, including
   its saved state.
2. In a virtual machine standing in for a host, with an emulated IOMMU and
   an emulated NVMe drive behind a PCIe root port: the drive is bound to
   `vfio-pci` there and VirtualBox passes it on to its guest, which reads
   from it and writes to it. Then what the hardware test asks for as far
   as it goes without hardware: pause and resume, the refused saved state,
   `unplugpci` and `plugpci` with the guest being asked and without, the
   host asking for the device back, a start without the device, a saved
   state with the empty slot.

The first runs are for setting this up and do not fail on what they find
(`sim_strict: no`).

**Run 220, the first one** (2026-11-16, head of the merge request):

The first part did everything it was to do. This is the first time the
code ran in a VM, and the first time Main and `VBoxManage` ran at all:

| What | Result |
|------|--------|
| VirtualBox from the build directory, no kernel module of VirtualBox loaded | works; `VBoxManage`, `VBoxSVC`, `VBoxHeadless` |
| A VM without anything of this work (ICH9, EFI, KVM) | boots the guest in 11 seconds; the root bridge is `PNP0A03` and the guest is not given PCIe hot-plug, as before |
| A VM configured for a device which is not there, with hot-plug | starts with the layout from the extra data; the guest finds `PNP0A08`, `_OSC: OS now controls [PCIeHotplug SHPCHotplug PME AER PCIeCapability]`, and its driver takes the slot: `pciehp: Slot #1 AttnBtn+ PwrCtrl+ MRL- AttnInd+ PwrInd+ HotPlug+ Surprise+ Interlock- NoCompl- IbPresDis- LLActRep+`; the slot is empty; no complaint of the guest kernel about the port |
| `showvminfo` for that VM | `hotplug,absent,unused` |
| `controlvm plugpci` of a device which is not there | refused with a message, the VM runs on |
| `controlvm savestate` with the empty slot, then starting the VM again | the state is saved and loaded, the guest goes on where it was |

The second part got as far as the guest kernel starting:

| What | Result |
|------|--------|
| The virtual machine standing in for the host | boots, has KVM (nested), `/dev/iommu`, the NVMe drive behind the emulated IOMMU in a group of its own, bound to `vfio-pci` |
| A VM with the drive passed through | starts: the device opens the drive through VFIO and IOMMUFD of a real kernel, the host kernel resets the drive, regions, interrupts and capabilities are read as they are (MSI-X with 65 vectors is emulated, the PCI Express capability too, power management is left out); the firmware runs and loads the kernel |
| The layout Main stores for a start without the device | stored, and it is what the drive has |
| A VM started without the drive (unbound from `vfio-pci`) | starts |
| The guest in these VMs | **does not get through its start**: every exit from this guest takes about a millisecond, 725000 of them in eleven minutes. The kernel switches on its timer tick of 1000 interrupts a second, each of which takes several exits while the interrupts still go through the PIC (115000 interrupts were delivered that way, 558000 were raised), and from there on it does nothing but serve them |

That is a property of where this ran, not of the device: the runner is a
virtual machine itself, so the guest of VirtualBox was at the third level
of hardware virtualization at least, and the cost of an exit multiplies
with each level. The same VM on the runner needs 200000 exits for a
complete start, which is nothing there.

**Run 221** (2026-11-17) tried two ways around that:

- The machine standing in for the host emulated in software (QEMU without
  KVM, with an AMD processor whose virtualization extension QEMU emulates
  as well, time counted in instructions). That machine works, KVM in it
  loads, and VirtualBox starts its VM, but the VM ends at once with a
  triple fault of the guest, with or without a device. Not followed up:
  it is VirtualBox on an emulated processor nobody runs it on.
- KVM as before, and the timers VirtualBox emulates slowed down to a
  twentieth of their speed in that VM (`VBoxInternal/TM/WarpDrivePercentage`
  = 5), the kernel of the guest keeping quiet on the serial port. **That
  works**: the tick which the kernel could not get past comes twenty
  times less often, and once the kernel is up it takes its time from KVM.

With the second way the simulation got through the first two phases, in
four and a half minutes:

| What | Result |
|------|--------|
| A VM without a device, in the virtual machine standing in for the host | boots the guest, the guest keeps running |
| A VM with the NVMe drive passed through (no hot-plug) | boots the guest; the guest finds the drive at `01:00.0` with its real IDs and its driver binds |
| The guest reads the first 8 MiB of the drive | the checksum is that of the image file on the outside: memory access of the device through the IOMMU, to guest memory which VirtualBox mapped through IOMMUFD |
| The guest writes to the drive | what it wrote is in the image file on the outside |
| Interrupts | MSI-X, two vectors in use, both counting (`/proc/interrupts` of the guest) |
| Pause and resume of the VM, then reading again | works |
| `controlvm savestate` with the device in the VM | refused; the log and the runtime error of the VM say why; the VM runs on. `VBoxManage` itself only says that saving failed |

This is the first time the device passed anything through.

**Run 222** (2026-11-17) added the device in the hot-plug capable slot,
on a runner of another kind than the two runs before it. 67 checks, two
of them failed, both for one check being wrong:

| What | Result |
|------|--------|
| A VM with the drive in the hot-plug capable slot | boots; the guest is given PCIe hot-plug, its driver has the slot (`Slot Status 0x0040`: occupied), the guest reads from the drive |
| The layout Main stores | stored |
| `controlvm unplugpci` | the guest is asked (`pciehp: Slot(1): Button press: will power off in 5 sec`), lets go, the command returns after 6 seconds, the guest has no drive any more, `showvminfo` tells `hotplug,absent,unused` |
| `controlvm plugpci` | the guest is told (`Button press: will power on`, `Card present`), switches the slot on, its driver binds, it reads from the drive what is on it |
| `controlvm unplugpci --timeout=1000 --force` while the guest uses the drive | the device is taken away, the guest notices, the VM runs on; `plugpci` afterwards gives the guest the drive back |
| A VM whose device is not bound to `vfio-pci` when it starts | starts from the stored layout with the slot empty; `plugpci` is refused while the device is not bound, and puts it in once it is; the guest reads from the drive |
| `unplugpci`, `savestate`, start again with the device there | the state is saved and loaded, and the device is put into the slot again by itself, as designed for a device which is there when a state is loaded: the guest takes it and reads from the drive. The check expected to have to call `plugpci` and failed on "is in the virtual machine already"; it is corrected, and the case of the device not being there when the state is loaded is added |
| The host wants the device back (`echo 1 > /sys/bus/pci/devices/.../remove`) while the guest uses it | the kernel relays the request once, the guest is asked and lets go, the host has the device after 6 seconds, the VM runs on; after a rescan `plugpci` gives the guest the drive back |

The whole second part took 14 minutes. Among the messages of the guest
kernel about the slot and the drive, in all phases, there is none about a
timeout, a failure or an error.

The logs of the VMs have two lines which read like errors and are none
where they stand: the guest switching the slot off resets the device, and
that reset finds the function already taken out of service (`Failed to
update command register in device (VERR_SEEK_ON_DEVICE)`) or the host
holding on to the device it is waiting for (`The device could not be
reset (VERR_TRY_AGAIN)`). The device is released either way and the host
kernel resets it then. The device no longer writes them there, see run
224 below.

**Run 223** (2026-11-17) is the first in which everything passes: 77
checks, none failed, none skipped, 20 minutes. New in it: a state which
is loaded while the device is there (the device is back in the slot by
itself and the guest reads from the drive), one which is loaded while the
device is not there (the slot stays empty, `plugpci` puts the device in
afterwards), `plugpci` refused for a device which is in the VM already,
and the script of the checklist in [INSTALL.md](INSTALL.md): on the
runner it tells that there is no IOMMU, in the simulated host it finds
nothing missing for the drive.

**Runs 224 and 225** (2026-11-17) are for the one change to the code
which the simulation led to, the commit `dd43ddf3` on top of the merge
request as it was: a device on its way out is not reported as failing.
A failed write to the command register is not logged for a function
which is out of service by then. A reset which the host refuses because
it is busy with the device is told apart from a function which has no
reset of its own: the bus is not reset instead, which the host would
refuse as well, and one line says what is the case (`The device is not
reset now, the host is busy with it and refuses. The host resets it when
it is let go of`). Nothing changes for the guest or the host. The fake
kernel of the testcase refuses resets while it waits for a function, as
the kernel does, and a new test has the host ask for a device the guest
uses (56 tests). Run 224: the tree builds, the tests pass, and the
simulation passes with `sim_strict: yes`, 79 checks, among them that the
logs of the VMs have none of the old lines; the new line is in the log
where the host asks for the device. Run 225: the tests with the
sanitizers, no report. The new test was not run against the device as it
was: it fails there by construction, as the old reset asks for the reset
of the bus which the fake kernel counts as refused.

The simulation has passed on both kinds of runner seen so far (AWS in
runs 221, 223 and 224, Azure in run 222). With `sim_strict: yes` a run
fails when a check fails; run 224 was made that way.

What the simulation does not have, and cannot: a device with more than
one function, a graphics card, Thunderbolt. What it could have and does
not yet: a device which is pulled without the host being asked first, and
an error of the device reported by the host.

**A Windows guest** (prepared on 2026-11-17, first run on 2026-11-18, see
run 226 below). The guest the work is for is Windows, and no Windows had
met the hot-plug capable slot before. A workflow can have one after all: Microsoft offers Windows
Server as an evaluation image for download, and it installs without
anybody at the keyboard. The flavor `winsim` of the workflow does that
(`sim/win-phases.sh`, `sim/win/`):

1. The first part of the simulation as before, with the Linux guest on
   the runner.
2. Windows Server 2025 (the edition without the desktop) is installed
   into a VM which is configured for a device of the host with hot-plug,
   the device not being there. Setup and the installed Windows both meet
   the PCI Express root bridge, what the firmware hands over, and the
   port with the slot.
3. A script in the guest tells on the serial port what Windows made of
   them: which root bridge it found and whether it works, whether the
   firmware handed PCIe hot-plug over (a property Windows keeps of the
   root bridge), whether its PCI driver runs the port, devices with a
   problem, crashes.
4. From the outside: the registers of the slot as the guest left them
   (`VBoxManage debugvm ... info pci verbose`, read by `sim/slotregs.pl`).
   A guest whose hot-plug driver runs the slot has switched on the
   hot-plug interrupt of the slot and the events it is for. The Linux
   guest is checked the same way from now on, in the phases `emptyslot`
   and `hotplug`.
5. `plugpci` of the device which is not there, a saved state with the
   empty slot, the power button, and the installed Windows started a
   second time.

What this can show: whether Windows takes the root bridge, the firmware
tables and the empty slot as they are. What it cannot: Windows with a
device in the slot, as the runner has no IOMMU. Whether Windows can be
started in the virtual machine standing in for a host, where the drive
is, depends on what a start of Windows costs there; the run counts the
exits of a start for that.

Tried before the first run, on a Windows 11 at hand: the script of the
guest (it finds the root bridge `PNP0A03` there, hot-plug not handed
over, as expected of a VM without this work), and the checks of
`win-phases.sh` against what that script told and against made-up
answers of `VBoxManage`. Not tried: the installation itself. The answer
file for setup follows what public templates for unattended
installations of Windows Server 2025 in virtual machines have. Two things
reported about such installations are provided for: setup of this
version is said to leave disks on some buses offline, not on SATA, which
is what the VM has; and installations with EFI are said to end in the
shell of the firmware when the boot loader of the DVD does not get the
key it asks for, so the Enter key is pressed until setup writes to the
disk, and the boot loader is started by name should the shell be there
after all. A second reader for these scripts was started and did not
come back with anything (it hung), so they go into their first run with
the author's own checks only.

**Run 226** (2026-11-18, the head of the merge request, 31 minutes): the
first Windows guest. 41 checks, 40 pass.

| What | Result |
|------|--------|
| Windows Server 2025 (evaluation, without the desktop) installed without anybody at the keyboard into a VM with the empty hot-plug capable slot | installed and reporting after 411 seconds; setup wrote to the disk 25 seconds after the VM was started, and asked nothing |
| The PCI root bridge | `ACPI\PNP0A08`, working, driver `pci` |
| What the firmware hands over, by the properties Windows keeps of the root bridge | PCI Express native control: yes; native hot-plug: yes; PME: yes; AER: yes; the capability structure: yes; SHPC hot-plug: no (Windows did not ask); extended configuration space: available |
| The port with the slot | `PCI Express Root Port`, status OK, no problem code, driver `pci` (`pci.inf` of Windows itself) |
| The slot registers, read from the outside | slot control `0x17fb`: hot-plug interrupt on, with it the attention button, presence, power fault, link state and command completed; power of the slot off, both indicators off. That is a guest whose hot-plug driver runs the slot. (The Linux guest in the same run: `0x17f1`, the same without presence and power fault.) |
| Devices with a problem | one, the device of the Guest Additions, which has no driver in a Windows without them |
| Crashes, and errors or warnings in the system log from ACPI, PCI, WHEA | none |
| `showvminfo`, `plugpci` of a device which is not there | `hotplug,absent,unused`; refused, Windows runs on |
| A saved state with the empty slot | saved and loaded, Windows goes on where it was |
| The installed Windows started a second time | its report is done after 32 seconds, everything as before |
| The power button | **Windows did not shut down** within five minutes. Not yet known whether the press arrived: what Windows does on a press is a setting, and the editions differ in it. The next run has Windows tell the setting, sets it to shutting down, and has the Linux guest count the interrupts of the ACPI hardware around a press, in a VM with the slot and in one without |

The VM had the guest type `Other` in this run, as the script did not
find the Windows types in the list VirtualBox gives (a mistake in the
script, corrected).

What a start of Windows costs, which decides whether it can be started
where the drive is: 524000 exits from the guest to VirtualBox for a
start up to the report (the Linux guest: 200000). At the millisecond an
exit took in the virtual machine standing in for a host, that is some ten
minutes. In that second start Windows read the HPET of VirtualBox twice
in all, so it keeps its time otherwise (the VM shows it a time stamp
counter which is invariant). During setup and after a saved state was
loaded it read the HPET constantly, 16000 times a second after the state
was loaded, which would not do there; so no state is loaded there. The
next step is what the first run was to decide about:

**Windows with the drive in the slot** (written on 2026-11-18, run 227).
The Windows which was installed on the runner is started in the virtual
machine standing in for a host, its disk given to that machine as a
disk, with the NVMe drive in the hot-plug capable slot. The script in
the guest tells when a device behind the port comes and goes and which
driver has it, and reads the first 8 MiB of the drive, whose checksum is
known outside. From the outside: `unplugpci` with the guest being asked,
`plugpci`, `unplugpci --force`, `plugpci`, as with the Linux guest. The
guest is told to shut down by a DVD which is put into its drive, so
nothing depends on the power button. All of this was tried beforehand
against a made-up `VBoxManage` whose answers stand in for the guest, as
far as that goes.

**Run 227** (2026-11-18, the head of the merge request, 74 minutes): the
part with the Linux guest passed with its new checks. The installation of
Windows did not get through, so Windows with the drive in the slot was
not reached.

| What | Result |
|------|--------|
| The slot registers of the Linux guest, read from the outside (new) | passed: the hot-plug interrupt of the slot and its events are on |
| The power button with the Linux guest (new) | the guest counts one more interrupt of the ACPI hardware after each press: in a VM without the slot, in one with the empty slot, and after a saved state was loaded. A press arrives; that Windows did not shut down in run 226 is about Windows |
| The installation of Windows | setup wrote to the disk after 38 seconds (18 presses of the Enter key), showed "Searching for disks" and stayed there for 50 minutes, nothing on the serial port |

Why: the VM stood still from 40 seconds after its start. Its log tells at
power-off that each of the two CPU threads had been in one single call
into KVM for the last 3002 seconds, that virtual time stood at 39.8
seconds, at a timer of the HPET which was due, and that a timer of the
real clock was 50 minutes overdue. The timers of VirtualBox are run by
the thread of CPU 0, which has to be got out of KVM for that with a
signal. A signal which arrives after that thread has looked for work and
before it has entered KVM gets it out of nothing, and it is not sent a
second time while the work waits. The next time the guest leaves for
VirtualBox makes up for that. Windows, which has its tick from the HPET
of VirtualBox here, had halted both CPUs for waiting for that tick: no
tick, so nothing to leave for, so no tick. Until second 38 the presses of
the Enter key had made the guest leave once a second.

This is in VirtualBox as it is without this work (`tmR3TimerCallback` in
`VMMR3/TMR3.cpp` and the loop around `KVM_RUN` in
`NEMR3Native-linux-x86.cpp`), on a Linux host with KVM, for a guest which
has its tick from a timer VirtualBox emulates. A VM with a network
adapter or with somebody at its keyboard gets going again with the next
interrupt, which makes it a hiccup there; this VM has neither. The one
difference between this VM and that of run 226 is the guest type, Windows
instead of Other, with which VirtualBox shows the guest that it runs
under a hypervisor. Whether that made the difference or chance did is not
known.

What was done: one commit on the branch `scratch/timer-wakeup`, which is
the head of the merge request plus that commit. The function which looks
at the timers every 10 ms notifies the thread again when the work has
been waiting at two of its calls in a row while the thread executes the
guest, and says so in the log. Linux hosts only. This does not close the
window; it bounds what a missed notification costs, to 20 ms. The Windows
part of the simulation watches for a VM which stands still from now on:
once a minute it looks whether the guest has left for VirtualBox at all.
If not, that is a failed check, and the thread of CPU 0 is woken from the
outside so that the run goes on. It also tells how often VirtualBox
wrote the new line into its log.

**Run 228** (2026-11-18, `scratch/timer-wakeup`, 161 minutes): the commit
about the timer builds and does what it is for. Windows with the drive in
the slot was not reached again, for another reason.

| What | Result |
|------|--------|
| The installation of Windows, the VM as in run 227 | gets through, in 3072 seconds. No VM stood still. VirtualBox wrote the new line 64 times in the first 11 minutes of that VM (it writes it 64 times at most) and 11 times in the three minutes of the VM of the second start: with this guest a notification is missed every ten to twenty seconds |
| The checks of run 226 | all pass again |
| The time Windows takes | setup 51 minutes where run 226 had 7, a start 208 seconds where it had 32. During setup Windows read the HPET of VirtualBox 62 million times (3.8 million in run 226) and had its tick from it (3.2 million interrupts of the first timer of the HPET, none in run 226) |
| The power button | Windows in the VM with the slot does not shut down; the picture of the screen shows it idle at the menu of its console. The same Windows shuts down at once in a VM without the slot |
| Windows in the virtual machine standing in for a host, with the drive in the slot | the firmware starts it (after finding nothing to start on the drive in the slot, which is in order), its kernel is loaded two minutes after the start, and there is no report of the guest within 50 minutes. The VM did not stand still: 2 million reads of the HPET in that time |

Why Windows is slow: the VM has a Windows guest type since run 227. For
such a guest VirtualBox means to show the interface of Hyper-V. With KVM
it cannot, shows its minimal interface instead and says so in the log.
Windows then knows of a hypervisor which tells it nothing about time,
does not use the time stamp counter and takes the HPET, each read of
which is an exit to VirtualBox. The VM of run 226 had the guest type
Other by mistake, so no such interface at all, and Windows took the time
stamp counter. That is a setting of the VM (`--paravirt-provider none`).
The Windows part of the simulation uses it from the next run on; the
hardware test gets told once that run has shown it again. It is also
what makes the missed notifications matter: a Windows which has its tick
from the HPET waits for a timer of VirtualBox whenever it is idle.

The power button is open. The Linux guest gets the interrupt with the
slot and without. The next run looks at the I/O APIC of the VM before and
after a press, and presses the button in three more VMs: one with the
port and its slot where the firmware tables do not hand native hot-plug
over, one without the port where they do, and one with neither.

**Run 229** (2026-11-19, `scratch/timer-wakeup`, 72 minutes): the Windows
VM without a paravirtualization interface.

| What | Result |
|------|--------|
| The time Windows takes | setup 569 seconds, a start 63 seconds, on the same kind of runner as run 228 (an Intel processor). Run 226 was faster still and had an AMD processor: there Windows did not have its tick from the HPET of VirtualBox, here it has, 800 times a second |
| The power button in the VM with the slot | Windows shuts down |
| The power button after a saved state was loaded | Windows does not shut down. The I/O APIC of the VM, read from the outside: the entry of pin 9, which is the interrupt of the ACPI hardware, has its remote IRR bit set before the press already, and after the press the interrupt is waiting in addition |
| The power button in the three VMs for comparison | Windows shuts down in each |
| Windows in the virtual machine standing in for a host, with the drive in the slot | no report of the guest within 50 minutes again: 5.9 million exits, 880000 interrupts of the HPET |

The power button, then, is not about the slot. With KVM the local APICs
are those of the kernel, which passes the EOI of a level-triggered
interrupt on to the I/O APIC of VirtualBox only for vectors it was told
of, and it is told when the guest writes an entry of the redirection
table. After a saved state was loaded the entries are there and the
kernel was not told: the first interrupt of such a pin is delivered, the
I/O APIC never learns that the guest is done with it, and it is the last
one. A Linux guest does not depend on that for this pin. This is in
VirtualBox as it is without this work (`ioapicR3LoadExec` in
`DevIoApic.cpp`, `apicR3KvmIoApicRteChanged` in
`APICR3Nem-linux-x86.cpp`). One more commit on `scratch/timer-wakeup`
(`f563e7f8`) tells the APIC about the loaded entries, on Linux hosts
with KVM only; the check which failed is what it has to turn. Why the
press did nothing in run 228, in a VM whose state had not been loaded,
is not known; the I/O APIC is shown before every press from now on.

Windows where the drive is: given up on runners with an Intel processor,
where it does not get through a start with either setting. On the AMD
processor of run 226 a start took half a million exits, which would be
some ten minutes there; the part runs when a run happens to get such a
runner and is skipped otherwise. Until it has run, Windows with a device
in the slot is for the hardware test alone.

**Run 230** (2026-11-19, `scratch/timer-wakeup` @ `f563e7f8`, 106
minutes): the commit about the I/O APIC, on a runner with an AMD
processor.

| What | Result |
|------|--------|
| The commit about the I/O APIC | builds without a warning, and Windows shuts down on the power button after a saved state was loaded. The entry of pin 9 has no remote IRR bit left before the press |
| Everything else on the runner | passes: 47 checks with the Linux guest and with Windows, none fails. Setup of Windows in 414 seconds, a start in 37 with two reads of the HPET. VirtualBox made up for a missed notification of a timer in the VM of the setup and in that of the second start, 64 times each, which is as often as it writes the line |
| Windows in the virtual machine standing in for a host, with the drive in the slot | ran for the first time on an AMD processor and did not get to its report in 50 minutes. The firmware of the VM talks to the drive in the slot (it looks for something to start on it, finds nothing, which is in order, and starts Windows from the disk). The kernel of Windows is loaded after a minute. From then on: 5.3 million reads of the HPET, no timer of the HPET set, the CPU never idle |

Why Windows does not get on there: that machine did not tell of an
invariant time stamp counter. The runner does, QEMU leaves it out of the
processor it shows unless asked, VirtualBox tells its guest what its host
tells it, and a Windows which is not told reads the time from the HPET,
with an exit for every look at the clock. The log of VirtualBox has it:
CPUID leaf 80000007 of the guest is 00000100 on the runner and 00000000
in that machine. On the runner a start of Windows takes 430000 exits in
all. This is about the machine the simulation builds, not about
VirtualBox and not about a real host, whose processor tells of the
counter. The machine for Windows asks QEMU for it from the next run on
(`invtsc=on`); the machine for the Linux guest stays as it passed.

What else changes with the next run: a Windows which did not get through
its start is powered off instead of being asked to shut down, which took
20 minutes of this run, and the start gets 40 minutes. The flavor
`allsim` runs the Linux guest and Windows in one run, with one build;
`sim_strict: linux` lets such a run fail for a check with the Linux guest
and not for one with Windows, which is still being found out and has a
download from Microsoft in it.

**Run 231** (2026-11-19, `allsim` with `sim_strict: linux`, the same
commit, 93 minutes, an AMD processor again): **failed**, for four checks
with the Linux guest in the virtual machine standing in for a host. All
four are waits which ended before the guest was done. Nothing in the run
points at the code.

| What | Result |
|------|--------|
| The tree, the 56 tests, everything on the runner | builds and passes, Windows included: setup in 370 seconds, a start in 32, the power button after a saved state was loaded |
| The Linux guest where the drive is | 60 of 64 checks pass, among them all of hot-plug, the start without the device and the saved states. Two of the six VMs were slow from their first second: the one with the drive passed through without hot-plug ran 7 minutes and the one for the host taking the drive back 12, where 2 are usual. In them the guest took 15 seconds to the point in its start it reaches in 5 otherwise, and three to eight times as long for everything about the drive |
| The four checks | the write to the drive (the check looked for it at once after the read instead of waiting for it; the guest wrote), the read after pause and resume (came after the 90 seconds it had), the guest running on after the refused saved state (its line came after the 60 seconds it had), and the drive after the host had taken it and given it back (the guest waits 40 seconds for the drive behind the controller and gave up; its driver had set the controller up and was not done with the drive in 90 seconds, without a message) |
| What the slow VMs have in common | the same number of exits to VirtualBox as the fast ones, in three to six times the time. The timers VirtualBox emulates were 1.8 and 4.2 seconds behind when the VMs ended, against less than 0.1 seconds in the four others and in all VMs of run 222 on the same kind of processor: the thread of the CPU was two milliseconds late for each of them instead of a tenth of one. VirtualBox did not have to make up for a missed notification in them. Why those two VMs and not the others is not known; a VM set up the same way was fast |
| Windows where the drive is | the time stamp counter told of does what it should: two reads of the HPET where run 230 had five million. Windows shows its start screen and is alive, and was not at its disk driver after 40 minutes: 1285 reads from the disk, which is what its loader reads, no interrupt of a device yet, 356000 exits in all |

What changes with it, all in the simulation and nothing in the code:

- The waits for a line of the guest are three times as long in the
  virtual machine standing in for a host. A wait ends when the line is
  there, so this costs time only where something is wrong. The check for
  the write waits for it now.
- The guest waits a minute for the drive behind its controller, then
  tells everything its kernel has to say and which tasks wait for what,
  and goes on looking instead of giving up.
- Every VM tells at its end how it got on: the load and the processor
  time of the machine it ran on, the busiest threads, how far the
  emulated timers are behind. The next slow VM is to tell why.
- Windows where the drive is: 2 GiB of memory instead of 3, the memory
  of the VM in huge pages (Windows goes through all of its memory early,
  and every page touched for the first time is costly at that depth,
  which is a guess the next run tests), an hour for its start, and every
  three minutes where it is, read from the outside.

The next run is for finding out again (`sim_strict: no`): the scripts
have changed too much for a run which fails by them.

**Run 232** (2026-11-19, `allsim`, for finding out, the same commit, 43
minutes, an Intel processor): all 112 checks pass, none fails.

| What | Result |
|------|--------|
| The Linux guest, on the runner and where the drive is | all 80 checks pass with the two commits which are not about the device: 16 on the runner, 64 in the virtual machine standing in for a host, where the six VMs took two minutes each and the whole part 690 seconds, as in run 224 |
| Windows on the runner | all 27 checks pass again, on an Intel processor this time: setup in 560 seconds, a start in 72, the power button also after a saved state was loaded |
| Windows where the drive is | skipped, the runner had no AMD processor. What was changed for it after run 231 has not run yet |
| How the VMs got on | every VM told. Nothing was slow, so the report has nothing to explain yet. One thing it corrects: how far the emulated timers are behind says little by itself. With the Linux guest on the runner they are behind by two thirds of the time the VM has run, in every run since 222 and before the commit about the timer, in VMs which are as fast as they get. With KVM VirtualBox looks at its timers every 10 milliseconds while the guest waits in the kernel, and a guest which keeps one of them set for less than that has it late every time. The two slow VMs of run 231 are still not explained |

With this run the two commits have been through everything the head of
the merge request has been through with the Linux guest, and through
Windows on both kinds of processor. What is left before they go into the
merge request is the run with the sanitizers.

### The maintenance branches, from 19 November

The merge request is on the development line of VirtualBox (`main`,
which calls itself 7.2.97). Nobody runs that. Upstream has two
maintenance branches in the same repository, `VBox-7.2` (7.2.22 is its
last release) and `VBox-7.1` (7.1.18).

| | `VBox-7.2` | `VBox-7.1` |
|---|-----------|-----------|
| The passthrough device (`DevPciVfio.cpp`) | there: upstream took it over from `main` in May 2026, with what it needs in PGM, PDM and the runtime | not there |
| What it lacks of the device as on `main` | four commits of June and July 2026: the capability pointer which may point backwards, the quirk for one graphics card, guest memory mapped in two ranges, a fix for the legacy interface | everything |
| The management of upstream (host PCI devices in the API, `--pci-attach` with a domain, Main configuring the device) | not there: the old PCI passthrough code is still in the tree, the device is configured through extra data only. On `main` this is some twenty commits of February and March 2026 | not there |
| The other files the 36 commits touch | differ from `main` in their headers only, apart from the I/O APIC, the time manager, `VBoxManage` and Main | all differ; the files of the VMM have other names |
| KVM as execution engine | the source is there and is **not built** for Linux on x86: `Config.kmk` builds the KVM backend for Linux on ARM only, and a VM does not start without the support driver. The development line builds it for x86 since 2026-02-02 (r172508) and has changed it with 58 commits since, none of which is here: on this branch the APIC is emulated in VirtualBox, not in the kernel | the same as 7.2, with a backend which differs from that of 7.2 in some 80 lines |
| What the device of upstream runs on | the VirtualBox kernel driver, as everything on this branch: the changes it came with reach into ring-0 for that | |
| Building it with the workflow here | works since run 236, with a `configure` which takes other options and translations which have to be switched off | not tried yet |
| Releases | 7.2.22 of 2026-10-19, a release with security fixes | 7.1.18 of 2026-04-21 is the last one. The branch got commits until 2026-09-25 and no release since April, while 7.2 had 7.2.20 and 7.2.22 in September and October |

What this means for the work, which takes KVM as execution engine and a
VM process without the support driver (security requirement S11: the
memory of the guest has to stay where it is while a device can reach
it): on the maintenance branches it does not run as they are built. Run
240 tried the change which builds the KVM backend there: the backend of
7.2 for x86 does not compile. It is the backend as it was before upstream
made it build and work, with a build fix on 2026-01-25 and some forty
changes after it (the APIC of KVM, interrupt injection, the MSRs a guest
gets intercepted, the state of the CPUs, timekeeping). Taking those to a
maintenance branch is a change to its VMM far beyond PCI passthrough, and
it is not done here.

So there are three ways from here, and which one it is depends on what
the hosts this is meant for can run:

1. The development line, which becomes the next release of VirtualBox
   with KVM on Linux. The merge request is that. Nothing more to do but
   to follow upstream until the release.
2. The engine of the maintenance branches, which is the VirtualBox kernel
   driver. The device of upstream runs on it on 7.2. The work would have
   to give up S11 as it stands and make sure another way that no page of
   guest memory changes its place or is given back while a device can
   reach it (all memory allocated when the VM starts, no ballooning, no
   page sharing, no replacing of pages by large ones, and the kernel
   holding on to every page it has mapped for the device). That is a
   piece of work of its own, in PGM and in the device, with a simulation
   which loads the kernel driver, and it is not started. On 7.1 it also
   takes the changes to the kernel module which upstream made for the
   device on 7.2.
3. KVM on a maintenance branch, with the backend of the development line
   taken over. Not recommended, see above.

The branches for 7.2 and 7.1 stay as what they are: the work and its
tests on those bases, building, for whoever takes way 2 or 3.

A fourth way showed up later on 2026-11-20: there is a KVM backend for
the released lines which is not upstream's. Cyberus Technology publishes
one for VirtualBox as a patch
([virtualbox-kvm](https://github.com/cyberus-technology/virtualbox-kvm),
GPL version 3, last updated 2026-10-21), and that patch goes onto the
7.2 branch with nothing but its line endings in the way. It uses the
interrupt controller of KVM with the I/O APIC in VirtualBox, keeps the
memory of the guest in the VM process in one piece, and makes the
process do without the support driver, which is what the passthrough
device asks of an engine. `pci-passthrough-hotplug-7.2-kvm` is the branch
for 7.2 with that patch on top (one place merged by hand). It builds,
and the simulation runs on it with the device (runs 247 and 248 below).
Its readme calls AMD processors experimental.

State of `pci-passthrough-hotplug-7.2` (pushed): the 7.2 branch of
upstream, then one commit with 24 revisions of upstream (the management
in the API, `VBoxManage` and Main, the PCI domain in host addresses, the
removal of the old passthrough code, four changes to the device; without
the list of PCI IDs, a data file this fork does not copy, so that Main
has no names for the PCI devices of the host), then 35 of the 36 commits
(all but the one about the I/O APIC, which is about the KVM backend of
the development line and does not fit this one), then r172508, which
builds the KVM backend, and the commit which takes r172508 back after run
240. The device, its testcase and the configuration
of the VM in Main are line for line what the merge request has. It
builds without a warning in a file the work changes and the 56 tests
pass (run 238). `IConsole` keeps its UUID there: the three new methods
take the place of three of its reserved ones.

State of `pci-passthrough-hotplug-7.1` (pushed, being built): the 7.1
branch of upstream, the device as upstream took it to 7.2 (without what
that changed in the kernel module and its runtime: on 7.1 an MMIO2
region with an existing backing is refused in a VM which runs on the
ring-0 hypervisor), the management of upstream (without the removal of
the old passthrough code, which is switched off there as it is), and the
same 35 commits, which went on with one conflict of a line. It builds
and its tests pass since run 246. One commit more since run 250:
`Console::i_saveState` returns its result, as on the lines after 7.1
(see that run). Two more since run 252: what the 7.2 branch received
and this one had not, see "The 7.1 line and what the 7.2 line received
after it".

**Run 247** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `2139a88e`, 27 minutes, AMD EPYC
9V74): the first build and the first simulation of the 7.2 branch with
the backend of Cyberus Technology.

- It builds with `configure --with-kvm` (7 minutes 18 seconds, every
  file again because the option changes the defines of all of them), and
  the tests of the device pass.
- On the runner all of it passes: the Linux guest with the empty slot,
  with a saved state and the power button, and Windows (installed in 546
  seconds, a start takes 45, the slot is run by its hot-plug driver, the
  power button works after a loaded state). The same processor with the
  backend of the development line had 414 and 37 seconds in run 230.
  This is the first time VMs of this work run on a released line of
  VirtualBox.
- Inside the virtual machine standing in for a host no VM gets anywhere:
  each stops a millisecond after it was started, with
  `Guru Meditation -6893 (VERR_NEM_IPE_3)` and no line saying what
  failed. So nothing with a device was tried on this backend yet.

What was found about the last point by reading: the status is what the
backend returns when one of the calls fails with which it hands the
state of the CPU to KVM, and a release build keeps quiet about which.
Other than the backend of the development line this one hands over two
registers more, `IA32_ARCH_CAPABILITIES` and `IA32_SPEC_CTRL`. The
second is one whose value the kernel tries on the processor of the host
before it takes it, and the processor of that host is a virtual one
which has no such register; the two levels differ in nothing else that
the logs show. Changed on both `-kvm` branches, as a commit after the
backend: the register is handed over for a guest processor which has it
only, and the checks of these calls write to the release log.

**Run 248** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `e45e74e1`, 74 minutes, Intel Xeon
6975P-C): the same with that change.

- **The device runs on the released line 7.2.** Inside the virtual
  machine standing in for a host all 64 checks with the Linux guest pass
  on the backend of Cyberus Technology, in 608 seconds: the drive passed
  through and read and written, pause and resume, a saved state refused
  while the device is in the VM; the drive in the hot-plug capable slot,
  taken out with the guest asked, put in, taken by force, put in again; a
  start without the device and the device put in later; saved states
  with the empty slot, loaded with and without the device there; the
  host asking for the device back. No assertion and no unexpected error
  in the logs of the six VMs, and no VM was behind with its timers.
- On the runner the 20 checks with the Linux guest pass.
- Windows on the runner did not get through its setup in 50 minutes
  (it was at the second of its three stages): 87 million exits, 57
  million of them reads of the HPET counter. The VM had no
  paravirtualization interface, which is what the backend of the
  development line wants (see run 228). This backend gives a guest the
  interface of Hyper-V with the help of KVM, and Windows without it
  takes the HPET for its clock on this processor. On the AMD processor
  of run 247 the same setting cost 28 million exits and setup got
  through. The simulation leaves the VM at its default on a build with
  this backend from here on.
- What it does not tell: whether the change after run 247 is what the
  VMs of that run needed. That was an AMD processor; on this one the
  host inside has the register. It is known when a run gets an AMD
  processor again.

**Run 249** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.1-kvm` @ `160d83a6`, 36 minutes, AMD EPYC
9V45): the first build of the 7.1 branch with the backend, and the
first run of the simulation with Windows left at its default
paravirtualization interface on such a build. 67 passed, 10 failed.

- It builds at the first attempt (6 minutes 52 seconds), the tests of
  the device pass.
- On the runner the 19 checks with the Linux guest pass.
- Windows on the runner, with the Hyper-V interface: installed in 276
  seconds and started in 25, with 2.9 million exits for the installation
  and not one read of the HPET (run 247, the same kind of processor
  without the interface: 546 seconds, 28 million exits). Root bridge,
  hand-over of hot-plug, port and slot, the refused plug and the power
  button are as before.
- **Windows does not go on after a saved state is loaded** there. The
  state is saved and loaded and the guest writes one line more. After
  that its line which comes every few seconds does not come any more, the
  power button does nothing, and told to shut down it says that it does
  and is still running four minutes later, with a few hundred exits a
  second: a guest which reacts and whose time does not move as it
  should. When the state is saved the backend
  fails to read eleven registers of the Hyper-V interface per CPU from
  the kernel and fails to write them when it is loaded; those are
  registers this kernel does not have, which is noise, and what Windows
  is missing after the load was not found. It is the backend and that
  interface, not the slot: the Linux guest goes through the same round
  on this backend (runs 247 to 249), and so did Windows without the
  interface (run 247). Whether the version of the backend for 7.2 has it
  too is not known yet. A VM with a device of the host cannot be saved
  anyway; this is about a VM whose slot is empty.
- Inside the virtual machine standing in for a host every VM stopped at
  its first step again, and the release log names the call now:
  `nemHCLnxExportState: rc=11 iMsr=12 (->0x48)`. Register 0x48 is
  `IA32_SPEC_CTRL`, as read after run 247, but the condition of the
  change after that run was the wrong one. The guest processor there has
  a feature which is in the register (PSFD), so it was handed over; the
  kernel of that host does not take it, its own processor being a
  virtual one which has the feature and not the register. Changed on
  both branches: the backend hands back to the kernel what it read of
  the register when the VM is set up, once, and leaves the register out
  from then on when the kernel does not take that. Where the kernel
  takes it, which is every host which is not itself a VM of this kind,
  nothing differs from the backend as it is published.

**Run 250** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.1-kvm` @ `2aaddf20`, 54 minutes, Intel Xeon
6975P-C): the same branch with the second change about the register. 95
passed, 6 failed.

- **Windows takes the drive in the hot-plug capable slot, lets go of it
  and takes it again**, inside the virtual machine standing in for a
  host: all 35 checks of that part pass, for the first time on any
  branch. Windows starts with the drive of the host in the slot (454
  seconds at that depth), its NVMe driver has it and reads the checksum;
  `unplugpci` presses the attention button and Windows switches the slot
  off after 6 seconds; `plugpci` puts the drive back and Windows reads
  from it; `unplugpci --force` takes it from a guest which uses it and
  the VM runs on; put in a third time it is read again. No line about a
  failed reset or register write in the log, the VM never stood still,
  Windows shuts down when told to. This is the 7.1 line with the backend
  of Cyberus Technology and Windows at its default (Hyper-V) interface.
- **A device of the host runs in a VM on the 7.1 line**, with the Linux
  guest as well: passed through, read, written, with its interrupts,
  after pause and resume.
- **Found on the 7.1 line: a refused save leaves the VM unusable.**
  `controlvm savestate` is refused with the device in the VM, as it
  should be, and after that the machine stays in the state Saving: it
  cannot be resumed and not powered off. On that line
  `Console::i_saveState` ends with success whatever became of the state,
  and the code which puts the machine back after a failed save never
  runs; a snapshot of a running VM goes on in the same way as if its
  state had been written. The lines after 7.1 return the result there.
  It is not a fault of the device, but the device refusing is what makes
  it happen in normal use, so both 7.1 branches return the result now
  (one line). The three phases after that one could not start their VM
  (four of the six failed checks), so the slot with the Linux guest has
  still not been seen on 7.1.
- Windows on the runner: installed in 341 seconds, started in 41. After
  its saved state is loaded it says nothing at all this time (the other
  two failed checks); the screen is the one from before the save. As in
  run 249.
- The host inside has the register this time and the kernel takes it:
  the line about it is not in any log, and the VMs run. An AMD processor
  is still to come for the second change.
- No assertion and no guru meditation in any log.

Changed in the simulation after it: a VM which cannot be powered off has
its process ended, so that the phases after it run; a snapshot of the
running VM with the device in it is tried next to the saved state (it
has to be refused, leave no snapshot and a VM which runs on); a Windows
which says nothing after the load is switched off and started once more,
as one which stops later already was.

**Run 251** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.1-kvm` @ `3b085eca`, 124 minutes, Intel Xeon
Platinum 8573C): the same with `Console::i_saveState` returning its
result and with the changed scripts. 148 passed, 12 failed.

- **The slot with the Linux guest passes on the 7.1 line**: all 67
  checks inside the virtual machine standing in for a host, in 405
  seconds. After the refused save the VM runs on. The three new checks
  pass: a snapshot of the running VM with the device in it is refused
  with the message of the device, no snapshot is left, the VM runs on.
  Then the drive in the slot taken out with the guest asked, put in,
  taken by force, put in again; a start without the device; saved states
  with the empty slot, loaded with and without the device there; the
  host asking for the device back.
- Windows on the runner: installed in 337 seconds, started in 30. After
  its saved state was loaded it went on this time and wrote its lines;
  the power button, which reached it (the pin of the I/O APIC shows the
  interrupt taken and done with), did not get it shut down in 150
  seconds, and neither did telling it to (two failed checks). Each of
  the three runs with a loaded state on this backend went wrong in
  another way. What reading the backend had shown by then, see the
  decisions: it saves and loads the registers of the Hyper-V interface
  of the first CPU only, and this VM has two.
- **Windows where the drive is stopped after the drive was taken out
  the first time** (ten failed checks). It starts with the drive in the
  slot (298 seconds), reads from it, and when asked lets go of it as in
  run 250: the attention button, six seconds, the slot switched off, the
  device let go of. From then on the guest writes nothing any more, with
  its VM running and its screen as it was. The registers of the slot
  show where it stands: Windows has switched the power of the slot off
  and has not yet switched the power indicator from blinking to off,
  which it did in run 250, and the three events of that moment (command
  completed, link state changed, presence changed) are still waiting to
  be taken note of. The port sends its message when the first of them
  comes up and none was waiting, as the specification has it, and
  Windows did not come for them. Whether the message did not arrive, or
  Windows could not take it, the logs do not tell; the VM left the guest
  some 66 times a second for an interrupt of the machine under it and
  hardly for anything else, which is a guest that executes and not one
  that waits. The same code passed all of this in run 250, on another
  processor. Not understood yet. The rest of that part then waited 70
  minutes for a guest which said nothing.

Changed in the simulation after it: when the guest says nothing any more
after a device was taken out, the part ends there, and before it does it
tells what the VM shows of the guest: the slot with the message of the
port and what the guest has masked of it, where the CPU is and whether
it moves, its interrupt flag and priority, the interrupt controllers.

**Run 253** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `e759aa6f`, 39 minutes, Intel Xeon
6975P-C): the 7.2 branch with the change to the backend about the
Hyper-V registers in a saved state. **150 passed, none failed, none
skipped**: the first run in which every check of all four parts passes.

- The change builds (6 minutes 38 seconds for all of the tree).
- **Windows goes on after its saved state is loaded and shuts down when
  the power button is pressed**, two seconds after the press, with two
  CPUs and the Hyper-V interface. That is the check which went wrong in
  three ways in runs 249 to 251 on the branch for 7.1; this version of
  the backend has the same code there, and it was not run without the
  change. The saved state has the registers of the second CPU now and
  KVM hands them back without a complaint; the eleven lines per save and
  per load about registers the kernel does not have are still in the
  log, as before.
- Inside the virtual machine standing in for a host all 67 checks with
  the Linux guest pass on this branch too, the three about the snapshot
  among them (638 seconds).
- **Windows where the drive is passes on 7.2 as well**, all 35 checks
  (491 seconds; Windows starts in 413): the drive taken out with the
  guest asked (6 seconds), put in, taken by force, put in again, read
  each time. It did not stop as in run 251; that makes two runs out of
  three in which this part passes, on two branches.
- What the line about the slot shows since this run: Windows masks every
  message of the port but the one it uses, the Linux guest masks none.
  So Windows makes use of the mask register of the MSI capability, which
  is where a message waits when it is sent while masked. Whether one
  was waiting when Windows stopped in run 251 is what the next stop will
  show.

**Run 254** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.1-kvm` @ `65feb364`, 63 minutes of which 24
went into downloading the image of Windows, Intel Xeon 6975P-C): the 7.1
branch with the same change to the backend and with the 26 changes taken
over from the 7.2 branch. **150 passed, none failed, none skipped**, as
on 7.2 in the run before.

- It builds (7 minutes 42 seconds for all of the tree).
- **What was taken over from 7.2 has run in VMs**: all 20 checks on the
  runner and all 67 inside the virtual machine standing in for a host
  pass with it (677 seconds), with the change to the VMM about a device
  and its own MMIO region in every access of a device to guest memory.
- **Windows goes on after its saved state is loaded and shuts down on
  the power button on this version of the backend too** (4 seconds after
  the press), which is where it went wrong in runs 249 to 251.
- **Windows where the drive is passes**, all 35 checks (488 seconds;
  Windows starts in 414, lets go of the drive 7 seconds after being
  asked). That part has now passed in three runs out of four, on both
  branches; the stop of run 251 has not come again and is not explained.

**Run 258** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.1-kvm` @ `1bfd163b`, 42 minutes, Intel Xeon
Platinum 8573C): the 7.1 branch with what came after run 254, the fixes
to the NAT library and the change about the extra data of an appliance,
and the first run of the check with a VM behind NAT. **155 passed, none
failed, none skipped.**

- It builds (10 minutes for all of the tree).
- **A VM behind NAT**: the guest has the virtio network adapter, gets
  the address 10.0.2.15 from the NAT engine, its gateway answers a ping,
  and the file of two megabytes it fetches through the gateway from the
  runner has the right checksum. That goes through the NAT library with
  the fixes and through the VirtIO network device with what was taken
  over from 7.2. The VM has to be allowed to reach the loopback
  interface of its host for it (`--nat-localhostreachable1 on`), which a
  new VM is not; the check sets that since a correction made while the
  run was building.
- The 67 checks inside the virtual machine standing in for a host pass,
  the 27 with Windows on the runner pass (Windows installs in 422
  seconds, goes on after its saved state is loaded, shuts down on the
  power button), and **Windows where the drive is passes**, all 35
  (Windows starts in 243 seconds, lets go of the drive 6 seconds after
  being asked). That part has now passed in four runs out of five on the
  two branches; the stop of run 251 has not come again.
- Not gone through by this run: the import of an appliance (a check for
  it was written while the run was under way and comes with the next
  one), and the commit about the size of a custom ACPI table, which came
  after it.

**Run 259** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.1-kvm` @ `9e858a53`, 57 minutes, Intel Xeon
6975P-C): the first run with the size check in the ACPI device, with the
testcases of the host services, with an appliance exported and imported,
and with Windows in a VM with a TPM 2.0. **172 passed, none failed, none
skipped.** One testcase outside of the simulation did not run through,
see the second point.

- It builds (7 minutes on top of the cached build of upstream's 7.1
  branch).
- **The testcases of the host services**: seven of eight pass
  (`tstHGCMSvc`, `tstGuestPropSvc`, `tstClipboardServiceHost`,
  `tstClipboardServiceImpl`, `tstSharedFolderService`, `tstShflCase`,
  `tstShflSizes`); the changes taken over from 7.2 had extended two of
  them. The eighth, `tstGuestControlSvc`, ended in its first step with a
  segmentation fault. That is the testcase and not the service: it
  connects its client without the memory in which the service keeps the
  state of a client, it is the same file on upstream's 7.1, 7.2 and
  development branches, and the test driver of upstream's validation kit
  has it on the list of testcases it leaves out. The step of the run
  which reports these testcases shows as failed for it, the only step
  which does. The testcase was rewritten after the run, see below.
- **An appliance exported and imported** (8 checks): the VM of the
  simulation is given a serial port which writes to a file, a shared
  folder and an extra data item, and is exported. `VBoxManage import`
  warns that the setting of the serial port is not imported; the VM
  which was imported has no file for its serial port, no shared folder
  and none of the extra data; imported with `--options KeepExtraData` it
  has the extra data; and it boots the guest from the disk which was
  imported. That goes through the changes to the import in Main and
  through the VMDK code, both with what was taken over.
- **Windows in a VM with a TPM 2.0** (9 checks): the installed Windows
  Server 2025 starts with the TPM added (41 seconds), reports a TPM of
  specification 2.0 which is enabled and activated, runs it with its own
  driver without a problem (`ACPI\MSFT0101`), goes on after a saved
  state is loaded and shuts down. This is the TPM device of 7.1 as it
  is, with the command buffer interface which 7.2 has reworked.
- What passed before passes: the VM behind NAT, the 67 checks inside the
  virtual machine standing in for a host, the 27 with Windows on the
  runner (Windows installs in 329 seconds), and **Windows where the
  drive is**, all 35 (Windows starts in 429 seconds, lets go of the
  drive 7 seconds after being asked). That part has now passed in five
  runs out of six on the two branches.
- The size check in the ACPI device is built and every VM of the run
  starts with it. No VM here names a table as a file, so the check
  itself was not gone through.
- **A correction.** The build without the 2D video acceleration for
  guests is nothing new: `configure --build-headless`, which the
  workflow and the recipe in [INSTALL.md](INSTALL.md) use, switches it
  off on 7.1 together with OpenGL, and has done so in every run. What
  these notes and the description of merge request 3 said before this
  run, that the runs so far had it in, was wrong and is taken back. The
  line in `LocalConfig.kmk` says the same once more and makes a
  difference only for a build with the user interface, which nobody has
  made here.

After run 259:

- `tstGuestControlSvc` rewritten, as commit 7 on `backports-7.1` and on
  the two branches which carry its commits. It gives its client the
  memory the service asks for, and tests messages of the host which the
  service has to refuse, a client fetching a message with
  `GUEST_MSG_PEEK_NOWAIT` and `GUEST_MSG_GET` (what it is told, and that
  it gets nothing when it asks for another message, with another number
  of parameters, with a parameter of another type or with a buffer which
  is too small), and a client fetching it the way of older guests, which
  is the code the change taken over from 7.2 is in. Written by reading
  the service, without a compiler; run 260 was its first build.
- The step of the workflow runs more of the testcases the tree has:
  three for the image formats (`tstVD-2`, `tstVDIo`, `tstVDSnap`), and
  of those which were built all along and not run `tstAudioMixBuffer`,
  `tstUsbMouse`, `tstIntNetR0`, `tstGuestControlMockHGCM` and
  `tstClipboardTransfers`. A testcase which is new to the step is tried
  first: the run tells what it does and does not fail for it, until it
  has been seen passing.

**Run 260** (2026-11-20, `tests`, which is the build and the testcases
without the simulation, `pci-passthrough-hotplug-7.1-kvm` @ `7f324666`,
15 minutes, AMD EPYC 7763): **all 16 testcases of the step pass**, and
the device testcase with its 56 tests.

- The rewritten `tstGuestControlSvc` builds without a warning and its
  three tests pass: the messages of the host, a client fetching a
  message, a client fetching a message the old way. One of its checks
  is there for the change taken over from 7.2 (with a parameter of
  another type the client gets none of the parameters before it); that
  this check fails on the service as it was before is what reading the
  two versions says, and was not run.
- The seven testcases of the host services which passed in run 259 pass
  again; `tstGuestControlMockHGCM`, `tstClipboardTransfers`, `tstVD-2`,
  `tstVDIo` (its six built-in scripts, on VDI, VMDK and VHD images in
  memory), `tstVDSnap` (VMDK images with differencing images written,
  merged and compared), `tstAudioMixBuffer`, `tstUsbMouse` and
  `tstIntNetR0` pass.
- All of them count from now on, but for `tstIntNetR0`, which upstream's
  test driver leaves out and which measures a throughput for a minute:
  it stays one which is tried.
- This run happened to have an AMD processor and no simulation in it;
  the VMs with a device have still not had one on these branches.

**Run 261** (2026-11-20, `allsim`, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `e759aa6f`, 38 minutes, AMD EPYC
9V45): the branch for 7.2 with the checks which came since its last run
(a VM behind NAT, an appliance exported and imported, Windows in a VM
with a TPM 2.0, the testcases of the tree), and the first run of a
branch with this backend on an AMD processor since the two changes about
the register. **172 passed, none failed, none skipped.**

- It builds (5 minutes 30 seconds on top of the cached build of
  upstream's 7.2 branch), and the 15 testcases of the tree which this
  branch can run pass. The one of the guest control service is as
  upstream has it here and is not run.
- **The VMs inside the virtual machine standing in for a host run on an
  AMD processor.** In runs 247 and 249, on such a processor, every VM
  there stopped at its first step, for a register the backend handed to
  a kernel which does not take it. Each of the seven VMs has the line
  now which the second change about the register writes (`NEM: The
  kernel does not take IA32_SPEC_CTRL for the guest (0), the register is
  left to it`) and runs: all 67 checks with the Linux guest and the
  device pass, and **all 35 with Windows and the drive in the slot**
  (Windows starts in 521 seconds, lets go of the drive 7 seconds after
  being asked, takes it again, has it taken by force and takes it once
  more). The IOMMU there is an emulated one of Intel on this processor
  too; an IOMMU of AMD has still not been part of anything.
- New on this branch and passing: the VM behind NAT, the appliance (the
  import warns about the serial port, the imported VM has no file for
  it, no shared folder and none of the extra data, has the extra data
  with `--options KeepExtraData`, and boots the guest), and Windows with
  the TPM 2.0 (starts in 25 seconds, uses the TPM with its own driver,
  goes on after a saved state is loaded). This is the TPM device with
  the command buffer interface as 7.2 has reworked it.
- Windows on the runner: installed in 260 seconds, started in 26. When
  its state is saved and loaded the log has the eleven lines about
  registers of the Hyper-V interface which the kernel does not have, as
  before; no VM of the run ended with a guru meditation.
- Windows letting go of a device has now passed in six runs out of
  seven on the two branches, on Intel processors and on this one.

**Runs 262 and 263** (2026-11-20, `sanitize`, for finding out, the
branches without the backend: `pci-passthrough-hotplug-7.1` @ `80d2f488`,
11 minutes, Intel Xeon 6975P-C, and `pci-passthrough-hotplug-7.2` @
`5d633ceb`, 13 minutes, Intel Xeon Platinum 8573C): the device testcase
built with AddressSanitizer, LeakSanitizer and
UndefinedBehaviorSanitizer on the two released lines, which it had only
been on the development line (run 233). On both: the 56 tests pass, the
three random tests run in their full length (20000 device models, two
million accesses to the root port, 100000 operations with devices
coming and going), and no sanitizer reports anything. The device, the
PCI bus code and the testcase are the same files on the branches with
the backend, so this stands for those too. The testcases of the tree
pass in both runs, 16 on 7.1 and 15 on 7.2.

**Run 264** (2026-11-20 to 21, `sim`, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `e759aa6f`, 34 minutes, Intel Xeon
6975P-C): the first run of the simulation with a device of two
functions, which is the part `mfhost`. **160 passed, none failed, none
skipped**; 59 of them are the new part.

- The virtual machine standing in for a host has two NVMe controllers at
  0000:01:00.0 and 0000:01:00.1 behind its root port, each with a drive
  of its own. Its kernel has them in one IOMMU group with nothing else
  in it, which is what makes them one device to hand over; the checklist
  script of INSTALL.md says so for each. Both are bound to `vfio-pci`.
- **Both functions passed through, no hot-plug** (8 checks): the guest
  has two controllers, reads from each drive what is on it (two
  checksums), writes to both, gets MSI-X interrupts of both, reads again
  after pause and resume; saving the state is refused and the VM runs
  on. What the guest wrote is on both drives of the host afterwards.
- **The device in the hot-plug capable slot** (19 checks): `showvminfo`
  tells the same for each function; the layout of each function is
  stored; `unplugpci` with the first function named has the guest asked
  and both drives gone after 8 seconds; `plugpci` with the second
  function named puts the device back and the guest reads from both
  drives; `unplugpci --force` takes both away from a guest which uses
  them and the VM runs on; put in again both are read. No line about a
  failed reset or register write.
- **A start without the device** (15 checks): the VM is built from the
  two stored layouts and the guest finds the slot empty. With one of the
  two functions bound to `vfio-pci` and the other not, `plugpci` is
  refused and the guest gets nothing of the device: all functions or
  none. With both bound the device goes in and both drives are read.
  The state is saved with the slot empty, and when it is loaded with
  the device there, the guest has both drives again.
- **The host takes the device back** (9 checks): both functions are
  removed on the host at once; the guest is asked and lets go, the host
  has both after 6 seconds, the VM runs on; after a rescan the device
  is put in again and both drives are read.
- The guest numbers its two controllers differently from one time to
  the next (the first function was `nvme0` once and `nvme1` twice in one
  VM), so its script finds each drive by the PCI device it belongs to.
- What this still does not have: the host can reset each of these two
  functions by itself. Functions which can only be reset together, as
  those of many graphics cards, are gone through by the testcase alone
  ("Reset of functions which can't be reset on their own"). And the
  guest was Linux.

**Run 265** (2026-11-21, `allsim`, for finding out,
`pci-passthrough-hotplug-7.1-kvm` @ `7f324666`, 128 minutes, AMD EPYC
7763): the branch for 7.1 with the device of two functions, the first
run of Windows with such a device, and the first run of a phase about
functions which the host cannot reset by themselves. **253 passed, 2
failed, none skipped.** It is also the first run in which the VMs
inside the virtual machine standing in for a host run on an AMD
processor on the branch for 7.1.

- What passed before passes: the 34 checks with the Linux guest on the
  runner, the 67 with the device of one function, the 36 with Windows on
  the runner.
- **The device of two functions on the 7.1 line**: the 59 checks of run
  264 pass here too.
- **Windows with the device of two functions** (41 checks, all pass):
  Windows starts with both functions in the slot (607 seconds), its
  NVMe driver has both controllers without a problem, and what it reads
  from each drive is what is on that drive; asked to, it lets go of the
  device and both functions are gone (8 seconds); put in again by
  naming the second function, it takes both and reads from both; taken
  by force and put in a third time, the same. The script in the guest
  finds the disk of a controller by the device the disk belongs to.
- **Functions the host cannot reset by themselves** (9 checks, 8 pass):
  the host is told to forget how it resets each of the two emulated
  controllers, which leaves the reset of their bus, as with many
  graphics cards. The device says so of each function, the VM is reset
  and the guest boots again and reads from both drives, the device is
  taken out of the slot and put in and is read again. The check which
  fails is the one on the log: the device asks the kernel for the reset
  of the bus, **the kernel does it and answers that it failed**
  (`VFIO#0: The device could not be reset (VERR_INVALID_FUNCTION)`,
  twice). The log of that kernel says why: `pcieport 0000:00:03.0: Data
  Link Layer Link Active not set in 100 msec`. The root port which QEMU
  emulates says that it reports whether its link is up and never
  reports it up, so a kernel which has reset the bus behind it waits for
  the link in vain. That is the port of the simulation, not the device
  of this work, and a port of a real host reports its link. What the
  run does show of the device: asked for a reset it cannot have
  confirmed, it says so once per reset, leaves the functions disabled
  until the guest sets them up, and the guest gets on. The simulation
  gives the machine with two functions a port which does not claim to
  report its link from here on (2.5 GT/s), with which the kernel takes
  the reset for done.
- **Windows where the drive is, the device of one function: Windows was
  stuck early in its start**, once, and the run waited the hour it had
  for it. The firmware had loaded Windows and the kernel of Windows was
  running (the start screen with the circle), 48 seconds after the VM
  was started. From then on nothing was read from the disk (1283 reads,
  which is what the loader makes), the storage driver of Windows never
  reset its controller, the guest left for VirtualBox for interrupts of
  the host only, some 70 times a second, and never for a device or a
  register, with CPU 0 at changing places in the kernel and its
  interrupts on. The circle on the start screen moved a few times in
  the hour, going by the pictures taken every three minutes. The VM
  never stood still. The same Windows, on the same runner, started in
  the machine with two functions afterwards without anything of the
  kind, and so it had in six runs before on other processors. This is not the stop of run 251, which came
  after a device was let go of; it is before Windows has a driver for
  anything. Not understood: the clocks of the two machines and of the
  two VMs are set up the same as far as the logs tell. The simulation
  now ends such a start after 15 minutes without a read from the disk,
  tells where the CPU is, what it leaves for and what time it is in the
  VM, and starts the VM once more, with the first start counted as
  failed.

Changed in the simulation after it: the port of the machine with two
functions, as said; the look at a stuck start and the second attempt;
and Windows with the device of two functions has the functions without
a reset of their own from the start, so that every time Windows
switches the slot off the bus is reset.

**Run 266** (2026-11-21, `allsim`, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `e759aa6f`, 68 minutes, Intel Xeon
6975P-C): the branch for 7.2 with all of that. **284 passed, none
failed, none skipped.**

- **The reset of the bus works against a real kernel.** With the port
  which does not claim to report its link, the kernel of the simulated
  host does the reset the device asks for and says so. With the Linux
  guest (9 checks): the device says of each function that it cannot be
  reset on its own, the VM is reset, the device is taken out of the slot
  and put in, the guest reads from both drives each time, and the log
  has the functions refusing their own reset three times over and no
  word of a reset which failed. The log of the kernel has the two
  functions reset together each time.
- **Windows with the device of two functions which can only be reset
  together** (43 checks, all pass): Windows starts with it in the slot
  (413 seconds), runs both controllers with its driver and reads from
  both drives; asked to, it lets go and both functions are gone (7
  seconds); put in by naming the second function it takes both and
  reads; taken by force and put in again, the same. Each time Windows
  switches the slot off the bus is reset, three times in the run, with
  no word of a failed reset. This is as near to a graphics card with its
  audio function in an enclosure as the simulation gets.
- Windows with the device of one function passes again, all 35 (it was
  stuck in its start in run 265; no start was stuck in this run).
- The 59 checks with the Linux guest and the device of two functions,
  the 67 with the device of one, and what runs on the runner itself
  pass.

What the simulation has not got of such a device: more than two
functions, a function which is not an NVMe controller, an option ROM,
legacy VGA, and a host which is not a virtual machine. (Functions
which are no drives, a ROM and legacy VGA have come since, see
"Machines with real hardware".)

**Run 267** (2026-11-21, `sim`, for finding out,
`pci-passthrough-hotplug-v1` @ `f563e7f8`, 38 minutes, Intel Xeon
6975P-C): the branch of the merge request, which is the development
line with its own KVM backend, with what the simulation has got since
its last run there (232). **169 passed, none failed, none skipped.**

- The device of two functions on the development line: all 68 checks
  pass, the 59 of run 264 and the 9 about functions which the host
  cannot reset by themselves, with the reset of the bus done by the
  kernel and reported done.
- The 67 checks with the device of one function pass, as in run 232.
- On the runner, new for this branch and passing: the VM behind NAT and
  the appliance exported and imported (the development line has the
  changes to the import by itself).
- The testcases of the tree which this line has pass, 12 of them; three
  of the shared clipboard are not where the step looks for them on this
  line, and the one of the guest control service is as upstream has it.

With that the device of two functions has been through the simulation on
all three lines, and the reset of the bus on the development line and
on 7.2. The device, the port and the testcase are the same code on the
three.

**Run 268** (2026-11-21, `allsim`, for finding out,
`pci-passthrough-hotplug-7.1-kvm` @ `7f324666`, 145 minutes, AMD EPYC
9V45): the branch for 7.1 with the changed root port, and a second look
at Windows where the device is on an AMD processor. **222 passed, 4
failed, none skipped.** The four are one thing: Windows did not get
through its start in the VMs inside the virtual machine standing in for
a host, in three starts out of three.

- **The reset of the bus on the 7.1 line**: the 9 checks of the phase
  pass, with the kernel doing the reset and reporting it done. With the
  59 others the device of two functions passes all 68 with the Linux
  guest; the 67 with the device of one function and everything on the
  runner pass too.
- **Windows on the runner**, which is one level of virtualization less
  on the same processor, with the same build: installed in 259 seconds,
  started in 25 and 21, all 36 checks pass.
- **Windows where the device is does not get through its start**, with
  the device of one function (an hour) and with the device of two (a
  first start given up after 18 minutes, a second one after 18 more).
  It is not stuck, as it looked in run 265: with the device of one
  function its disk was read some 500 times in the hour, where a start
  which works reads thousands of times in three minutes. It crawls.
- **What it is busy with**, from the counters the KVM of that machine
  keeps for the VM, which the simulation reads since run 265: in 18
  minutes the guest left 6.9 million times, 6300 times a second, of
  which VirtualBox saw 375000; 415000 interrupts were put into the
  guest, 380 a second, more than nine in ten of them after waiting for
  the guest to take interrupts again; it halted 13 times in all. No
  device of VirtualBox is involved (nothing by the I/O APIC, no access
  to a device since the firmware), so these are most likely interrupts
  of the timers which the kernel emulates for the guest, and what the
  guest does about each: some sixteen exits an interrupt. The CPU is at 100 per cent with
  that. At this depth an exit costs a hundred times and more what it
  costs on hardware (a millisecond to VirtualBox in run 220), and 6300
  of them fill the second; on a host which is not itself a virtual
  machine they would be next to nothing.
- So this is the simulation at its limit, on these AMD processors, and
  no finding about the device or about what a guest gets on hardware.
  On Intel processors Windows got through its start at this depth in
  every run so far (seven, runs 250 to 259 and 266),
  on AMD ones it did twice (run 261 on the branch for 7.2, 521 seconds;
  run 265 with the device of two functions, 607 seconds) and did not
  four times (runs 265 and 268, both on the branch for 7.1). Whether
  the two lines differ in this or the runs did is not known; the
  backend is the same code on both.
- What it does mean for the branch for 7.1: Windows with the device of
  two functions rests on one run there (265), and Windows with
  functions which can only be reset together has not run on that branch
  at all. Windows with the device of one function has passed on it four
  times (runs 250, 254, 258 and 259). The device code is the same on
  the three lines, and on 7.2 all of it has passed (run 266).

Changed in the simulation after it: every line which tells how a start
of Windows is getting on has the counters of KVM, so that a start which
works can be compared with one which does not; a start counts as stuck
when its disk is read fewer than a hundred times in a quarter of an
hour; the look at a guest which says nothing any more (run 251) has the
counters too; and the check on the resets of the bus is left out when
Windows never got up.

### INTx (WP8), from 2026-11-22

Not on any branch of a merge request yet: the work is on
`scratch/intx`, three commits on the head of
`pci-passthrough-hotplug-v1` (`6fe456f0`). The same three apply to the
branches for 7.2 and 7.1 as they are and are on `scratch/intx-7.2` and
`scratch/intx-7.1`. See "Where it is now" at the end of this section.

What was wrong is more than the notes said. They said that a device
which only has INTx does not work beyond its first interrupt. Reading
the device for this showed what the first interrupt leaves behind: the
interrupt line of the guest was raised and stayed raised until the
guest disabled INTx, switched to MSI or MSI-X, or the VM was reset. For
a guest a line which stays high is an interrupt which never ends: its
handler is called again as soon as it has returned. A Linux guest ends
that by switching the line off after a hundred thousand rounds, with
whatever else is on that line; Windows has no such way out. A driver
which enables MSI before its device can interrupt never meets this,
and the drive of the simulation is such a device, so no run did. The
driver of Windows for a High Definition Audio controller, which is what
the audio function of a graphics card is to it, uses INTx unless its
installation says otherwise, and graphics drivers are known to. So a
graphics card in a Windows guest, which is what this work is for, was
likely to meet it. That is from what is known of those drivers, not
from a run.

What the commit does: an interrupt of the device is a pulse on the line
of the guest, up and down again, which the PCI bus and the I/O APIC
have a level for. The host masks the interrupt of a device when it
passes one on, and nothing tells the device when the guest is done with
it, so the interrupt thread asks the device again (unmasks it) 100
microseconds later. A device which still has an interrupt says so at
once, which is another pulse; while it keeps saying so the time is
doubled, up to a longest time, which bounds what a device costs which
nobody deals with. It stays inside the device: the I/O APIC and the VMM
are as they were.

The longest time was 8 milliseconds in the first commit, which is what
runs 269 and 270 built, and is 2 milliseconds since the second, which
runs 271 and 272 built. A device which has its next interrupt ready every
time it is asked cannot be told from one nobody deals with, so the
longest time is also the pace of a device with many interrupts: 125 a
second with 8 milliseconds, 500 with 2. That is the price of sampling
the device instead of knowing when the guest is done, and why such a
device is better off with MSI or MSI-X.

The I/O APIC as the KVM backend of Cyberus Technology has it knows of
the trouble a raised line makes: it counts how often a line is passed
on without having gone down and holds it back for a tenth of a second
after ten thousand times (`Interrupt storm on GSI ..., delaying
injection`). With the line going down after each pulse that count
starts anew each time.

Two other ways were looked at and not taken. A callback from the I/O
APIC at the EOI of the guest is what the comment in the code had asked
for; it changes a device every VM has and the interfaces between it,
PDM and the PCI bus, on three lines and for two backends, and none of
that can be gone through by the testcase. Trapping every access of the
guest to the device while an interrupt is pending, which is what QEMU
does where the kernel cannot tell it of the EOI, needs the memory of
the device to change between mapped and trapped while the guest runs,
in the code which also takes a device out of the address space when the
host wants it back.

**Run 269** (2026-11-22, `tests`, for finding out, `scratch/intx` @
`42d73998`, 10 minutes, Intel Xeon 6975P-C): the first build. It builds
without a warning in a file it changes, and all tests pass, the new one
among them: five interrupts of a device which is dealt with at once
arrive as five pulses, with the line low after each and the device asked
after each; a device which holds its interrupt gets pulses at times
which grow, within bounds; the pulses end when it lets go, when the
guest disables INTx and when it switches to MSI, with nobody asking the
device then; a device which still holds its interrupt is heard at once
when the guest is back at INTx; after a reset of the VM the device is
asked and its interrupt arrives; and a device taken out of the slot
while it holds its interrupt gets no pulse and no question after that.
The fake kernel of the testcase has a function which holds its
interrupt for this.

**Run 270** (2026-11-22, `sanitize`, the same commit, 11 minutes): the
same with AddressSanitizer, LeakSanitizer and
UndefinedBehaviorSanitizer and the random tests in full length: all
pass, no report.

**Run 271** (2026-11-22, `tests`, for finding out, `scratch/intx` @
`b2b6e1ee`, 10 minutes, AMD EPYC 7763): the second commit, with the
longest time at 2 milliseconds and the bounds of the test changed with
it. It builds, and all tests pass.

**Run 272** (2026-11-22, `sanitize`, the same commit, 10 minutes, AMD
EPYC 9V45): the same with the sanitizers and the random tests in full
length: all pass, no report.

**Run 273** (2026-11-22, `sim`, for finding out, the same commit, 45
minutes, Intel Xeon 6975P-C): the simulation with the change, 177
checks, none failed. Its phase `intx` (on the `meta` branch) has the
Linux guest started with `pci=nomsi`, so that the driver of the drive
gets a line interrupt: the guest boots with the device, reads from the
drive, has the interrupt of the drive at the I/O APIC (`IO-APIC
16-fasteoi nvme0q0, nvme0q1`) and not as MSI or MSI-X, writes, reads
again after the VM was paused and resumed, boots again after a reset of
the VM and reads, and its kernel has no word of an interrupt nobody
answered for, of a line switched off or of a command which timed out. A
build without the change leaves the phase out. All other phases pass as
before, the device of two functions and the reset of its bus among
them.

**Runs 274 and 275** (2026-11-22, `tests`, for finding out,
`scratch/intx-7.2` @ `601e7710` and `scratch/intx-7.1` @ `97f447c7`, 10
and 8 minutes, Intel Xeon 6975P-C and AMD EPYC 9V45): the two commits on
the lines for 7.2 and 7.1, where they apply as they are. Both build, all
tests pass.

A reading by somebody who had not written it (2026-11-22). The change
to the device and its tests were given to a reader who knew neither,
with the questions a review asks: the threads and the file descriptors,
the arithmetic of the times, whether a device can end up never asked
again, and whether the tests check what they say. Nothing was found
which keeps a device from working. What was found, and what became of
it as a third commit (`6fe456f0`):

- When asking the device failed it was not asked again, with the host
  still masking its interrupt. It is tried again at the slowest pace
  now, and a test has the host refuse once.
- The check that a device which was taken out is not asked could not
  fail: the fake kernel did not see a request to what stands in for the
  device. It does now. And the device did send one such request, which
  it does not any more: a function which is out of service is not
  asked, and the interrupt thread takes the critical section of the
  slot for asking, without waiting for it.
- The fake kernel let INTx be unmasked which was not set up; vfio-pci
  does not. It refuses now and counts that with what it refuses
  otherwise, which the tests with interrupts check, the random ones
  among them.
- The rule for the time until the device is asked was tested by timing
  only, and the half of it which is for a device the host cannot ask
  directly not at all. It is a function of its own now, and a test goes
  through it by its numbers.
- The INTx test did not suspend and resume the VM. It does now, with
  the device holding its interrupt. Its lower bound for the pulses of
  such a device would have passed with a longest time of 25
  milliseconds; it goes by the time now.
- A comment was wrong about what asking at once is for when the thread
  gets going.
- Left as it is: for a device the host has to mask at its interrupt
  controller, which old devices are, the bound of 500 interrupts a
  second depends on how quickly the host passes the answer of the
  device on, and a slow host has the time start short again. What such
  a device costs stays bounded, by the shortest time plus that slowness.
  A rule which is slower to start short again would also slow down a
  device which is dealt with at once and has many interrupts, and
  nothing here can tell which of the two matters more. The comment at
  the times says so. Also left: each interrupt asks for an EMT by
  itself, which is 500 requests a second at most.

**Run 276** (2026-11-22, `sanitize`, for finding out, `scratch/intx` @
`6fe456f0`, 13 minutes, Intel Xeon Platinum 8573C): the third commit
with the sanitizers and the random tests in full length: it builds, 60
tests pass, no report.

Where it is now (2026-11-22, 11:17 UTC). The three commits are one
commit for each line, with the tree which was tested (`git diff` between
the two is empty): `4add131b` for `pci-passthrough-hotplug-v1`,
`a170413a` for the 7.2 branch, `2486f750` for the 7.1 branch. They are
not on those branches yet. Merged into the branches with the KVM
backend they are `scratch/intx-7.2-kvm` @ `26e4045a` and
`scratch/intx-7.1-kvm` @ `9f8f5cba`. Before the branches of the merge
requests get them: run 277, the simulation on `scratch/intx` with the
third commit; run 278, the whole simulation with Linux and Windows on
`scratch/intx-7.2-kvm`; and the same on `scratch/intx-7.1-kvm`. The
simulation has a step with Windows for this since (`win_intx` on the
`meta` branch): the script in the guest sets `MSISupported` to 0 for
the controller of the drive and starts the controller anew, so that
Windows gives it a line interrupt, and reads from the drive again. That
step has not run yet.

**Run 277** (2026-11-22, `sim`, for finding out, `scratch/intx` @
`6fe456f0`, 45 minutes, AMD EPYC 7763): the simulation with the third
commit: 177 checks, none failed, the phase `intx` among them. With that
`pci-passthrough-hotplug-v1` has the commit (`4add131b`, pushed on
2026-11-22). The branches for 7.2 and 7.1 and those with the KVM
backend wait for runs 278 and 279, the whole simulation on
`scratch/intx-7.2-kvm` and on `scratch/intx-7.1-kvm`.

**Run 278** (2026-11-22, `allsim`, for finding out,
`scratch/intx-7.2-kvm` @ `26e4045a`, 133 minutes, AMD EPYC 7763): the
whole simulation on the 7.2 line with the KVM backend: 264 checks pass
and 5 fail, none of them for the device. Everything with the Linux
guest passes, the phase `intx` with it: a guest which does not use MSI
has its drive at the I/O APIC that backend has. Windows with the device
of two functions got through its start and through every step with the
slot. The five:

- Windows with the drive of one function did not get through its
  start, twice, as on this kind of runner before (see "Run 268").
- The step with Windows and INTx ran for the first time. Windows
  started both controllers anew with `MSISupported` at 0, its driver had
  both again, and what it read from both drives afterwards is what is
  on them. Whether it was a line interrupt it read with, the run does
  not tell: the script in the guest asked WMI for the interrupts of a
  controller and found nothing, and the two checks which wanted a small
  interrupt number failed for that.
- After that step the guest did not shut down when it was told to. It
  was alive, with 56 lines saying so after the step. It did not see the
  DVD which tells it to shut down, which was the second DVD it was
  given; the two were alike in name and size, which is the likeliest
  reason and is not shown.

Changed in the simulation after it (`meta` @ `151334a`): what kind of
interrupt a function has is told by the host, whose `/proc/interrupts`
has a line `vfio-intx` for a function with a line interrupt and lines
`vfio-msix` for one with messages, and counts them; the checks want the
first, none of the second, and the count to have gone up while the
guest read. The script in the guest goes through all resources Windows
has given out. The two DVDs differ in name and size. Run 282, the part
of the simulation with Windows on the same branch, is the first with
that. The branches for 7.2 and 7.1 wait for it.

**Run 279** (2026-11-22, `allsim`, for finding out,
`scratch/intx-7.1-kvm` @ `9f8f5cba`, 110 minutes, Intel Xeon 6975P-C):
the same on the 7.1 line, started before the simulation was changed:
292 checks pass and 5 fail. Everything with the Linux guest passes, the
phase `intx` with it. Windows got through its start with the drive of
one function and with the device of two, and through every step with
the slot. The five are those of run 278 again, in both parts with
Windows: the script in the guest could not tell the interrupt of a
controller, and the guest did not see the DVD which tells it to shut
down. As there, Windows read from the drives after their controllers
were started anew, and what it read is what is on them. Run 283 is the
part with Windows on this branch with the simulation as it is since.

**Run 282** (2026-11-22, `winsim`, for finding out, the branch of run
278, 46 minutes, Intel Xeon 6975P-C): the part with Windows, with the
simulation as changed: all 155 checks pass. Before the step Windows has
messages for both controllers (interrupt numbers above four thousand
million) and the host has its lines `vfio-msix` for them. After it
Windows has IRQ 16 for both, and the host has one line for both:
`23: ... IR-IO-APIC 23-fasteoi vfio-intx(0000:01:00.0),
vfio-intx(0000:01:00.1)`. Those are two functions of a device which
share an interrupt line, as the functions of a graphics card can.
Windows reads what is on the drives with that, the host counting 128
interrupts meanwhile with the drive of one function and 311 with the
device of two, keeps running, and shuts down when it is told to.

With that the branches for 7.2 have the change:
`pci-passthrough-hotplug-7.2` @ `a170413a` and
`pci-passthrough-hotplug-7.2-kvm` @ `26e4045a`, pushed on 2026-11-22.

**Run 283** (2026-11-22, `winsim`, for finding out, the branch of run
279, 42 minutes, Intel Xeon 6975P-C): the same on the 7.1 line: all 155
checks pass, with the same to be seen of the interrupts: IRQ 16 in
Windows for both controllers, one line `vfio-intx` for both functions
on the host, 106 interrupts of the host while Windows read with the
drive of one function and 251 with the device of two.

With that the branches for 7.1 have the change as well,
`pci-passthrough-hotplug-7.1` @ `2486f750` and
`pci-passthrough-hotplug-7.1-kvm` @ `9f8f5cba`, and every branch of a
merge request about the passthrough work has it (2026-11-22, 14:35
UTC). What "Where it is now" above names as waiting is done. Seen
nowhere: a device which has nothing but INTx, the audio function of a
graphics card, hardware.

**A device whose second function is an audio controller** (the part
`hdawinhost` of the simulation, on the `meta` branch since 2026-11-22).
What comes nearest here to a graphics card with its sound: the device
behind the port is a drive and a High Definition Audio controller as
its two functions, both in one IOMMU group, and Windows is the guest.
Windows has a driver of its own for such a controller, and HWTEST.md
says of it that it runs the controller with a line interrupt unless it
is told otherwise; the part is to show whether that is so. It tells
which interrupt the audio function has by what the host has for it,
whether the driver of Windows finds the codec behind the controller,
and it has Windows play three seconds of silence and tells how long
that took and how many interrupts the host counted meanwhile, once as
Windows set the device up and once after the drive was told to use
INTx, so that both functions have a line interrupt. The steps with the
slot are those of the part with two drives.

**Run 284** (2026-11-22, `winsim`, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `26e4045a`, 163 minutes, AMD EPYC
9V74): the first run with that part, and it tells nothing about it: 93
checks pass, 5 fail, 1 is skipped. The runner had an AMD processor, on
which Windows does not get through its start two levels of
virtualization deep (see "Run 268"): the parts with one drive and with
two gave up after two attempts each, and the new one waited an hour for
a Windows which crept along at the pace known from there, some seven
thousand exits a second for 440 interrupts. What the run does show of
the new part: the host has the two functions in one group and both
bound to `vfio-pci`, and the VM is created with both. The audio
controller as QEMU emulates it has no reset of its own; the step which
has the host forget the resets of the functions gave up over that and
counts it as done since.

Changed after it: a run can name the parts of the simulation it is
about (input `sim_parts` of the workflow), and such a run is cancelled
at its start when it is for Windows two levels deep and its runner has
an AMD processor, which the workflow tells in its first steps. Run 285
is the part with Windows on the runner and the new part, nothing else.

**Run 285** (2026-11-22, `winsim` with those two parts, for finding
out, the same branch, 60 minutes, Intel Xeon 6975P-C): 116 checks pass,
3 fail, 2 are skipped. The part ran. Windows started with the device of
a drive and an audio controller and went through every step with the
slot: asked to let go of it, the device put in again, taken away
without asking, put in again, each time with the reset of the bus the
device needs when its functions have no reset of their own (the audio
controller as QEMU emulates it has none to begin with). The drive
worked each time, at the end with a line interrupt.

What the part was for it could not tell. The Windows of the simulation
is a Server Core, and that has no driver for a High Definition Audio
controller: the function is there and shows with problem 28, and
Windows has nothing to play sound with. The three checks about the
codec are the three which failed; since this run that is told once, as
skipped. The line interrupt the host has for the audio function is the
one a function has before any driver has set it up.

What Windows does with such a controller where it has the driver is
told another way since: the inventory for Windows (`hw/inventory.ps1`,
see "Machines with real hardware") has a line for each graphics card
and each sound controller on the PCI bus with the kind of interrupt
Windows runs it with. Where it was tried, on a Windows 11 which is a VM
itself, the High Definition Audio controller of that VM has the driver
of Windows for it (`HDAudBus`) and a line interrupt. That is one
emulated controller. The inventory of a machine with a graphics card
tells it of the sound function of a real one.

Not done: the new test against the device as it was
(`scratch/intx-before`), a run which ends well when the test fails.
That the test fails there is what reading says: the line is left high
and the device is never asked again, and the test checks both. It was
not seen.

State of `pci-passthrough-hotplug-7.2-kvm` (pushed): the 7.2 branch as
above, the backend of Cyberus Technology in its version of 2026-10-21 as
one commit (source, licence and the one place merged by hand are in its
message), two commits about the register, and one about the Hyper-V
registers in a saved state. It is built with `configure --with-kvm`.
Every check of the simulation passes on it since run 253; run 261 went
through all 172 there are now, on an AMD processor.

State of `pci-passthrough-hotplug-7.1-kvm` (pushed): the 7.1 branch as
above, the backend in its last version for the 7.1 line (2025-11-03, two
places merged by hand), the same two commits about the register, and the
7.1 branch merged in again for the change to `Console::i_saveState`. It
builds since run 249. Since run 254 it also has the change to the
backend about the Hyper-V registers in a saved state and what was taken
over from the 7.2 branch, and every check of the simulation passes on
it. Windows has had the drive in the slot, out and in again in runs 250,
254, 258 and 259 and stopped after the first removal in run 251, which
is not understood yet. Run 259 had the head `9e858a53`, with everything
taken over from 7.2 and the size check in the ACPI device; one commit
came after it, which changes a testcase only (`tstGuestControlSvc`) and
is built, with the testcase passing, in run 260.
Merge request [#4](https://github.com/MarquisDeGris/virtualbox/pull/4).

### Machines with real hardware, from 2026-11-22

The runners of the workflow have no graphics card, no IOMMU to switch
on and no device to pass through, and the machine this work is done on
is a virtual machine. For a machine which has such things the `meta`
branch has a directory `hw/` since 2026-11-22, see its README: scripts
which are started there with one command, write down what they find
field by field, and publish it on the branch `hw-results`, from where
it is read when this work goes on. Whoever starts them does not have to
know what they are for, and an assistant is not needed for it; where
one is used, the README has the one command which keeps it to the two
scripts.

So far there is the inventory, for Linux and for Windows: processor,
virtualization, IOMMU groups, the graphics cards and what shares their
groups, what there is for building. It only reads. What it writes has
no name of a machine or a person in it, and both scripts refuse a
result which has; the fork is public.

For a machine which runs Windows the README has the plan: the
inventory there, then Linux from an external drive with the IOMMU
switched on in the firmware, a VirtualBox built by the workflow fetched
instead of built, the card bound to `vfio-pci` by the person at the
machine, and the tests as one command each.

What exists for the steps under Linux (`hw/linux/`, the README lists
them):

- `fetch.sh` fetches the VirtualBox the workflow has built and tells
  which packages of the distribution it needs and are missing. Nothing
  is built or installed on the machine.
- `prereq.sh` names the device the tests are going to be about, the
  first graphics card which is not the one the firmware shows its
  screen on, and goes through the checklist of INSTALL.md for it.
- `bind.sh` prints what giving the device to `vfio-pci` takes and does
  it when it is told to, as root. It refuses the card the firmware
  shows its screen on.
- `test-a.sh` is the first test and needs no operating system in the
  VM: a VM with the device in the hot-plug capable slot starts, the
  device is taken out and put in twice, the VM is reset and powered
  off. The result has what VirtualBox tells of the device at each step
  and the lines the log of the VM has from the device.

**The build to fetch.** The workflow has a flavor `package`: like
`tests`, and then the directory VirtualBox runs from is made one file,
with a text in it which says what it was built from and what it needs
at run time. A second workflow, `release.yml`, publishes the file of
such a run in the release `hw-builds` of the fork, a pre-release, from
where it can be fetched without logging in; that job is the one place
in the workflows which may write to the repository. **Run 286**
(2026-11-22, `package`, `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a`,
11 minutes) made the first one, 110 MB, and the release workflow
published it. `hw/builds.txt` lists it. That build is the 7.2 line with
the KVM backend; it has no emulated 3D in it (`--disable-dxvk`).
**Run 321** (2026-11-24, `package` with 3D acceleration, the same
branch @ `585a8166`, 37 minutes, Intel Xeon 6975P-C) made the build
which was fetched from then until run 362, `vbox-585a816662b0-3d-ubuntu2404.tar.zst`,
155 MB. It has the change to the device of that day, see "The device
does not ask a function which is out of service". The build without 3D
acceleration is still the one of run 286 and does not have it, which
`hw/README.md` says. **Run 322** (the same day, `sim` with the part
`barhost`, the same branch and commit, 24 minutes, Intel Xeon Platinum
8573C) fetched the new build as a machine with real hardware does: the
script which fetches gets the file which is listed, with its checksum,
and its `VBoxManage` runs; the first test goes through its 15 checks
with that build and the device of four gigabytes. All 50 checks of the
run pass. **Run 362** (2026-11-25, `package` with 3D acceleration, the
same branch @ `572356d1`, 12 minutes, AMD EPYC 9V45) made a build
which was the one to fetch for some hours,
`vbox-572356d18f9e-3d-ubuntu2404.tar.zst`, 155 MB: it has the PCI lock
where a function goes away for the guest, see "A second reader for four
later commits", and the testcase passes on that head in the same run.
No run fetched it. **Run 366** (the same day, `package` with 3D
acceleration, the same branch @ `cc3dc981`, 16 minutes, AMD EPYC 9V74)
made the build which was fetched until the next day,
`vbox-cc3dc981fd82-3d-ubuntu2404.tar.zst`, 155 MB: it has, besides, the
lock of the slot let go of where a live state is refused, see the same
section, and the testcase with its 59 tests passes in the run. **Run
367** (`sim` with the parts runner, simhost and barhost, the same
commit, 49 minutes, AMD EPYC 9V74) fetched it as a machine with real
hardware does: the script gets the file which is listed, with its
checksum, its `VBoxManage` runs, and the first test goes through its 15
checks with that build. All 130 checks of the run pass. **Run 378**
(2026-11-26, `package` with 3D acceleration, the same branch @
`b1136fa2`, 20 minutes, Intel Xeon 6975P-C) made the build which was
fetched until 2026-11-28, `vbox-b1136fa26e96-3d-ubuntu2404.tar.zst`, 155 MB: it
has, besides, the two changes to Main of that day, see "Who waits for
whom, in Main and in the root port". The testcase passes in the run.
**Run 379** (the same day, `sim` with the parts runner and barhost,
strict, the same commit, 29 minutes, AMD EPYC 9V74) fetched it as a
machine with real hardware does: the script gets the file which is
listed, with its checksum, its `VBoxManage` runs, and the first test
goes through its 15 checks with that build. All 51 checks of the run
pass. **Run 413** (2026-11-28, `package` with 3D acceleration, the same
branch @ `17f8e83b`, 14 minutes, Intel Xeon 6975P-C) made the build
which was fetched until 2026-12-04,
`vbox-17f8e83b630c-3d-ubuntu2404.tar.zst`, 154 MB. It has, besides,
the changes of 2026-11-27, which are about what
real hardware does more often than the simulation: a kernel which
gives no legacy VGA ranges for a card is told as that, a device
without its addresses on the host is refused with words for what gets
them back, and a device the host reported an error of is held on to
until the host has reset it. No run needed that build; it was made for
whoever tests next. The testcase passes in the run. **Run 415** (the
same day, `sim` with the parts runner and barhost, strict, the same
commit, 34 minutes, Intel Xeon 6975P-C) fetched it as a machine with
real hardware does: the script gets the file which is listed, with its
checksum, its `VBoxManage` runs, and the first test goes through its 15
checks with that build. All 64 checks of the run pass. **Run 433**
(2026-12-04, `package` with 3D acceleration, the same branch @
`68ff1d2e`, 12 minutes, AMD EPYC 9V45) made the build which was fetched
until 2026-12-11, `vbox-68ff1d2edd41-3d-ubuntu2404.tar.zst`, 155 MB. It has,
besides, the change about a device which leaves in the moment a VM is
powered off or destroyed, see "The end of a VM, and a device which goes
at that moment", and the testcase passes in the run with its 66 tests.
It was published some hours after it was built: the run of the whole
simulation on that head got a runner on which Windows does not start
in the machine which stands in for a host (run 429), and the build
waited for a run which had Windows with a device (run 434). **Run
435** (the same day, `sim` with the parts runner and barhost, strict,
the same commit, 37 minutes, Intel Xeon 6975P-C) fetched it as a
machine with real hardware does: the script gets the file which is
listed, with its checksum, its `VBoxManage` runs, and the first test
goes through its 15 checks with that build. All 67 checks of the run
pass. **Run 468** (2026-12-11, `package` with 3D acceleration, the
same branch @ `73fdaf95`, 18 minutes, AMD EPYC 9V74) made the build
which is fetched since, `vbox-73fdaf9596d4-3d-ubuntu2404.tar.zst`,
155 MB. It has, besides, the six commits which came of the reading of
the whole device, see "A reading of the whole device for security",
and what upstream has on its 7.2 branch since October; the testcase
passes in the run with its 71 tests. It was published when Windows
with a device and the Linux guest with every check counting had run
on that commit (runs 463 and 464). **Run 469** (the same day, `sim`
with the parts runner and barhost, strict, the same commit, 36
minutes, Intel Xeon 6975P-C) fetched it as a machine with real
hardware does: the script gets the file which is listed, with its
checksum, its `VBoxManage` runs, and the first test goes through its
15 checks with that build. All 67 checks of the run pass.

The inventory has, since 2026-12-03 (version 2 of `hw/inventory.sh`),
the port in front of each card and what the kernel does about that
port by itself: reporting errors, hot-plug, and downstream port
containment, which is a port taking its link down on an error. The
device holds on to a device through that as well as through a reset of
the bus, but the simulation has only seen the reset, as its port
contains nothing; the inventory of a machine with real hardware tells
which of the two there is. Run 420 has the line for the emulated card of the part `vgahost`:
`pci-0000:01:00.0-port: 0000:00:03.0, class 0x060400, the kernel runs
on it: pme aer`, which is a root port with error reporting and without
containment, as the port of the simulation is.

Since 2026-12-21 (version 4) it also has whether the machine uses
interrupt remapping and what the three settings are which make the
kernel go on without the protection (`allow_unsafe_interrupts` of the
two modules, and the mode of VFIO without an IOMMU), where the kernel
has them: the device is to refuse a host which has the first set, see
the row of that day in Decisions, and the inventory tells before the
test whether a machine is such a host. The new lines were tried with
files standing in for `/proc/interrupts` and `/sys/module`; no run has
had them yet.

Since version 3 of the same day the inventory also tells how many
bits of physical address the processor has (`cpu-address-bits`), by
which the firmware of a VM sets memory aside for a port with an empty
slot, see "A device with gigabytes of memory". Run 425 is the first
with it: `cpu-address-bits: 48 bits physical, 57 bits virtual`, in
the inventory of the runner and in that of the machine which stands
in for a host in the part `vgahost`.

**The scripts tried here.** The simulation runs `test-a.sh` at the end
of its parts with the Linux guest, with the emulated NVMe drive as the
device, so that the script has run before it runs where a run costs
somebody an evening. **Run 287** (2026-11-22, `sim`, the same branch,
42 minutes, Intel Xeon 6975P-C; 177 checks pass, 2 fail) was its first
run, and the two which failed are the script, with one function and
with two: it ended at creating its VM, whose settings went to the home
directory of root and not under the directory the script says it stays
in. Corrected. **Run 288** (2026-11-22, `sim` with the parts `runner`
and `simhost`, 29 minutes, Intel Xeon 6975P-C): all 109 checks pass,
and the script goes through its 15 checks: the VM starts with the
device, VirtualBox tells the device in the slot and in use, out and in
twice, the reset, the power off, the device with `vfio-pci` afterwards,
and no line of the device in the log about something which did not
work.

**A second test** (`hw/linux/test-b.sh`, from the evening of
2026-11-22). The first test has no operating system in the VM. The
second puts a small Linux guest together on the machine it runs on: the
kernel that machine runs, the modules the kernel has for the functions
of the device with their firmware, and an init which tells on the
serial port of the VM what the guest makes of the device: which driver
has it, where its BARs are and how large, its interrupts, and for a
graphics card its connectors and whether a monitor is on one. The
script makes checks of that. It is what a run on hardware is to tell
beyond "there was a picture".

It took four runs to get it to run here (289 to 292, each `sim` with
some parts; the first script passed in all of them):

- Run 289: the guest did not start. It was to be started by a script
  for the shell of the firmware, a way the simulation has as a fallback
  and had never gone. The guest is a unified kernel image now, as the
  guests of the simulation are.
- Runs 290 and 291: the guest still said nothing, in ten minutes. The
  VM of the scripts had two CPUs and time passing at its usual pace;
  the guests of the simulation have one CPU and time at a twentieth of
  its pace in the machine standing in for the host, as every exit from
  a guest is slow there. The scripts can be told both, which the
  simulation does and a machine with real hardware does not need.
- Run 292: the guest starts. With the drive the script goes through
  its 12 checks.

**A device with four gigabytes of memory** (the part `barhost` of the
simulation, since the same evening). What a graphics card has and the
drive of the simulation does not is memory by the gigabyte, in a BAR
which the firmware of the VM and the guest have to place above four
gigabytes and which the VM has to map as a whole. Nothing had tried
that. The part has a device whose memory is nothing but memory (ivshmem
of QEMU), four gigabytes of it, kept in a file on the runner, and no
reset of its own. The two scripts run with it, and the guest of the
second writes to the first and to the last four bytes of the memory.

What runs 291 and 292 showed with it: the VM starts with the device,
the device is taken out of the slot and put in twice, the VM is reset
and powered off (the first script, 15 checks). The guest has the memory
at four gigabytes, above the memory of the VM, with its full size; it
reads back what it wrote to both ends; and what it wrote is in the file
at both ends (run 292). One check of the second script failed there
and was the check's fault: a module of the kernel names the device,
the one of the virtio devices, which names every device of their
vendor and does not take this one. Run 293 has the check as it is meant, with a device no driver is expected for, and the connectors counted by whose they are: both scripts go through their checks with the device, 15 and 12, and what the guest wrote is in the file.

That is four gigabytes with a device which has no driver. A graphics
card has more, registers besides memory, and a driver which sets the
card up; the size alone is what this tells of.

**The ROM of the device** (run 294). A graphics card has its firmware
in its ROM, and its driver reads it there. The passthrough device
copies the ROM when the VM gets the device, and until this run that
had run with the stand-in for the kernel of the unit tests only. The
device of four gigabytes has a ROM now, 64 KiB which are a file of the
runner, and the second script has the guest read the ROM and compares
its size and checksum with what the host has: what `bind.sh` read
before the device went to vfio-pci, or what the host reads when the
test starts. Run 294: `bind.sh`, which ran for the first time, read
the bytes of the file, and the guest reads the same.

**A graphics card, as far as the simulation has one** (the part
`vgahost`, run 294). The device is the standard VGA adapter of QEMU:
16 MB of video memory, registers in memory, a ROM with a BIOS in it,
legacy VGA ranges, no interrupt and no reset of its own. It is the
adapter the machine standing in for the host starts with, so its ROM
is the copy the firmware of that machine made. The kernel has a driver
for it, which makes a card with one connector of it and takes a
monitor to be on that: what the second script looks for with a
graphics card and had had nothing to find it with. Run 294, at the
first try:

- The first script goes through its 15 checks with it.
- The second, 16: the driver of the guest has the card and its video
  memory, the guest reads the 39424 bytes of the BIOS as the host
  does, the card has its connector with a monitor on it, and the
  connector of the adapter the VM has anyway is not counted for it.
- The second once more with `HW_VGA=yes`, 20: the VM has no graphics
  adapter of its own and is given the legacy VGA ranges of the card
  (`ExposeVga`), which is what it takes for a card to show a guest
  from its start. Before a driver has the card the guest reads a
  register through the legacy ports and the start of the text memory,
  which has the first letter of what the firmware of the machine
  standing in for the host wrote to its screen. It sets three
  registers through the ports and reads them back, and reads back what
  it writes to both ends of the memory at 0xa0000. Then the driver
  takes the card as before.

What this is not: a card with a display engine a driver has to set up,
with firmware to load, with interrupts, with a driver for the firmware
of the VM in its ROM, or with anything which takes its time on real
hardware. It is the paths of the passthrough device for a ROM, for
video memory which a driver maps, and for the legacy ranges, each for
the first time with a guest.

Runs 292 to 295 are of the branch for 7.2 with the KVM backend of
Cyberus Technology, which is the build that is published for machines
with real hardware. Run 296 is the development line with the same two
parts and run 297 the branch for 7.1 with that backend, the latter on
an AMD processor; all their checks pass as well, 58 and 59.

**Every script once** (run 295). What a machine with real hardware is
to run had in part run nowhere. The simulation runs all of it now,
with one of the two parts above:

- On the runner: `fetch.sh` gets the build as it is published, finds
  it to be the one `builds.txt` lists, and its VBoxManage runs. The
  inventory is written, and `publish.sh` puts it on the branch for
  results as `popolupo`, in a repository which is made for that on the
  runner and gone with it.
- In the machine standing in for the host: the inventory tells of the
  IOMMU and, in the part with the VGA adapter, of the graphics card
  with its driver, its IOMMU group and that the firmware shows its
  screen on it; `prereq.sh` finds nothing missing; and the first test
  passes once more with the build which was fetched, which is the one
  somebody at such a machine gets.

All 58 checks of the run pass. The inventory for Windows ran on one
machine, a VM, and publishing it from there worked the same way
(2026-11-22).

Since run 297 the part with the device of four gigabytes ends with
`bind.sh --undo`, after which the host has the device back.

**One command for what takes root** (`hw/linux/tests.sh`, run 299).
Binding the device, the checklist as root and the tests were four or
five commands with `sudo`. They are one now, which runs the scripts
that were there one after the other, the second test twice for a
graphics card, and tells at its end which results there are.
`prereq.sh`, which is run before it and without root, tells what the
second test needs to put its guest together, so that it can be
installed first and no test stops for it. Run 299: after the device was
given back to the host, the one script binds it again, goes through the
checklist and has both tests pass, 15 and 14 checks.

**A third test, in which the device leaves the guest and comes back**
(`hw/linux/test-c.sh`, 2026-11-25, run 357). The scripts had a VM
without an operating system which has the device taken out and put in,
and a guest whose drivers take the device. What this work is about was
not among them: a guest whose driver has the device, and the device
leaving and coming back. The third test is the second one with that
added, twice: the guest is asked for the device and lets go of it, the
device is out of the slot and stays with `vfio-pci`, it is put in
again, and the drivers which had it take it again. The guest tells on
its serial port, whenever it changes and every five seconds, which
driver has which function, how many connectors the graphics cards
behind the port have and on how many of them something is, and what its
kernel says about the devices meanwhile; the script makes checks of
that. `tests.sh` runs it last, `HW_SKIP_PLUG=yes` leaves it out.

Run 357 (`sim` with the four parts which run these scripts,
`pci-passthrough-hotplug-7.2-kvm` @ `05f1d33a`, 67 minutes, AMD EPYC
9V74): all 215 checks pass. The third test passes with the drive (25
checks; the driver `nvme` has it again), with the device of two
functions (27), with the device of four gigabytes which no driver takes
(26, and the same once more from `tests.sh`), and with the graphics
adapter of the emulator (31): its driver, `bochs-drm`, lets go of the
card and takes it again with its connector and what is on it, two to
three seconds after the card was put in. The guest lets go five to
eight seconds after it was asked, five of which its kernel waits after
the attention button. What this is not: a real graphics card, whose
driver has more to give up and to set up again than that one, and a
cable which is pulled, as the device stays where it is on the host.

Not tried: anything on a machine with real hardware and with the
graphics card of one; a device which a driver of the host takes back,
as the simulated host has none for its device; publishing to the fork
from another machine, which takes the right to push there; the command
for an assistant. No result has arrived on `hw-results` (2026-11-23,
05:45 UTC).

### 3D acceleration for VMs, from 2026-11-23

What the tracker of upstream has about 3D, requests and reports, takes
a VM with 3D acceleration to be worked on, and nothing here could run
one: the builds of the workflow have no user interface, for which
configure switches 3D off, and a runner has no graphics card.

Both can be had. A run which has `VBOX_WITH_VMSVGA3D=1` among its
arguments for kmk builds with 3D acceleration: configure is not told
to leave out DXVK, which is what renders for the graphics adapter of a
VM on a Linux host and is part of the tree from 7.2 on, and
`LocalConfig.kmk` switches on again what configure switches off. On a
runner the renderer is the one Mesa has in software for Vulkan, which
DXVK takes where there is nothing else.

The simulation has a phase for such a build, `gfx3d`, on the runner: a
VM with 3D acceleration and a guest which has the kernel driver for
the graphics adapter of the VM. With the adapter in this mode that
driver keeps what is on the screen in objects of guest memory, which
the host reads from and writes to at the guest's word; the guest
writes 4000 lines of text to its screen. Nobody looks at the picture.

Run 301 (2026-11-23, `sim` with the part on the runner,
`scratch/intx-7.2-kvm` @ `26e4045a`, 20 minutes, AMD EPYC 7763), at
the first try:

- The tree builds with 3D acceleration, in 13 minutes on top of the
  build of the base.
- A VM with it starts and boots the guest. Its log has DXVK 2.6.2 and
  Direct3D at feature level 11_1. The driver of the guest has the
  adapter, is offered shader model 5, writes its screens, and the
  guest runs on.
- 37 checks pass and 2 fail, both for what the check looked at: three
  lines the driver says of every adapter which is not of its maker,
  and counters which count something else than was thought. A picture
  of the screen as the host has it is taken in their place.

Run 302 (the same day, the same commit, with the parts on the runner,
with the device of four gigabytes and with the VGA adapter, 31
minutes, Intel Xeon Platinum 8573C): all 69 checks pass. The phase
with its checks put right: the picture of the screen of the VM, taken
from the host, is the last 49 of the 4000 lines the guest wrote, each
readable. And the build with 3D acceleration goes through the parts
with a passed through device as the build without it does, the
scripts for a machine with real hardware included.

Run 303 made the package of that build, which is published next to
the one without 3D acceleration and has "-3d-" in its name. It is the
build `hw/linux/fetch.sh` fetches when it is not told which: one build
for whatever is tried on a machine with a graphics card, the
passthrough and VMs with 3D acceleration.

**Windows with 3D acceleration** (run 306, 2026-11-23, the parts on
the runner with the Linux guest and with Windows, 47 minutes, Intel
Xeon 6975P-C, all 86 checks pass at the first try). A graphics adapter
with 3D acceleration is of use to Windows with the driver for it only,
which is part of the Guest Additions. The part with Windows has a
phase for a build with 3D acceleration: the Guest Additions which
Oracle publishes for the release line (7.2.22) are fetched and
installed in the guest without a question asked, Windows is started
again in the VM with 3D acceleration switched on, and the simulation
has the screen change forty times with keys. It is done on top of a
snapshot which is given up afterwards.

- The Guest Additions install in 16 seconds, and the graphics adapter
  goes from the basic driver of Windows to the one of the Guest
  Additions.
- Started with 3D acceleration, that driver tells the host that it
  runs with it (in the log of the VM: 3D, VGPU10), the host puts the
  screen out by the accelerated way and counts 266 pictures brought to
  the screen that way in four minutes. The picture kept at the end is
  the sign-in screen of Windows, drawn as it should be.
- The VM and the guest run on through it, and Windows shuts down when
  told to.

It is Windows Server 2025 without the desktop, whose sign-in screen is
most of what there is to draw; a desktop with programs which draw
themselves is more than this.

What this is not: a program in a guest which draws in 3D, or the
driver of a graphics card. It is the way from the driver of a guest
through the adapter to a renderer, with a Linux guest which writes
text and with Windows which shows its sign-in screen.

What is to come of it: Windows with 3D acceleration with the whole
build under the sanitizers (see "VMs with the sanitizers"), and a
Windows with a desktop and a program which draws, which is what the
reports in the tracker are about.

### VMs with the sanitizers, from 2026-11-23

The testcase of the passthrough device has run with the sanitizers of
GCC from the start, against a stand-in for the kernel. Since run 305
the workflow can build the whole tree with them
(`VBOX_WITH_GCC_SANITIZER=1` among the arguments for kmk, the switch
the tree has for it) and run the simulation with that build: VBoxSVC,
VBoxManage and the VM process with every device in it, with a real
kernel under them and a guest which runs. What the address sanitizer
finds ends the program at that place and is written to a file.

Run 305 (2026-11-23, `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a`,
the part on the runner, built with 3D acceleration too, 37 minutes,
Intel Xeon 6975P-C):

- The tree builds that way, in 22 minutes, and its programs run: the
  VMs boot with KVM, and a phase takes about twice its time.
- One finding, six times, the same in VBoxSVC and in each of the five
  VM processes: the event queue Main has for XPCOM frees an event as
  another type than it was allocated as (`NativeEventQueue.cpp`,
  `plEventDestructor`), with the size of the smaller type, 120 bytes
  for an object of 128. It is code of upstream which has nothing to do
  with a guest, and the allocator of the C library takes no notice of
  the size. The sanitizer ends the program at it, which made one check
  fail: the VM which had saved its state was gone before that was
  told.
- Nothing else. No report about a device, about the VMM, about the
  passthrough code as far as the part on the runner runs it (the empty
  slot), or about the graphics adapter with 3D acceleration and the
  renderer under it, whose phase passed. No report of undefined
  behaviour at all.
- 35 checks pass, 2 fail: the saved state, and the check that the
  address sanitizer has nothing to say.

The finding is put right on a branch of its own,
`fix/event-queue-delete-type`, one commit on `main` of upstream, which
is merge request #7 of the fork. Run 307 (the same day, 22 minutes,
AMD EPYC 9V74) is that branch with the sanitizers: the development
line builds that way too, in 17 minutes, all 20 checks pass, and with
this kind of finding left switched on the address sanitizer has
nothing to say, of VBoxSVC or of a VM process. For a tree which has
the defect the simulation tells the sanitizer to let this one kind of
finding pass, so that the programs get further.

**The parts with a passed through device, with the sanitizers** (run
309, the same day, `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a`, the
parts on the runner, with the drive and with the device of four
gigabytes, 61 minutes, AMD EPYC 7763). The settings of the sanitizers
go into the machine which stands in for a host, where VirtualBox has a
kernel with an IOMMU under it and a device to pass on. With the drive:
passed through, read and written, with its interrupts, after pause and
resume; taken out of the slot with the guest asked and by force and
put in again; a start without it; the host asking for it back; a
guest which uses INTx. With the device of four gigabytes: its memory,
its ROM, the scripts for a machine with real hardware. The part with
the drive takes 24 minutes that way, 17 without.

- The sanitizers wrote nothing, in any part: no report about the
  passthrough device, the bus, Main or the VMM, with the one kind of
  finding of run 305 let pass, and none of undefined behaviour.
- 135 checks pass and 2 fail, neither for something a sanitizer found.
  The build which is fetched was started with the libraries of the
  build of the run and did not run, which is put right in the scripts.
  And the first test, run once more by the script for all which takes
  root, counted twelve lines of the device in the log of its VM which
  tell of something that did not work, after it had passed with no
  such line earlier in the same part. Which lines is not known: the
  result had the first sixty lines of the log and not those. A test
  writes the lines it counted into its result since. Run 310 repeated
  the part the same way, and the test passed both times with no such
  line: what the twelve lines were is not explained, and the kernel of
  the machine standing in for the host has nothing about the device
  from that time but resets which were done.

Run 310 also had the build which is fetched run, and found the check
which keeps names out of a result at work in the wrong place: the
build with 3D acceleration says of itself with which options it was
configured, one of them a path of the runner which built it, and on a
runner that path has the name of the user in it. The script which
fetches leaves that option out of its result now, and so does a
package when it is made.

**Windows with 3D acceleration, with the sanitizers** (run 308, the
same day, `scratch/intx-7.2-kvm` @ `26e4045a`, the parts on the runner
with the Linux guest and with Windows, 99 minutes of which 58 were the
runner fetching the packages of a kernel, Intel Xeon 6975P-C). All 88
checks pass. Windows Server 2025 is installed in 351 seconds, started
again, given a TPM, saved and loaded, gets the Guest Additions, is
started with 3D acceleration and has its screen change forty times,
all of it with the sanitizers in VBoxSVC and in the VM process, the
graphics adapter and the renderer under it included. The sanitizers
wrote nothing.

**The development line, with the sanitizers** (run 314, the same day,
`pci-passthrough-hotplug-v1` @ `4add131b`, the parts on the runner,
with the drive and with the device of four gigabytes, 46 minutes, AMD
EPYC 9V45). The branch of the first merge request has the KVM backend
of upstream under the same passthrough device. The sanitizers wrote
nothing there either, in any part. 130 checks pass and 1 fails, which
was a defect of the scripts for a machine with real hardware: a test
ended the service of VirtualBox and did not wait for it to be gone,
and the test after it, started at once by the script which runs them
all, talked to the service which was ending and did not get the VM of
the test before cleared away ("Machine settings file ... already
exists"). The simulation waits between two tests, which is why only
the script for all of them met it. The twelve lines of run 309 were
something else, which run 313 found out, see below. A test waits for the service to be
gone now, at its end and at its start, starts with a VirtualBox which
knows of no VM, and ends only the service which was started from its
own build, not one of a VirtualBox installed on the machine.

**The device of two functions and the VGA adapter, with the
sanitizers** (run 313, the same day, `pci-passthrough-hotplug-7.2-kvm`
@ `26e4045a`, 52 minutes, AMD EPYC 7763). The sanitizers wrote nothing
in either part: two functions passed through, taken out and put in as
one, a start without them, the host asking for both back, the reset of
their bus; the VGA adapter with its ROM and its legacy ranges. 127
checks pass and 1 fails, and that one explains the twelve lines of
run 309, as the lines are in the result now: the first test counted
three lines of the device at its end,

    Failed to passthrough PCI config read at offset 0xc with VERR_SEEK_ON_DEVICE, returning 0

and the same for 0xd and 0xf, 70 milliseconds after the first function
was taken out of service in a removal by force. What they are: the
device lets go of a function at once, its file descriptor taken by one
which refuses everything, and has an EMT do the rest a moment later;
until then the function is still there for the guest. A guest which
reads registers of the function in that moment gets the ones the
device passes on to the hardware from the stand-in, which refuses
those reads. The three offsets fit one read of four bytes at 0xc, of
which the byte at 0xe is not passed on. Nothing which is not there is
reached and the reader is given zero; the line says "Failed". It takes
a guest which reads at that moment, as the firmware of a VM without an
operating system does for a while after the start, longer where all
is slower, which is why the sanitizers brought it out.

(Corrected the same day. This said that the PCI bus reads these
registers when the EMT switches the decoding of the function off. The
code of the bus reads none of the three; the reader is the guest.)

Two things follow. The test counts lines of this kind by themselves
and not as something which did not work. And the device should answer
such a read from what it knows of the function instead of asking a
device it has let go of, and say nothing of it: a change to the device
on all its branches, with a test. It is written and on every branch
since 2026-11-24, see "The device does not ask a function which is out
of service" below.

**The scripts once more, after their correction** (run 315, the same
day, `scratch/intx-7.2-kvm` @ `26e4045a`, the part with the device of
four gigabytes, without the sanitizers, 34 minutes, Intel Xeon
6975P-C). All 50 checks pass. The script which runs every test ran
them one after the other, 15 and 14 checks, and the second one found a
VirtualBox which knows of no VM. No line of the kind run 313 found was
written in this run, so the count of such lines was not tried by it.

**The device does not ask a function which is out of service** (the
same day). The change which follows from run 313. A register which
the device passes on to the hardware, and the status register, are
read from the hardware while the function is in service and at no
other time. From the moment it is out of service until the EMT has
made it go away for the guest, such a read is answered from what is
kept of the register for the PCI bus, like the registers the device
never asks the hardware for; after that everything reads as ones, as
before. A read which is under way when the function goes out of
service fails at the stand-in and is answered the same way. No line is
written for either, and none for a write which is under way then; a
write after that was dropped before already.

What a guest has of it: the three registers of run 313 read as zero in
that moment as they did, going by the code, which keeps nothing of
them (no test reads their values then), and the status register reads
as what is kept of it, with its bit for the capability list, where it
read as zero. What the log has of it: nothing.

The test. The fake kernel of the testcase counts the reads and writes
at an offset which the real kernel refuses because the file has no
offsets, which is what becomes of a read of the stand-in, and it can
call the test before a read of the configuration space is done. The
test of a device which is taken back has two new parts. In the first
the guest reads all 256 bytes of the configuration space after the
device has let go of the function and before the EMT has done its
part: the IDs read as before, the status register has its bit for the
capability list, and nobody has asked the stand-in. In the second the
plug is pulled from inside the read of the status register, at the
point where the device is about to ask: that read is the one which
reaches the stand-in, the guest gets the status register as kept, and
the same read again gets the same without anybody being asked.

The runs. On the development line the testcase passes with the
sanitizers, its 57 tests and the three random tests in full length, no
report (run 316, `scratch/cfg-gone` @ `432ae816`). On the 7.2 line
with the KVM backend the testcase passes and so does the whole
simulation with a Linux guest, all 211 checks: the runner, the drive,
the device of two functions, the device of four gigabytes and the VGA
adapter (run 317, `scratch/cfg-gone-7.2-kvm` @ `585a8166`). On the 7.1
line with the KVM backend the testcase passes (run 318,
`scratch/cfg-gone-7.1-kvm` @ `656e0e59`); the simulation was not run
again there, the change being the same lines. Two deliberate defects
in the change, each on a branch of its own. Without the second look at
the function after a read which failed, the part which pulls the plug
from inside a read fails and nothing else does: the status register
reads as zero in that read and as kept in the next (run 319).
With the device asked whether the function is in service or not, both
parts fail and nothing else does: the read of the whole configuration
space counts 65 reads which reach the stand-in, and the part with the
plug pulled counts two where one was under way (run 320).

The branches of the merge requests have the change since 2026-11-24,
each by a push which only adds to what was there:
`pci-passthrough-hotplug-v1` @ `432ae816`, `-7.2` @ `5edbdf1a`,
`-7.2-kvm` @ `585a8166`, `-7.1` @ `9cd83b17` and `-7.1-kvm` @
`656e0e59`. The build which a machine with real hardware fetches has
it since run 321, see "The build to fetch" under "Machines with real
hardware".

What no run can show: that the lines of run 313 are gone from a VM.
They came in two runs on one kind of runner and in none on another
(runs 309 and 313, and 310), so a run without them proves nothing. The
testcase is what shows it, with the device asked for nothing where
it wrote those lines.

**Windows with a device in the slot, with the sanitizers** (run 323,
2026-11-24, `scratch/cfg-gone-7.2-kvm` @ `585a8166`, which is the head
of the merge request for 7.2 with the KVM backend; the parts on the
runner, Windows on the runner and Windows in the machine standing in
for a host; 62 minutes, Intel Xeon 6975P-C). What was missing here:
Windows Server 2025 in a VM whose VBoxSVC and VM process are built
with both sanitizers, with the drive in the hot-plug capable slot. All
110 checks pass, the 32 with Windows and the drive among them: Windows
starts with the drive and reads from it, lets go of it when asked,
takes it when it is put in, loses it by force and takes it again, runs
its controller with a line interrupt, and shuts down. The sanitizers
wrote nothing in any part, no file at all. Windows took 432 seconds
to its first report there, which is what it takes without the
sanitizers as well (409 to 521 seconds in five earlier runs).

Not done this way: Windows with the device of two functions and with
the one whose second function is an audio controller.

**The changes of 25 and 26 November in a VM, with the sanitizers** (run
383, 2026-11-27, `pci-passthrough-hotplug-7.2-kvm` @ `b1136fa2`, the
parts on the runner, with the drive and with the device of two
functions, for finding out; 60 minutes, Intel Xeon 6975P-C). Since run
323 the device takes the PCI lock where a function goes away for the
guest and lets go of the lock of its slot before it tells the VM that
a live state is refused, and Main has its two changes for a VM process
which is told to end. The testcase had run with the sanitizers for the
first two (runs 359 and 364); a VM had not, and no testcase reaches
Main. All 212 checks pass, 43 on the runner, 98 with the drive and 71
with the device of two functions, none left out, and the sanitizers
wrote nothing in any part, no file at all, with the one kind of
finding of run 305 let pass as before. What ran that way, among the
rest: the VM process told to end with the VM paused, by itself and
with the memory of the guest being written to a file (the session got
closed while the file was still being written, in the first round),
with a device of the host in the VM, and while a device is being taken
out; a snapshot of the running VM refused, with the VM running on; the
device taken out with the guest asked and by force, with one function
and with two; and the reset of the bus behind the port.

**On 2026-12-05** the phases about the hot-plug of the host and about
an error of the device ran in VMs with the sanitizers, and so did
Windows with the device of two functions (runs 445 and 446), see "The
7.1 line, and VMs with the sanitizers" under "The end of a VM, and a
device which goes at that moment". From run 446 on such a run checks
by itself that the programs have the address sanitizer in them.

**The other parts on that head** (runs 447 and 448, 2026-12-05,
`pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e`, the whole tree built
with the sanitizers, both for finding out). Run 447 has the nine parts
with the Linux guest which had not run that way on this head: the
drive, the device of two functions, the device with four gigabytes of
memory, the graphics card of the emulator, an error of the device with
one function and with two, the device of two functions and the drive
behind a switch unplugged on the host, and the drive with four
gigabytes of memory on a host of 39 bits of physical address. 526
checks pass, none fails, 2 are left out as before (the plugging in
after an error, which the emulated port does not do). Run 448 has
Windows with the drive, with the drive and an audio controller, and
with the drive with four gigabytes of memory on a host of 39 bits: 281
pass, none fails, 1 is left out as before (Windows has no driver for
the audio controller). The sanitizers wrote nothing in either, no file
in any of fifteen places, and the check that the programs have the
address sanitizer in them passes in thirteen: every part but the two
which only run the scripts for a machine with real hardware, which
start their VM another way. With runs 445 and 446 every part the
flavor `allsim` has, sixteen, has run with the sanitizers on the head
of 2026-12-04.

### An error of the device, in the simulation (2026-11-24)

What VirtualBox does when the host reports an error of a device it has
passed on was tried by the testcase only, against the kernel the
testcase makes up; "Next" had the same in the simulation as not
planned. It is there now, as a part of its own (`errhost`, a machine
of its own, so that a kernel which does not get over an error costs
no other check): a Linux guest uses the drive in the hot-plug capable
slot, and the port the drive is behind reports an error it cannot
correct. The kernel of the machine which stands in for the host takes
that up as it does with real hardware: its AER driver reads the
registers of the port, tells the drivers of all which is behind the
port, and for an error it takes for fatal resets the bus. The driver
which has the drive for VirtualBox (`vfio-pci`) tells VirtualBox, and
VirtualBox takes the device out of service and tells the guest that
the slot is empty.

The error has to come from somewhere, and it is made up. The first
try was the means the kernel has for trying this out, the module
`aer_inject`; the kernel of the runners does not have it (**run 326**,
where the phase was skipped). So it comes from outside that machine:
the emulator which is the machine has a command for making a port
report an error, the machine gets a socket for commands which nothing
inside it can reach, and a script on the runner (`sim/host-agent.sh`)
gives that one command when the script inside the machine asks for it
through the directory the two share. It takes no other request. The
port then does what hardware does: it sets its status and raises its
interrupt.

The phase (`hosterror`), twice, with an error which by the
specification is not fatal (Completer Abort) and with one which is
(Malformed TLP): the port is made to report it; the kernel has it in
its log; the log of the VM says "The function is taken out of service:
the host reported an error of the device"; the guest finds its slot
empty and its drive gone; the VM runs on; VirtualBox tells the slot is
empty; the host still has the device; `plugpci` puts it back; the
guest takes it and reads from the drive.

**Run 327** (2026-11-24, `sim` with that part only, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `585a8166`, 18 minutes, Intel Xeon
Platinum 8573C): all 20 checks of the phase pass, both errors.
VirtualBox had the device out of service in the second the kernel
logged the error. After the error which is not fatal the kernel says
"device recovery successful". After the fatal one it reset the bus
behind the port, waited for a link which that emulated port never
tells of ("Data Link Layer Link Active not set"), and said "device
recovery failed": the port of the machine again, as in run 265, and no
finding about VirtualBox, which did the same as before, and the device
could be put back all the same. A host whose recovery fails is a case
of its own, and this run is what there is of it.

**Run 328** (the same day, the same part and branch, 17 minutes, Intel
Xeon 6975P-C): the machine of this part has the port which does not
claim to tell of its link, as the parts with other devices have it.
All 20 checks pass again, and after the fatal error the kernel says
"Root Port link has been reset" and "device recovery successful": its
reset of the bus got through, with the device already let go of by
VirtualBox. The part is among those a run of the simulation has by
default since.

**The same with a device of two functions** (a part of its own,
`mferrhost`, with the machine of the part about such a device; **run
329**, the same day, the two parts with an error, the same branch, 19
minutes, Intel Xeon 6975P-C). A graphics card with its audio function
is such a device, and the kernel tells the drivers of both functions
when the port in front of them reports an error, so VirtualBox is told
twice of what is one event. All 22 checks of the phase pass with it,
and the 20 with the drive again, 89 in the run: both functions are
taken out of service, each once and within a fraction of a second of
each other, the guest finds both drives gone, the VM runs on, and
`plugpci` puts the device back with both drives read from again; after
the fatal error the kernel's reset of the bus gets through as well.
This part is a default one too.

**The other two lines** (runs 330 and 331, the same day, the two
parts with an error): on the branch of the merge request,
`pci-passthrough-hotplug-v1` @ `432ae816`, which has the KVM backend
of upstream (15 minutes, AMD EPYC 9V45), and on the branch for 7.1
with the KVM backend, `pci-passthrough-hotplug-7.1-kvm` @ `656e0e59`
(21 minutes, AMD EPYC 7763). All 89 checks pass on both, the 20 and
the 22 of the phase among them, and the kernel's recovery succeeds
after each error. With that every branch of a merge request about the
passthrough work has been through it.

**With Windows as the guest** (the three parts with Windows in the
machine standing in for a host end with the same two errors now;
**run 336**, 2026-11-24, `winsim`, `scratch/cfg-gone-7.2-kvm` @
`585a8166`, which is the head of the merge request for 7.2 with the
KVM backend, 61 minutes, Intel Xeon 6975P-C). All 258 checks pass and
one is left out as before (this Windows has no driver for the audio
controller). With the drive, with the device of two functions and
with the one whose second function is an audio controller: VirtualBox
takes the device out of service in the second the kernel logs the
error, Windows finds the drive gone, and the second function with it,
and runs on; `plugpci` puts the device back, and the driver of Windows
has it and reads from the drive again. 16 to 20 checks for each
device. In the machine with the drive the kernel of the host calls its
recovery failed after the fatal error, for what its port does not tell
(as in run 327); in the other two it succeeds. The run before it which
was meant for this, run 332, had a runner on which Windows does not
get through its start, and two more were cancelled for that at once.

What this does not show: an error of a real device, which may leave
the device in a state no reset gets it out of; and a device which is
pulled without the host being told first, which the emulated port
cannot do.

### The device leaves the host and comes back, in the simulation (2026-11-24)

A device in an enclosure on a cable is not there all the time. So far
the simulation had the host take the device back by a word to its
kernel and have it again by looking for it; the device never left the
machine. With the script on the runner which does things to that
machine from outside (see the section before this one) it can. A part
of its own, `plughost`: its machine has its kernel run the slot of the
port itself, as a kernel does for a port an enclosure connects to (the
firmware of the emulated machine keeps that to itself by default), and
a drive which outlives the device which is taken away.

The phase (`hostplug`): a Linux guest uses the drive in the hot-plug
capable slot of the VM. The device is unplugged from the host: the
port is told so from the runner, the kernel of the host announces that
it will switch the slot off and asks the driver which has the device
to let go of it. That driver asks VirtualBox, VirtualBox asks the
guest, the guest lets go, and the host has no such device any more.
`plugpci` of the device is refused then, and the VM runs on. The
device is plugged in again: the kernel of the host finds a card in the
slot and a new device at the address, with no driver; it is bound to
`vfio-pci`, which INSTALL.md says is to be done each time a device was
plugged in; `plugpci` puts it into the VM, and the guest reads from
the drive.

**Run 333** (2026-11-24, `sim` with that part only, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `585a8166`, 14 minutes, AMD EPYC
9V45): all 16 checks of the phase pass at its first run, 55 in the
run. The device was gone from the host 13 seconds after the port was
told; five of them the kernel of the host waits after its own
announcement, and five the guest does the same in its VM. The log of
the VM has "The device is not reset now, the host is busy with it and
refuses. The host resets it when it is let go of", which is how it is
meant to go when it is the host which takes the device. The part is
one a run has by default since.

**The same with a device of two functions** (a part of its own,
`mfplughost`; **run 337**, the same day, the two parts in which the
device is unplugged, the same branch, 19 minutes, Intel Xeon 6975P-C).
All 16 checks of the phase pass with it, and the 16 with the drive
again, 79 in the run. The kernel of the host asks the driver of each
function to let go, the second function six seconds before the first;
VirtualBox asks the guest once and takes both functions out of service
in the same moment; both are gone from the host 13 seconds after the
port was told. Plugged in again, second function first as the emulator
wants it, both are there within a second, are bound and put into the
VM, and the guest reads from both drives. The phase tells rightly now
that a device which came back has no driver. This part is a default
one too.

**All parts in one run** (**run 338**, the same day,
`pci-passthrough-hotplug-7.2-kvm` @ `585a8166`, the simulation as it
is by default now, with its nine parts, 72 minutes, Intel Xeon
6975P-C). All 315 checks pass, none is left out, and the testcase of
the device passes in the same run. The four parts of this day, the two
with an error and the two with the device unplugged, go through with
the five there were.

**With Windows as the guest, and what the emulated port does not do**
(**run 340**, the same day, `winsim` with the device of two functions,
36 minutes, Intel Xeon 6975P-C; 147 checks pass and 1 fails). The part
with Windows and the device of two functions ended with the device
being unplugged from the host. That went as it should: the host lost
both functions 15 seconds after the port was told, Windows found the
drive and the second function gone and ran on, and `plugpci` was
refused. Plugged in again the device did not come back to the host,
whose kernel said "Cannot train link: status 0x2000".

**Run 341** (the same day, the two parts with the Linux guest, each
going through the unplugging, an error of the device and the
unplugging once more, and telling what the port says of its link at
each step; 32 minutes, Intel Xeon 6975P-C; 141 pass, 2 fail) shows
what that is. The port has link status 2011 while nothing has happened
to it, and the device comes back when it is plugged in. After the
phase with the two errors the port has link status 2000: the speed and
the width of its link are gone, and stay gone. Unplugging still works.
Plugged in again the device is not taken, with the same words as in
run 340, in both parts. So it is the emulator: its port does not keep
the width of its link over what happens to it in the phase with the
errors, and the kernel of the host takes no device from a port whose
link has no width. In run 340 the errors had come before the
unplugging. A port of a real host keeps its link, and this is no
finding about VirtualBox; what it means for the simulation is that a
device cannot be plugged in again after such an error. The phases look
at the port before they try, and leave the plugging in out, saying
why, where the port has no width; with Windows the unplugging and
plugging in comes before the error where the port still has its link.

This paragraph said until run 343 that any reset of the bus behind the
port does it, and until run 345 that it is the reset after the error
which the kernel takes for fatal. Neither is so: no reset has to do
with it, see runs 343 and 345 below.

**Run 342** (the same day, the same two parts with the phases as they
are after run 341, 29 minutes, Intel Xeon 6975P-C): 139 checks pass,
none fails, and 2 are left out with their reason. In both parts the
device is unplugged and plugged in again, the two errors are gone
through, and the device is unplugged once more, which passes; it is
not plugged in again then, the port having link status 2000.

**Windows as the guest, with the order turned round** (**run 343**,
the same day, `winsim` with the two parts in which the device can be
unplugged, the one with the drive and the one with the device of two
functions, 49 minutes, Intel Xeon 6975P-C). All 223 checks pass and
none is left out. In both parts the port had link status 2011 when its
turn came, so the unplugging came before the errors. The host lost the
device 13 and 14 seconds after the port was told; Windows found the
drive gone, and the second function with it, and ran on; `plugpci` of
the device which is not on the host was refused. Plugged in again the
device was on the host within a second, with no driver, was bound to
`vfio-pci`, `plugpci` put it into the VM, and the driver of Windows
took it and read from the drive: 13 checks with the drive and 15 with
the device of two functions. The two errors came after that and went
as in run 336. In the part with two functions the device had been
reset by a reset of its bus three times by then, by the log of the VM,
and the port had its link all the same.

**The other two lines** (**run 344**, the same day, the two parts with
the Linux guest on the development line, `pci-passthrough-hotplug-v1`
@ `432ae816`, 27 minutes, AMD EPYC 9V74; **run 345**, the same on
`pci-passthrough-hotplug-7.1-kvm` @ `656e0e59`, 29 minutes, Intel Xeon
6975P-C). In each 139 checks pass, none fails, and 2 are left out with
their reason, as in run 342. The device leaving the host and coming
back has passed on all three lines with that.

**What takes the width of the link** (run 345, and the source of the
emulator). Run 345 is the first in which the port is looked at before
and after each error. It has link status 2011 before the first error,
the one the kernel does not take for fatal and resets nothing for, and
2000 after it. So it is no reset, and it is not VirtualBox, which is
told of the error and does nothing to a port. It is how the emulator
makes a port report an error which cannot be corrected. Read in its
source, QEMU 8.2.2, which is what the runner has: the function which
does it (`pcie_aer_inject_uncor_error` in `hw/pci/pcie_aer.c`) writes
the device status register of the port, 16 bits, with 32. The 16 bits
after it are the lower half of the link capabilities, where the
highest speed and width of the port are, and they are zero from then
on. A port of the emulator tells of its link, each time it is asked,
as what the device behind it tells, limited to its own capabilities
(`pcie_sync_bridge_lnk` in `hw/pci/pcie.c`): no speed and no width,
with whatever device. The current source of the emulator writes 16
bits. And it is seen, since the phases show the link capabilities of
the port (run 347): 00300604 for the root port before the first error,
with the speed and the width in the lower half, and 00300000 after it,
the link status going from 2011 to 2000 with that.

**A part with a switch** (`swplughost`, 2026-11-25). The machine has a
root port, the two ports of a switch behind it, and the drive in the
slot of the lower one, which is how a device in an enclosure on a
cable is connected: behind the ports of the switch the cable ends in.
It was written so that the drive could be plugged in again after an
error, the error being reported by the root port and the slot being at
another port.

**Run 346** (2026-11-25, `sim` with that part only, for finding out,
`pci-passthrough-hotplug-7.2-kvm` @ `585a8166`, 17 minutes, Intel Xeon
6975P-C; 47 checks pass, 3 fail, 1 is left out) shows what works and
what does not. The drive behind the switch, at the host address
`0000:03:00.0`, is passed through as any other: the VM starts with it
and the guest reads from it. It is unplugged from the port of the
switch as it is from a root port, gone from the host 12 seconds after
the port was told, the guest having been asked. What does not work is
the plugging in: the downstream port of the switch this emulator has
tells of link capabilities without a speed and a width (00000400) and
so of a link without a width, from the start, with nothing done to it.
The phase saw that and left the plugging in out, and the two phases
after it had no device, which is two of the three checks that fail.
So this part cannot show a device which comes back, after an error or
before one. It goes through the errors first and the unplugging last
since: an error which the root port reports, with a switch between it
and the device, and the reset of all of that after the error which the
kernel takes for fatal.

**Run 347** (the same day, the part with the errors first, 25 minutes,
Intel Xeon 6975P-C; 63 checks pass, 3 fail, 1 is left out). The error
phase passes with the switch, all of it. The root port reports the
error, the kernel tells the driver of the drive two ports below, and
VirtualBox takes the drive out of service in the same second; the
guest finds its slot empty, the VM runs on, `plugpci` puts the drive
back and the guest reads from it. With the error the kernel takes for
fatal it resets everything below the root port, the switch with it,
calls its recovery successful, and the drive is put back and read from
after that as well. The checklist script finds nothing missing and has
its line about the port.

The three which fail are the unplugging after that and what follows
from it: the port of the switch is told that the drive is to go, and
the kernel of the host does nothing, for three minutes. That port has
slot status 0050 since the reset, a completed command pending which
nobody took note of, where it had 0040 before. So it is the host, the
kernel and the emulated port between them, and not VirtualBox, which
is not asked anything. What is taken to be behind it is with the
function `port_take_note` in `sim/vbox-phases.sh`; the phase clears
that bit before it unplugs since, and says so where it does.

**Run 348** (the same day, 19 minutes, Intel Xeon 6975P-C) has the
part pass: all 68 checks of the run, with the plugging in left out as
it has to be. Before the unplugging the phase found slot status 0050
at the port of the switch, with the slot control as the kernel has it
(03f1, the interrupt of the slot on), cleared the bit, and the kernel
heard of the request: the drive was gone from the host 12 seconds
after the port was told, the guest having been asked and having let
go. The part has 37 checks: 7 for its setup, 20 for the two errors, 10
for the unplugging, the one which is left out among them, so 36 which
pass. It is one a run of the simulation has by default since. What it adds to the others: a device which is not behind a root
port but behind a switch, at a bus two below; an error which is
reported by another port than the one the device is in; and the reset
of a switch with the device behind it.

**The other two lines, and all parts in one run.** The part with the
switch passes on the development line (**run 350**,
`pci-passthrough-hotplug-v1` @ `432ae816`, 19 minutes, Intel Xeon
6975P-C) and on the 7.1 line with the KVM backend (**run 352**, @
`68c5b765`, 22 minutes, AMD EPYC 7763), with the same 68 checks and
the same one left out as in run 348. **Run 349** (`sim` as it is by
default now, with its ten parts, `pci-passthrough-hotplug-7.2-kvm` @
`585a8166`, 84 minutes, Intel Xeon 6975P-C) is the first run of all of them
since the phases the parts share were changed for the part with the
switch: all 411 checks pass, and 3 are left out with their
reason, the plugging in after the errors in the two parts without a
switch and the plugging in in the part with one.

The third check which failed in run 346 is one of the checklist script of
INSTALL.md, and it was the script which was wrong. The port of this
switch has no access control services, so the kernel has the port and
the drive in one IOMMU group, and the script called that a group with
other devices in it which would be handed over. A port the device is
behind is not handed over: it keeps the driver of the kernel, which
permits a group like that, and VirtualBox had the drive. The script
tells of such a port in a line of its own now and counts nothing as
missing for it; another device in the group is what it was. Item D2
of INSTALL.md says the same.

What this does not show: a device which is gone without the host
having been asked, as when a cable is pulled; with the emulated port
the host is asked first. And a device which is plugged in again after
an error, for the reasons above: no port of this emulator takes one
then. That is left for the hardware, see HWTEST.md, part H.

### A check of the testcase which came too early (2026-11-25)

**Run 351** (2026-11-25, the part with the switch on
`pci-passthrough-hotplug-7.1-kvm` @ `656e0e59`, 10 minutes, Intel Xeon
6975P-C) failed before it got to the simulation. The testcase of the
device, `tstDevPciVfio`, had one of its tests fail, "Hot-plug slot: a
state is loaded while the host waits for the device", with "line 7178:
slot status 0x150". The workflow runs a testcase which failed once
more in the debugger, and there it passed. The same commit had passed
it in every run before, run 345 the last.

What it is: when the host takes a device back, the thread of the
device which watches out for that lets go of the functions first and
tells the port of the slot right after, in that order so that nothing
of the device can be reached by the time the guest hears of an empty
slot. For a moment the host has the device and the slot still tells of
a card; slot status 0x150 is a card which is there, a link which has
changed and a command which was completed. Five places of the testcase
waited for the host to have the device and looked at the slot at once,
and this one looked in that moment. The testcase was wrong to expect
otherwise. A guest which looks in that moment sees a slot it has
switched off itself with the card still in it, and is told of the card
going right after. The device is as it was, and the order stays.

The testcase waits for the slot at these five places now
(`tstSlotWaitForEmpty`, five seconds at most): `20438da2` on the
development line, `53ca3518` on the 7.1 line, merged into the 7.1 line
with the KVM backend (`68c5b765`). **Run 352** (see "The other two
lines" above) has the testcase pass on that head and the simulation
after it; **run 353** (`tests`, `pci-passthrough-hotplug-v1` @
`20438da2`, 10 minutes, AMD EPYC 7763) has it pass on the development
line, and **run 355** (`sanitize` on the same head, 11 minutes, Intel
Xeon 6975P-C) with the sanitizers, which have nothing to report, and
with the three random tests in full length. A test which fails once in
some hundreds of runs is not shown
gone by two which pass; what is shown is that the change builds and
that the tests pass with it. The 7.2 line has the same commit since
run 349 was done, which ran on the head before it (`7af415e3`), and
so has the 7.2 line with the KVM backend, by a merge (`05f1d33a`);
**run 354** (`tests` on that head, 11 minutes, AMD EPYC 9V74) has the
testcase pass there. The heads of the five branches are
`pci-passthrough-hotplug-v1` @ `20438da2`, `-7.2` @ `7af415e3`,
`-7.2-kvm` @ `05f1d33a`, `-7.1` @ `53ca3518` and `-7.1-kvm` @
`68c5b765` with that. The two lines without the KVM backend had no
run of their own for it: their commit is what the lines with the
backend have, which were run. The build for a machine with real
hardware stayed the one of `585a8166` for that: the head after it
differs in the testcase only. (It is the one of run 362 since the same
day, for another change.)

### A second reader for four later commits (2026-11-25)

The decision of 2026-11-13 has unbuilt code read by somebody who did
not write it, and the one of 2026-11-22 had the INTx change read that
way before it went to the branches. Four commits written in between
and after had no such reader: `dd43ddf3` (a device on its way out is
not reported as failing), `432ae816` (a function which is out of
service is not asked for its config space), `20fd927d` (TM, an EMT
which missed the notification of the timer) and `f563e7f8` (I/O APIC,
level-triggered interrupts after a saved state was loaded with KVM).
Two readers got them on 2026-11-25, the two about the device and the
two others, with the code and without what the writer thinks of it.
Every point was checked against the code before anything was changed.

**What was wrong, and is changed.** When a function goes out of
service, an EMT clears the decode bits of its command register, which
removes the guest mappings of the BARs, and makes the function go away
for the guest (`pciVfioFunGoneOnEmt`). It did that with the lock of the
slot and without the PCI lock, which an EMT holds while it is in a
write of the guest to the config space. Such a write can be past the
check for a function which is out of service when the function goes,
and it changes the command register and the mappings too. So two EMTs
could be at the mappings of a function at the same time, and a write
which enables decoding could come after the other EMT had looked at
the command register: the memory which stands in for the BARs of a
function that is gone stayed mapped then, until a reset of the VM. The
code is older than the two commits which were read; it is where the
first of them says "while this was on its way". A device in the
hot-plug capable slot was not affected, as the slot is emptied with
its lock held and its link is down before an EMT gets there; a device
which is in the VM for good was. It takes the host taking the device
back, or an error of the device, in the same moment as a write of the
guest on another CPU. `pciVfioFunGoneOnEmt` takes the PCI lock now,
after the lock of the slot, the order the device has everywhere else.

A new test (`tstRemovalWhileWriting`, 58 tests) has a write of the
guest on its way to the device when the host takes the device back,
once to the command register and once to a register which is passed
through, and another thread playing a second EMT which gets around to
what is left to do: it has to wait for the write, and afterwards the
function is gone for the guest with nothing of it mapped.

**What was said and is not so, and is said differently now.**

- The two commits about the device kept three kinds of access from
  being reported as failing when the function went out of service in
  that moment. Others still were: the interrupt setup ("expect a
  broken device"), a write to the MSI or MSI-X control register, and
  an access to a BAR or to the legacy VGA ranges through the device
  file. They look at the function first now. Three of these lines had
  no limit and have one of 64 now.
- The log said of a reset which the host refuses because it is busy
  with the device: "The host resets it when it is let go of". Nothing
  in the device knows that, a host is busy with a device for other
  reasons than waiting for it, and the reader recalls the kernel not
  resetting a device which it cannot lock when it is let go of either.
  The line ends "It keeps its state apart from being disabled" now.
  Not changed: the reset is not tried a second time. What holds the
  lock of a device for a moment is rare, and what holds it longest
  besides the unbinding is the kernel recovering from an error of the
  device, which resets it anyway.
- "What is kept of the register" which the guest reads of a function
  on its way out is nothing for a register which is passed through:
  most read as zero, as they did when the read failed. The comment
  says so now.
- TM: the comment and the commit message named one way for
  `VMCPU_FF_TIMER` to be set without the EMT getting to know, a poke
  which comes too early. There is a second, and it is no race: with
  the KVM backend of upstream every EMT polls the timers before it
  enters the guest, and one which is not the EMT for the timers and
  finds a timer expired sets the flag and notifies nobody
  (`tmTimerPollInternal`). Before `20fd927d` nothing served that until
  the EMT left the guest for another reason; since then the
  notification of that commit does, one to two ticks (10 to 20
  milliseconds) after the flag was set, where a timer is served within
  one tick otherwise. The backend of Cyberus Technology, which the
  branches for use have, does not poll that way and has a timer of its
  own for the next deadline. The comment and the log line are
  corrected. Not changed: notifying at the first tick already would
  halve that delay on the backend of upstream; it is a change to the
  timer code which wants runs of its own with guests of several CPUs,
  and is noted under "Next".
- I/O APIC: the comment said the interrupt was the last one "until the
  guest writes the entry anew". A write of the guest keeps the remote
  IRR bit; an EOI or a reset clears it. And a state which was saved
  from a VM that already had the bit stuck, by a build before
  `f563e7f8`, loads with the bit stuck: the load cannot tell it from an
  interrupt in service. Such a VM gets the pin back with a reset. The
  comment says both now.

**What the readers found in order**, among other things: the order in
which a function goes out of service (the flag before the descriptor
is replaced, both under the lock of the slot), that the stand-in never
answers the way a busy host does, that nothing uninitialised or out of
bounds is read for a function which is gone, the order of the locks,
that the saved state of the I/O APIC is unchanged in format and that
no interrupt is delivered twice by the load, that the new member of TM
has one writer, and that neither change reaches other hosts or other
execution engines.

**Not looked into**: a reader suspects that the EOI of a
level-triggered interrupt can get lost after a load with another
execution engine of upstream as well, where a table which says which
EOIs to pass on is not rebuilt. That is not this work and was not
checked.

**What the tests do not show**, as the readers say and as is so: no
test looks at the log, so the changes to what is logged can be taken
out with every test passing. A write to a register which is passed
through and which fails because the function goes in that moment is
not made to happen by a test: the fake kernel tells a test of a write
after it has taken it. The values the guest reads of registers which
are passed through while a function is on its way out are read and not
looked at, and the device of the tests has a config space of 256
bytes, so nothing beyond that is read in that state. Where the host
refuses a reset, the test passes whether the device has asked once or
not at all.

**Runs.** Run 358 (`scratch/red-evidence-19` @ `c365019f`, the new test
without the change to the device, expected to fail): the check the test
is about fails in both of its variants. Two more checks of the test as
it was then failed too, and wrongly: they expected one access to what
stands in for the device, and there is none, as the fake kernel tells of
a write after it has taken it. They are not in the test any more; the
test as it is was not run against the device without the change. Run
359 (`sanitize` on the head of the development line, `2e4e6786`): the 58
tests and the three random tests pass, and no sanitizer has a report.
Run 360 (`tests` on `pci-passthrough-hotplug-7.1-kvm` @ `625a36ed`):
they pass there.

The heads were, with that, `pci-passthrough-hotplug-v1` @ `2e4e6786` (three commits
more), `-7.2` @ `1bccc3ab`, `-7.2-kvm` @ `572356d1`, `-7.1` @ `296c0002`
and `-7.1-kvm` @ `625a36ed`. The 7.2 line has the comment in TM and not
the one in the I/O APIC, whose change it does not have; the 7.1 line has
neither of the two changes and so the two commits about the device
only. Not run: the development line without the sanitizers, and the two
lines without the KVM backend by themselves. The simulation on the new
head of the 7.2 line with the backend is run 361, see below. Run 362
(`package` with 3D acceleration, 12 minutes, AMD EPYC 9V45) was the
build of that head for a machine with real hardware, published, and the
one to fetch until the build of run 366 took its place the same day.

**A reader for what came of it, and a second thing which is older.**
The three commits above went to the branches without a reader of their
own, which is not how it is decided either; they got one the same day.
He found nothing wrong in what they do: no caller of
`pciVfioFunGoneOnEmt` holds the PCI lock already, the lock of the slot
is always taken before the PCI lock and never the other way round, what
is done with the PCI lock held is what a write of the guest to the
command register does with it, and the test fails without the lock and
has no way to hang. Three of his points are about texts and are a
commit of their own: the line about a reset which the host refuses
spoke of the device where the functions are reset one by one (it says
now that what was not reset keeps its state), the description of a
member of TM still had the old wording, and a comment in the I/O APIC
said more than the code of upstream keeps to.

Going through who waits for whom, he found this, which is older than
any of it. The state of a VM cannot be saved while a device is in the
slot, and the VM is told so with a runtime error. For a state which is
saved while the VM runs on, a live snapshot or teleporting, the thread
which saves finds that out, and such a thread has an EMT do the telling
and waits for it. `pciVfioSaveCheck` held the lock of the slot all the
while, and everything the device asks to be done on an EMT takes that
lock: an EMT which had taken up an INTx pulse in that moment, say,
waited for the lock, and with one CPU the VM stood still where it was
to say no. The lock is let go of before the VM is told now. A state
which is saved for good, with the VM suspended for it, was not
affected: that is refused on an EMT, which tells by itself. A fourth
reader read this change before it went to the branches: nothing wrong
in it, what it returns is what it returned, and no state can get saved
with a device in the slot because of it; a sentence each of a comment
and of the message were inexact and are corrected.

A new test (`tstSlotLiveStateRefused`, 59 tests) has the device raise
its INTx interrupt, so that there is work for an EMT, asks whether a
live state can be saved, and has a thread playing the EMT do that work
while the VM is being told: it has to get done. For this the stand-in
for PDM can call the test when a device raises a runtime error. Run 363
(`scratch/red-evidence-20` @ `5a8518a8`, the test without the change,
expected to fail): that one check fails, after the five seconds the
thread is given, and nothing else does. Run 364 (`sanitize` on the head
of the development line, `d85a8eed`): the 59 tests and the three random
tests pass, no sanitizer has a report.

Run 365 (`tests` on `pci-passthrough-hotplug-7.1-kvm` @ `4220a8d5`):
the 59 tests pass there. Run 361 (`sim` with its ten parts, strict,
`pci-passthrough-hotplug-7.2-kvm` @ `572356d1`, which is the head with
the PCI lock and before this last change, 103 minutes, Intel Xeon
6975P-C): 415 checks pass, none fails, and three are left out with
their reason, the plugging in after an error which no port of the
emulator takes. It is the first run of all ten parts with the third
script for a machine with real hardware in the four parts which run
those scripts.

The heads are `pci-passthrough-hotplug-v1` @ `d85a8eed` (44 commits),
`-7.2` @ `690cd60a`, `-7.2-kvm` @ `cc3dc981`, `-7.1` @ `35068a8e` and
`-7.1-kvm` @ `4220a8d5`. The 7.2 line has the text in TM and not the
one in the I/O APIC, the 7.1 line the line of the log only. Not run:
the development line without the sanitizers, and the two lines without
the KVM backend by themselves.

Run 366 (`package` with 3D acceleration on that head of the 7.2 line
with the backend, 16 minutes, AMD EPYC 9V74) is the build for a machine
with real hardware which has both changes; it is published, and
`hw/linux/fetch.sh` fetched it until the build of run 378 took its
place, see "Machines with real hardware". The testcase passes in that run. Run 367 (`sim` with the
parts runner, simhost and barhost, strict, the same head, 49 minutes,
AMD EPYC 9V74) is the simulation on that head: all 130 checks pass, and
it fetched that build as a machine with real hardware does, ran its
`VBoxManage`, and had the first of the scripts go through its 15 checks
with it.

The simulation had no snapshot for which the VM keeps running: the
one it asks for with the device in the VM has the VM paused first, and
that is refused on an EMT. Its part with the device in the slot asks
for a live one as well now, which has to be refused with nothing of it
left and the VM running on. Run 368 (`sim` with the part simhost, not
strict, `pci-passthrough-hotplug-7.2-kvm` @ `cc3dc981`, 39 minutes,
AMD EPYC 7763) is its first run: the live snapshot is refused, the VM
has no snapshot afterwards and runs on, and all 114 checks of the run
pass. The drive of the simulation uses MSI-X there, so no EMT has work
of the device in that moment; what the run shows is the way through
the VMM which the test has a stand-in for.

### Who waits for whom, in Main and in the root port (2026-11-25)

The two things the readers found on that day were of one kind:
somebody waits for somebody else with a lock held, or goes without a
lock where one is needed. The device had been gone through for that by
then, by the third reader. Main and the root port had not, so a reader
got them: every place on the way of `plugpci` and `unplugpci` which
waits, with what is held there, and every function of the slot with
its lock and its callers.

**What was wrong, and is changed.** `Console::i_releaseVMCaller()`,
which is code of upstream, counts down how many hold on to the VM, and
powering the VM down waits for that count to reach zero. It gave up
without counting where it could not become a caller of the Console
object, and nobody can from the moment `Console::uninit()` starts. So
whoever held on to the VM when the Console was uninitialised left the
count up, the VM was never powered off, and the VM process stayed for
good. `Console::unplugHostPCIDevice()` of this work holds on to the VM
for as long as the guest is given to let go of a device, which made a
moment of a minute: the frontend being told to end while a device is
being taken out is enough. `VBoxHeadless` then tries to save the state
of a running VM, which is refused with the device in the VM, and closes
the session. The count goes down now whatever the state of the object.
Another reader read that change before it went in and found nothing
wrong in it. It does not cover a power-up which failed while somebody
held on to the VM; that is upstream's as well, has nothing to do with a
device, and was left.

**What was found and left**, all in code of this work:

- When the guest switches the slot off, disables the link or resets
  the bus behind the port, the port tells the device with the PCI lock
  held, and the device resets the device of the host there, which can
  take a second or more with a reset of the bus. The PCI lock is the
  lock of all devices of the VM, so the VM waits for its own doing. No
  two threads wait for each other in it.
- A device is taken out without `--force` when the guest lets go of
  it, and that is told by the link of the slot being down. A guest
  which disables the link or resets the bus behind the port while it is
  asked has its device taken as well, without having switched the slot
  off. The slot is one from which a device can go at any time, and the
  guest was asked; it is not what the guest said, though.
- A VM which was started paused and never ran: `plugpci` is refused
  with a message about the state of the VM which does not fit, and
  `unplugpci` goes through.
- Two more commands for the same slot within the ten milliseconds
  between two looks of one which waits can have that one take a device
  which was put in after it was started.

**What was found in order**, among other things: no lock of Main is
held where `plugpci` or `unplugpci` wait; the VM cannot be destroyed
while a thread of the API is in the device, as powering down waits for
it, one piece of a quarter of a second at most; the port takes the PCI
lock only, the device its own lock first and that one second, and
nothing takes them the other way round; the registers of the slot
change with the PCI lock held; the slot has no timers; and nothing a
guest writes to the slot makes Main or the device wait without an end,
or has a command tell of something which did not happen.

**How it shows.** No testcase reaches Main, so the simulation has it.
A new phase of its part with the drive (`intxslot`) has a guest which
uses no MSI and the device in the hot-plug capable slot, which no
phase had: the interrupt of the drive is INTx and goes through the
port of the slot (the guest reads from the drive with it), and a live
snapshot is refused with the VM running on, which with INTx is where
a VM could stand still before the change of the same day. Such a
guest is not told of its slot, as the port tells by MSI only (decision
of 2026-11-12); the first run of the phase expected otherwise and had
four checks fail for that (run 369), and the phase goes by the
decision since: the command which asks the guest for the device says
after the time it was given that the guest did not let go, and the
device stays. That makes this guest the one which keeps a command
waiting, and at the end of the phase the VM process is told to end
while `unplugpci` waits for the guest. **Run 370** (`sim` with the
part simhost, exploring, `pci-passthrough-hotplug-7.2-kvm` @
`cc3dc981`, the head without the change to Main, 44 minutes, AMD EPYC
7763): the VM process is still there 90 seconds later, the one check
of 126 which fails.

**Run 371** (`sim` with the part simhost, the head with the change to
Main, `d9083189`, 37 minutes, Intel Xeon 6975P-C): the VM process ends
within a second, with the VM powered off in order, and all 126 checks
pass.

**A second thing, behind the first.** No check of run 371 looked at
what VirtualBox makes of the VM afterwards, and what the run showed by
the way was that the settings of the VM stayed locked: every command
which wanted the VM failed. The phase was given a second look for that,
whether the service knows a minute later that the VM is off, and has
the VM process told to end once more before, with nothing else going
on. **Run 374** (the same part, exploring, the same head, 41 minutes,
Intel Xeon 6975P-C): the VM process ends within a second both times,
and both times the service does not know; 129 checks pass and these
two fail. The service is not waiting for anything, as the places its
threads are in show. So it has nothing to do with a device being taken
out. What happens, read in the code of upstream: `Console::uninit()`
powers the VM down, the VM tells of its last states on another thread,
and the function which takes the last one, the VM being off, to the
service gives up there, because nobody but the thread of `uninit()`
can become a caller of an object which is being uninitialised. It is
the same pattern as with the count above, at another place. The
service is left with the state "stopping" for the machine, the session
ends in good order right after, and for a session which ends that way
the service leaves the state alone: a machine without a session in a
state which says that it is busy, which takes no session until the
service is started anew. `VBoxHeadless` gets there whenever it is told
to end and cannot save the state of the VM, which with this work is so
for every VM with a device of the host in it, and with a VM which is
paused. `uninit()` does now what the callback could not: when there is
no VM any more and the state is still "stopping", it tells the service
that the VM is off, on its own thread. That is so too when it was not
`uninit()` which powered the VM down but the guest, which was shutting
down as the session got closed; the reader of the change added that
case. A first version let the function get through for every thread
and every state; the same reader found that this reaches to where a
state save which failed is being undone, and that a VM process could
come to stand there. It did not go to the branches.

The reader of that change read both versions. Of the one which went in
he says: nothing wrong in what it does. The call to the server is made
by the thread which closes the session, with the lock of the session
held, as the call a moment earlier which says "stopping" is; a setter
of the server which waits for that session in that moment and the call
would wait for each other, which was so before for the earlier call.
The event for the state is fired from `uninit()` now, to whoever still
listens; of the Console itself that is the display, which does nothing
with it. And a session which is closed while a state save of a paused
VM that failed is being undone still leaves the machine paused without
a session, as before. These are left.

**Runs with both changes.** Run 375 (`sim` with the part simhost, not
strict, `pci-passthrough-hotplug-7.2-kvm` @ `b1136fa2`, 43 minutes,
Intel Xeon 6975P-C): all 131 checks pass. The VM process ends within a
second both times, and both times the service has the VM as powered off
at once. Runs 372 and 376 (`tests` on the development line, `d8d44eb9`
with the first change and `2409b39e` with both) and runs 373 and 377
(the same on the 7.1 line with the KVM backend, `2c7878c5` and
`6d552882`): they build with the changes to Main and the tests pass.
Run 378 (`package` with 3D acceleration, `b1136fa2`, 20 minutes, Intel
Xeon 6975P-C) is the build for a machine with real hardware which has
both; it is published and the one which is fetched, see "Machines with
real hardware".

The heads are `pci-passthrough-hotplug-v1` @ `2409b39e` (46 commits),
`-7.2` @ `4b6e5ddc`, `-7.2-kvm` @ `b1136fa2`, `-7.1` @ `fc72156b` and
`-7.1-kvm` @ `6d552882`. Not run: the sanitizers on these heads, as the
two changes are in Main, which the testcase does not reach, and the
last simulation with the sanitizers in the whole build is older; the
two lines without the KVM backend by themselves. The simulation ran on
the development line and on the 7.1 line afterwards (runs 381 and 382,
see below and the list of runs). Run 379
fetched the build of run
378 and used it, see "Machines with real hardware".

**The same with upstream's code alone (2026-11-26).** Whether to tell
upstream of the two things in Main had been left to who this work is
for, and the answer of 2026-11-26 was yes. Until then both had been seen
with a device of the host in the VM only; that they are upstream's was
read, not shown. The part of the simulation on the runner has a phase
for it since, the last one (`endpaused`): a VM with nothing of this work
in it is paused and its process is told to end. `VBoxHeadless` tries
nothing for a paused VM and closes the session, so the Console powers
the VM down from its `uninit()`. Once by itself, and once while the
memory of the guest is being written to a file through the API
(`debugvm dumpvmcore`), which holds on to the VM for as long as it
writes. With the file it is a matter of the moment, so the log of the VM
is read for whether the file was still being written when the session
got closed; a round in which it was not tells nothing, and there are
three. A tree without the two changes, told by its source, runs the
phase all the same, and what goes wrong there is told as skipped and not
counted.

**Run 380** (`sim` with the part runner, exploring, `main` @ `b6bea721`,
which is upstream's without any change, 10 minutes, AMD EPYC 7763; the
engine is KVM there): both show. With the VM paused the process ends
within two seconds; the log of the VM has no line about the VM being
off and, where it would be, the failed attempt of the function which
sets the state to become a caller of the Console; and `VBoxManage
showvminfo` fails from then on for the 90 seconds the service was given
(`LockMachine`, `NS_ERROR_FAILURE`, which is the server refusing a
session for a machine in a busy state). A service started anew has the
VM as powered off. With the file being written, in the first round: the
VM process is still there 90 seconds later, its main thread in
`Console::i_powerDown()` under `Console::uninit()`, and the log has the
failed attempt of `i_releaseVMCaller()` right after the line about the
file.

**Run 381** (`sim` with the parts runner and simhost, not strict as the
first run with the new phase, `pci-passthrough-hotplug-v1` @
`2409b39e`, 44 minutes, Intel Xeon 6975P-C): all 137 checks pass and
none is skipped. In the new phase the process ends within two seconds
both times, the second time with the file still being written when the
session got closed (it was done 0.4 seconds after), the log of the VM
has its line about the VM being off, and the service has the VM as
powered off at once. It is the first simulation of the development
line with the two changes as well: the part with the drive passes
there, 98 checks, with the phase of the guest without MSI in which the
frontend is told to end with the device in the VM and while it is
being taken out.

Upstream was told on 2026-11-26: issue 1009 of its
tracker, https://github.com/VirtualBox/virtualbox/issues/1009, in the
form for bugs: what goes wrong and where in the source, the commands
which show it, what run 380 has of it (the lines of the logs, the stack
of the process which stays), the two commits, and what run 381 has
with them. It says what was not tried: other hosts than Linux, other
frontends, and the released lines, whose code is the same in these
places.

### Two things read in the interrupt code of upstream (2026-11-26)

The readers of 2026-11-25 had left two suspicions about code of upstream
which is outside the passthrough device. Whether to spend time on them
was a question to who this work is for, and the answer of 2026-11-26 was
yes: look into them, and tell upstream if they hold. Both hold as facts
of the source of `main` (b6bea721). Neither was tried in a VM. Both came
with virtual interrupt delivery on 2026-08-25 (472003b54f, 66f002734f,
92ac7a1f6e of upstream) and are in `main` only: the 7.2 and 7.1 lines
have none of that code, so the lines with the KVM backend, which are
the ones for the target, are not affected.

- **After a saved state is loaded, the EOI of a level-triggered
  interrupt does not get to the I/O APIC**, with VT-x and virtual
  interrupt delivery. The EOI exit bitmap is built from a copy of the
  redirection table which the APIC keeps, the copy is written only when
  the guest writes an entry, it is not in the saved state, and loading
  the table does not tell the APIC. The bitmaps start as zero and are
  written anew only when the copy changes. So after a load the EOI is
  virtualized without an exit, the remote IRR bit of the entry stays
  set, and the pin delivers one interrupt and no more. It is the same
  gap which `f563e7f8e7` of this work closed for the KVM backend of
  `main` on 2026-11-19, where it was seen with a Windows guest and the
  power button; that commit left the other backends alone on purpose.
  Trying it takes an Intel host which offers virtual interrupt delivery
  to VirtualBox. The runners of
  GitHub run VirtualBox with KVM as its engine (run 380), so the
  simulation cannot.
- **The I/O APIC stores an entry which it computed before it released
  its lock.** `ioapicSetRedirTableEntry` reads the entry, computes the
  new one with the bits a guest cannot write taken over, releases the
  lock to tell the APIC (which gathers all EMTs when something of
  the route changed), takes the lock again and stores what it computed.
  An EOI on another EMT in between clears the remote IRR bit, and the
  store sets it again: the pin is dead from then on. It takes a guest
  which writes a level-triggered entry while the interrupt of that entry
  is in service on another CPU. Linux does both under one lock, so it is
  probably rare; nothing here tried to hit it.

Neither is a way for a guest to do anything to a host: a guest loses
interrupts of its own. Nothing was changed for them in the branches.
The development line is as `main` is in both; a change there would be
one to the I/O APIC and the APIC with no test which reaches it, for a
host this work has none of. Upstream was told: issue 1008 of its
tracker, https://github.com/VirtualBox/virtualbox/issues/1008, filed
on 2026-11-26 in the form for bugs, saying in its first paragraph that
both are from reading and neither was tried. Before it was filed
somebody who had not been told what was suspected was given the source
and the two questions, what the EOI exit bitmaps are made of after a
load and whether every value the function stores is still valid when
it stores it, and came to the same two answers. That reader added that
the pin comes back with a reset of the I/O APIC or a write to its EOI
register, that an interrupt delivered in the window is delivered twice,
and that only the xAPIC mode of the guest was traced; the issue says
so.

### A graphics card with its legacy VGA ranges in the slot (2026-11-27)

What this work is for is a graphics card which comes and goes, and a
card which is to show a guest from its start has its legacy VGA ranges
given to the VM (`ExposeVga`): the I/O ports 0x3b0 to 0x3bb and 0x3c0 to
0x3df and the memory at 0xa0000. The two had not been together in any
test. The testcase had the ranges with a device which stays for the
life of the VM (`tstVga`) and the slot with devices which have no such
ranges; the simulation had the second script for a machine with real
hardware with these ranges (`HW_VGA=yes`, since run 294) and the third,
in which the device leaves the guest and comes back, without them. It
was on the list of what is open as "test-c with `HW_VGA`".

**What the code does**, read on 2026-11-27 (`DevPciVfio.cpp` @
`2409b39e`): the ranges are made once, when the VM is built, also in a
VM which starts without the device when the configuration asks for them
and what a VM with the device told has them; they are the VM's until it
ends. Every access through them goes through the device file with the
check every other access has: a function which is out of service reads
as all ones and takes no write. When a device is put into the slot the
kernel is asked where its legacy VGA region is, and a device without
one is refused as another kind of device. Nothing was found wrong in
that.

**What was found on the way**, by holding the stand-in for the kernel
of the testcase against the source of the kernel (Linux 7.0,
`drivers/vfio/pci/vfio_pci_core.c`): the kernel has the legacy VGA
region of a VGA device only when it was built with
`CONFIG_VFIO_PCI_VGA` and its module `vfio-pci` was not loaded with
`disable_vga`, and where it has none it does not answer with a region
of no size, as it does for a BAR which is not there and as the stand-in
did. It refuses the question with EINVAL. The device, upstream's code
in this, took that for a failure of the question: a VM with `ExposeVga`
on such a host did not start, which is right, and said "Getting
information for region 8 of opened VFIO device failed with 22", which
tells nobody what to do; a card put into the slot of a VM with these
ranges was refused with the same words. Nothing unsafe: no VM got
ranges in either case.

**What was changed.**

- The device asks about this region with a function of its own, which
  gives the refusal back as a region that is not there
  (`pciVfioQueryVgaRegionInfo`). The VM does not start and says that
  the kernel of the host has no legacy VGA ranges to give for the
  device and what it takes to have them; a card for the slot is refused
  as another kind of device, the legacy VGA ranges being what differs,
  and the log has a line which names the option of the kernel and the
  parameter. Which VM gets ranges and which device is taken is as
  before. The
  stand-in for the kernel refuses as the kernel does, and `tstVga` has
  a device for which the kernel has no such ranges, with `ExposeVga`
  (the VM does not start and names `CONFIG_VFIO_PCI_VGA`) and without
  (it is passed through).
- A new test of the testcase, `tstSlotVga`: a VGA device with
  `ExposeVga` in the slot. While the slot is empty the VM still has the
  ports, a read through either range of them and from the video memory
  finds nothing, and a write and a fill get neither to the device nor
  to what stands in for it, whether the device was taken out
  from under the guest, with the slot switched off, or pulled from the
  host; when it is back the guest reaches it there again. A device the
  kernel has no such ranges for is refused, in a VM which was started
  with the device and in one which was started without. That one has
  the ranges with nothing behind them until the device is put in.
- The third script for a machine with real hardware takes `HW_VGA=yes`
  (`hw-out/test-c-vga.txt`): the guest tells every few seconds what a
  register of the card reads as through the legacy ports, and the
  script has two checks more in each round, that nothing answers there
  while the card is out and that the register of the card is read again
  when it is back. `hw/linux/tests.sh` runs it for a graphics card
  after the third test, and the simulation has it in its part with the
  VGA adapter (`vgahost`).
- The script of the checklist has a line for a VGA device which tells
  whether the kernel gives its legacy VGA ranges away, and the
  inventory tells `CONFIG_VFIO_PCI_VGA` and the parameter of `vfio-pci`.
  INSTALL.md (V4) and HWTEST.md name the kernel option.

**What was found and left.**

- The ranges answer while the guest has the slot switched off and the
  device is still in the VM, and for a device which was put in before
  the guest has switched the slot on: the device is reset and disabled
  then and the guest reaches neither its configuration space nor its
  BARs, but
  an access to a legacy port or to the memory at 0xa0000 goes to the
  kernel for the card as at any other time, and the kernel has its VGA
  arbiter hand these ranges to the card for each access without
  looking at what the guest has switched off (`vfio_pci_vga_rw`). A
  card in a slot without power would not answer. It is the guest's own
  card all the while; nothing was changed.
- A VM which is started without its card has the ranges only if what
  the last start with the card told has them. With `ExposeVga` set
  after that start, a start without the card has none, and a card
  which is put in then is passed through without them until the VM is
  started with the card. The log tells nothing of it.

**What the setting costs a host**, read on the same day in the source
of the kernel (`vfio_pci_vga_rw` in `drivers/vfio/pci/vfio_pci_rdwr.c`
and `drivers/pci/vgaarb.c`, Linux 7.0) and not tried: every access of
the guest to these ranges has the kernel hand them to the card of the
VM through its VGA arbiter. A card of the host which still answers at
the legacy ranges loses them then, and where no bridge can do that for
it, as for a card on the root bus, the kernel switches the memory and
I/O decoding of that card off; nothing switches them on again by
itself. The usual graphics drivers say that their card can do without
the legacy ranges when the arbiter asks them, which it does when it is
first used with more than one card, and such a card is left alone. A
card with the frame buffer of the firmware only is not: a guest with
these ranges can make the screen of such a host stand still. That is
the kernel's doing, `ExposeVga` is off unless somebody sets it, and a
guest whose driver takes the card needs it only to be seen before that.
INSTALL.md says so under its list for the VM and names what keeps it
away for good: `vfio-pci` loaded with
`disable_vga=1`, with which a VM that has `ExposeVga` does not start
and, since the change above, says why. The simulation shows nothing of
this: its machine which stands in for a host has one graphics adapter,
the one which is passed through.

**Read by somebody else before it went in.** The two commits for the
tree (the device with the stand-in for the kernel and `tstVga`, and the
new test) were given to a reader who had not written them, with the
source of the kernel and the question what is wrong in them, before
they went to a branch. The reader found nothing which stops them and
five things to do better, which were done: the first version asked the
kernel twice, once to see the refusal and once more through the old
function, and asks once now; the offset of the region was set to zero
for a device which is refused, and is left alone now; the check of the
empty slot could not tell a port of the VM which answers with all ones
from a port nobody has, so the stand-in for the VMM tells now whether
somebody has a port, and the check also looks at whether anybody asked
what stands in for the device; two of the values the test gives the
device to tell were the same. The second reading of what came of it
found the new line of the log naming two reasons for a refusal where
the kernel has three, the third being a function which is no VGA
device; the line names all three now. The reader also said what the
test does not hold the device to, which is the first point of what was
left, above.

**Runs.** Run 390 (`tests`, `pci-passthrough-hotplug-v1` @ `5732c720`,
9 minutes, AMD EPYC 9V74): the tree builds and the testcase passes with
its 60 tests and three random ones, the two about these ranges among
them. Run 391 (`tests`, `pci-passthrough-hotplug-7.1-kvm` @ `903f9a65`,
12 minutes, AMD EPYC 9V74): the same on the 7.1 line with the KVM
backend. Run 392 (`sim` with the part vgahost, exploring,
`pci-passthrough-hotplug-7.2-kvm` @ `c5e9ca0e`, 24 minutes, AMD EPYC
9V74): all 62 checks pass, and the testcase passes on that line as
well. The third script with `HW_VGA=yes` goes through its 37 checks at
the first try. The guest reads 0x67 from the miscellaneous output
register of the VGA adapter through the legacy ports, 0xff in both
rounds while the adapter is out of the VM, and 0x67 again when it is
back; its driver has the adapter again two and three seconds after it
was put in, with its connector and the monitor on it. The script of the
checklist tells there that the kernel gives the legacy VGA ranges of
the adapter away, and the inventory has the parameter of `vfio-pci` as
N; the configuration of the kernel cannot be read in that machine.
Run 393 (`sanitize`, the development line at the same commit, 12
minutes, Intel Xeon Platinum 8573C): the testcase passes with the
sanitizers and the random tests in full length, and they have no
report.

The heads are `pci-passthrough-hotplug-v1` @ `5732c720` (48 commits),
`-7.2` @ `4db97a70`, `-7.2-kvm` @ `c5e9ca0e`, `-7.1` @ `8a025eb9` and
`-7.1-kvm` @ `903f9a65`. Not run: `hw/linux/tests.sh` with a graphics
card, which is where that script takes the variants with `HW_VGA=yes`;
the simulation runs it with the device of four gigabytes, which is no
graphics card. The build which is
published for machines with real hardware is of `b1136fa2`, the head
before these two commits, and the scripts run with it.

**With a kernel which gives no ranges away, and told to upstream
(issue 1013).** What the device says to such a kernel had been tried
with the stand-in for the kernel only. Whether upstream is to be told
of the message was a question to who this work is for, and the answer
of 2026-11-27 was: if it can be shown, and not if it comes of the
setup here. So the simulation has a part for it, `vganohost` (meta
`ddd28ba`): the graphics card of `vgahost` in a machine where `vfio-pci`
is loaded with `disable_vga=1`, which is a parameter the kernel has for
this and one way to such a host, the other being a kernel built without
`CONFIG_VFIO_PCI_VGA`. Its one phase, `vganone`, gives a VM the card by
extra data, as the top of `DevPciVfio.cpp` says, with `ExposeVga`, and
starts it. **Run 396** (`sim` with that part, exploring, `main` @
`b6bea721`, the code of upstream without any change, 16 minutes, Intel
Xeon 6975P-C): the VM does not start and says "Getting information for
region 8 of opened VFIO device failed with 22
(VERR_INVALID_PARAMETER)". **Run 395** (the same on
`pci-passthrough-hotplug-v1` @ `5732c720`, 18 minutes, Intel Xeon
6975P-C): the VM does not start and says "The kernel of the host has
no legacy VGA ranges of the device which could be exposed to the
guest, as ExposeVga asks for. It was built without CONFIG_VFIO_PCI_VGA,
or its module vfio-pci has the parameter disable_vga set". The script
of the checklist has its line for that host: `vfio-pci` was told not to
give the ranges away. Nothing of this depends on the machine being an
emulated one; it follows from what the kernel answers. Upstream was
told the same day, in the form for bugs, as a small thing about a
message: https://github.com/VirtualBox/virtualbox/issues/1013, with the
commands, the lines of the log, both runs and the commit, and with
what was not tried, which is a kernel built without the option and a
real graphics card. The tracker had nothing about it before. The part
is not among those a run of the simulation has by default.

### A drive which Windows does not start after an error the host takes for fatal (run 389, 2026-11-27)

What it comes to is shown in the simulation, and that this is what
happened in run 389 is a reading still; what is known, what was done
about it and what is left.

**What run 389 showed.** In the part with Windows and the device of an
NVMe controller and an audio controller, whose functions have no reset
of their own (`hdawinhost`), everything passes up to the last step: the
port in front of the device reports an error which the kernel of the
host takes for fatal, VirtualBox takes the device out of service in
the same second, Windows finds both functions gone and runs on, the
host has the device, and `plugpci` puts it back. Windows then has the
controller of the drive with problem 10, which is a device it could
not start, and reads nothing from the drive; the VM runs on and shuts
down when told. The step before it, the same with an error which is
not fatal, passes in that part, and the fatal one passes in the same
run in the other two parts with Windows and in the two with the Linux
guest. This part had run once before, in run 336 on 2026-11-24, and
passed there.

**What differs in the logs.** When VirtualBox opens the device for
`plugpci` after the fatal error, the kernel of the host says "vfio-pci
0000:01:00.0: enabling device (0000 -> 0002)" in run 389 and in none
of the runs and parts in which the step passes: the command register
of the function was empty when it was opened. The kernel resets the
bus behind the port for a fatal error, right after it has told the
drivers, and a reset of the bus empties the configuration of what is
behind it, the BAR registers with the command register.

**A reading of it, not shown yet.** The kernel does not write the
configuration back after that reset (`pcie_do_recovery` in
`drivers/pci/pcie/err.c`, Linux 7.0); a driver does that when it is
told of the reset, and `vfio-pci` has no function for that. What
`vfio-pci` does is write the configuration it kept from when the
device was opened once, when its user lets go of the device. VirtualBox
lets go the moment it is told of the error. If that is before the
kernel's reset, the reset undoes it and nothing writes the registers
again; if it is after, the device is as it was. Which comes first is a
matter of microseconds in the machine which stands in for a host. On a
real host the reset takes its time, and letting go at once may well
lose there as a rule. Why this one part and not the others is not
answered by that; its device is the one which cannot be reset by the
function, and the kernel's driver takes other ways with such a device
when it is let go of.

**What is being done.** Both phases about an error of the device, with
the Linux guest and with Windows, read the BAR registers of every
function from the host before the error and again before the device is
put back, and have a check that they are the same (meta `038e565`).

**Run 394** (the same day, `winsim` with the parts runner, win and
hdawinhost, exploring, `pci-passthrough-hotplug-7.2-kvm` @ `c5e9ca0e`,
34 minutes, Intel Xeon Platinum 8573C): all 147 checks pass and one is
left out as before. The step which failed passes: after both errors
the BAR registers of both functions are what they were, the kernel
says nothing of enabling the device when it is opened again, and
Windows starts the drive and reads from it. So the part has failed
once in three runs (336, 389, 394), and the check has seen the case
which works only. It stays in both phases, which run in every run of
the simulation, and tells when the case comes again.

The source of the kernel has one thing more to say to it
(`vfio_pci_config.c`): `vfio-pci` compares the BAR registers of the
device with what it read when the device was opened whenever its user
writes the command register, and writes them again if they differ. A
device which stays open while the kernel resets the bus gets its
addresses back that way. One which was let go of before the reset is
opened later with empty registers, which are then what `vfio-pci` takes
for right.

**The reset by hand (run 397, the same day).** What the reading comes
to can be made to happen without waiting for it: a phase of its own,
`lostaddr`, in the parts with an error of the device (meta `ba2db8b`).
The guest lets go of the device, so that nobody has it, and the port in
front of the device is made to reset its bus with nobody told, by the
bit of its bridge control register which does that, which is what the
kernel does itself about an error it takes for fatal. Once with the
device asleep, which is where the kernel puts a device nobody uses, and
once with the device kept awake, which is what the kernel keeps it as
while it deals with an error. Run 397 (`sim` with the part errhost,
exploring, `pci-passthrough-hotplug-v1` @ `5732c720`, 25 minutes, AMD
EPYC 7763, 84 checks pass, none fails, 3 are left out):

- Asleep: the BAR registers are empty after the reset, and the device
  has its addresses again when it is woken up. `plugpci` takes it and
  the guest reads from the drive.
- Awake: the BAR registers are empty after the reset and stay empty
  when the device has fallen asleep and is opened again. The kernel of
  the host says "vfio-pci 0000:01:00.0: enabling device (0000 ->
  0002)" then, the line of run 389. `plugpci` takes the device, with
  a build of before the change below, and the guest finds a controller
  it cannot start ("nvme nvme0: Device not ready; aborting
  initialisation, CSTS=0x0", "probe failed"), which is what Windows
  had in run 389. The VM runs on, and the device can be taken out.
- Removing the device on the host and scanning the bus (`echo 1 >
  .../remove`, `echo 1 > /sys/bus/pci/rescan`) gives it its addresses
  again, and after it was bound to `vfio-pci` again `plugpci` takes it
  and the guest reads from the drive.

So a device which is awake and which nobody has when its bus is reset
is left without its addresses, the kernel hands it out all the same,
and a guest gets a dead device. That VirtualBox let go of the device
before the kernel's reset in run 389 is still a reading: the order of
the two was not seen there. Its outcome is this one, line by line.

**The device tells such a device (the same day, commit `dd03eb1c` on the
development line, on all five branches).** A device is looked at when
it is opened, for a VM which starts with it and for the slot it is put
into (`pciVfioFunCheckHostAddresses()`): if it has BARs and none of
its BAR registers has an address, it is refused with
`VERR_IO_NOT_READY` and a message which says what has the host set it
up again: writing 1 to the file `remove` of the device, which the
message names, the same for its other functions, then 1 to
`/sys/bus/pci/rescan`, and binding the device to `vfio-pci` again.
`VBoxManage controlvm plugpci` says it in its own words, and a VM
which is to start with such a device does not start and says it. What
is read is what the kernel answers for a BAR register of a device
which was opened and not written to: the address the device itself has
there (`vfio_config_init()` and `vfio_bar_fixup()` in
`vfio_pci_config.c`, Linux 7.0). One address is enough for a device to
be taken; an address of 4 GiB and more is in the next register, which
is read for a 64-bit BAR.

Three things keep this from refusing a device which is in order, and
the first was found only when the change was read against the source
of the kernel, after it was written:

- A virtual function (SR-IOV) has no addresses in its BAR registers at
  any time, they are with the function it belongs to, and the kernel
  shows its registers as they are. So the check is done only for a
  device the host shows as an ordinary function: sysfs has its config
  space and no function it belongs to (`pciVfioIsOrdinaryFunction()`).
  Where sysfs tells nothing, nothing is checked.
- Only on an x86 host, where no memory of a device is at the address
  zero.
- A setting of the function, `SkipHostAddressCheck`, switches the
  check off, for a device which is like that at all times and works.
  None is known to be passed through; one with the Enhanced Allocation
  capability would be, which the kernel does not show to who has the
  device, and one all of whose BARs the kernel has at fixed places.

The testcase has two tests more, 62 now: a VM started with such a
device in twelve variants (BARs of each kind, one address left, a
virtual function, a device sysfs tells nothing of, the setting, the
legacy interface with the device known by its address), and the slot
(taken out on request and after an error, refused twice and taken once
set up again, a VM started without the device, and a device of two
functions one of which is like that). The BAR registers of all device
models have addresses now, and the stand-in for the kernel has what
sysfs tells of a function.

A reader who had not written the change read it twice. The first
time: nothing wrong in the device and in Main; half of the new test
for the slot never ran, by a variable used twice, and the place in
sysfs which Main's way of configuring the device leads to was not
tested; the message did not say that the device has to be bound again
nor which file to write to, and there was no way to switch the check
off. All of that was changed. The second time: the changes are right,
and three small things, of which two were changed (a setting with a
value which is none fails the start of the VM as the other settings
do, and the test covers the device configured by its address).

Found and left: when a VM is refused its start for this, the mappings
of the BARs made before the check are not taken back by the device,
as with the other failures at that place, which is how upstream's
code has it; the process of the VM ends then. The message is about
one function, the first which is found; the others of a device which
was reset are like it, and the message says to remove them as well.

**Runs.** Run 398 (`tests`, `scratch/lostaddr` @ `dd03eb1c`, which
is the commit before it went to the branches, 10 minutes, Intel Xeon
6975P-C): the testcase passes with its 62 tests and three random ones.
Run 400 (`sanitize`, `pci-passthrough-hotplug-v1` @ `dd03eb1c`, 10
minutes, AMD EPYC 9V74): the same with the sanitizers and the random
tests in full length, no report. Run 399 (`sim` with the parts errhost
and mferrhost, exploring, the same head, 25 minutes, AMD EPYC 9V45,
137 checks pass, none fails, 2 are left out as before): the phase with
a build which tells such a device, with the device of one function and
with the one of two. After the reset with the device awake `plugpci`
refuses the device and says what to do, the release log names the file
to write to (`/sys/bus/pci/devices/0000:01:00.0/remove`), the slot
stays empty and the VM runs on. After the device was removed, found
anew and bound again, `plugpci` takes it and the guest reads from the
drive, from both drives with the device of two functions. This run is
also what has the device configured by its address with the interface
VirtualBox uses by default, which is how Main configures it and which
the testcase cannot do: its stand-in for the kernel has no directories
to list.
Run 402 (`sim` with the part errhost, exploring,
`pci-passthrough-hotplug-7.2-kvm` @ `a349b046`, 21 minutes, Intel Xeon
6975P-C, all 92 checks pass): the same on the 7.2 line with the KVM
backend, where it also builds the change and runs the testcase.
Run 403 (`tests`, `pci-passthrough-hotplug-7.1-kvm` @ `1259a688`, 13
minutes, AMD EPYC 9V74): the testcase passes on the 7.1 line with the
KVM backend. Run 401 was that run started with the wrong branch to
reuse a build of, and ended in its first minute; nothing of the code.

The heads were `pci-passthrough-hotplug-v1` @ `dd03eb1c` (49 commits),
`-7.2` @ `eed48f76`, `-7.2-kvm` @ `a349b046`, `-7.1` @ `f0ad59f4` and
`-7.1-kvm` @ `1259a688`. The checklist script tells such a device as
well (`tools/pci-passthrough-check.sh`: as missing if the device is
awake, as to be checked if it sleeps, since a sleeping device can get
its addresses back when it is opened), and INSTALL.md has it in
section 6 (meta `df0f1ca`).

**Holding on to the device (the same evening, commits `f238d07a` and
`69ae4877` on the branch of the merge request; this was item 7d).**
What decides is the order of two things, and it was read in the source
of the kernel (v7.0) before anything was changed. The kernel calls the
driver of every device behind the port, and `vfio-pci` signals its
user there and does nothing else, whatever the error is
(`vfio_pci_core_aer_err_detected`). For an error it takes for fatal
the kernel resets right after that (`pcie_do_recovery` in `err.c`): as
a rule the bus the device is on (`aer_root_reset`,
`pci_bus_error_reset`), with every device on that bus locked for the
2 ms of the reset and for the wait after it, which is 100 ms as a rule
and lasts until the device answers, a minute at most
(`pci_bridge_wait_for_secondary_bus`). Nothing there puts a state
back, and `vfio-pci` has none of the callbacks in which a driver does.
What `vfio-pci` does is put back what the device had when it was
opened, at the moment the device is closed (`vfio_pci_core_disable`).
VirtualBox closed the device as soon as it was told, which is before
the reset or in the middle of it, and what is written to a device in
reset is lost.

So the device is not closed at once any more:

- The function goes out of service at once, as before: the guest finds
  nothing where it was, and ordinary memory takes the place of the
  memory of the device.
- The file of the device is kept under a number of its own, which only
  the watcher thread uses. That thread ends the interrupts of the
  device and has it neither decode its addresses nor act as a bus
  master, right away and again every tenth of a second, because
  something an EMT had on its way into the kernel when the guest lost
  the device can switch that on again. Where the kernel has the device
  locked for its reset, the first of these waits for the reset to be
  over, and the time counts from there.
- When `ErrorHoldMs` is up (2000 unless set, 0 for what was done
  before, ten seconds at most) the device is asked whether it answers,
  and is closed if it does. One which does not is asked again every
  tenth of a second and closed after `ErrorHoldMaxMs` at the latest
  (15000 unless set).
- The host gets the device without the time being up when it asks for
  it, all functions of it, also while the VM is being powered off. A
  VM which is powered off holds on to the device for what is left of
  `ErrorHoldMs`, and no longer for one which does not answer.
- `plugpci` is refused meanwhile, with the status
  `VERR_RESOURCE_IN_USE`, which the API tells as
  `VBOX_E_INVALID_OBJECT_STATE` with the words to try again in a few
  seconds. `unplugpci` and the state of the slot tell of an empty
  slot; the device is not free for anybody else on the host before it
  is let go of.
- The thread which passes the interrupts of a function on passes none
  on for a function which is out of service.

The kernel does not tell its user which kind an error is of, so a
device is held on to for two seconds as well after an error nothing is
reset for.

A second thing came of reading the kernel for this (commit
`69ae4877`). `vfio-pci` answers for the vendor ID and the device ID of
every device by itself. The check whether a device still answers when
the host wants it back read the vendor ID, so it could not tell a
device which was pulled: the guest would be asked to let go of it, and
the host kept waiting for as long as the guest gets, 15 seconds unless
set. It reads the register with the revision and the class now, which
`vfio-pci` passes on to the device. This was read in the source and
seen nowhere: nothing here pulls a device without the kernel being
asked first, which is the orderly way and went the right way before.

**Two readers, three versions.** The change could not be built on
this machine, and its first version did not build at all: a pointer
to a constant where the function called takes none (run 404, four
minutes, no test ran). The reader of that version, who had the source
of the kernel to check against, found that as well, and more:

- "Does not answer" went by the command register reading all ones,
  which `vfio-pci` does not return: it answers one bit of that
  register by itself. The register with the revision and the class
  decides now, and the stand-in for the kernel in the testcase has
  that bit.
- What an EMT had on its way into the kernel when the function went
  out of service is done to the device after it was told to keep
  quiet, and before the change the closing of the file came after it
  and undid it. Hence the telling again every tenth of a second, and
  the thread for the interrupts passing none on.
- The destructor waited 30 seconds for the watcher thread and went on
  under it if it had not ended, and the kernel can have that thread
  wait for longer since this change. It waits ten times 30 seconds
  now, with a line in the log each time. Going on after that under a
  thread which still runs is the weakness it was; nothing in a device
  can keep its instance from being freed. (Since 2026-12-04 it waits
  for as long as it takes, see "The end of a VM, and a device which
  goes at that moment".)
- A request of the host let go of the one function it came for, and
  was not looked for while the VM was being powered off.
- Tests which took a state for reached a moment too early (the count
  of opens of the stand-in read without its lock, putting a device in
  right after the file was closed), and settings and paths no test
  went through.

The second version had all of that, and a second reader, who did not
know the first one's words beyond a list of what had been found, read
it whole. No crash, no deadlock and no error of the compiler any more.
What he found is in the third version: ending the interrupts was done
under the lock of the slot and could wait there for an EMT which
waits for the kernel, so it is the watcher's first step now, without
the lock; comments which said more than the kernel does ("at least a
tenth of a second", "resets the bus"; both hold as a rule and not
always); the result of the API missing in its description; and eleven
changes to the device which no test would have noticed, of which
tests were written for those that can be tested without a kernel
which makes its callers wait: an interrupt set up again on a device
which is held on to does not get to the guest and is ended again, the
command register switched on again is cleared again, the host asking
while the VM is being powered off, two functions and a request for
one of them, the limits of the two settings, the time beginning anew
for a second error, and that a device which is taken out on request,
wanted back by the host or pulled is let go of at once also when a
time is configured. The one change to the device in the third version
(where the interrupts are ended) was not read by a third reader.

Two things he found are older than this change and stay as they are.
The watcher thread tells the root port that the slot is empty while it
has the lock of the slot, and that takes the lock of the PCI bus; an
EMT which has that lock and is kept waiting by the kernel, in an
access of the guest to the device during the reset, keeps the watcher
waiting with the lock of the slot for as long. And an error which
comes after the watcher thread was told to end finds nobody: the
destructor closes that device at once.

**What was seen.** The testcase has two tests for it, 64 with them,
and three random ones as before. Its stand-in for the kernel has the
host reset the bus of a function, which leaves the function without
addresses in its BAR registers and not answering until the test says
it does again, and puts the BAR registers back when the last user
lets go of a function, unless the function does not answer then. That
is the kernel as read above without one thing: the stand-in makes
nobody wait, and it resets before it tells of the error where the
kernel tells first. With it a device which is held on to keeps its
addresses, with the device nodes and with the legacy interface, with
one function and with two, and one which is let go of at once, as the
setting 0 has it, loses them and is refused when it is to go in again,
which is how it was before the change.

Run 405 (`tests`, `scratch/hold2` @ `e49de4ef`, the second version,
10 minutes, Intel Xeon 6975P-C) and run 407 (`tests`, `scratch/hold3`
@ `69ae4877`, the third, which is what the branches have, 9 minutes,
the same processor): the testcase passes. Run 408 (`sanitize`,
`pci-passthrough-hotplug-v1` @ `69ae4877`, 12 minutes, AMD EPYC 7763):
the same with the sanitizers and the random tests in full length, no
report. Run 410 (`tests`, `pci-passthrough-hotplug-7.1-kvm` @
`16f2acff`, 12 minutes, Intel Xeon 6975P-C): the testcase passes on
the 7.1 line with the KVM backend.

Run 406 (`sim` with the parts errhost and mferrhost, exploring,
`scratch/hold2` @ `e49de4ef`, 30 minutes, Intel Xeon 6975P-C, 141
checks pass, none fails, 2 are left out as before) is the change with
a real kernel on the machine which stands in for the host. After the
error which that kernel takes for fatal the log of the VM has the
function out of service, the device held on to 23 ms later and let go
of 2.2 seconds after that, "2000 ms after it was told to keep quiet".
The device has its addresses then, `plugpci` takes it and the guest
reads from the drive. After the error which is not fatal, for which
the kernel resets nothing, it is the same with 2.1 seconds. With the
device of two functions both are held on to and let go of a tenth of
a second apart. The phase with the reset by hand passes as before.
How long the kernel's reset took is not in what the run kept: its log
was read right after the error. Run 409
(`sim` with the part errhost, `pci-passthrough-hotplug-7.2-kvm` @
`6876af7e`, 21 minutes, Intel Xeon 6975P-C, all 94 checks pass) is the
third version on the 7.2 line with the KVM backend: held on to for 2.1
and 2.2 seconds, addresses in place, put in again, the guest reads.

Run 411 (`winsim` with the parts runner, win and hdawinhost,
exploring, the same head, 53 minutes, Intel Xeon 6975P-C, 149 checks
pass, 1 fails, 1 is left out as before) is the part in which run 389
had Windows unable to start the drive: Windows with the device of a
drive and an audio controller. After the error which the kernel takes
for fatal both functions are held on to, for 2.1 and 2.3 seconds, the
device has its addresses, `plugpci` takes it, and Windows has the
drive with its driver and reads from it. The check which fails is an
earlier one and none about an error. After an ordinary `plugpci` the
script waited for the line in which Windows tells of the second
function, and went on when half of that line had arrived: without the
number of the problem, which this Windows has for an audio controller
at all times, as it has no driver for one. The line was complete a
moment later and is the one of run 394. The script waits for the
number now, and the part passes with that in run 416.

Run 416 (2026-11-28, `allsim`, with every check of the parts with the
Linux guest counting, `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b`,
120 minutes, Intel Xeon Platinum 8573C) is the whole simulation on the
head with all of this, thirteen parts: 771 checks pass, none fails, 4
are left out with their reasons as before. Eight of the parts have the
host report its two errors, with the Linux guest and with Windows, a
device of one function and of two, and one behind a switch: sixteen
times the device is held on to, between 2000 and 2106 ms after it was
told to keep quiet, has its addresses and goes into the guest again.
The parts in which the host wants a device back, takes it and brings
it back go through the path the second commit changed. The check of
the script which failed in run 411 passes. Run 417 (the same day,
`sim`, every check counting, `pci-passthrough-hotplug-v1` @
`177dc429`, 132 minutes, Intel Xeon 6975P-C) is the same for the head
of the merge request with the Linux guest, ten parts: 500 pass, none
fails, 5 are left out as before.

Before this change the device came back to a guest as one it could
not start once, in run 389, and not in the other rounds with such an
error before and after it. The rounds with the change are no proof by
their number. What they show is the order, which the log of the VM has
each time: the device is closed two seconds and more after the kernel
has told of the error, and the kernel resets right after telling.

The heads were `pci-passthrough-hotplug-v1` @ `69ae4877` (51 commits),
`-7.2` @ `d5cfbd35`, `-7.2-kvm` @ `6876af7e`, `-7.1` @ `75164450` and
`-7.1-kvm` @ `16f2acff`, and are, with the commit to the testcase of
the next paragraph, `177dc429` (52 commits), `c99951b4`, `17f8e83b`,
`fc0a7a80` and `8b96d45e`. INSTALL.md has the holding on in section 6,
and the phases with an error wait for the device to be let go of
before they look at its addresses and put it in again (meta
`61f5366`).

**The random test with a device held on to (the night after, commit
`177dc429`, in the testcase only).** The random test of the slot ran
with a device being let go of at once, like every test written before
the change: what it holds after each operation went by that. It runs a
second time now, with 30 ms for holding on and 150 ms as the longest
time. In that pass the host reports more errors, and for half of them
it resets the bus first, so the device is without its addresses and
does not answer until the test says it does again. Everything else
goes on at random meanwhile: a device is put into the slot, taken out,
wanted back by the host or pulled, the VM is reset, and its state is
saved and loaded. A device which is put in while one is held on to has
to be refused; one which was let go of while it did not answer has to
be refused as a device without addresses, and has to be without them;
any other has to have them and go in. The first pass is what it was,
with the same operations for the same seed.

Run 412 (`sanitize`, `scratch/fuzzhold` @ `177dc429`, which is the
head of the merge request since, 11 minutes, Intel Xeon 6975P-C): 64
tests and four random ones, no report. The second pass in full length
is 100000 operations, in which the device is put in 2198 times and
taken by the host 1072 times, and 2388 states are saved and 1951
loaded. It found nothing.

**What is left.**

- That run 389 was this is a reading still: the order of the reset
  and of letting go was not seen there. The order is seen now, and it
  is the right one.
- None of it was seen on real hardware. A reset of a bus takes longer
  there than on the machine which stands in for the host, and a device
  which needs more than two seconds to answer again is waited for, for
  15 seconds at most.
- A port which takes its link down by itself on an error (downstream
  port containment) is in no test with a kernel: the port the
  simulation has does not do that. The kernel locks nothing there, the
  device just does not answer until the link is back, and what the
  change does about it is ask the device before it lets go of it. The
  testcase has that case with its stand-in.
- A VM process which is killed lets go of its device at once, at
  whatever moment. The device is told as one without addresses then
  when it is opened next, and set up again by hand.
- A port which takes its link down by itself and the two older
  findings are what is left as item 7e under Next.
- The two older findings of the second reader, see above. The
  weakness of the destructor is gone since 2026-12-04, see "The end of
  a VM, and a device which goes at that moment".
- A host which is not x86, and a device sysfs tells nothing of, are not
  looked at by the check for a device without addresses.
- The build for machines with real hardware has these changes since
  2026-11-28 (`vbox-17f8e83b630c-3d`, run 413), see "Machines with real
  hardware".

### A device with gigabytes of memory, and a slot which was empty when the guest started (2026-12-03)

What a graphics card has and the drive of the simulation has not is a
region of memory of gigabytes. The part `barhost` has had a device
with such a region since 2026-11-22, one no guest has a driver for and
which is in the slot when the guest starts. Two things had not been
tried, and both are what happens when an enclosure with a graphics
card is connected to a VM that runs: such a device coming into a slot
which was empty when the guest started, and Windows meeting such a
region at all.

**Who gives a device its addresses.** Read in the code on 2026-12-03,
as it decides what a guest has to do by itself:

- With EFI firmware, which is what [INSTALL.md](INSTALL.md) asks for
  (V1) and what the simulation and the scripts for real hardware use,
  the firmware places the BARs and sets the windows of the bridges
  itself. It is built from the OVMF platform of EDK2 (the source is in
  the tree of upstream; the build takes the firmware as upstream
  ships it). For a PCI Express port with a hot-plug capable slot and
  nothing behind it, its module for hot-plug asks for two megabytes of
  memory which is not prefetchable, for no I/O ports, and for
  prefetchable memory a 256th of what the firmware has for 64 bit
  BARs, where that is more than 32 GB. How much that comes to goes by
  the processor, see below; a guest has to give the port more when a
  device comes which needs more. A hint about what to set aside is
  read from ports of one vendor only, which is not the vendor of this
  port.
- With BIOS firmware the device model of the PCI bus does it when the
  firmware asks (a write to port 0x410). That code was read for this
  too, see "Three things read in the code of upstream" below. BIOS
  firmware stays outside what is supported here.
- The root bus has a window for 64 bit addresses in the ACPI tables
  with either firmware, from above the memory of the VM to 64 GB.

**Two new parts of the simulation** (`pmrhost` with the Linux guest,
`pmrwinhost` with Windows; meta `781dd06`). Their device is the NVMe
controller of the other parts with four gigabytes of memory added, as
QEMU gives a controller a "persistent memory region" when asked: a
region of its own (BAR 4), prefetchable and with 64 bit addresses,
which is what the memory of a graphics card is, on a device both
guests have a driver for. Nobody reads or writes that memory; where
it is put is what the parts are about. That is read from the outside,
by a new script (`sim/pciwin.pl`) which takes what `debugvm info pci`
tells of the windows of the port, the regions of the device and its
command register, and says whether every region has an address
inside a window. And the guests tell what they have: the Linux guest
the lines of the `resource` files of the device and of the port,
Windows the memory ranges it gave them. The Linux part runs the
phases `passthrough`, `hotplug` and `startempty` with these checks
added. The Windows part has a phase of its own (`win-bigbar`):
Windows starts with the device in the slot, starts with the slot
empty and is given the device, lets go of it when asked and takes it
again.

**The Linux guest places it, also in the slot which was empty** (run
421, `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b`, AMD EPYC 7763;
all 67 checks of the part pass).

| Where the device is | What the port passes on | The four gigabytes |
|---|---|---|
| Passed through without a slot | memory `e1600000..e16fffff`, prefetchable `100000000..1ffffffff` | at `100000000`, the guest tells the same |
| In the slot when the guest starts | I/O `1000..1fff`, memory `e1400000..e15fffff` (the two megabytes of the firmware), prefetchable `100000000..1ffffffff` | at `100000000` |
| Taken out with the guest asked and put in again | the same | at `100000000` again |
| Put into the slot which was empty when the guest started | the same windows afterwards | at `100000000`; the kernel says twice "BAR 4 [mem size 0x100000000 64bit pref]: can't assign; no space" and "failed to assign", gives the port a window of four gigabytes and places the region in it |

The guest reads from the drive each time, and a saved state taken
with the slot empty is loaded with the device there and without it,
as in the part without the four gigabytes. The machine which stands
in for the host has the region at `380000000000` itself.

**Windows takes it too, where the port has room** (run 423, the same
branch and commit, Intel Xeon 6975P-C; all 131 checks of the run pass,
40 of them in the new phase). Run 421 told nothing of Windows: on its
runner, an AMD EPYC 7763, Windows did not get through its start in the
machine which stands in for a host, twice, before any check about the
device, with the numbers of the earlier runs on that processor (no
read from its disk after the first 1284, 6400 exits a second for 390
interrupts; runs 278 and 332). Parts with Windows in such a machine
are skipped on that processor and on the EPYC 9V74 since (meta
`f02516d`), which saves forty minutes of waiting each time.

| Step | What the port passes on | The device |
|---|---|---|
| Windows starts with the device in the slot | memory `e4400000..e45fffff`, prefetchable `800000000..fffffffff`, no I/O | the driver of Windows has it (`status=OK problem=0 service=stornvme`), Windows reads from the drive; the four gigabytes at `f00000000` |
| Windows starts with the slot empty | the same windows | nothing behind the port |
| The device is put into that slot | the same | the driver of Windows has it and Windows reads from the drive; the four gigabytes at `f00000000`, the registers at `e45fc000` |
| Taken out with Windows asked (7 s), put in again | the same | as before |

What Windows tells of the memory it gave out (`WIN: MEM`) has the
ranges below 4 GB only, the registers of the device and the two
megabytes of the port; a range above is not in what it is asked
through, so the registers of the VM decide here.

**What the run did not show, and why.** The port had 32 GB for
prefetchable memory while its slot was empty, so Windows had nothing
to find when the device came. That size is the firmware's, and it
goes by the processor: the firmware takes an eighth of the address
space the processor of the VM tells of as its range for 64 bit BARs,
and sets a 256th of that range aside for a port with an empty slot.
The processor of the VM tells what the processor of the host tells.

| Bits of physical address | For example | Set aside for the empty port |
|---|---|---|
| 39 | many desktop and portable PCs with an Intel processor | 256 MB |
| 46 or more, of which the firmware takes 46 | the runners here, servers | 32 GB |

With 39 bits a graphics card whose largest region has 256 MB does not
fit beside its other regions, and one with more does not fit at all:
the guest has to give the port more when the card comes, as the Linux
guest did in run 421. Whether Windows does was not asked by run 423.
It is asked by two more parts, `pmrhost39` and `pmrwinhost39` (meta
`c8052b0`): the same in a machine whose processor tells of 39 bits.
The inventory of a machine with real hardware tells that number since
(`cpu-address-bits`, version 3 of `hw/inventory.sh`).

Windows also showed in run 423 that it is not held up by where the
firmware puts things (see the third of the things read below): the
windows it was left with are inside what the ACPI tables give the
root bus, which is not where the firmware had them.

**With 39 bits both guests give the port more** (run 424, the same
branch and commit, Intel Xeon 6975P-C; the machine which stands in for
a host is given a processor of 39 bits there, and the guest in the VM
reads "39 bits physical" as well). 185 checks pass and one fails,
which is the script's, see below.

| Guest and step | What the port passes on for prefetchable memory | The four gigabytes |
|---|---|---|
| Linux, the device in the slot at the start | `100000000..1ffffffff` | at `100000000`. The firmware had the window and the region at `7000000000`, where the top eighth of an address space of 39 bits begins; the kernel says "can't claim; no compatible bridge window" of both and places them itself |
| Linux, taken out with the guest asked and put in again | the same | at `100000000` again |
| Linux, the slot empty at the start | `100000000..1001fffff`, two megabytes | nothing behind the port |
| Linux, the device put into that slot | `100000000..1ffffffff` | at `100000000`, after "can't assign; no space" and "failed to assign" twice, as in run 421 |
| Windows, the device in the slot at the start | `f00000000..fffffffff` | at `f00000000`; the driver of Windows has the device (`status=OK problem=0 service=stornvme`) and Windows reads from the drive |
| Windows, the slot empty at the start | `ff0000000..fffffffff`, 256 MB | nothing behind the port |
| Windows, the device put into that slot | `f00000000..fffffffff` | at `f00000000`, the registers at `e45fc000`; the driver of Windows has the device and Windows reads from the drive |
| Windows, taken out when asked (7 s) and put in again | the same | as before |

The 256 MB of the empty port under Windows are what the reading of
the firmware came to, against the 32 GB of run 423. Windows made four
gigabytes of them when the device came: the window begins lower and
ends where it ended. Nothing else had addresses up there in this VM;
a VM in which another device has the addresses below the window of
the port was not tried, nor one with two such ports.

The check which fails is "guest: has the gigabytes of the device
which was put in again at an address" with the Linux guest. The guest
tells of its resources in a line on its serial port, and the script
read the line when half of it had arrived (`GUEST: RES 2 dev
0:e1400000-e1403fff 4:1000000`); the VM tells of the same moment that
the region is at `100000000..1ffffffff`, inside the window of the
port. The line ends with a word of its own since and the script waits
for that word (meta `26cce90`). Run 425 is the part with that change:
the line is whole each time and all 55 checks of the part pass.

**A change which was written and is not taken over** (branch
`scratch/slotwin`, commit `923509bd`, run 422). Before the firmware
was read, the windows of the port were taken to be the work of the
device model's own set-up of the PCI buses, and a change was written
which has that set-up put address space aside for a device that is
not in its slot, from the regions the device registered, with a test
which has the set-up run with the device, without it and after a
reset. It builds, and the 64 tests which were there pass; the new
test fails (run 422), for a reason of its own: its write of four
bytes to the port of one byte which starts the set-up is not passed
on by the stand-in for PDM, so the set-up never ran. A reader who had
not written the change found what its author had come to meanwhile:
that set-up does not reach any bridge (below), so the change would
have moved nothing, and it is for VMs with BIOS firmware only. The
branch stays where it is as a record. Nothing of it is on a branch of
a merge request.

**Three things read in the code of upstream**, none a matter of
security. The third was seen in a run when this was written, the other
two were not. The first and the third were told to upstream on
2026-12-06, see below the list:

- The set-up of the PCI buses for BIOS firmware
  (`ich9pciFakePCIBIOS` and what it calls) takes the bridge it is
  setting up to be the first PCI device of the device instance it was
  called with, and is called with the instance of the root bus all
  the way down. The root bus registers no PCI device, so the bus
  numbers, the command register and the windows of every bridge are
  written to a structure nobody reads. Devices behind a bridge are
  given their addresses all the same. The author and the reader came
  to this separately. A guest on BIOS firmware has to set up every
  bridge itself.
- The reader found more on the same path: the ROM of a device of the
  host is registered as a prefetchable region with a BAR of 32 bits,
  and that set-up sizes and places it like a BAR in its pass for
  prefetchable memory, so a device with a ROM and a region too large
  for below 4 GB ends with "unresolvable prefetchable memory" on the
  first run, and the next run takes the ROM for a region of I/O
  ports, as the bit which enables the ROM stays set from the sizing.
- With EFI firmware, the firmware has its range for 64 bit BARs in
  the top eighth of the address space of the guest
  (`PlatformDynamicMmioWindow`), and the ACPI tables of the VM tell
  of a window from above the memory of the VM to 64 GB. A region the
  firmware puts up there is outside what the guest is told the root
  bus passes on. Seen in run 419 with the device of the part
  `barhost`: "BAR 2 [mem 0x380000000000-0x3800ffffffff 64bit pref]:
  can't claim; no compatible bridge window", after which the kernel
  places the region at 4 GB itself. That is where the four gigabytes
  are in every row of the table above: the place the Linux guest
  gave them.

**Shown with the tree of upstream and told to upstream (2026-12-06,
runs 456 to 458, issues 1035 and 1036).** Who this is for said yes to
telling upstream of the first and the third of these; the first had
been read only, so it was to be shown first, and both with the code of
upstream alone, as the reports before.

That took three runs on `main` @ `b6bea721`, as the device model of
upstream takes neither of the two devices with four gigabytes of
memory the simulation has: the VM does not start with the drive, whose
capabilities are in an order upstream's parser refuses (run 456), nor
with the device of the part `barhost` (run 457). And a ninth network
adapter by itself is not behind a bridge: Main puts it on bus 0 (run
457). So both are shown without a device of the host, in two phases
on the runner which are asked for by name (`fwwin`, `biosbus`):

- `fwwindow`: the sample device of the tree which is there for large
  BARs (`DevPlayground.cpp`, built with the testcases) with a
  prefetchable BAR of four gigabytes on the root bus, EFI firmware.
  The ACPI device says "Enabling 64-bit prefetch root bus resource
  0x0000000100000000..0x0000000fffffffff", the firmware has the BAR at
  `0xe000000000`, the top eighth of the 40 bits it goes by on the
  runner, and the kernel of the guest says "can't claim; no compatible
  bridge window" and puts it at 4 GB (run 458). Issue
  [1035](https://github.com/VirtualBox/virtualbox/issues/1035).
- `biosbus`: the first network adapter behind a root port, by the
  extra data of the VM, booted with EFI firmware and with BIOS
  firmware. For the second the guest boots from a CD with ISOLINUX
  which `run.sh` makes; the disk of the guest is for EFI firmware
  only. With EFI firmware the kernel finds "PCI bridge to [bus 01]"
  with its windows and the adapter inside them. With BIOS firmware it
  finds "PCI bridge to [bus 00]" with empty windows, says "bridge
  configuration invalid ([bus 00-00]), reconfiguring", finds the BARs
  of the adapter where the set-up put them and no window around them
  ("can't claim; no compatible bridge window"), and places bridge and
  adapter anew (run 458). So what was read holds: three functions
  (`ich9pciBiosInitBridgeTopology`, `ich9pciBiosInitBridge`,
  `ich9pciBiosInitBridgePrefetchable`) take the first PCI device of
  the instance they were called with for the bridge, and are called
  with the instance of the root bus for every bus. Issue
  [1036](https://github.com/VirtualBox/virtualbox/issues/1036).

The second thing of the list, the ROM in the pass for prefetchable
memory, is on the same path and was not shown or told.

**What is left.**

- Done in run 424: Windows gives the port more when a device comes
  which needs more than the port has. Not tried: a VM in which
  something else has the addresses next to the window of the port,
  and a device which needs more than the window of the root bus above
  4 GB has, which ends at 64 GB. Where a guest does not find the
  room, what there is to choose from is having the card connected
  when the VM starts, where the firmware sizes the port by the card,
  or a firmware which sets more aside, which is a firmware built from
  its source and not the one upstream ships.
- A graphics card has regions of several kinds at once (I/O ports,
  memory which is not prefetchable beyond the two megabytes, a ROM);
  the device of these parts has one large region and its registers.
- BIOS firmware: not run, and by what was read not a firmware to use
  with a device of the host. Nothing in the code refuses it or tells
  of it; [INSTALL.md](INSTALL.md) says so since 2026-12-04 (under
  V1), and it stays at that, see the decisions.
- Of the four parts, the two with 39 bits are in what the flavor
  `allsim` runs by itself since 2026-12-04 (meta `3ca7b4d`); the
  other two stay parts to ask for. The workflow as it is since has
  started a run (425); no run of that flavor has had the two parts
  yet.
- None of it was seen on real hardware.

### The end of a VM, and a device which goes at that moment (2026-12-04)

Item 7e had one thing left about the end of a VM: the destructor of the
passthrough device went on after five minutes under a watcher thread
which had not ended. Reading for it found a second thing, in the code
of this work and not in that of upstream, and it is the larger one.

**What was found.** PDM powers off and destroys the devices of a VM in
the order they were created in, one after the other on EMT(0)
(`PDMR3PowerOff`, `PDMR3Term`), and it creates them by their class: the
PCI buses and ports first, the interrupt controllers after them, a
device of the host late. The threads PDM gives a device are suspended
when the VM is powered off. The watcher thread of the passthrough
device is not one of those: the host waits for its device in every
state of the VM, so the thread works until the destructor of the
device ends it, which is after the APIC was destroyed. When the host
takes the device back in between, or reports an error of it, the
thread tells the root port that the slot is empty, and the port raised
its interrupt for the guest. The destructor of the APIC of upstream
frees the pages of the APIC and clears the pointers to them, and an
interrupt which is delivered after that goes through such a pointer.
So by the code a device which is unplugged while the VM is being
destroyed could end the VM process at the end of powering off, with
the guest already gone. That is read, not seen: no test with a kernel
can place an unplugging in that moment, which is as long as PDM takes
for the destructors of the devices in between and was not measured.
It was read for the APIC of VirtualBox; what an interrupt at that
moment does with a KVM backend, where it is a request to the kernel,
was looked at briefly by the reader and not followed.

The testcase did not show it: its stand-in for PDM destroyed the
devices in the reverse order, the passthrough device first.

Read with it and in order: a VM is destroyed from the state "off" only
(`VMR3Destroy`), so the power-off notification of a device comes
before its destructor unless the construction of the VM failed; the
other EMTs leave their loops before EMT(0) destroys anything.

**What was changed**, in one commit ("PCI passthrough: the end of a VM
with a device which goes at that moment"):

- The root port has a power-off notification. With the PCI lock it
  takes back the flag which says that there is a guest to tell; who
  reports a change of the slot after that changes what the port knows
  and nothing the guest sees, and no interrupt is raised.
- The passthrough device has one as well. From then on its thread asks
  no guest to let go of the device and gives none time, so the host
  gets its device at once and not after the time a guest would have
  had (15 seconds unless configured), and it asks nothing of an EMT.
  The reader of the first version found why the last matters: a
  request which is made while EMT(0) is destroying the VM is served by
  nobody, and the VMM writes "Requests pending" to the log when it
  finds it and stops there in a strict build. The request is made
  with the lock of the slot now, which the notification takes, so it
  is made before the VM is powered off or not at all.
- The destructor waits for the watcher thread for as long as it takes,
  with a line in the log for each of the first ten times 30 seconds
  and for every tenth after. Nothing of the instance is freed under a
  thread which runs. What that costs: a VM whose device the kernel
  does not let go of stays in the state "stopping" for as long, where
  it was reported as powered off after five minutes before.
- The testcase: its stand-in for PDM powers off and destroys devices
  in the order PDM does and powers off every VM whose construction was
  completed, as the VMM does; it counts interrupts raised while
  devices are being destroyed, and every test checks at its end that
  there was none. Two tests more: the host takes the device from a VM
  which is powered off (unplugged, wanted back, an error), and a VM
  destroyed while a device is held on to for two seconds.

**What the tests show and what they do not.** The first of the two new
tests fails on the code as it was: the slot tells the guest and an
interrupt is sent. The reader worked that out, and run 436 has it,
see "What was seen". The
second passes on the code as it was: the old limit was ten times 30
seconds, and no test holds on to a device for five minutes. It shows
that the destructor waits for more than ten of its rounds, which are
a tenth of a second in the build of the testcase.

**Read by a second pair of eyes.** A reader who did not write the
change read the first version whole and the second for what had
changed, against the sources of the VMM and not against the words of
the commit. The first reading found the change right and the window
closed, and four things besides: the request for an EMT named above;
that the order as the first version told it was wrong, the ports
being destroyed before the interrupt controllers and not after, which
leaves the finding as it is and moves where the window begins; that
the stand-in for PDM did not power off a VM which was never started,
where the VMM does; and that the second new test passes on the code
as it was. The second reading found two small things, which are in
the third version: what was asked of an EMT while a VM was being
constructed gets its turn after the devices were destroyed when the
construction fails, and does nothing then now; and the function which
takes a device out on request went on asking a guest after the VM was
powered off. The third version was not read again: its two changes
are what the reader asked for.

**What was seen.**

| Run | What ran | Result |
|-----|----------|--------|
| 426 | the first version, the testcase with the sanitizers | 70 pass (66 tests and four random ones), no report |
| 427 | the second version: the testcase, and the simulation with the parts `simhost`, `plughost` and `errhost` on the development line | the testcase passes; 247 checks pass, none fails, 3 are left out as before |
| 428 | the third version, which is what the branches have: the testcase with the sanitizers | 70 pass, no report |
| 436 | the testcase of the change with the device and the root port as they were before it (branch `scratch/vmoff-old`), in a run which is to fail | the first new test fails with 9 errors in its three variants; the 69 others pass |

In run 427 the guest is asked and lets go of the device as before, the
host gets its device back, the VM process ends when it is told to with
a device of the host in the VM and while one is being taken out, and
VirtualBox knows that the VM is off after each. None of the checks is
about a device going while a VM is destroyed; the testcase is where
that is.

**The first new test fails on the code as it was** (run 436, branch
`scratch/vmoff-old` @ `02def1ee`: the three files of the device and of
the bus as the commit before the change has them, the testcase, its
stand-in for PDM and the makefile as the change has them). In a VM
which is powered off:

| The host | What the code as it was does | Checks which fail |
|---|---|---|
| has the device unplugged | the port tells of an empty slot and of two changes (slot status `0x108`, was `0x40`), one interrupt more is sent, two requests are made for an EMT | 3 |
| asks for the device | the guest which is not there is asked with the attention button (slot status `0x41`) and an interrupt, and is waited for: the functions are still open after ten seconds | 3 |
| reports an error of the device | as with the device unplugged | 3 |

The other 69 pass on that code, the second new test among them, as
said above. The count of interrupts sent while the devices are being
destroyed stays at zero in every test on that code as well: no test
has a device go in that moment, and the new test has it go after the
VM is powered off, which is before. What it shows is that the port
goes on telling a guest, which is what ends the VM process when the
interrupt controllers are gone.

The change is on all five branches since 2026-12-04, as one commit and
on the two branches with a KVM backend by a merge. The runs of those
branches are in the table of the runs.

**Run 429, and what it leaves open.** The whole simulation on the
branch for 7.2 with the KVM backend (`68ff1d2e`) got a runner with an
AMD EPYC 9V45. Everything before the parts with Windows in the machine
which stands in for a host passes there: eleven parts with 600 checks,
among them every part in which the host takes a device back, reports
an error of it or has it leave and come back, and Windows on the
runner with the empty slot. The four parts which have Windows with a
device told nothing. Windows did not get through its start in the
machine which stands in for a host, eight times out of eight, before
anything about the device, and the counters are those of runs 268 and
332 (item 4d). So Windows with a device of the host has not been seen
on a head with this change. A run of those parts on a runner with an
Intel processor is what is left for that. The build for machines with
real hardware of this head (run 433) is built and not published; it
waits for that run.

**Run 434 is that run** (the same head, an Intel Xeon 6975P-C, 74
minutes; 360 checks pass, none fails, 1 is left out as before). In
each of the four parts Windows starts with the device in the slot,
lets go of it when asked, takes it again and shuts down, and where a
part has them, the device taken by force, the device leaving the host
and the two errors of the host go as they did before the change. The
logs of the VMs have no line about requests left pending and none
about a wait for the watcher thread, in this run and in run 429. The
build of run 433 was published after this run, see "Machines with real
hardware".

**Run 437 is the same on the 7.1 line** (2026-12-05,
`pci-passthrough-hotplug-7.1-kvm` @ `2a7823a8`, an Intel Xeon 6975P-C,
72 minutes; 360 checks pass, none fails, 1 is left out as before).
Windows with a device had last run on that line on 2026-11-21 (runs
265 and 268), so the run is also the first on it for what the parts
with Windows got since: the device unplugged from the host and plugged
in again, the two errors of the host with the device held on to after
each, the part with a device whose second function is an audio
controller (`hdawinhost`), and the part with a drive which has four
gigabytes of memory on a processor with 39 bits of physical address
(`pmrwinhost39`). In each of the four parts Windows starts with the
device in the slot, lets go of it when asked, takes it again and shuts
down, and what the host does to the device in between goes as on the
7.2 line. The logs of the VMs have no line about requests left pending
and none about a wait for the watcher thread. What they tell of the
end of a VM, in the part `winhost`: powering off takes 2 milliseconds,
the VM is being destroyed 3 milliseconds after that, and destroying it
takes 31.

**The host asks for its device in the moment a VM ends, in the
simulation (2026-12-05).** The simulation had no step for this, and
the testcase was where it was. It has a phase now (`offremove`, meta
`29d4db6`). Powering a VM off takes a millisecond and destroying it 30
to 80, so the asking is placed by the log of the VM: a helper
(`sim/offwatch.pl`) waits for the line which tells of a state of the
VM and writes to the file `remove` of the device in sysfs then, which
is how a host asks for a device. Six rounds, each with a VM of its own
whose guest reads from the drive first: the host asks a second and a
half before the command which powers the VM off, so that a guest is
being asked and waited for when the VM goes; when the VM begins to
power off; when it begins to be destroyed; and 5, 12 and 20
milliseconds after that. Each round checks that the host gets its
device, that VirtualBox has the VM as powered off and not as aborted,
that the log of the VM ends with the VM destroyed and has no line
about requests left pending or a wait for the watcher thread, and that
the kernel of the host tells of no process which ended by a fault.
Where in the end of the VM the device was taken out of service is read
from the order of the lines in the log and told with the result.

| Run | What ran | Rounds 1 to 3 | Rounds 4 to 6 |
|-----|----------|---------------|---------------|
| 438 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | the function is taken out of service 1.7, 1.8 and 0.6 ms after the VM began to be destroyed, and the port is told of the empty slot 40, 42 and 38 ms after it began; the host waits 60 ms from the command in the first round and 45 and 39 ms in the others | the destructor of the device closes it before the host is heard; the host waits 132, 140 and 114 ms |
| 440 | `pci-passthrough-hotplug-v1` @ `ad2c2e53` | out of service 1.4 ms after the VM began to be destroyed, in the millisecond of powering off, and 0.4 ms after it began to be destroyed; the port is told 34, 29 and 37 ms after it began; the host waits 50, 34 and 38 ms | as in run 438; 680, 657 and 618 ms |
| 439 | the device and the port as they were before the change (`scratch/vmoff-old` @ `02def1ee`) | no function is taken out of service: the thread presses the attention button, 1.5 s before the VM is off, 0.3 ms after it is off and 0.6 ms after it began to be destroyed, and waits for a guest; the destructor closes the device | as in run 438; 585, 818 and 898 ms |
| 441 | the port as it was, the device as it is (`scratch/vmoff-oldport` @ `c39d3544`, the development line) | as in run 440: the port is told 34, 32 and 34 ms after the VM began to be destroyed | as in run 438 |
| 442 | the same on the 7.2 line with the KVM backend (`scratch/vmoff-oldport-72kvm` @ `beea63d1`) | as in run 438: the port is told 38, 37 and 33 ms after the VM began to be destroyed | as in run 438 |

In every round of every run all checks pass, 39 in each run.

*With the change* (runs 438 and 440): in the first three rounds the
port is told of the empty slot while the VM is being destroyed, 29 to
42 ms into it. The watcher thread takes that long to let go of the
device, and the destructor of the device waits for it. The ports and
the interrupt controllers of the VM are destroyed before that device,
so the port is told after it and they were destroyed, which is the
moment the change is about, and nothing comes of it: the VM is
destroyed in 55 to 81 ms where it takes 27 to 61 without, and its
process ends in order. In the first round the thread is waiting for a
guest when the VM is powered off, and it is the destructor which wakes
it; it lets go of the device then and not after the time a guest would
have had. In the second round of run 438 the thread asked the guest
0.7 ms after the VM began to power off, which the log tells by the
line about the attention button: the port had been powered off by then
and told nobody.

*Without it.* The code as it was passes the phase as well (run 439):
asked by the host, its thread asks the guest at once and waits, so the
port is told early and not again, and the device goes when the
destructor closes it. What the reading of 2026-12-04 found needs the
port told late, and of the code as it was only a device which was
unplugged or had an error did that, which the simulation cannot place
within these milliseconds. So two branches were made which have it by
construction: the device as it is, which tells the port late in every
one of the first three rounds, and the port as it was, without its
power-off notification, which tells a guest whenever it is told (the
first new test of the testcase fails on both, with 6 errors, as it is
to). Runs 441 and 442 are those, one on each KVM backend. The port is
told 32 to 38 ms after the VM began to be destroyed, in six rounds of
six, and the VM process ends in order every time: powered off for
VirtualBox, the log ending with the VM destroyed, no fault in the
kernel log, no assertion.

**What that says.** With a KVM backend, upstream's and the one of the
branches for use, the interrupt of the port in that moment did not end
the VM process in any of six rounds. No line of a log tells of the
interrupt itself; that the port as it was raises it is what the
testcase shows (runs 436, 441 and 442). The reading was for the APIC
of VirtualBox, which is what a VM has whose processor is run by the
kernel driver of VirtualBox; the simulation has no such VM, and for it
the finding stays read and not seen. The builds for machines with real
hardware up to 2026-12-04 had the code as it was, with a KVM backend.
The change stays as it is: a port which is being destroyed has no
business with a guest, whatever the backend makes of it.

**The 7.1 line, and VMs with the sanitizers (2026-12-05, runs 444 to
446).** The first two are the part `plughost`, which has four rounds of the
phase and after them the device unplugged on the host and put back,
and an error of the device, after which it is held on to.

- Run 444 is `pci-passthrough-hotplug-7.1-kvm` @ `2a7823a8`, which had
  not had the phase. All 24 checks of it pass. The function is taken
  out of service 1.5 ms after the VM began to be destroyed, 0.4 ms
  after the VM was off, which is 4.4 ms before it began to be
  destroyed, and 0.7 ms after it began; the port is told 38, 35 and
  39 ms after it began; the host waits 37 ms from the command in the
  first round and 41 and 39 ms in the others. In the fourth round the
  destructor closes the device and the host waits 112 ms. With that
  the phase has run on all three lines.
- Run 445 is `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` with the
  whole tree built with the sanitizers of GCC for addresses and
  undefined behaviour: VBoxSVC, `VBoxManage` and the VM process. The
  same checks pass, and the sanitizers wrote nothing, no file, for the
  programs on the runner and for those in the machine standing in for
  a host. Out of service 2.9 ms after the VM began to be destroyed,
  0.1 ms after it was off and 0.9 ms after it began to be destroyed;
  the port is told 39, 41 and 38 ms after it began. What the watcher
  thread does while a VM is destroyed (2026-12-04) and a device held
  on to after an error (2026-11-27) had been with the sanitizers in
  the testcase only, whose stand-in for PDM is not PDM; the parts
  about the hot-plug of the host and about an error had not run with
  them in a VM (runs 304 to 383 had the parts `simhost`, `mfhost`,
  `barhost`, `vgahost` and those with Windows).
- Run 446 is the same head and build with Windows Server 2025 and the
  device of two functions (the parts `win` and `mfwinhost`), which is
  what comes nearest to a graphics card with its audio function here
  and had not run with the sanitizers: run 323 had Windows with the
  drive alone, on the head of 2026-11-24. All 180 checks pass, none
  is left out, and the sanitizers wrote nothing in any of the three
  places they are looked for. Windows starts with both functions in
  the slot, lets go of the device when asked, takes it again, has it
  taken by force, has it unplugged from the host and plugged in
  again, and takes it again after each of the two errors of the host,
  after which VirtualBox holds on to the device for a moment and lets
  go of it then.
  The run is also the first with a check of its own for the
  sanitizers being there (meta `4532b14`): with the first VM a part
  starts, the library of the address sanitizer has to be among what
  is mapped into the VM process and into VBoxSVC. It is, on the
  runner with the Linux guest, on the runner with Windows and in the
  machine standing in for a host. The runs before it told that by how
  their tree was built only.

**What is left.**

- Powering off waits for the lock of the slot now, with all EMTs
  gathered, where only the destructor did before: for as long as the
  kernel keeps the watcher thread in closing a device. Not measured
  with a real kernel: in the rounds of the phase `offremove` powering
  off took 0.5 to 1.0 ms, and none of them had the thread closing a
  device when the notification came.
- The branches for use have a KVM backend, with which an interrupt is
  a request to the kernel. Whether the window ended a VM process there
  as well was not read to the end. Tried on 2026-12-05, it did not:
  six rounds on the two backends with the port as it was (runs 441
  and 442, see above). For a VM whose processor the kernel driver of
  VirtualBox runs, the finding stays read and not seen. The change is
  the same on every branch.
- Main beyond the two calls which power a VM off and destroy it was
  not read for this.
- The simulation has the host ask for its device in the moment a VM
  is powered off or destroyed since 2026-12-05 (the phase `offremove`,
  see above), and four of its rounds are in the part `plughost`,
  which every run of the flavors `sim` and `allsim` has (run 443 is
  the first, and the part passes with them; run 444 has them on the
  7.1 line and run 445 with the sanitizers). A device
  which is unplugged or has an error in that moment is not in it:
  neither can be placed within these milliseconds.
  [HWTEST.md](HWTEST.md), part H, has a step for a machine with real
  hardware, a cable pulled while the VM goes away.

### A reading of the whole device for security (2026-12-05)

Every change since the middle of November had a reader of its own.
Nobody had read the device as a whole as it is now, 7600 lines, with
what the changes do to each other. Before the hardware test two
readers who wrote none of it read all of it, each with one question,
and neither was given an answer to confirm:

- What comes from the guest or from the device: the config space, the
  capability lists, MSI and MSI-X, the BARs and the ROM, the memory of
  the guest for the device. Both count as hostile here, the guest and
  a device on a cable.
- Threads, locks and lifetimes: the watcher thread, the slot, what is
  asked of an EMT, a device which goes and comes, the end of a VM.

Each finding was checked against the code before anything was changed.

**What they found right.** No array is indexed by something the guest
or the device says without a check, no size from the device gets to
memory unchecked, and no count overflows on the way; both parsers of
capability lists end on every list; the table of MSI-X is where the
device says only if that is inside its BAR, and its pages are never
mapped into the guest. A file descriptor is closed by the destructor
only and gets another device by having it put on its number; mapped
device memory is replaced in place and not unmapped. The lock of the
slot is taken before the PCI lock everywhere. A device which is held
on to after an error is let go of in a bounded time on every path.
Nothing is asked of an EMT once the VM is off, and Main calls the
device without its own lock and waits for its callers before the VM is
powered off.

**What was changed**, six commits, each with its test:

| Commit | What the device does now |
|--------|--------------------------|
| "config space accesses of other sizes than one, two and four bytes" | An access to the config space through the MCFG region gets to a device with the size it has. The passthrough device and the port with the hot-plug capable slot answer one of more than four bytes at once, a read with all bits set, a write with nothing done |
| "a write to the command register which the device does not take" | When the write to the device fails, the guest gets no decoding and no bus mastering it did not have: no BAR is mapped for the guest which the device does not decode as far as the device model knows |
| "the size of the ROM of a device which is there when the VM is built" | The ROM is copied into memory of the VM process. Its size has to be one a configured layout can have: a power of two, a multiple of the page size, 256 MB at most. Another size is refused with a message when the VM is built |
| "a notification of the host about a device which is just being put into the slot" | The watcher thread is woken whenever a function goes out of service; who puts a device into the slot empties the eventfds and counts the device as another one first; the thread takes a notification and notes down which device it is about with the lock of the slot held; and it starts its work when the constructor is done |
| "the MSI-X table of the guest stays for the life of the instance" | The table and the pending bits the guest gets are allocated once for a function and freed by the destructor, a device which is put in starts them over, and the handler of the trapped pages goes by the layout the VM was built from |
| "the destructor lets go of mapped device memory before it closes the device" | Ordinary memory takes the place of mapped device memory before the file of the device is closed, so the host has its device when the VM is destroyed and not when the process ends. The destructor checks the versions first |

Two of them are about defects of this work, and what these were is
said here. The MSI-X table and the pending bits were freed and
allocated anew each time a device was put into the slot. Nobody waits
for an access of the guest to their pages which is on its way when the
device before goes: the guest loses its mappings, which keeps new
accesses away and not one which got to the handler before, and the
handlers of this device run without a lock. Such an access, on another
virtual CPU, could read or write memory which had been freed a moment
ago. It takes two virtual CPUs, a device which is put in again, and a
thread which stays off its processor for a millisecond at the wrong
place. The other one: an error the host reported of a device while it
was being put in, its first function in and the second on its way, was
dropped when the device before had been taken out by the management,
and the device stayed in service.

**The tests, and what they show on the device as it was.** The
testcase has five tests more, 71 and four random ones, and its fixture
checks after every test that no device memory is left mapped when the
VM is gone. Run 449 is the first build, with the sanitizers: all pass,
no report. Run 450 is the same tests with the device as it was, in a
run which is to fail:

| Test | On the device as it was |
|------|-------------------------|
| "Hot-plug slot: a device is put in while the guest is at the MSI-X table": twelve threads play virtual CPUs at the table and the pending bits while the device is taken out and put in, 2000 times | the address sanitizer reports a use of freed memory: the pending bits, read by one of the threads after the device was put in again. By its own checks the test does not fail there; it takes the sanitizer to see it |
| "Hot-plug slot: an error of a device which is just being put into the slot" | fails in each of three rounds: both functions stay in use and the slot tells of a card |
| "Command register, the device doesn't take the write" | fails: the BAR is mapped into the guest |
| "ROM of a size which is not passed through" | fails for both sizes which are to be refused |
| The check of the fixture | fails after every test which ends with a mapped BAR, 111 times |

The test of the sizes of config space accesses was not run on the
device as it was.

**The reading of the change.** A third reader, who had written none of
it and read neither report, went through the six changes and their
tests. All six do what they say, and nothing which worked is broken.
One thing was left in the first version: the watcher thread took the
notification and looked at the number of the device after it, two
statements with nothing between them and whoever puts a device in, so
that in a window of a few instructions what the device before had left
could be taken for a notification about the new one, which would have
gone out for it. The thread does the two with the lock of the slot
held now, which whoever puts a device in holds from before the
eventfds are emptied until the device is in service. The reader also
found that the last check of the test with the twelve threads was left
out without a word once the stand-in for PDM had kept its 256
interrupts, which it had after about 250 rounds; that the port answered a
write of more than four bytes at once and not a read; and that the
fixture left ordinary memory behind for each BAR. All of it is in the
second version (run 451: 75 pass, no report). What came of that
report was not read by a reader again.

**Where it is.** The six commits are the same change on all three
lines. They were on branches of their own until the simulation had run
with them, and the branches of the merge requests are at exactly these
commits since 2026-12-11: `pci-passthrough-hotplug-v1` @ `d3c17b14`,
`-7.2` @ `815b0edb`, `-7.1` @ `8e2219ab`, and merged for the lines
with the KVM backend, `-7.2-kvm` @ `b3b0ae5f` and `-7.1-kvm` @
`1c98a956`. What upstream has since October was merged on top of three
of them the same day, and the two for 7.1 got the two small changes of
it which matter there, see the section after this one. The runs with
the six commits:

| Line | Runs |
|------|------|
| Development line | 451 (the testcase with the sanitizers), 452 (the simulation, ten parts with the Linux guest, every check counting: 527 pass, 5 left out with their reasons as before) |
| 7.2 | 454 (it builds, the testcase passes); with the KVM backend 453 (Windows with a device: 360 pass, 1 left out as before, the numbers of run 434) and 459 (eleven parts with the Linux guest, every check counting: 587 pass, 3 left out as before) |
| 7.1 | 455 (it builds, the testcase passes); with the KVM backend 460 (the drive, the hot-plug of the host with the rounds at the end of a VM, an error of the device, every check counting: 277 pass, 1 left out as before) |

One thing shows in the simulation which the change about the
destructor was to bring: in the round in which the destructor closes
the device before the host is heard, the host has its device 29 to 31
ms after it asked (runs 452, 459 and 460), where it had it after 112
to 140 ms, which was when the process had ended (runs 438 to 444).

**What is left**, noted by the readers and not changed:

- A memory BAR which is smaller than a page is trapped as a page. A
  guest which puts such a BAR at an address which is not a multiple of
  the page size does not get it mapped; nothing else comes of it. A
  graphics card has no such BAR; some controllers on the same cable
  may.
- The device relies on the kernel for refusing a host without
  interrupt remapping and does not look at the setting which makes the
  kernel go on without it (`allow_unsafe_interrupts`).
  [INSTALL.md](INSTALL.md) says that it must not be set, and since
  2026-12-11 the checklist script tells when it is, as it does for the
  mode of VFIO without an IOMMU: each counts as a missing item. The
  simulation sets it for a moment and checks that the script tells
  (run 467). Since 2026-12-22 the device looks itself, on the three
  branches without the KVM backend (`pci-passthrough-hotplug-7.2` @
  `ffc174db`, `-v1` @ `67b9f7f8`, `-7.1` @ `9906df62`; the same patch
  on each). It reads the parameter of `iommufd` each time a function
  is opened, and with the legacy interface of VFIO the one of
  `vfio_iommu_type1` as well when the VM is built, which is the one
  time the kernel goes by that one. It takes no function while a
  parameter is set, cannot be read or has something in it which is
  neither on nor off; one of `iommufd` which is not there counts as
  set, unless the VM uses the legacy interface and `vfio_iommu_type1`
  has its own. The commit was read by four readers who had not written it, one
  after the other, and reworked after each. What came of the fourth
  report was not read again: one condition, texts and two additions to
  the tests. Built and tested on each line on 2026-12-22 (runs 492,
  494 and 495): the testcase has 75 tests and four random ones with
  it, and all pass. The branch for 7.2 with the KVM backend has it
  since the simulation ran with it (run 496, `53af654e`: 249 stages,
  none failed, none left out). That run had the stage for the refusal
  for the first time: with the parameter of iommufd on for one
  `plugpci`, the device is refused, `VBoxManage` names the parameter,
  the log of the VM names the file, and the slot stays empty. The
  branch for 7.1 with the KVM backend gets the check after its
  simulation. The parameter of `vfio_iommu_type1` and the legacy
  interface as a whole met a real kernel in run 497, on the
  development line (`67b9f7f8`): the simulation has a phase for them
  since 2026-12-22 (`legacy`), and the 13 stages of its first run
  pass. A VM which cannot open the node of iommufd has the container
  and the group open and not that node, the guest reads from the
  drive, `unplugpci` and `plugpci` go through with the group staying
  with the VM while the slot is empty, and with the parameter of
  `vfio_iommu_type1` on the VM does not start and names the file. The
  stage for the refusal at `plugpci` passes on that line too. That is
  one run on one kernel (7.0, with `CONFIG_VFIO_CONTAINER=y`); a
  kernel whose `/dev/vfio/vfio` is served by iommufd has not been
  tried. What the check leaves open, as its texts say: a
  parameter which goes on and off again between the two looks, and a
  process of the VM which is shown only a part of `/sys/module`. See
  the rows of 2026-12-21 and 2026-12-22 in Decisions.
- **Seen once and not understood (run 497, 2026-12-22):** a guest
  which uses no MSI did not come up with the device in the hot-plug
  capable slot (phase `intxslot`, development line `67b9f7f8` with the
  KVM backend of upstream, AMD EPYC 7763). The phase had passed in the
  22 runs before it whose logs are at hand, on every line, the last
  time an hour earlier on the 7.2 line with the other KVM backend (run
  496); and in the same run the phase right before it passed (`intx`:
  the same guest and the device at the same address, the port without
  the slot). What the logs have: the guest tells its kernel version
  and its list of PCI devices, with the NVMe driver bound to the
  drive, and then nothing for ten minutes; the VM process uses a whole
  processor all that time, about a tenth of it in the kernel of the
  simulated host and the rest in the guest or in its own code (the
  numbers do not tell which of the two); the
  timers of the VM are 8 seconds behind at the end (20 to 300 ms in
  the other phases of the part); the registers of the guest at
  power-off are in the kernel, in an interrupt handler which sets the
  timer of the APIC, and the task which was interrupted is a program
  of the guest (its FS base is loaded; at the end of the phase before,
  which passed, the processor is in the idle task, with none and with
  interrupts on); the log of the VM and the kernel of the simulated
  host say nothing about it. What they do not tell is what kept the
  guest busy. The counters of the VM at power-off, held against the 13
  earlier runs of the phase whose logs of the VM are kept, say what it
  was not. It was not a flood of interrupts of the drive (the device
  passes an INTx interrupt on as a pulse and asks the device again, up
  to 500 times a second for a device nobody deals with): every pulse
  makes the thread of the processor leave KVM by a signal, and it left
  that way 24,912 times in 685 seconds, 36 times a second with
  everything else which wakes it. The guest took 19 interrupts of the
  drive and acknowledged each: the exits which no counter of the VM
  has are those acknowledgements, 39 to 41 in a whole phase in 12 of
  the 13 earlier runs (70 in one), which is what the guest tells for
  the line of the drive at the end of the phase. So the drive answered
  while its driver set it up; whether a twentieth interrupt was due is
  not known. And the guest touched no emulated device in the ten
  minutes: the exits for I/O ports and for device memory are those of
  one start (76,191 and 59,475, against 73,848 to 83,437 and 59,124 to
  60,793 in the earlier runs). What is left is a guest which computes
  where nothing comes out to VirtualBox: a program of the guest, or
  its kernel for one, in memory (the script of the guest starts two
  programs in a pipe at that point, which count the lines of the
  kernel log), the timer of its APIC (which the kernel of the
  simulated host serves under this backend), or the registers of the
  drive, which are mapped into it; or a thread of the VM process which
  computes on its own. A reader who had not written the code went
  through the INTx path of the device, the bridge, the I/O APIC and
  the KVM backend of upstream with these symptoms and found no cause.
  Two things in the
  KVM backend of upstream were read on the way, neither shown to
  matter here and neither tried in a run. KVM is told the routes of
  the I/O APIC only when the guest writes an entry as level triggered,
  so routes of an earlier use stay, and acknowledgements come out to
  VirtualBox for vectors which need none (the phase `intx`, which
  resets the VM, has 2,400 to 7,100 exits without a counter in the
  four runs on this line and about 90 on the other lines, which would
  fit). And the backend goes into the guest without a look at the
  requests which are queued, and a signal which arrives between its
  look at the timers and the entry is spent, so a request, which an
  INTx pulse is, can wait until the processor comes out for something
  else. The guest has the line of the drive to itself in this
  phase as in `intx`: a guest without MSI does not run the slot, and
  the earlier runs show the NVMe driver alone on the line. What stands
  out among the runs: of the 22 before, three were on the development
  line, and all three on Intel processors. This was the first run of
  the phase with the KVM backend of upstream on an AMD processor, and
  one run tells nothing about how often it happens there. The
  simulation was given more to note for a guest which does
  not come up, see the row of 2026-12-22 in Decisions. No run was
  spent on trying it again; the phase is part of every run with the
  part simhost.
- Between a function going out of service and an EMT taking the
  mappings from the guest, the guest writes to ordinary memory which
  took the place of the BARs. That is dropped when the EMT gets to it,
  which is a matter of one hand-over of the two locks as a rule.
- An EMT which passes an INTx interrupt on holds the lock of the slot
  while it waits for the PCI lock, and the watcher thread waits that
  long; the time a guest gets for letting go of a device starts when
  the attention button was pressed, which needs the PCI lock once.
  Both waits end with whoever holds the lock.
- If the interrupt thread does not answer in its five seconds while
  the interrupts are being switched off, the device and the thread
  disagree about the mode until the guest picks another one.
- The interrupt thread takes an eventfd which reports an error for
  one which has an interrupt: it reads, finds nothing and waits again,
  which returns at once. An eventfd which stays in error would keep
  the thread at a whole processor with no line in the log. None is
  known to get there while the thread looks at it (found by reading on
  2026-12-22; it goes in with the next change to the device).

### What upstream has since October, merged (2026-12-11)

The heads of upstream moved for the first time since this work began to
follow them: `main` from `b6bea721` to `86d19210`, four commits, and
`VBox-7.2` from `edfe7955` to `3ae61806`, six commits. `VBox-7.1` is
where upstream left it.

| Line | What came |
|------|-----------|
| `main` | zlib 1.4 in the place of zlib 1.3.2 (the library copied, the build switched to it), and a testcase for it |
| `VBox-7.2` | the same; an old copy of libpng removed; a multiplication and division of 64 bits in IPRT (`ASMMultU64ByU32DivByU64`) and, using it, the reference time of the Hyper-V interface for guests, both taken by upstream from pull requests of its public repository |

None of it touches a file of this work, and the merges have no
conflict. The zlib and the libpng of the tree are not what a build on a
Linux host uses, which takes both from the distribution, so a build
here changes by the two small things on the 7.2 line only. And of
those, a build with the KVM backend has nothing in what a VM runs:
the VMM such a VM runs in is built without the file with the change
to the reference time, as the backend has a file of its own for the
Hyper-V interface and lets the kernel keep that clock. The file is
still compiled into the ring-0 module, which a VM with the backend
does not load, as it runs without the support driver. The function of
IPRT is used by that change alone, besides its testcase.

What was done, in this order: the fork's copies of the two branches
were moved to upstream's heads; each was built as it is, for the builds
on top of it (runs 461 and 462); the heads of the merge requests with
the merge were built and run on branches of their own (runs 463 to
466); and the branches were moved then.

| Branch | Head | Runs with it |
|--------|------|--------------|
| `pci-passthrough-hotplug-v1` | `26cb501a` | 465: it builds, the testcase passes with its 75 |
| `pci-passthrough-hotplug-7.2` | `15ead291` | 466: the same |
| `pci-passthrough-hotplug-7.2-kvm` | `73fdaf95` | 464: the simulation with the Linux guest, every check counting, 276 pass and 1 is left out as before; 463: Windows with a device, 360 pass and 1 is left out as before |

The simulation was not run again on the development line for this:
what the merge brings there is a library a Linux build does not use.

Upstream gave its 7.1 branch none of this. Of what the 7.2 branch got,
the two small fixes are what the rule for that line asks to be tried
(see "The 7.1 line and what the 7.2 line received after it"), and they
were taken over the same day: two commits on
`pci-passthrough-hotplug-7.1` (`d7990d14`), merged into the branch with
the KVM backend (`47236edc`), and the same two on `backports-7.1`
(`e29d3e2f`), which has nine commits with them.

- What did not apply as it is: three lists in the makefile of IPRT,
  for the ring-0 driver on 32-bit ARM and on SPARC, which on 7.1 do not
  have the older function with the 32-bit divisor and are left without
  the new one too; and the lines with the revision of three files,
  which stay as they are on 7.1.
- The rest was compared with upstream's two commits line by line and
  is the same. No reader went over it besides: it is upstream's code as
  it is.
- Runs 470 and 471 (`tests`, on branches of their own first): both
  lines build, the testcase of the device passes with its 75, no
  warning of the compiler for the files which changed.
- The testcase of IPRT for inline assembly, `tstRTInlineAsm`, has the
  checks for the new function, and the workflow builds and runs it
  since these runs. Its part "Math", where those checks are, passes in
  both. The testcase as a whole reports one error in both, in its part
  about CPUID, which does not agree with what the virtual processor of
  a runner tells: on one runner about the APIC id in a leaf of AMD
  which that Intel processor answers, on the other about the second
  topology leaf read twice. That part is upstream's as it is and has
  nothing of the change; the workflow counts the part "Math" and tells
  of the rest since run 472, which was on the development line and
  passes there too.
- What no run goes through: the reference time itself. With the KVM
  backend the VMM is made without that file, as on 7.2, and the branch
  without the backend, where it is in the VMM, runs no VM in the
  workflow.

### What upstream has since 2026-12-12, not merged (2026-12-13)

The heads of upstream moved again on 2026-12-12: `main` from `86d19210`
to `c57fed7e`, six commits, and `VBox-7.2` from `3ae61806` to
`aae027c4`, five commits. `VBox-7.1` is where upstream left it.

| Line | What came |
|------|-----------|
| `main` | OpenSSL 3.5.10 in the place of OpenSSL 3.5.8 (the library copied and upgraded, the build switched to it, the old copy deleted), a testcase of IPRT for two uses of it (`tstRTCrCipher`), and the old copy of zlib deleted |
| `VBox-7.2` | the same |

Outside the directories of the two libraries the commits change three
makefiles (`Config.kmk`, `src/libs/Makefile.kmk` and the one of the
testcases of IPRT) and add the testcase. None of it touches a file of
this work. The branches for 7.2 have changes of their own in
`Config.kmk`, and the one with the KVM backend in the makefile of the
testcases; the three merges, into `pci-passthrough-hotplug-v1`, `-7.2`
and `-7.2-kvm`, were computed with `git merge-tree` and have no
conflict.

The OpenSSL of the tree is not what a build on a Linux host uses:
`configure` takes the one of the distribution unless it is told
`--build-libssl`, and the workflow does not tell it that. So a build
here changes by the new testcase only, and what a newer OpenSSL is
worth to a host comes with the packages of its distribution.

Nothing of it was merged then. A merge of upstream is a step of its own
with its own runs (decision of 2026-12-11), and GitHub started no runs
from 2026-12-12 to 2026-12-14, see the note under "CI runs". It is
merged together with release 7.2.24, on all branches but the one for
7.1 with the KVM backend since 2026-12-21, see the next section. The
lines for 7.1 take nothing of it: upstream gave its 7.1 branch none of
it, and it is a library a Linux build does not use.

### Release 7.2.24 of upstream (2026-12-18)

Upstream released 7.2.24 on 2026-12-15. `main` went from `c57fed7e` to
`9bdaee97`, fifteen commits, and `VBox-7.2` from `aae027c4` to
`a6196b10`, sixteen commits. `VBox-7.1` is where upstream left it.

Both branches got the same fourteen changes on 2026-12-14. The changelog
of the release says "Security-related fixes" and no more, and the
commits say what their subjects say. The rest is the number of the
version on the 7.2 branch (two commits) and a line in the template for
reports on `main`.

| Revision on `main` | Commit on `VBox-7.2` | Subject of upstream | On the 7.1 lines |
|--------------------|----------------------|---------------------|------------------|
| r175274 | `3ffeb5f4` | Storage/VHDX: BAT entry calculation fixes | taken over |
| r175275 | `ed0958a7` | Dev/VGA: Check framebuffer bounds | taken over |
| r175276 | `2a991ae7` | Dev/SVGA3d: Screen update pixel check fix | taken over |
| r175277 | `9dec1ea1` | RDP: VRDE color depth fixes | 7.1 has no such sources |
| r175278 | `3ad13b3a` | OVA/Import: Appliance import NVME path checks | taken over |
| r175279 | `0483e7d0` | Dev/IOMMU: Queue shrink handling | taken over |
| r175280 | `3cd0797a` | SSM/HM: TPR patch load checks | taken over; the file is `VMMR3/HM.cpp` there |
| r175281 | `f4d47591` | RDP: String read conversion checks | 7.1 has no such sources |
| r175282 | `b1da8477` | Network/NAT: Disable TFTP on empty prefix | adapted |
| r175283 | `44f7a972` | SSM/VMSVGA: Size/offset checks for loading | adapted |
| r175284 | `5036c32f` | SSM/UART: FIFO load checks | taken over |
| r175285 | `70cfa558` | RDP: TLS handshake timeout | 7.1 has no such sources |
| r175286 | `a0d0abab` | Storage/VHDX: block and sector size checks | taken over |
| r175287 | `6dbf3b1d` | Dev/LsiLogic: SPI config pages check | taken over |

**For the development line and the 7.2 lines.** None of the fourteen
changes a file of this work. The one file both sides have changed is
the changelog of the manual on the 7.2 lines: upstream put the section
of the release below the one for the version to come, which is where
the entries of this work are, and they stay there. The merges were
computed without a work tree (`git merge-tree --write-tree`, git 2.56):
`main` into `pci-passthrough-hotplug-v1` and into the branch of request
402, `VBox-7.2` into `pci-passthrough-hotplug-7.2` and `-7.2-kvm`, and
each of the two into the heads which have the change to the port on top
(`scratch/slot-press-v1`, `-72`, `-72kvm`). None has a conflict.

The merge is made on branches of their own on 2026-12-18, not on the
branches of the merge requests: `scratch/up7224-72` is `VBox-7.2`
merged into the 7.2 line which has the change to the port, and
`scratch/up7224-72kvm` is that merged into the line with the KVM
backend, with the tree a direct merge gives. The simulation passes on
the second (run 484 of 2026-12-18, the ten parts with the Linux guest,
133 minutes): the build tells of itself as 7.2.25, the testcase of the
device passes with its 76 tests, the testcases of the tree which count
pass, and of the 584 checks of the simulation 581 pass, none fails and
3 are left out, each where the emulated port has lost the width of its
link (the decision of 2026-11-24). Every check which run 481 made on
the head without the merge is among them with the same result. So
nothing of what the simulation looks at changed with the release, on
this line. On 2026-12-21, after the run with Windows for the change to
the port had passed (run 488, on the tree which the first of the two
merges gives), `pci-passthrough-hotplug-7.2-kvm` was moved to
`44d31378` and the fork's copy of `VBox-7.2` to upstream's head. The
parts with Windows have not run on the head with the release merged.
The same day the other merged heads were built, each with the testcase
of the device and the testcases of the tree: the 7.2 line (run 490,
`scratch/up7224-72` @ `3ac1f36b`, built from nothing, as the fork's
copy of `VBox-7.2` had moved), the development line (run 491,
`scratch/up7224-v1` @ `dab7c2a3`) and the 7.1 line (run 489, see
below). All three pass, the testcase of the device with its 76 tests,
without a warning for the files of this work. After that
`pci-passthrough-hotplug-7.2` was moved to `3ac1f36b`,
`pci-passthrough-hotplug-v1` to `dab7c2a3` and the fork's copy of
`main` to upstream's head (`9bdaee97`). The simulation has not run on
the development line with the release merged or with the change to the
port: its last run there is run 452. One with some of its parts comes
next. Upstream's two heads are
not built by themselves this time either, see the decision of
2026-12-18: the changes are small, in files this work does not touch,
and a build which fails names the file; if one of the merged heads
fails in a way which does not, upstream's head is built then.

The same merges exist without the change to the port as well since
2026-12-18, as local branches: upstream's branch merged into the head
of each merge request as it is (`scratch/rel7224-72` `74fd5a98`,
`scratch/rel7224-72kvm` `f47e8c94`, `scratch/rel7224-v1` `e7ffebcb`).
None has a conflict. With the change to the port merged on top, each
of them gives the very tree of the merge which was made the other way
round (`3ac1f36b`, `44d31378`, `dab7c2a3`), so the two orders end at
the same sources, and run 484 is a run of what both end at for the
7.2 line with the KVM backend. These branches were for the case which
the decision of 2026-12-18 names, that the run with Windows does not
come about. It did on 2026-12-21, so they are not needed; they are
not pushed and not built.

**For the 7.1 lines.** Upstream gave its 7.1 branch none of it. As with
what the 7.2 line received before (see "The 7.1 line and what the 7.2
line received after it"), the changes which have code on 7.1 are taken
over: eleven of the fourteen, as one commit on top of `backports-7.1`
which lists them by revision. Nine are the changed lines of upstream as
they are. The three for the RDP server have nothing to change, the
tree of 7.1 has no sources of that server. Two are adapted:

- NAT: the driver which 7.1 builds is another source file than the one
  upstream changed (`DrvNATlibslirp.cpp`). It gets the same change, one
  line.
- VMSVGA: 7.1 keeps the content of a screen in another form than 7.2
  does. The checks of the screens are upstream's as they are; the check
  of the saved content of a screen is written for the form 7.1 has, and
  the place which reports a load which failed is where 7.1 has the
  call.

A second reader read the commit against the originals and against the
code around each change on both lines. The nine which are taken as
they are, the change for NAT and leaving out the three for the RDP
server it found right, and nothing which would not compile. In the
part for VMSVGA it found what is written for 7.1 not complete; a
second commit completes it, and the reader read that one as well and
found nothing more in it.

The two commits are on the branch `scratch/bp71-7224` (`6819a383`),
pushed to the fork on 2026-12-18. No run was started on 2026-12-19 and
2026-12-20. On 2026-12-21 the branch is built and the testcases of the
tree pass with it (run 486). Ten of the eleven files are compiled,
without a warning. The eleventh, `DevVGA-SVGA3d.cpp`, is not part of
the build: the workflow configures a build without a user interface,
and such a build has no 3D part of the graphics device. What changed
in that file was read, by the one who wrote it and by the second
reader, and no run had compiled it when the branch was moved. The
workflow compiles the file alone since, where the build is without the
3D part, as a thing which is tried (meta `3c2ce01`). Run 489 of
2026-12-21 is the first with it on the 7.1 line, on a tree which has
the file as `backports-7.1` has it: it compiles, without a warning
which names it. `backports-7.1` (merge request #3) is at `6819a383`
since 2026-12-21, and its description tells of the two commits and of
what was checked.
On 2026-12-18 the two commits were also picked onto the head of
`pci-passthrough-hotplug-7.1`, computed without a work tree: the
branch `scratch/up7224-71` (`1a3a1793`), each commit with the changed
lines of its original, and `scratch/up7224-71kvm` (`3fcc68d4`) is that
branch merged into the line with the KVM backend. Neither has a
conflict, and the change to the port (`scratch/slot-press-71` and
`-71kvm`) merges onto each without one: the two sets of changes have
no file in common. With the six commits of the change to the port
picked on top, the two are `scratch/up7224p-71` (`01d2f4e2`) and, that
merged into the line with the KVM backend, `scratch/up7224p-71kvm`
(`fc1d485a`); their trees are the ones which merging
`scratch/slot-press-71` and `-71kvm` gives. The two with the change to
the port are pushed since 2026-12-21, the two without it are local and
not built. The first of the two which are pushed was built the same
day (run 489): the testcase of the device passes with its 76 tests,
the testcases of the tree pass as in run 486, there is no warning for
the files of this work, and `pci-passthrough-hotplug-7.1` is at that
head (`01d2f4e2`) since. The branch with the KVM backend is moved
after a run of the simulation on `scratch/up7224p-71kvm`, which comes
next.
What this does not make of 7.1 is
said in the section about the 7.1 line: it is not the line which has
what 7.2.24 has.

**Where upstream stands.** News articles of 2026-12-14 and after, and
a discussion in upstream's tracker since 2026-12-15 (issue 1053), say
that most of upstream's developers have left Oracle and that the
project gets maintenance only. Oracle has said nothing about it. On
2026-12-17 several of the former developers wrote in that discussion,
as their own word and not Oracle's, that they are looking for a way to
continue VirtualBox under a new name and that this will take time.
For this work nothing changes by it for now: its branches are in this
fork, the releases of the 7.2 line still come and are merged here, and
the 7.1 lines get what the 7.2 line gets from here since 2026-11-20.
What it may change later is where the work is offered. Issue 999 is in
Oracle's tracker, and it is no merge request because the agreement
Oracle asks of contributors cannot be signed under a pseudonym (see
"The issue with upstream"); a continuation with other terms for
contributions would be a place for one. That is looked at when there
is such a place.

### What upstream has since 7.2.24, merged (2026-12-24)

Upstream's commits of 2026-12-23 and 2026-12-24 are one thing: the TPM
library libtpms in version 0.10.3 in the place of 0.10.2. Five commits
on `main` (up to `ef93649c`), four on `VBox-7.2` (up to `2a9a6e32`):
the directory of the library under a new name, `Config.kmk` and
`src/libs/Makefile.kmk` for it, and for Windows hosts the list of
OpenSSL functions the runtime exports (`VBoxRT-openssl-3.0.def`).
`VBox-7.1` has no new commit (`e307f442`).

What 0.10.3 is, from the release notes and the advisories of the
library's project (public since 2026-12-02): besides some two dozen
other entries it has eight which carry an advisory. In the emulation of
TPM 2.0: state of SMAC objects missing when the state is saved
(GHSA-m5jc-r52r-v223), reads outside a buffer when a state is unpacked
(GHSA-3j28-cv9j-8gmr), a check of the size which is left in a buffer
(CVE-2026-85769), the decoding of OAEP made nearer to constant time
(CVE-2026-6727), an object cleared when it is flushed (CVE-2026-6726).
In the emulation of TPM 1.2: an offset which overflowed in the NVRAM
commands (GHSA-mj5h-vxqm-vjf9, rated high by the project), the number
of entries of a list in `CMK_CreateBlob` (GHSA-q844-94j6-gj2p), and CBC
input which is not a multiple of the block size (GHSA-627q-vjcr-3fjj).

**Merged the same day** into `pci-passthrough-hotplug-7.2`
(`b103cd19`), from there into `pci-passthrough-hotplug-7.2-kvm`
(`a420c6e0`), and `main` into `pci-passthrough-hotplug-v1`
(`12c46d48`). All three merges are clean, and each is the change of
upstream and nothing else (1604 files, 1231 lines added, 261 removed);
no file of this work is touched by it. The merges were made without a
checkout (`git merge-tree`), and the copies of `main` and `VBox-7.2` in
the fork are brought up by GitHub itself (`.ci-tools/fork-sync.sh`).
The first build of a merged tree is run 498, the simulation run of the
7.2 line with the KVM backend of that evening (see "CI runs"): the tree
builds, the device testcases and the testcases of the tree pass, and
the simulation on the runner passes.

**That run did not compile the new library, and no run before it
compiled the old one.** A sentence here said it had; the log of the run
says otherwise, read on 2026-12-24 in the evening. The `configure` of a
maintenance branch takes the TPM library of the distribution when it
finds one and builds the one of the tree only with `--build-libtpms`;
the workflow installs `libtpms-dev`, so `configure` says `Checking for
libtpms: found` and writes `SDK_VBoxLibTpms_LIBS := tpms`, and the
makefile of `src/libs` leaves the directory of the tree out then
(`src/libs/Makefile.kmk`, the test of `SDK_VBoxLibTpms_INCS`). The
library of Ubuntu 24.04 on the runner was 0.9.3-0ubuntu4.24.04.1.
That package is of July 2025 (Ubuntu's notice USN-7617-1, for one
advisory of that year,
<https://ubuntu.com/security/notices/USN-7617-1>), and it is what the
archive of Ubuntu 24.04 gave the runner on 2026-12-24: it is older than
the advisories of December 2026, so their changes are not in it. The same goes for the other libraries which `configure`
finds, in run 498: libxml2 2.9.14, zlib 1.3, liblzf, OpenSSL 3.0.13,
curl 8.5.0, libvpx 1.14.0, libogg, libvorbis, libjpeg, liblzma and
libpng 1.6.43 are the ones of Ubuntu, not the ones of `src/libs`. So
every build and every package of the 7.1 and 7.2 lines so far has had
the TPM of Ubuntu in it (the workflow has installed the package since
its first day, and the 169 logs kept of such builds all have that line
of `configure`), and a merge of a library of the tree has changed
nothing in them. (The development line is different: its
`configure.py` takes the libraries of the tree unless told otherwise.)

What follows from it, decided the same evening: the workflow asks for
the TPM library of the tree on the maintenance branches from now on
(`--build-libtpms`; `VBOX_SYSTEM_LIBTPMS=1` among the arguments for kmk
asks for the one of the distribution), because that library is what a
guest with a TPM talks to, a Windows 11 guest has one, and the changes
for the advisories are in the tree. The other libraries stay those of
the distribution, which get their repairs from there. A run tells
which TPM library its build has. No VM of the simulation had a TPM so
far; a phase which uses it (`tpm`: a VM with TPM 1.2 and one with 2.0,
each started, its state saved and loaded, and started again) is written
and goes into the next simulation runs.

**The 7.1 lines.** Upstream's 7.1 branch has libtpms 0.9.7 and got
nothing. The library's project has released 0.9.8 together with
0.10.3, and its change list names the same eight advisories. By the
rule of 2026-11-20 (the 7.1 lines of this fork get what the 7.2 line
gets) the change from 0.9.7 to 0.9.8 is brought to
`pci-passthrough-hotplug-7.1` and its KVM line as a commit of this
fork: the difference of the two releases of the library applied to the
directory of the tree, which has upstream's own changes in it. Decided
here, provisional.

Done the same evening as one commit on `scratch/tpm098-71` (`4509e72e`,
on `pci-passthrough-hotplug-7.1`, pushed, not built yet). The
difference between the tags v0.9.7 and v0.9.8 of the library (fetched
from its project, 34 files) applies to the directory of the tree
without a conflict. Checked file by file against the two releases: 31
of the 34 files were the files of 0.9.7 and are the files of 0.9.8
afterwards, byte for byte; the other three (`tpm12/tpm_crypto.c`,
`tpm2/NVMarshal.c`, `tpm_library.c`) have changes of VirtualBox, which
are the same lines before and after, and no change of 0.9.8 falls into
a part which VirtualBox has replaced by code of its own (`#ifndef VBOX
... #else`). The directory is `src/libs/libtpms-0.9.8` now, with the
three places which name it. One function of OpenSSL is new to the
library (`CRYPTO_memcmp`), and the list of what the runtime exports on
a Windows host has it now, as upstream did for 0.10.3; that part
cannot be built here. For the run there is `scratch/tpm098-71kvm`
(`9be05bc2`, pushed): that commit merged into the 7.1 line with the KVM
backend as it waits to be moved (`scratch/up7224p-71kvm`), without a
conflict and with the same difference as the commit. Next: a
simulation run of it with the phase `tpm`, which is the run that line
has been waiting for as well; then `pci-passthrough-hotplug-7.1` and
its KVM line are moved.

### The host going to sleep with a device in a VM (2026-12-11)

The plan and the hardware test name a sleep of the host (PLAN.md, the
tier T5; HWTEST.md, part L), the latter with one sentence until today,
about a device behind Thunderbolt, which goes away and comes back. What
happens with a device which stays, as a card in a slot of the machine
does, was written down nowhere, and nothing about a sleep was tried.
This is what was read about it, and what the simulation can show.

**What was read.**

- `VBoxSVC` listens on the system bus for the login manager telling
  that the host is going to sleep (`PrepareForSleep` of
  systemd-logind). It pauses every VM which runs then, and lets those
  VMs run again when the host is told to be awake. It holds nothing
  which makes the host wait for that. A VM paused this way is not
  resumed by hand: `controlvm resume` is refused for it with a message
  about the power management of the host. This is code of upstream
  (`HostPowerLinux.cpp`, `HostPower.cpp`, `ConsoleImpl.cpp`) which this
  work does not change.
- The device of this work has no part in a pause of the VM: it has no
  callback for one and is not told the reason.
- The kernel, read in 6.8 and in 7.0: `vfio-pci` has nothing of its own
  for a sleep of the system (its `vfio_pci_core_pm_ops` are for a
  device which is put to sleep while the system runs). The PCI core
  saves the configuration registers of the device and puts it into a
  low power state (`pci_pm_suspend_noirq`), and when the host wakes up
  it powers the device up and writes the registers back
  (`pci_pm_default_resume_early`). The program which has the device
  open is not told.
- The IOMMU is set up again before that. The drivers for the IOMMUs of
  Intel and of AMD do it among the first things of a resume
  (`syscore_resume`), and the devices get their registers back after
  it (`dpm_resume_noirq`). So a sleep is no moment in which the kernel
  lets a device reach memory it was not given.
- VirtualBox has no sleep for a guest (ACPI S3), by which a guest could
  be made to put its device to sleep first.

So a guest which runs again after a sleep of the host has a device
whose configuration registers are as it left them and which has lost
everything else its driver had set up, and nobody has told it. A
device behind Thunderbolt may go away and come back instead, which is
the unplugging and plugging in which the device of this work knows.

**What the simulation shows of it.** The machine which stands in for a
host cannot sleep: its files come over 9p, whose driver has nothing
for coming back from a sleep. What a sleep does to the device itself
is to be had without one: the host resets the device by its own word
(the file `reset` in sysfs), its kernel saves the configuration
registers before and writes them back after as around a sleep, and
nobody is told. The phase `hostreset` does that, the last one of the
part `errhost` since 2026-12-11, in three rounds with the drive in the
slot. Run 473, on the branch for 7.2 with the KVM backend and an AMD
processor: all 25 checks of the phase pass (122 in the run, with the
part on the runner and the rest of `errhost`; none failed, none left
out).

- The device reset under the guest. The host resets it (`flr` is what
  its kernel has for it), the BAR registers are as before on the host,
  the VM runs on, and its log has no line about a reset or a register
  write which failed. The guest is in the middle of a read. Its NVMe
  driver waits 30 seconds for the answer, asks for the command to be
  taken back, waits 31 more, and sets the controller up again
  (`timeout, aborting` and `timeout, reset controller` in its kernel
  log, 0.3 seconds until the controller has its queues). The kernel
  tells of one read error, which is of reading ahead; the read which
  was under way comes back with what is on the drive, and so does
  every read after it. VirtualBox has no part in this beyond passing
  on what the guest does with its device.
- The device out before and in after: `unplugpci` with the guest
  asked, the device reset while it is out, `plugpci`. The guest takes
  the device and reads from the drive.
- The same with the VM paused, as a VM is while its host sleeps:
  `controlvm pause`, `unplugpci --force`, the reset, `plugpci`,
  `controlvm resume`. Both commands are taken with the VM paused, and
  the guest finds when it runs again that its device is gone and that
  one was plugged in (`Link Down`, `Card not present`, `Card
  present`), and reads from the drive. Taking a device out and
  putting one in with the VM paused had been tried nowhere before.
  The guest also finds the attention button pressed, as `--force`
  asks first and takes when the time is up; the hot-plug driver of
  Linux drops that when it sees the device gone.

**What VirtualBox does around a sleep, in the simulation.** That
`VBoxSVC` pauses the VMs for a sleep was read only, as the machine
standing in for a host has no system bus and no login manager. Since
the evening of 2026-12-11 a phase `hostsleep` comes after `hostreset`:
it starts a system bus of its own, has a new `VBoxSVC` find it, and
says on it what the login manager says before a sleep and after it
(the signal `PrepareForSleep`, with true and with false). Run 474, on
the same branch with an Intel processor: all 23 checks of the phase
pass (145 in the run, none failed, none left out).

- The device stays in. Told that the host is going to sleep, `VBoxSVC`
  pauses the VM by itself (`Pausing VM execution, reason 'HostSuspend'`
  in the log of the VM, `Host suspending: Paused 1 VMs` in its own),
  and `controlvm resume` is refused meanwhile with `VM is paused due to
  host power management`. The host resets the device under the paused
  VM. Told that the host is awake, `VBoxSVC` lets the VM run again, and
  the guest gets over the reset as in the phase `hostreset`: its NVMe
  driver sets the controller up again after its two waits, and the
  read which was under way and the reads after it come back right.
- The device out and in by a script of the host. With the VM paused by
  `VBoxSVC`, `unplugpci --force` takes the device away from the guest,
  the device is reset, and `plugpci` puts it in, before `VBoxSVC` is
  told that the host is awake. The guest finds its device gone and one
  plugged in when it runs again, and reads from the drive. This is the
  order in which a script has its turn which systemd runs around a
  sleep (one in `/usr/lib/systemd/system-sleep/`). Read in systemd 255:
  the login manager tells of the sleep first, and tells of the waking
  up when the job of the sleep has ended (`logind-dbus.c`), which is
  after the program which runs those scripts before the sleep and
  after it (`suspend.target` comes after `systemd-suspend.service`).

The sleep in this is two words on a bus, less than half a second apart
in the first round and two seconds in the second. The host is awake
all the time.

What this does not show: a sleep. The processes of the host standing
still, its clock jumping ahead, the IOMMU and the interrupts of the
host coming back, a device which loses its power for real and what a
firmware does to it before the kernel runs again, a device behind
Thunderbolt, and any guest driver but the one for NVMe of Linux are
for a machine with real hardware (HWTEST.md, part L).

**With Windows as the guest (run 476, 2026-12-14).** What this work is
for is a Windows guest, and both rounds above have a Linux one. The
simulation has them with Windows as well, in a part which is asked for
by name (`sleepwinhost`, the phase `win-sleep` of `sim/win-phases.sh`).
The script in the guest takes a word for reading from its drive once
more and tells when Windows last took the controller, by which a
controller the driver set up again is told from one Windows took anew.
Where a reading goes wrong it is asked a second time, and after each
round the part prints the slot and the device as the device model has
them, read from the outside. Run 476, on the branch for 7.2 with the
KVM backend and an Intel processor: 122 checks pass and 5 fail, one in
the first round and four in the second; none is left out.

- The device stays in, and the host resets it under the VM which
  `VBoxSVC` paused for the sleep. Windows runs on. The first read after
  it fails: the program in the guest gets `The request could not be
  performed because of an I/O device error` from Windows. The read
  which is asked for after that comes back with what is on the drive.
  Windows has the controller since the same moment as before, so its
  NVMe driver has set the controller up again by itself, as the driver
  of Linux does. Other than with Linux, where the read which met the
  reset came back right after the two waits, a program in Windows is
  told of an error once. Windows does not crash, and the log of the VM
  has no line about a reset or a register write which failed.
- The device out and in by a script of the host, with the VM paused by
  `VBoxSVC`. Both commands are taken, as with the Linux guest, and the
  VM runs again. Windows does not have the device then: it tells of no
  NVMe controller in the slot, when asked and when asked a second time,
  and `showvminfo` tells the slot as `hotplug,present,unused`. Read from
  the outside while the VM was still paused, the slot had three things
  to tell at once, with a device in it and its link up: the attention
  button pressed (`--force` asks first, and takes when the time is up),
  the presence of a device changed, the link changed. Sixteen seconds
  after the VM ran again the link is down: Windows has switched the
  slot off with the device in it, and has taken the three things as
  told. The hot-plug driver of Linux makes of the same a device gone
  and a device plugged in and drops the button; Windows lets go of what
  is there. It runs on and shuts down when it is told to.

So the way with a script of the host around a sleep leaves a Linux
guest with its device and a Windows guest without it, and
[INSTALL.md](INSTALL.md), section 7, says so since this run. Not tried:
whether `unplugpci` and `plugpci` once more, with the VM running, give
the device back to Windows then. In the other parts with Windows a
device which is put into the slot of a running VM is taken, also after
one was taken away by force, with more time between the two than
here. What is looked at next is the port telling a guest of the two
things one after the other, see item 12 of "Next". With that port
Windows has its device after the same steps (run 488, see below).

**The port tells of one thing after the other (2026-12-14).** The root
port with the slot is changed for that, on a branch of its own
(`scratch/slot-holdback-72kvm` @ `79efc00c`, three commits on the branch
for 7.2 with the KVM backend). The branch of the merge request for 7.2
with the KVM backend has it since 2026-12-21, with the three commits
which are told of further down; the other branches of merge requests
do not have it yet.

- A device which is put into the slot is kept from a guest which was
  told that the last one went, or that the link changed, and has not
  taken note of it. A guest has taken note when it has cleared in the
  slot status what it asked to be interrupted for. A guest which gets
  no interrupts for the slot is not waited for: it finds what is there
  when it looks. Until the guest has taken note the slot is empty for
  it and the link is down, and the device model tells the device as
  being there and not in use.
- When the guest has taken note, it has two seconds of the VM's time
  in which it does not write to the port, and then the device is shown
  to it like any which is put in, with an interrupt. The two seconds
  are for what a guest does to a slot whose device went: the hot-plug
  driver of Linux switches the slot off, waits a second and looks at
  the slot again, and Windows switched the slot off some seconds after
  it ran again (run 476). A device which appears in the middle of that
  is part of the old story to the guest. Each write to the port starts
  the time anew, a hundred times at most, so that a guest which keeps
  writing to the port gets the device all the same.
- A press of the attention button which the guest has not dealt with
  goes with the device it was about. A guest which was interrupted for
  the button and for nothing else gets a message of its own for the
  device going. A press while a device is not shown yet is dropped.
- A reset of the VM shows what is in the slot. Nothing of this is in a
  saved state: after a state is loaded the registers which were loaded
  tell whether the guest has taken note.

What stays as it was: a guest which has taken note before the device is
put in is told of the device at once, also when that is a moment after
it took note. The two seconds are not given then. With the VM running
that was seen to work with Windows and with Linux before, with more
than a moment between the two (the part `win`, the phase `hotplug`).

The testcase has all of it for the port alone, in
`tstPortSlotGoneAndBack`: after each step the slot status, the link,
what the device in the slot was told and the number of interrupts. The
fake PDM of the testcase got timers whose time is up when a test says
so. Both random tests know that a device can be in the slot without
being shown, and when; the one for the slot waits for the port itself
to be empty where it took the slot status for it. The tests of the slot
which put a device in before the guest took note expect it later, and
the check they share takes a device for kept back only where the guest
has something left to take note of. A reader who did not write the
change went through it before it was built, and through what was
changed after that. Of that reading: one expectation of the new test
was wrong (a reset of the VM takes the interrupts of the port from the
guest before it gets to the slot, which starts the time), a press of
the button for a device which is not shown stayed in the slot status,
and nothing bounded the time for a guest which keeps writing. All
three are in.

Run 477 (`tests` on that branch): the device and the testcase build
without a warning in the files which were changed, and the testcase
passes, 76 tests of 76, among them the new one and the three random
tests (400000 operations on the port, 40000 on the slot twice).

The simulation with this port, on the branch which has the three
commits told of below on top (`scratch/slot-press-72kvm` @ `6f169830`).
With the Linux guest the phases `hostreset` and `hostsleep` pass as
before (run 481, the part `errhost`, 2026-12-18), and so do the ten
parts with the Linux guest on the head which has release 7.2.24 merged
as well (run 484).

With Windows the part `sleepwinhost` ran on 2026-12-21 (run 488, an
Intel processor, 33 minutes; six starts before it had got an AMD
processor and were ended). It has the checks of run 476: 125 pass and
1 fails, none is left out, where run 476 had 5 failing.

- The device out and in by a script of the host, with the VM paused by
  `VBoxSVC`: the four checks which failed in run 476 pass. Read from
  the outside while the VM was still paused, with the device taken out
  by force, reset and put in, the slot told of one thing: the presence
  of a device changed and the link changed, no device in the slot, the
  link down, and no press of the button. The device in it did not
  decode its memory. After the VM ran again the script in the guest
  told of the device gone and then of a device there, 37 seconds after
  the VM ran again. Windows has the controller from a new arrival
  (11:14:53 by its clock, where the one before was from 11:08:16), with
  its NVMe driver and without a problem, and the first read from the
  drive gives what is on it. Read from the outside then: a device in
  the slot, the link up, the device decoding its memory at an address
  inside what the port passes on. `showvminfo` tells
  `hotplug,present,inuse`, the log of the VM has no line about a reset
  or a register write which failed, and Windows runs on and shuts down
  when it is told to.
- The device staying in and reset under the paused VM goes as in run
  476: the first read after it fails with the I/O error, the second is
  right, and Windows has the controller from the arrival it had. That
  first read is the one check which fails. It is what the NVMe driver
  of Windows does about a controller which was reset under it, and the
  port has no part in it.

So a script of the host around a sleep leaves Windows with its device
as well, in the simulation, with this port. The change is part of the
merge request for 7.2 with the KVM backend since 2026-12-21, and
[INSTALL.md](INSTALL.md), section 7, and part L of
[HWTEST.md](HWTEST.md) tell of it since that day, and of what a build
from before does. The branches of the development line, of 7.2 and of
7.1 have the change since the same day, each after a run in which the
tree builds and the testcase passes with the tests of the change (runs
489 to 491); the simulation with the change has run on the 7.2 line
with the KVM backend only. Not shown by this: what the driver of a
graphics card does when its card comes back this way, and a sleep
itself.

One small thing was left from the reading: a press of the button which
the port drops still started the ten seconds in which the passthrough
device does not press again. It needs a device taken out and another
put in between the device looking at the link and pressing, and it was
so before the change, when such a press met a slot which was empty for
the guest. Written on 2026-12-14 as three commits on top, branch
`scratch/slot-press-72kvm` @ `6f169830d6`: the function of the port
which presses tells whether the press was dropped for a device which is
not shown, and the passthrough device puts the time of its last press
back then. A press at a port which tells nobody anything, as after the
VM is powered off, counts as one as before: the same reader, who found
nothing wrong in the first of the commits, saw that the passthrough
device would press in every round of a wait otherwise, in the short
time between the port and the device being powered off. The second
commit is my answer to that. A second reader, who knew nothing of the
work before, read the second and the third and found nothing wrong in
either. The third is what that reader said to the second: the function
tells of a dropped press and of nothing else, also where it gives up
on an assertion, and the test checks what it tells before the VM
construction is complete, with the slot empty, and after the VM is
powered off with a device in the slot which is not shown. The same
reading found one thing which was there before the change: the
passthrough device read the clock before the time of its last press,
so that of two threads which press at the same moment the one which
the other overtook took the other's press for one of long ago and
pressed again. It reads the time of the last press first now. The
three commits are built and the testcase passes with them (run 481),
and the runs of the simulation above are on them. Nothing in the test reaches the
passthrough device putting the time back, which takes a device changed
between its look at the link and the press.

**What is not done.** The device does nothing about a sleep of the
host by itself. It could: a device can ask why its VM is paused, and
one in the slot could be taken away from the guest when the host goes
to sleep and be put in again when the host is awake, which is the last
round above done by the device. That gives the guest a device with
nothing left in it, at the price of the guest losing its device for
that moment. For a graphics card that may be the only way which
works; for a drive with a file system in use it is the worse one, as
its driver gets over the reset by itself and the file system stays.
What the driver of a graphics card does when its card has lost its
power under it is not known here, so this waits for part L of the
hardware test, which asks for both since today. Until then
[INSTALL.md](INSTALL.md), section 7, tells the two ways there are: the
device out of the VM before the sleep and in again after it, or the
host kept awake as long as the VM runs.

### The issue with upstream, 2026-11-23

The work is made known to upstream since 2026-11-23: issue 999 in the
tracker of `VirtualBox/virtualbox`,
https://github.com/VirtualBox/virtualbox/issues/999, a feature request
in the form upstream asks for. It says what the passthrough device of
`main` cannot do with a device which comes and goes, that there are
patches for it in this fork and where, what they have, how they were
tried and what was not tried, which is everything on hardware. It lists
seven defects of `main` which were found on the way and do not depend
on the rest, each with the commit which has its description. It says
that this is no pull request because the work is done under a pseudonym
and no contributor agreement can be signed that way, and that upstream
is welcome to use any of it.

It promises one thing: what the first test on hardware shows is added
there.

Before it was filed, all the fork has in public was searched for names
which are not to be public: the history of every branch with all its
changes, who the commits are by, the names of the branches, the texts
of the merge requests and releases, and the profile of the account.
Nothing was found. The search is a script which is kept with the tools
of this work; it takes the names from the machine it runs on, hands
them to the programs which search as a file, and prints counts.

Whoever answers there is answered there. What may be a way for a guest
to harm a host is not written there or anywhere else in public, see
`SECURITY.md` of upstream.

Since 2026-11-24 the issue has a first comment, from this side: the
defect in the event queue of Main which the sanitizers found (see "VMs
with the sanitizers"), as an eighth defect of `main` which does not
depend on the rest, with its commit and with merge request #7 of the
fork for what was run. Whether to tell upstream of it had been left to
who this work is for, and the answer was yes. Before it was posted,
all the fork has in public was searched for names again, as before
the issue was filed: nothing was found (183 commits on this branch,
368 on the code branches, the names of the branches, the texts of the
merge requests and releases, the profile). Nobody else has written
there so far.

Since 2026-11-26 there are two more issues from this side, both in the
form for bugs and both after a yes of who this work is for: 1008,
https://github.com/VirtualBox/virtualbox/issues/1008, with two things
read in the interrupt code of `main` (see "Two things read in the
interrupt code of upstream"), and 1009,
https://github.com/VirtualBox/virtualbox/issues/1009, with the two
defects of Main which let a VM process stay and a machine keep the
state "stopping" (see "Who waits for whom, in Main and in the root
port"). The text of each was searched for names before it was filed,
and all the fork has in public on the same day, before and after:
nothing was found (215 commits on this branch, 404 on the code
branches, the names of the branches, the texts of the merge requests
and releases, the profile). The three issues are looked at whenever the
work is taken up, and whoever answers there is answered there.

**Upstream itself, as read on 2026-12-21.** Issue 1053 of upstream's
tracker, opened on 2026-12-15, asks how VirtualBox goes on. Its text
says that nearly the whole team has left and that the product is kept
as it is; the article it names as its source could not be read from
here, so that is not checked. In that issue a developer of VirtualBox
wrote on 2026-12-17, as a personal message and expressly not as a
statement of Oracle, that former members of the team are looking for a
way to continue VirtualBox under a new name and that this will take
time; four more wrote that they stand behind it. Release 7.2.24 came
out on the day the issue was opened.

Nothing changes here for now: issue 999 and the comments on reports
stay where they are, and the fork follows upstream's branches as
before. If a continuation appears which takes contributions without an
agreement that needs a real name, this work can be offered there. That
is not decided, and nothing is sent there before it is. The issue is
looked at with the others at each round.

### Requests from the tracker of upstream, from 2026-11-22

Asked for on 2026-11-22: to take up what users ask for in the public
tracker of VirtualBox where it can be done and tested here, what is
about 3D first. The tracker has 62 open requests (label `enhancement`)
and no priorities. Each one which is taken up is a branch of its own
from the development branch of upstream and a merge request inside this
fork. Nothing is sent upstream: that takes a contributor agreement,
which is not for this work to sign.

How 3D and this work relate: the 3D acceleration of VirtualBox is for
the graphics card it emulates, the passthrough is for a graphics card
of the host. A VM uses the one or the other. What is done for 3D here
is for VMs without a card of their own.

| Request | What it asks for | What became of it |
|---------|------------------|-------------------|
| 798 | `VBoxManage modifyvm --accelerate-3d=on --graphicscontroller=vmsvga` to work in that order as well | done, merge request [#5](https://github.com/MarquisDeGris/virtualbox/pull/5), see below |
| 674, 904 | more video memory than 256 MB | The 256 MB are the screens. The 3D objects of a guest have a limit of their own, 4 GB and up to 32, which the manual did not say: a paragraph for the manual, merge request [#6](https://github.com/MarquisDeGris/virtualbox/pull/6). A setting of its own for it in the API and the user interface is not done |
| 668 | Vulkan for Linux guests by paravirtualization | months of work, not taken up |
| 518 | WDDM 2.0 and DirectX 12 for Windows guests | months of work, not taken up |
| 678 | hot-plugged devices to be seen in the settings | the graphical user interface, which is not built here |
| 944 | a way into the setup of the UEFI firmware which does not take a key hit in time | done, merge request [#8](https://github.com/MarquisDeGris/virtualbox/pull/8): `VBoxManage modifynvram <vm> firmwaresetup`, see below |
| 810 | strings of one's own in the DMI table of type 11, for handing a guest its name or a key | looked at on 2026-11-24 and not taken up then, for a reason which was only half right: that more strings than the two there are (`DmiOEMVBoxVer` and `DmiOEMVBoxRev`) take a DMI table larger than the 768 bytes it has, which reaches into the BIOS. Read again on 2026-12-21: the table as it is has room for short ones. Written that day: up to eight strings, `DmiOEMString1` to `DmiOEMString8` of the firmware device, about 200 bytes for all of them; branch `feat/dmi-oem-strings` of the fork, four commits on `main` (`79fc00e2`), the first of which puts right the size check of the table, which let a table be three bytes longer than its room. Read by three readers one after the other, the second and the third each with a model of the sizes which went through more than a hundred thousand combinations of string lengths (both run again by the author, with the same results): with the check as it was, tables one to three bytes too long got through, with the new one none, and none which fits is refused. Their points are in it: the limit of 255 bytes for the structure, the manual saying that the strings are in the settings and in the log of the VM and no place for a secret, an error which names the key, and that a VM which sets none of the new keys gets the table it always got, byte for byte. Not built and not run; the simulation has a phase for it (`dmioem`: the guest finds two such strings in its DMI table, and a VM whose strings do not fit does not start), tried with a table made by hand only. A key of an SSH server does not fit, which a larger table would take |
| 881, 936 (reported as bugs) | the size of a screen does not follow the window with the Guest Additions in a guest with Wayland | looked at on 2026-11-24, not taken up: it takes a guest with a desktop and the Guest Additions, which the simulation does not have |
| 580 | the KVM interface for a guest without its clock | done, merge request [#10](https://github.com/MarquisDeGris/virtualbox/pull/10): a configuration value, `VBoxInternal/GIM/KVM/Clock`, see below. The manual says to leave the clock offered on a Linux host with KVM, for what the checks showed of the KVM backend of upstream |
| 979 | the installer of the Guest Additions to find the terminal emulator of a Debian system, `x-terminal-emulator`, for desktops whose own the script does not know | done, merge request [#11](https://github.com/MarquisDeGris/virtualbox/pull/11): one entry in the list of the script, tried last; tried here with emulators which are made up, see below |
| 390, 131 | time stamps in the logs, by which the time of day is meant | a text for the manual, merge request [#12](https://github.com/MarquisDeGris/virtualbox/pull/12): what the time in front of a line is, and how to have the time of day there with what the logger has, see below. A setting for it, or a date, is not in it |
| 402 (reported as a bug) | the IPv6 addresses of a guest among its guest properties, where the IPv4 addresses are | written on 2026-12-15 for Linux guests, branch `feat/guestinfo-net-ipv6` of the fork (four commits on `main`, head `7e5959cb50`), read by a second reader in three rounds, built and run on 2026-12-21 (run 487), merge request #13 of the fork since that day. The service of the Guest Additions reads `/proc/net/if_inet6` and writes `Net/<n>/V6/Count`, `V6/<m>/IP` and `V6/<m>/Prefix` with the first entry of an interface, the addresses which reach everywhere first and the link-local one last, none which the guest still checks for a second owner. An interface without an IPv4 address had no entry; it gets one if it has an address other than a link-local one, after all the others and in the order of the interface index. A VM has 256 guest properties at most, so there are limits: 8 addresses of an interface, 16 of the guest of which 8 can be link-local ones, 8 entries for interfaces without IPv4. A testcase of the host, `tstVMInfoIfInet6`, tries the reading of the kernel's text; the manual and the changelog tell of the properties. In run 487 the testcase passes with its four parts, one of which reads the file of the runner itself, and the two source files of the service which have the change compile for a Linux guest without a warning; the part which writes the properties is compiled and was not run anywhere. Open: a try in a Linux guest with the Guest Additions, which the simulation does not have, and the other guest systems |
| 659 | a VM to end with a message on a host which uses five-level page tables, where it hangs today | looked at on 2026-12-15, not taken up: both reports are of AMD server processors, no runner is such a host with the execution engine the reports are about, and the lines of this work which are for use have the KVM backend |
| 1057 (a bug report of another reporter) | the emulated HDA sound device changes a few bytes of the memory of a Linux guest with 32 GB while a desktop session runs | the cause was read from the source on 2026-12-21 and written to the report as a comment. The reporter had it there already, and upstream has an open pull request with the same change (1031, for issue 896): the comment was cut down to what it adds. The branch `fix/hda-position-buffer-upper-half` of the fork (`ff481343`) has the same change. Not built and not run, see below |
| 1055 (a bug report of another reporter, 3D) | a Windows guest with VBoxSVGA 3D gets the same values each time from Direct3D timestamp queries which it uses again | the cause was read from the device and from the driver of the Guest Additions on 2026-12-21 and written to the report as a comment; the change is the branch `fix/vmsvga-timestamp-query-reuse` of the fork, one commit on `main` (`8123f865`). Compiled on 2026-12-22 and a merge request since, see the next row and below; not run in a guest |
| 1055, the change | the same, as a merge request | merge request [#16](https://github.com/MarquisDeGris/virtualbox/pull/16) since 2026-12-22 (`fix/vmsvga-timestamp-query-reuse`, one commit on `main`, `8123f865`). Run 493 compiles the changed file alone with the switches of the 3D part, which the build of the runners leaves out otherwise, and says nothing of a warning. No runner has a graphics card, so no guest has used the changed device |
| 1012 (a report of this work) | the timers of a VM with the KVM backend of upstream served when they are due, and no guru meditation where a guest has its timer interrupt come through the 8259A | written on 2026-12-22 as a change for the fork: branch `fix/nem-kvm-timer-deadline`, two commits on `main`, read three times, not built or run yet; see "Issue 1012, the change" below |
| 1066 and 522 (bug reports of other reporters) | after `VirtualBox-*.run uninstall` the MIME database of the host is for root alone to read and a desktop finds the type of no file | the cause in report 1066 was read against the tree and the released file on 2026-12-22 and is as told; the change the reporter proposes, and one more line of the same script, as merge request [#17](https://github.com/MarquisDeGris/virtualbox/pull/17); a comment on each report (the two are the same, which neither said); not run, see "Report 1066" below |
| 1064, 1065 (bug reports of another reporter) | the installer for Windows sets file associations where it was told not to, and takes `.vhd` away from Windows for good | looked at on 2026-12-22, not taken up: the installer for Windows is not built here, so a change to it could not even be built, let alone tried |
| 1067 (a bug report of another reporter) | in a boot menu the Enter key of the numeric keypad ends the countdown and starts nothing | the cause was read from the BIOS on 2026-12-22, see "Report 1067" below; the simulation has a phase which sends the key to GRUB (`kpenter`, asked for by name), and run 498 of 2026-12-24 shows the report with it on a tree with upstream's BIOS; the change is the branch `fix/bios-keypad-enter` (the C source only, local, not built), whose listings take a run with the 16-bit compiler, which the workflow can fetch since 2026-12-22 (no such run yet); a comment on the report after that run |
| 974, 1000, 1043 (bug reports of other reporters) | the kernel modules of the Guest Additions do not build any more after a kernel update of the guest: Ubuntu 22.04 (HWE) and 24.04 with 6.8.0-149, Debian 13 with 6.12.117, CentOS Stream 10 with 6.12.0-284 | merge request #18 (`fix/ga-kmod-distro-kernels` @ `81c3e204`, four commits, read by two readers). The causes are changes of kernel 6.19 in older kernels, see "Reports 974, 1000 and 1043" below. A workflow builds the modules for the kernels of distributions and of kernel.org (`ga-kmod`); its five runs of 2026-12-24: upstream's code fails as the three reports say, with the commits all modules build for Debian 13, Ubuntu 24.04 and 22.04 HWE, CentOS Stream 9 and 10, AlmaLinux 9 and 10, Fedora and kernel.org's 6.6.166, 6.12.123 and 6.18.70. Found with it: the host driver of upstream does not build for the RHEL 10.4 kernel either, which is the fourth commit and report 1071 to upstream. Comments on 974 and 1000 are out. Upstream has pull requests of others for parts of it (886, 955). A note on pull request 955 says that its test would break 6.13 up to 6.18.54. Nothing was loaded on any kernel. Open: a run with the releases just below and at each version number |
| 1034 (a bug report of another reporter) | on a Linux host a desktop shows VDI, VMDK and VHD images with the icon of any hard disk although the packages install pictures for them | branch `fix/linux-icons-shared-mime-names` @ `38ee7a9f` (one commit on `main`, pushed on 2026-12-22, not built): the makefile of the Linux installer installs the same pictures also under the names a desktop asks for. Read on that day from the data file of shared-mime-info at its releases: since 2.2 it has types of its own for these formats (`application/x-vdi-disk`, `x-vmdk-disk`, `x-vhd-disk`, and `application/ovf` for an OVA archive) with the types of `virtualbox.xml` as aliases, so a file has the type of the database and its icon is asked for by that name; 2.1 does not have them. The three installers (`install.sh`, the rules for Debian, the spec for RPM) take whatever the icon directories of the build have, so the list in the makefile is the one place; kBuild makes one rule for each target name, so one picture under two names is two entries. The OVA picture goes in under `application-ovf` by the same reading, which the report does not name. Debian unstable has files of these names in one icon theme of its own directory only, none in `hicolor` (its search of package contents, same day). A merge request follows a build which shows the files in the output |
| 1015 (a bug report of another reporter) | after a snapshot of a running VM was cancelled in the Manager, the Manager ends, and at the next snapshot the VM process ends | branch `fix/save-cancelled-usb-and-gui` @ `1811025c` (two commits on `main` @ `ef93649c`, pushed on 2026-12-24, read by two readers, not built). See "Report 1015" below. The VM process: for a saving the USB root hub takes the devices which have no saved state away from the guest and gives them back only when the VM is resumed after a state was saved; Main resumes a VM whose saving failed or was cancelled for another reason, and a VM the user had paused is resumed by the user, so the devices stay away and the next saving detaches devices which are not attached. Run 498 of 2026-12-24 shows it on a tree with upstream's root hub, without the Manager: a snapshot which fails for want of space, the guest without its tablet, the VM process gone at the next snapshot (phase `savefail`, asked for by name). The Manager: closing the notification of a progress cancels it, the cancelling waits in an event loop of its own, and what is handled in there can delete the notification under its caller; read, not run. Open: a simulation run of the branch, the merge request, a comment on the report |
| 772, 606, 675 | JSON from the commands which have `--machinereadable`; more settings for the unattended installation of Debian; LZ4 for saved states | read on 2026-12-21, not taken up. The first is the output of `VBoxManage showvminfo` and its like made a second time, in several hundred places, to be of use (lists of adapters and folders, not the flat names of today). The second is asked of the wizard of the graphical user interface. The third changes the format of saved states, which every VM with a state depends on, for a gain nobody measured |
| 502 | more written down about how to write a debugger plug-in and how to add something which is called by a name | a text in the header, merge request [#15](https://github.com/MarquisDeGris/virtualbox/pull/15) since 2026-12-21 (branch `doc/dbgf-plug-in`, one commit on `main`, `78be48e0`): the Doxygen group of the plug-in interface in `include/VBox/vmm/dbgf.h` says how the module is named, what its entry point is called with, what it can register (info handlers, guest OS diggers), that the commands of the console are not part of the interface, and how a plug-in is found and loaded. A comment only; checked by reading the code it tells of, no plug-in was written and loaded |
| 183 (reported as a bug) | more than seven USB devices of the host in a VM | a text for the manual, merge request [#14](https://github.com/MarquisDeGris/virtualbox/pull/14) since 2026-12-21 (branch `doc/usb-port-count`, one commit on `main`, `4072dc27`): a section "Number of USB Ports" in "USB Settings". Each USB device takes a port of a virtual controller, the USB tablet as well; the xHCI controller has 8 ports for USB 1.1 and 2.0 devices and 6 for USB 3.0, and the numbers are configuration values (`USB2Ports`, `USB3Ports`, up to 32 together), which a developer of upstream gave in the report and the manual did not have. Checked by reading the three controllers and the USB part of the VMM; no VM was started with more ports. What the report also tells of, filters which do not take their device at the start of the VM, is not looked into |
| 537 | the files `.vboxclient-*.pid` of `VBoxClient` in a place of the XDG base directories and no longer in the home directory of the user of a Linux guest | looked at on 2026-12-21, not taken up. The path is made in one function of `VBoxClient`, but two scripts of the Guest Additions go by it as well: the one which starts `VBoxClient` with a session, and the one which tells the running ones of every user that an update begins. All three have to agree, also across an update, where the ones running are of the version before. That takes a guest with a session and the Guest Additions to try, which the simulation does not have |
| 846, 716 | what a VM does when its host shuts down, as a setting; the log of a VM which crashed kept apart from the others | looked at on 2026-12-21, not taken up: both are asked of the graphical user interface, which is not built here. `VBoxManage modifyvm` has an option for the first, `--autostop-type`, which the manual leaves out on purpose: a comment in its source says that most of the autostart services take no notice of it |
| 1072 (a bug report of mine, found while reading the script for another change) | the Linux Guest Additions never log their hint about signed kernel modules and Secure Boot when the service starts: `start()` of `vboxadd.sh` calls `kernel_requires_module_signature()` without the kernel version the function needs (the function of the same name in the host script takes none); the same call is in `main`, `VBox-7.2` and `VBox-7.1` | one line, merge request [#19](https://github.com/MarquisDeGris/virtualbox/pull/19) since 2026-12-24 (branch `fix/ga-start-secure-boot-hint` @ `e07be82b`, one commit on `main` @ `ef93649c`); tried with the two functions taken out of the script and a stand-in for the kernel's config tool (old call: no hint, new call: hint), not run in a guest; reported as issue 1072 on 2026-12-24 with the line. With the change the hint is also logged for somebody who signed the modules with a key of their own, as the host script does; told in both texts |
| none (found here while reading for merge request #18; report 857 of upstream may be a case of it, which is not shown) | the Linux Guest Additions decide once, by the kernel which runs, whether the `vboxvideo` module is built, also when the modules are built for another kernel (the hook after a kernel was installed, `quicksetup all`, `TARGET_VER` from the environment): a guest which runs a kernel before 7.0 and gets one from 7.0 on has the module built for the new kernel, where the rule of the script says to leave it out, and the other way round | branch `fix/ga-vboxvideo-by-target-kernel` @ `6358f2ba` (one commit on `main` @ `ef93649c`, read by a second reader whose points were taken, pushed on 2026-12-24, no merge request yet): the rule is a function which takes the kernel version, and the line for depmod goes by the modules installed for all kernels. The kernel module workflow tries `vboxadd.sh quicksetup <version>` of the tree in the containers of the distributions from `meta` @ `b6b41c2` on (`RESULT … vboxadd-rule` and `vboxadd-quicksetup`; for a tree without the function it tells what the script did and counts nothing). No run yet: the runs of 2026-12-24 were used up. Not built, not run in a guest |
| 897 (a bug report of another reporter) | with a dynamic VDI image, discard switched on and no host I/O cache, a discard request of the guest now and then never completes: the I/O thread reads one block of the image without end, the guest resets the port every 30 seconds, and the VM can no longer be powered off | The cause was found by reading `VD.cpp` and `VDI.cpp` and then shown with `tstVDIo`, the storage test program of the tree, and a script, without a VM. When the discard state drops a block, what was discarded of it is zeroed by a metadata write inside the block, and the request goes on from inside the completion of that write, while the write is still in the tree of the metadata transfers. If the request then needs the dropped block, the block is read as a whole; the range of that read touches the one of the write, so the read cannot be entered into the tree, and from there on every read removes its successor from the tree by its key. The change (`fix/vd-discard-after-dropped-block` @ `53ed6f11`, merge request [#21](https://github.com/MarquisDeGris/virtualbox/pull/21)): a write which is done and which nobody holds leaves the tree before the waiting requests go on, and a transfer is taken out only if it is the one which is in there under its key. A second reader went through it and through the backends which have metadata transfers and found nothing it breaks. Run 499 (the branch): `tstVDIo` passes with a new part of `tstVDDiscard.vd`, and the script of the tests workflow comes back. Run 500 (`main` of upstream, unchanged): the same script does not come back within 90 seconds. Told in the report on 2026-12-25, with the script and the steps. Not tried in a VM |
| none (found on 2026-12-24 by a reading of the PCI bus code) | the interrupts of a device behind two or more PCI bridges never arrive in the guest: the walk from a bridge up to the host bus (`devpcibridgeCommonSetIrqRootWalk()` in `DevPciIch9.cpp`) tests its bitmap of the buses it has seen the wrong way round and gives up at the second bridge | One character, `fix/pci-nested-bridge-irq-walk` @ `ccad25c3`, merge request [#20](https://github.com/MarquisDeGris/virtualbox/pull/20); the same line is in the 7.2 and 7.1 branches. One level of bridges is not touched by it. Who is behind two bridges: a device handed through with a guest address on bus 3 or higher (the passthrough device of upstream sends MSI-X itself and does not take this walk, MSI and INTx do), and, by the rules of Main for the ICH9 chipset, the second NVMe controller and the second virtio-scsi controller of a VM, which go to bus 3. Found by reading. A phase of the simulation for it is written and not run yet (`nvme2`: a VM with two NVMe controllers, the guest tells of the drive and of the interrupts of each). Run 502 of 2026-12-31 shows it on the code of upstream: the driver of the guest gets no interrupt of the second controller (see "The runs of 2026-12-31"). Run 503 of the same day, a build with the change: the controller behind the two bridges comes up at once (2.35 s after the start of the kernel instead of after the timeout of 60 s) and its interrupts are counted. Reported to upstream on 2026-12-31 as report 1109, with the lines, the cause and the guest lines of both runs |
| 919 (a bug report of another reporter) | on a Linux host the battery of a device connected to the host (a game controller, a mouse) is shown to the guest as the battery of the machine: a desktop host gives its guests a battery, and it is gone when the device is unplugged | The poller for Linux hosts in `DrvACPI.cpp` counted every supply under `/sys/class/power_supply` whose type is `Battery`; the kernel tells the battery of a device by the attribute `scope`, which reads `Device`. Such a supply is skipped now (`fix/linux-host-device-battery` @ `95464b86`, merge request [#22](https://github.com/MarquisDeGris/virtualbox/pull/22)); one without that attribute, as the ACPI battery of a laptop, counts as before. On a laptop the same stops a discharging mouse from making the guest's battery a discharging one. Read by a second reader. Not built yet, and the runners have no such supply, so a run can show the build only; not told in the report before that |
| 930 (a bug report of another reporter, with pull request 931 of the same person) | the instruction emulator computes a wrong address for RIP-relative operands of ADCX/ADOX and of the VEX instructions with an immediate byte, and VPEXTRB/W/D/Q store to a wrong address | The pull request is open with upstream. Its two commits are merged into `scratch/main-next` as they are (2026-12-25), after a check of mine over the files: with it each of the 44 address calculations of the VEX map 3 file passes one immediate byte and fetches that byte after the calculation, those of ADCX and ADOX pass none, and the same check shows nothing in the files for the 0F, 0F 3A, VEX map 1 and VEX map 2 opcodes of the development branch (the file of the one-byte opcodes has immediates of other sizes, which the check does not know). Its tests are for the validation kit, which is not built here |
| 940 (a bug report of another reporter, with the cause and a change in it) | Linux guests with a kernel from 6.6 on sometimes stall at boot ("rcu_preempt detected expedited stalls") | `rtR0MemObjLinuxVirtToPage()` of the runtime for Linux kernel modules read a page table entry with `__pte_map()` and gave it back with `pte_unmap()`, which unlocks RCU from 6.6 on (and in the newer kernels of RHEL 9) while `__pte_map()` locks nothing: every call left its caller with one unlock too many. `vboxguest` gets there when it is loaded, `vboxsf` for every page of some requests. The change of the report is taken: `pte_offset_kernel()` and no unmap (`fix/linux-r0-virt-to-page-rcu` @ `752755fd`, two commits, merge request [#23](https://github.com/MarquisDeGris/virtualbox/pull/23); merged into `scratch/kmod-next` and `scratch/main-next`). Checked in the page table header of the kernel (6.4, 6.5, 6.6, 6.12) and by a second reader, whose corrections are the second commit (6.6 and not 6.5; what the module hands to the host when it is loaded is a constant of the module, not a buffer on the stack). On upstream's code run 6 of the kernel module workflow shows the sign the report names: `vboxguest.ko` asks the kernel for `__rcu_read_unlock` and not for `__rcu_read_lock`, on three kernels. The branch itself is not built yet and not run in a guest; the simulation has a phase for the modules in a guest from `meta` @ `30d8796` on (`ga`). Since 2026-12-31: on the code of upstream the kernel of the guest warns about RCU after the module was loaded (run 502), and the modules of the branch build for fifteen kernels and ask the kernel for neither of the two functions (run 7 of the kernel module workflow). The run of the phase with the change is run 503: no warning about RCU after the module of the tree was loaded by a process which keeps running. Next: a comment in the report with both runs |
| none (seen on 2026-12-25 by the second reader of another change, in the shared folder driver for Linux guests) | when the guest cannot make an inode for a file the host says exists, the file is told to be missing instead of the lookup failing for want of memory, and the path made for it is never freed | `vbsf_inode_lookup()` tested the status of the request to the host, a success at that point, where the result of `vbsf_create_inode()` was meant. One line: the test is for the inode (`fix/vboxsf-lookup-inode-check` @ `413b0276`, merge request [#24](https://github.com/MarquisDeGris/virtualbox/pull/24), merged into `scratch/kmod-next`). Read; not built yet, and not something a run shows (the guest has to run out of memory), so no report with upstream |
| 832, 981 (bug reports of two other reporters, neither with an answer) | after a snapshot of a VM with EFI was taken, restored or deleted, the boot entries which the guest had written are gone, or the VM has the NVRAM of another snapshot | The API server wrote an old copy of the NVRAM over the file: every `NvramStore` object of it reads the file once and writes its copy back with every save of the settings of the machine. Merge request [#25](https://github.com/MarquisDeGris/virtualbox/pull/25) since 2026-12-31 (branch `fix/nvram-old-copy-of-the-api-server`, one commit on `main`, `ba9f4917`): the file is written only after the content was changed by way of the object. Read twice by a second reader. The phase `nvrestore` of the simulation is for it. See "Reports 832 and 981" below |
| 1111 (mine, filed on 2026-12-31 19:33 UTC; seen on 2026-12-25 by the reader of the shared folders service; no other report in the tracker names the function, and the two which name the system call are about another matter) | on a Linux host a part of a file copied between two different offsets is read at the offset of the target and written at the offset of the source; a Linux guest gets there with `copy_file_range()` on two files of a shared folder and is told that the copy went well | `RTFileCopyPartEx()` in `src/VBox/Runtime/r3/linux/RTFileCopyPartEx-linux.cpp` made the offset for the target from the one of the source and the other way round (lines 157 and 158; the assertions after the system call and the generic fallback have it right). With two equal offsets, which the copy of a whole file uses, nothing shows. The same lines are in the 7.1 and 7.2 branches. Merge request [#26](https://github.com/MarquisDeGris/virtualbox/pull/26) since 2026-12-31 (branch `fix/iprt-linux-copy-part-offsets`, one commit on `main`, `7ee632d8`: the two lines and a line of the change log). The phase `ga` of the simulation gets a step for it: the guest copies the second of three blocks of one file to the first block of another one, and the phase looks at the target from outside the VM. Runs 502 and 504 show it on the code of upstream (the three blocks of the target are `xAx`), run 503 has `Bxx` on a tree with the change. Reported to upstream as 1111 with the lines, the way a guest gets there and the steps |
| 966 (a bug report of another reporter, with the cause and a change of their own in it) | a guest on a bridge to a wireless interface of a Linux host does not get the multicast frames for groups which only the guest has joined, so nobody on the network can resolve the IPv6 addresses of the guest | Main sets `SharedMacOnWire` for a wireless interface, the internal network opens its trunk with `INTNETTRUNKFACTORY_FLAG_NO_PROMISC`, and for such an instance `vboxNetFltPortOsSetActive()` of the filter driver for Linux returned at once: nothing was asked of the interface, whose receive filter has the groups of the host only. Merge request [#27](https://github.com/MarquisDeGris/virtualbox/pull/27) since 2026-12-31 (branch `fix/vboxnetflt-linux-allmulti-shared-mac`, one commit on `main`, `2f041c4c`): such an instance asks the interface for all multicast frames (`dev_set_allmulti()`) where the others set promiscuous mode, and gives that back when the trunk becomes inactive, the interface goes down or goes away. Written anew, the change of the reporter was not taken (a comment in a tracker says nothing of its licence). Read by a second reader, whose remarks are in it. Built for seven kernels (run 8 of the kernel module workflow), the first form for fifteen (run 7). **Not run:** there is no wireless interface in the simulation. Not looked at: kernels from 6.15 on have a lock of their own for the interfaces of some drivers, and whether calls from the notifier fit that; the calls for promiscuous mode, which are upstream's, are in the same position |
| none (seen on 2026-12-31 in a build for the kernel of Fedora Rawhide; no report in the tracker names either function) | "Linux 7.5": the kernel modules of upstream do not build for Linux 7.5 as it is at the end of its merge window (`7.5.0-0.rc0` of 2026-12-30). `apply_to_page_range()` is exported to three named modules of the kernel only from 7.5 on, so `vboxdrv.ko` and `vboxguest.ko` are refused when their symbols are checked; and `find_lock_page()` is gone, which `vboxsf` used | Branch `fix/linux-kernel-7.5` (one commit on `main`, local; its second reader has answered on 2026-12-31 and the branch is **not finished**, see the end of this row): from 7.5 on `rtR0MemObjNativeProtect()` looks up the page table entries of the executable memory itself (the mapping is made by that code with `vmap()`, one entry for each page) and does to each what the callback of the old call did, and `vboxsf` looks up and locks the folio (`filemap_lock_folio()`) and takes its page. Built: run 8 of the kernel module workflow, all five modules for that kernel with the symbols checked. **Not run:** no kernel of 7.5 is booted anywhere here. 7.5 is not released; the first release candidate is expected in the first days of January, and things can still change until the release. **What the second reader found, checked here:** (1) on `main` alone the branch builds for no kernel from 7.4 on, as `PageWriteback()` is gone since 7.4 (kernel commit `9ea9dc1606be`, which is in v7.4); run 8 built because `scratch/kmod-next` has the commit of pull request 956 of upstream for 7.4 merged, which `main` has not. The branch is to be put on top of that commit. (2) In the same merge window `vmap()` began to map pages which follow each other in memory with one larger entry where the processor has one (kernel commit `3d790911a4fd` of 2026-12-09): 2 MB on x86, and by the reader 64 KB on arm64. Neither the walk of the branch nor the call it replaces can set the protection of single pages there; both give up, `rtR0MemObjNativeProtect()` makes "not supported" of that, and the loader of the support driver takes "not supported" for success (`SUPDrv.cpp` 5824). The memory of a loaded image is mapped without the right to execute first (`memobj-r0drv-linux.c` 789 to 791), so the first call into such an image would fault in the kernel of the host. By reading; whether the pages of an image do end up under a larger entry needs both the frames and the address to line up, so it would be seldom on x86 and common on arm64. Decided here, provisional: the branch stays local until the first release candidate shows what `vmap()` does. Built anew on 2026-12-31 (`23cd17fb`, on top of `scratch/linux-7.4`, so that it builds alone): `vmap()` in the kernel source of that day (`mm/vmalloc.c`: `vmap_pages_range_batched()`, `get_vmap_mapping_order()`) does map runs of pages which follow each other in physical memory with one larger entry where the frame number is aligned for it, and `vm_map_ram()` there maps with single entries always and is exported to all modules; so from 7.5 on executable memory is mapped with `vm_map_ram()` (writable, not executable), the entries are looked up as before, and an entry which is not found makes `RTR0MemObjProtect()` fail with a status the support driver does not pass over, so that the image is not loaded. Not built yet (the next run of the kernel module workflow with the Rawhide target), not run, no second reader yet |
| 1074 (a bug report of another reporter, confirmed there by a second one) | the clock of a Linux guest runs 9.43 percent fast with the KVM paravirtualization interface on a host whose TSC has more than 4 GHz | Read in `TMR3.cpp`: for such a host `TMR3Init()` gives the guest a TSC of 4 GHz - 1 and the mode `VirtTSCEmulated` (lines 463 to 470), the switch of the mode stays allowed, and when the guest enables a paravirtualized clock `TMR3CpuTickParavirtEnable()` (3843 to 3903) switches to the TSC of the host, which is faster than what the guest was told. The Hyper-V interface asks for the same switch (`GIMR3Hv.cpp` 1268, 1301), so a Windows guest is in the same position by reading. Branch `fix/tm-tsc-mode-switch-capped-frequency` (one commit on `main`, `3d9c873d`, local; its second reader has answered on 2026-12-31 and the remarks are in: the limit is 2^32 Hz, about 4.29 GHz, and not 4 GHz, the line in the log tells the frequency before and after the cap, and the message says what it costs, an emulated TSC for as long as the VM runs; merged onto `scratch/main-next` for a build): no switch when the frequency was capped, which is what the setting `/TM/TSCModeSwitchAllowed=0` of the second reporter does by hand. Built in run 505; merge request #28 of the fork since 2026-12-31, and a comment in the report of upstream with the places in the code and the change (2026-12-31). **Not run:** no machine here has such a TSC, and the simulation runs with the KVM backend, which does not take this path |
| 828 (a bug report of another reporter: several NVMe devices which a guest cannot tell apart) | seen in run 502: a Linux guest refuses the second NVMe controller of a VM ("Duplicate cntlid 0 with nvme0 …, rejecting"), as every controller has the serial number `VB1234-56789`, the same model and the controller ID 0 | Branch `fix/nvme-serial-per-controller` (one commit on `main`, `32141360`, local; its second reader has answered on 2026-12-31 and the remarks are in; on `scratch/main-next` for a build): the default of `SerialNumber` has the instance in it for the controllers after the first (`VB1234-56789-1` for the second); the first keeps its default, a configured one is taken as before, and a saved state with the old one loads (the load writes a line to the log and goes on). The other side of the report, the drives of one controller, is not touched: they are namespaces of it, and what a guest tells them apart by is the identifier of the namespace, which the device gives (the UUID of the medium as NGUID, `DevNVMe.cpp` 4629 to 4653; no EUI64) - an earlier form of this row said it gave none, which was wrong. For a VM which exists the serial number of the second and later controllers changes with this, also when a state saved by the old code is loaded; the old one can be kept with the extra data `VBoxInternal/Devices/nvme/<n>/Config/SerialNumber`. Run 503 shows the other half of the picture: with the change for the bridges the controller behind them is the first one the guest gets to, and the refused one is the controller on bus 0. Built in run 505, which gave no result for the two controllers: the VM of the part did not start, for a defect of another change (see "Run 505") |
| 1075 (a bug report of another reporter, with the cause in it) | a Windows 11 guest resets the link of its SATA drive some eleven minutes after each start: the AHCI device completes the command READ LOG EXT with the command code 0x2f where the status is (error, data request, device fault) | Read in `DevAHCI.cpp`: a request which needs no I/O of the medium gets its status in `ahciProcessCmd()`, the completion sets one only for requests with an I/O type, and status and error are kept in the bytes of the guest's command which hold the command code and the features. Three cases set none: READ LOG EXT (4153 to 4221), READ NATIVE MAX ADDRESS and its EXT form (4011 to 4013; status 0xf8 or 0x27 and the address the guest sent) and STANDBY IMMEDIATE (4102; status 0xe0). The same in the 7.2 and 7.1 lines. Branch `fix/ahci-status-of-commands-without-io` (one commit on `main`, `f6a698ad`, local, with its second reader since 2026-12-31; on `scratch/main-next` for a build): READ LOG EXT completes with "ready" when it has data and is aborted when more than its one sector is asked for, READ NATIVE MAX ADDRESS answers with the last sector as the IDE device does, STANDBY IMMEDIATE completes with "ready". A part of the simulation for it (`ahci`, asked for by name): a Linux guest with the driver of the controller sends the three commands through the SCSI layer of its kernel (ATA PASS-THROUGH (16), `sim/ga-helper.c`) and tells the registers which came back, the data, and what its kernel says about failed commands and resets of the link; an IDENTIFY DEVICE before and after is the check on the check. Run 504 (upstream's code) shows the three as the report has them: the status is 0xe0, 0x27 and 0x2f, the command codes, and the kernel of the guest resets the link twice. It also shows IDENTIFY DEVICE coming back with the status 0x00, as the controller leaves the status at the end of the transfer in the PIO setup FIS at zero, which is where the Linux driver takes it from; a second commit sets that byte. The branch is `fix/ahci-status-of-commands-without-io` @ `536b8572` now (two commits on `main` @ `ef93649c`, local). Its second reader is done and found the first commit fine with remarks, which are in: the form of READ NATIVE MAX ADDRESS with 28 bits names the last sector of what IDENTIFY DEVICE gives as the size (0x0ffffffe for a drive of 2^28 sectors or more; the IDE device says 0x0fffffff there, one more than its own IDENTIFY DEVICE), the commit message says which of the old answers raised a task file error, and it names a fourth case which is left alone (DEVICE RESET to an ATAPI device, which sends a second answer with the bytes of the guest). The reader found the two faults of the phase which run 504 showed as well. Run 505 is the phase on `scratch/main-next` @ `d86da975`, which has both commits in the form before these remarks. Run 505 built them and gave no result for the phase: its VM did not start, for a defect of another change (see "Run 505"). The reader has read the branch a second time (2026-12-31): the code of both commits is right by that reading, the remarks were about the words of the two messages and about the change log, which has an entry of its own for the PIO setup FIS now; the branch is `44496cd7` with them. For the phase the reader names three ways to a wrong result, all three checked in the scripts and in the kernel source and taken into the next form of the scripts: a tree with the first commit only was told as having both (the two are told apart by a line of code each now), a command which came back in the short layout with 0x50 passed (the kernel gives that layout only for a request which failed), and a command without any answer was told and not counted on a tree with the change. The same form of the scripts sends the form with 28 bits and has a second drive of 160 GiB for the addresses above 2^28 (`meta` @ `c6597a3`; the helper is not compiled yet in that form) |
| 1076 (a bug report of another reporter, with pull request 1077 of the same person) | a Guru Meditation (`VERR_VMM_RING0_ASSERTION` in the pool of shadow pages) of VMs with much memory on AMD hosts with nested paging and large pages | Read here (2026-12-31): `PGMAll.cpp` 1407 makes the base address of a page directory for a guest in long mode with `RT_BIT_64(iPdPt << X86_PDPT_SHIFT)`, a shift count taken for a bit number, so that the base is not aligned; the place which does the same for PAE (1221) is right, and `pgmPoolTrackDerefPDPae()` (`PGMAllPool-x86.cpp` 4883 to 4912) counts the 2 MB pages of the directory from that base. The pull request changes that one line and is right by this reading. The same line is in the 7.2 line (1407) and the 7.1 line (1567). Branch `fix/pgm-amdv-long-mode-pd-base` (`ea4e5ec7`, local): the commit of the pull request as its author made it (`371f0830`, fetched as `refs/remotes/upstream/pr-1077`) and a commit of this fork with the change log entry; built in run 505; merge request #29 of the fork since 2026-12-31. **Not run:** the path is the one of AMD-V with nested paging without the KVM backend, which no run here takes. The stop-gap of the report: `--large-pages off` |
| none (found on 2026-12-31 by the reading of the host service of the shared folders) | the host refuses the wait of the Guest Additions for changes of the shared folders after about 64 such changes, guest reboots or restarts of the Guest Additions service of a running VM: the count of the pending waits (`g_cMappingChangeWaiters` in `mappings.cpp`, limit 64 at line 976) goes up with every wait taken and never down | The guest still learns of changes (the automounter of VBoxService asks again a second after a refused wait, and a wait with an old version is answered at once), but from then on it asks once a second for as long as the VM runs, and the release log gets "Too many threads waiting for changes!" 32 times. Branch `fix/sharedfolders-mappings-waiters-count` (one commit on `main`, `9718f37c`, local; its second reader has answered on 2026-12-31 and the remarks are in, among them that an earlier form of the message said the guest was no longer told of changes, which was wrong): the two functions which end waits take one off for each, and the testcase of the service (`tstSharedFolderService`, which the workflow runs) gets a test with 80 waits ended by a cancel and 80 ended by a mapping added or removed. Merge request #30 of the fork since 2026-12-31. Built in run 505, where the testcase passes with the new test ("Many waits for changes of the mappings in a row"); the test has not been run on a tree without the change, where it has to fail at the 65th wait by reading |
| 1101 (a bug report of another reporter: a VM made by an unattended installation of Windows was renamed, did not start, was renamed back, and Windows was installed anew over the old installation) | Two things by reading, **neither shown yet**. (1) The auxiliary image of the unattended installation (a VISO) names its script files with absolute paths (`UnattendedInstaller.cpp` 851, 1301), so after the folder of the VM was renamed it cannot be opened, which is the error of the report's log; names without a root would be taken relative to the folder of the VISO (`VISO.cpp` 346 to 358). (2) Why the installation ran again: a guess. The rename is a save of the settings; if it ends in a save by the object of the API server which has an old copy of the NVRAM (the cause of reports 832 and 981), the boot entry of Windows is lost, the firmware looks at the removable media first, and the auxiliary image, which the installation leaves attached, starts without asking | The phase `nvrename` of the simulation (asked for by name, written on 2026-12-31): the guest changes the NVRAM, then a setting is changed, a medium attached and taken off, the VM renamed and renamed back, with the API server kept alive, and after each step the file has to be what the guest left. Run 504 (upstream's code): all eight stages pass, none of these steps changes the NVRAM file. So the first of the two things does not show, and nothing is written to the report: what is left is the second one (the paths in the auxiliary image), which the simulation cannot run without an unattended installation |
| 1110 (mine, filed on 2026-12-31 19:15 UTC; seen in the first run of the phase `tpm` of the simulation; nothing else in the tracker has the words of the log or the driver's name) | a VM whose TPM type is changed between 1.2 and 2.0 has a TPM which does not start: the library keeps what a TPM has for good under one name for both versions (`permall`), the driver hands the name on to the NVRAM store, and nothing takes the state of the old TPM away (`TrustedPlatformModule::setType()` in Main changes the setting only). At the next start the library cannot unpack what it finds, the log has "Failed to initialize TPM emulation with 0x101", the VM starts all the same, and the guest gets an error for every command to the TPM. It stays so for every later start, and no command of VBoxManage removes the state | `fix/tpm-state-of-the-other-version` @ `4ed419e0`, one commit on `main` @ `ef93649c`, local; merged into `scratch/main-next`. At a power on `DrvTpmEmuTpms.cpp` looks at how the permanent state begins (a TPM 2.0 state has the magic of `PERSISTENT_ALL_Marshal()` behind 16 bits of version, a TPM 1.2 state begins with the tags `TPM_TAG_NVSTATE_V1` and `TPM_TAG_PERMANENT_DATA`; both read in the bundled libtpms 0.10.3). A state which is plainly the one of the other version is moved to a name of its own and the TPM starts as a new one; when the VM has a TPM of that version again, the state is taken back, so a change of the type and back gives the VM the TPM it had, with its keys. Taking the state away at the change of the type would have been less code, and was not done: a user who changes the type by mistake would lose what the TPM holds. A state which begins like neither is left to the library, as before. Shown on the code of upstream in run 504 and on the tree of this fork in run 503. **Run 505, the first run of the change, found a defect of it:** the first start with the other TPM works (the state is put aside, the guest finds the TPM 2.0, PCRs, saved state), and the start after it fails, as do all later ones: the NVRAM store takes only names of letters and digits when it loads its file (`NvramStore::i_loadStoreFromTar()`), and the names the state was put aside under were `permall-tpm-1.2` and `permall-tpm-2.0`. They are `permalltpm12` and `permalltpm20` now: the branch is rebuilt as `196b0e47` (local, and in the local `scratch/main-next`), with the remarks of its second reader, who had found the same defect by reading before the result of the run was known. From the reader, each point looked at in the source before it was taken: the log tells of a state which could not be read, put aside or taken back, and of a state of the version of the VM which lies aside next to the one in use; the buffer of a read which failed is wiped; the message says for which direction the number 0x101 holds. The verdict of the reader with the new names is "fine with remarks": by that reading the two signatures are right byte for byte for libtpms 0.9.0, 0.9.7 and 0.10.3 (0.9.6 not read), power on is the right and the only place (a VM restored from a saved state gets its store from that state and is not powered on, and the type of a VM with a saved state cannot be changed), no other place which handles the NVRAM file looks at the names, and a VirtualBox without the change keeps such an entry and writes it back. Named against the design and left as it is: the state which lies aside goes where the NVRAM file goes (snapshots, clones, exported appliances, saved states), as the state in use does; a user who wants a new TPM does not get one by changing the type and back; nothing but the log shows that a state lies aside (a sentence for the user manual is still to write). The phase has the points of the reader about it as well (`meta` @ `c6597a3`): the VM is started once more with a state lying aside, the TPM 1.2 which comes back is compared with the first one by the proof value in its state, and a tree without the change has its TPM 2.0 looked at in a VM without the old state. The round back to the TPM 1.2 has not run yet. The report to upstream is filed as 1110 (the defect of upstream with the commands and the log lines of run 504; without a word on a repair of this fork, which follows as a comment when the corrected branch has passed a run) |
| 1073 (a note of another reporter with the lines which a build with Qt 6.12 and Python 3.15 needed) | the GUI does not compile with Qt 6.12: eight source files use `QFile` or `QFileInfo` without including the header; and the configure script of the 7.2 line does not know Python 3.15 | `fix/gui-qt-6.12-missing-includes` @ `78475e49`, one commit on `main` @ `ef93649c`, local: the includes, each in the place the order of its block gives it. All eight files were looked at on `main` and on the two product lines: the class is used and the header is not included, in all three. `main` has a new configure script (`configure.py`) without a list of Python versions, so the second half is for the product lines only: `scratch/pl72-fixes-1225` @ `b49d16a9` and `scratch/pl71-fixes-1225` @ `73399de3` have the includes and `python3.15` in `SUPPYTHONLIBS` (local). Not built yet; no Qt 6.12 and no Python 3.15 in the CI here, so a build can only show that nothing breaks with Qt 6.4. That Qt 6.12 no longer brings the two classes along by way of other headers is the reporter's word, not checked here |

The tracker also has 20 open bugs about 3D. Nearly all need a graphics
card and a certain host to be seen, which the runners do not have.

**Request 798** (`feat/modifyvm-graphics-order` @ `ca3e5b3b`, one
commit on `main`). `modifyvm` applies its options as they come, and two
of the graphics options depend on a third: whether 3D acceleration can
be had and which sizes the video memory can have depend on the graphics
controller. `--accelerate-3d` and `--vram` are remembered now and set
when all options have been gone through, the 3D acceleration first. The
report was about the first; the second has the same fault and nobody
had reported it. Two kinds of command lines which went through before
are refused now, as they ask for what the VM cannot have: 3D
acceleration followed by a graphics controller without it, and a size
of the video memory which fits the VM as it is and not what the same
command makes of it. Manual and changelog say so.

The workflow has a step for this since (`Command line checks`):
`VBoxManage` of the build with a `VBoxSVC` of its own creates a VM,
changes it and reads it back, without starting it. Six checks, three
command lines which have to work and three which have to be refused
with the VM left as it was. A tree without the change is told by its
source and is not checked. The step which runs the testcase of the
passthrough device ends well on a tree which does not have it, so that
such a branch can be built with the `tests` flavor.

**Run 280** (2026-11-22, `tests`, for finding out, that branch, 5
minutes): it builds. The build as the workflow configures it has no 3D
acceleration; the two checks which do without it pass.

**Run 281** (2026-11-22, the same with `VBOX_WITH_3D_ACCELERATION=1`
for the build, which changes what the API says a graphics controller
can do and nothing else, 7 minutes): all six checks pass. They count
since. No run has shown them failing without the change: for the
command of the report that is what the report shows, for the others it
is what reading the code says.

**The manual text** (`feat/doc-3d-object-memory` @ `7c65ccc3`, one
commit on `main`): one paragraph and one command under "Screen Tab".
The numbers and the name of the configuration value are read from the
source of the graphics device. The file is well-formed XML; the
workflow does not build the manual, and no VM was run with the value
set.

**Request 944** (`feat/nvram-firmware-setup` @ `acd8fb87`, two commits
on `main`). The firmware of a VM gets to the operating system so
quickly that the key which leads into its setup is hard to hit, in a
window which has to be clicked into first. The UEFI specification has
a way which needs no key: the variable `OsIndications`, in which the
firmware is asked to enter its setup at the next start. The firmware
VirtualBox comes with goes by it and takes the request back when it
does, as its source says and as run 324 then showed. What was missing
is a way to ask from the host. `VBoxManage modifynvram <vm>
firmwaresetup --enable` makes the request in the variable store of
the VM and creates the variable if the store does not have it;
`--disable` takes back a request the firmware has not acted on; the
other bits of the variable are left as they are. It uses what the API
has. Manual and changelog say so.

The checks for it. The step `Command line checks` of the workflow has
eight, about what the command writes: a VM without a variable store,
nothing to take back, asked for, asked for twice, taken back, no
option, and both ways with another bit of the variable set. The
simulation has a phase `fwsetup` on the runner, about the firmware
going by it: the VM is asked and started, brings up no guest for 90
seconds and runs; its screen is kept; when it is powered off the
firmware has cleared the request; the next start boots the guest; and
a request which was taken back before the start changes nothing.
Neither does anything for a tree without the sub-command.

**Run 324** (2026-11-24, `sim` with the part on the runner, for
finding out, the first commit `83aa0765`, 25 minutes, Intel Xeon
6975P-C). It builds. The simulation: all 24 checks pass, the five of
the new phase among them; the guest boots in 12 seconds where it was
not there after 90 with the request. The picture which was kept shows
the first page of the setup of the firmware, with its device manager,
boot manager and boot maintenance manager; it was looked at, nothing
checks it. The command line checks: one of the eight passes. The
others fail where the variable store was just made and has no variable
yet. That version of the sub-command went through the list of all
variables to see whether the one it wants is there, which did not work
for such a store.

**Run 325** (the same day, the second commit `acd8fb87`, 9 minutes,
AMD EPYC 7763). The sub-command asks for its one variable by name and
takes not getting it as its not being there. All eight command line
checks pass, and all 24 of the simulation again, the guest booting in
5 seconds. The command line checks count since.

Not tried: a guest whose boot manager is in the variable store,
Windows for one. The firmware acts on the request before it looks at
a boot entry, so it should not matter. Not done: the same in the
graphical user interface, which the report asks for too and which is
not built here.

**Report 996, about the manual** (2026-11-25). Not a request, and as
small as a change gets: the text about `VBoxManage modifymedium
--compact` has "non-VID" where it means VDI, and names ext2 and ext3
as the file systems the `zerofree` utility supports, which has
supported ext4 as well for years. Two places in
`doc/manual/en_US/man_VBoxManage-modifymedium.xml`, on
`fix/doc-modifymedium-compact` @ `5476f2d7`, merge request #9 in the
fork against `main`. The help which `VBoxManage` prints is made from
that text, so the step `Command line checks` of the workflow looks at
the help where a tree has the text corrected. **Run 356** (`tests`, 5
minutes, AMD EPYC 7763): the branch builds, and the help of the
`VBoxManage` which was built says "non-VDI" and "ext2, ext3 and ext4".
The check counts since. That the utility supports ext4 is from what it
says of itself; it was not tried here.

**Request 580** (`feat/gim-kvm-clock-option` @ `dfb8faa1`, two commits
on `main`, 2026-11-27). A Linux guest takes `kvm-clock` when the KVM
paravirtualization interface offers it, and where that clock does
worse than the TSC the way around it was the kernel parameter
`no-kvmclock` in every such guest. The request asks for a way to have
the interface without the clock from the host. The KVM provider reads
a configuration value now, `/GIM/KVM/Clock`, true by default: with
false the two feature bits of the clock are left out of the CPUID leaf
of the interface, and the rest is offered as before. It is set as
extra data of the VM (`VBoxInternal/GIM/KVM/Clock`); the API is as it
was. The MSRs of the clock stay, for the guest of a saved state: a
state brings along what its guest was offered, the VM goes on with
that, and the log says where it differs from the configuration. Manual
and changelog say so.

The change was read by a second reader before it was pushed, with the
code and not with what the author thought of it. Nothing in the code
had to be put right. What came of the reading: the line in the log
when a state is loaded, the manual saying that the setting is for a
start from powered off and for the KVM interface only, and a paragraph
about what else the clock does. A guest which sets the clock up has
the VM switch to letting it read the TSC of the host; without the
clock a VM with more than one CPU which runs with the hypervisor of
VirtualBox emulates every read of the TSC. That is so for a guest with
`no-kvmclock` as well, and the manual says it now. Read in passing and
not changed: the KVM backend of upstream hands the CPUID leaves to the
kernel before a saved state is loaded and not again after it.

The check for it is a phase of the simulation on the runner,
`kvmclock`, for a tree which has the value. What the guest does about
its clock its kernel tells on the serial port, and what the VM did for
the clock is in the log of the VM. A VM without the value: the guest
sets the clock up. Its state is saved and loaded with the value 0: the
guest goes on, and the log says that the state is of a VM which
offered the clock. A start with the value 0: the guest boots, finds
the KVM interface, says nothing of the clock, and the VM has set up
none. The state of that guest is loaded with the value taken back: the
guest goes on without a clock, and the log says so. A start with the
value taken back: the guest sets the clock up again.

**Run 384** (2026-11-27, `sim` with the part on the runner, for
finding out, the first commit `e9f4b6c8`, 15 minutes, Intel Xeon
6975P-C). It builds. Ten of the twelve checks of the new phase pass,
all of the above. The two which fail are about the guest without the
clock running on: it reports itself every ten seconds by its own
clock, and did not within 45. Its kernel had not been able to
calibrate the TSC against the PIT or the HPET and took the HPET as its
clock source, and the log of the VM which loaded its state has the
clock of the timers 60 seconds behind.

**What that is.** Not the setting: the KVM backend of upstream. It
enters the guest without the deadline of the next timer of the VM
(`NEMR3RunGC` in `NEMR3Native-linux-x86.cpp` does not use what
`TMTimerPollGIP` returns), so a timer of a device which expires while
the guest runs or idles is served when the tick of TM comes by, every
10 milliseconds. The PIT, the HPET and the ACPI timer go by the clock
of the VM which does not pass a timer that has not been served, so
their time falls behind. A guest with `kvm-clock` has its time from
the processor and takes no notice, which is why no run had shown it.
The KVM backend of Cyberus Technology, which the branches for use
have, sets a timer for the deadline. Item 7a under "Next" is about a
part of the same.

The phase takes the time of the guest since: the time between two
reports of the guest, by its own clock and outside, with and without
the clock and after each saved state. A slow guest counts on a tree
whose backend sets a timer for the deadline, told by its source, and
is told as skipped with the numbers on a tree whose backend does not.

**Run 385** (the same branch and commit, 20 minutes, Intel Xeon
Platinum 8573C): 34 pass, none fails, 4 are skipped: the two things of
Main, and the two about the time. With the clock 10 seconds of the
guest take 11; without it 91, and 90 after a saved state. This time
the kernel of the guest calibrated the TSC with the HPET, and its
watchdog marked the TSC unstable against the HPET a second later.

**Run 386** (`scratch/kvm-clock-7.2-kvm` @ `aba26798`, the same commit
on the head of the 7.2 line with the KVM backend of Cyberus
Technology, 17 minutes, Intel Xeon 6975P-C): all 51 pass, none is
skipped. Without the clock the guest calibrates the TSC with the HPET,
takes the TSC as its clock source, and 10 seconds of it take 9
outside, 11 take 9 after a saved state.

The second commit (`dfb8faa1`) is a paragraph of the manual, which
says to leave the clock offered for a VM which runs with KVM on a
Linux host, and why. It is text; no run was made for it.

Not shown by a run: a host with the hypervisor of VirtualBox itself,
a guest with more than one CPU, and a guest other than Linux. Not
done: a setting in the API or the user interface; a change to the KVM
backend of upstream for its timers.

**The timers of the KVM backend of upstream, told to upstream (issue
1012, 2026-11-27).** The user said yes to telling it on 2026-11-27.
As with issue 1009 it was shown with upstream's code alone first, and
for that the simulation has a phase on every tree, `devtime`: a guest
whose kernel is told not to use the clock (`no-kvmclock`, a disk of
its own) in the VM as it is, and the usual guest in a VM which is told
to have no paravirtualization interface. Both guests have their time
from the devices of the VM. The time of the guest is taken as in the
phase `kvmclock`, and a slow guest counts on a tree whose backend sets
a timer for the deadline.

**Run 387** (`main` @ `b6bea721`, upstream's code without any change,
`sim` with the part on the runner, for finding out, 10 minutes, AMD
EPYC 7763), with the VM without an interface only. The guest does not
get through its start: 23 checks pass, the one of the phase fails, 2
are the things of Main told as skipped. The kernel of the guest, which
finds no hypervisor, checks whether its timer interrupt ticks
(`timer_irq_works()`: more than 4 ticks within some 15 milliseconds
here), gets too few with timers which are served every 10
milliseconds, says that the timer is not connected to the I/O APIC and
has it come through the 8259A. 2.6 seconds after its start the VM
stops with a guru meditation, `VERR_NEM_IPE_5`: the backend gives an
interrupt of the PIC to the kernel with `KVM_INTERRUPT`
(`nemHCLnxHandleInterruptFF`), and the kernel answers EEXIST while it
still has the one before. That is a second thing in the same backend.
A guest which finds the KVM interface leaves the check out, which is
why no run had come by it. Not a matter of security: what stops is the
VM of the guest which does it.

**Run 388** (the same code, 15 minutes, Intel Xeon 6975P-C), with both
guests: 25 pass, none fails, 4 are skipped, the two things of Main and
the two of the phase. The guest with `no-kvmclock` cannot calibrate
the TSC against the PIT or the HPET, takes the HPET as its clock
source, and 10 seconds of it take 91: what runs 384 and 385 had with
the commit for request 580, with upstream's code alone. The log of
the VM has the clock of the timers 120 seconds behind after two and a
half minutes. The VM without an interface stops with the same guru
meditation, at the second start of the guest; the first one ended in
the panic of the kernel about its timer. The phase tells that as
skipped on a tree with the backend of upstream, by the line of the
assertion in the log.

Issue 1012 has what was read, the numbers, the lines of the logs and
the runs, and the guru meditation as the second thing which came up
when it was tried; it says what was not tried (more than one CPU, a
guest other than Linux, a host which is not a virtual machine itself).
The Linux sources were looked up for it (`timer_irq_works()`, and
`kvm_vcpu_ioctl_interrupt()` for the EEXIST).

**Run 389** (2026-11-27, `allsim`, `pci-passthrough-hotplug-7.2-kvm` @
`b1136fa2`, Intel Xeon 6975P-C) had the phase on a tree with the
backend of Cyberus Technology, where both guests have to keep time,
and they do: the guest told not to use the clock of the interface and
the guest in a VM without an interface both take the HPET as their
clock source, and 11 seconds of the guest take 10. No VM stops there.

**Request 979** (`feat/autorun-x-terminal-emulator` @ `35120aa7`, one
commit on `main`, 2026-11-28, merge request #11). The disk with the
Guest Additions starts its installer for Linux guests through
`autorun.sh`, which looks for a terminal emulator to run it in and
knows five by name. A desktop with none of them gets no window with
the installer, which is where Linux Mint is with the terminal emulator
it has switched to; its maintainer asks for the name Debian and what
derives from it have for the terminal emulator of the system,
`x-terminal-emulator`, which by their policy takes `-T` for the title
and `-e` for the command like `xterm`. It is one entry in the list of
`getxterm()` now, tried last, so nothing changes where one of the five
is found. Tried here, which a shell script allows: the two functions
taken out of the script and run with emulators which are made up as
the only ones to be found. Each of the five is picked before the new
name, it is picked when it is the only one, and it is started with the
title and the command as the script passes them: nine checks, all
pass, and the two about the new name fail with the script as it was.
That was the shell of Git for Windows; no run of the workflow, which
builds no disk with Guest Additions, and no Debian system. Not taken:
the name of the one terminal emulator of Linux Mint, which the name of
the system covers, and a place before `xterm`, which would change what
happens today on a system with both.

**Requests 390 and 131** (`feat/doc-log-time-stamps` @ `94c480ce`, one
commit on `main`, written on 2026-11-28, merge request #12 since
2026-12-03). Users ask for time stamps in the logs, and mean the time
of day: each line of a log begins with the time since its process was
started. In the first of the two issues a developer names the way
there is, the environment variable `VBOX_RELEASE_LOG_FLAGS` with
`time`, and says that the default is what the developers want; the
user answers that this is to be found nowhere. So it is a text for the
manual, three paragraphs and a command in "Collecting Debugging
Information": what the time in front of a line is, that the line `Log
opened` has the date and the time in UTC, and how to have the time of
day in front of every line, for one VM with `VBoxManage startvm
--putenv`, for a VM which is running with `debugvm logflags`, and for
the log of `VBoxSVC` with its own variable. It was read in the source
of the logger and of Main, and tried by a phase of the simulation
written for it (`logtime`, on the runner): in run 418 a VM started that way has the time of day in front of all 2300 lines of its log, and it is the time which the line `Log opened` tells. Not in it: a
setting, the time of day as the default, or a date in front of each
line, for which the logger has no flag.

**The tracker was read up to issue 1015 on 2026-11-28.** New since
1004: a Linux guest with kernel 7.3 and the Guest Additions which
hangs, on a Windows host with Hyper-V (1005); a crash of the user
interface on a Windows host (1006); a request for a VMXNET3 network
adapter (1007); a Windows guest which is slow after an update of
Windows, on a Windows host (1010); a desktop guest with VMSVGA (1011);
guests which stall on a Windows host with an AMD processor (1014); the
user interface crashing when a snapshot is cancelled while it is taken,
and the VM ending at the next snapshot, on a Linux host (1015). None of
them is small and can be tried here as it stands. The last one is about
taking a snapshot of a running VM and cancelling that, which
`VBoxManage` and the simulation can do without the user interface; it
was not tried.

**The tracker was read up to issue 1028 on 2026-12-03.** Nothing in it
is a request which is small and can be tried here. Four reports of one
reporter are about the KVM backend of upstream on a Linux host (1016
to 1019, of 2026-11-29, closed by the reporter the same day, no word
of a developer). Two of them say what this work has found and told as
well: a guest which gets a level-triggered interrupt no more after a
saved state was loaded, as the routes given to the kernel are not
part of the state (1016; here the commit about the I/O APIC, which
issue 1008 names), and the timers of the VM being served only when an
EMT happens to leave the kernel (1018; here the commit about the
timer and issue 1012). The other two are new to this work and about
that backend alone: a reset of a VM with busy vCPUs which leaves the
kernel's state of the vCPUs as it was (1017), and Windows with an
emulated NVMe controller on pin interrupts in an interrupt storm, as
the kernel picks the same vCPU every time for an interrupt meant for
the one with the lowest priority (1019). Neither was looked for here;
the lines for use have the backend of Cyberus Technology.

**The tracker was read up to issue 1032 on 2026-12-04.** New since
1028: `VBoxManage modifyvm --x2apic off` switches the APIC off as
well on the development line, so that such a VM does not start a
guest of 64 bit (1029), with a pull request of the reporter of the
four reports above (1030), who has two more pull requests there for
older reports, about the HDA device and about ballooning with the
native execution engines (1031, 1032). Nothing here sets that option,
and none of it is a request to take up here.

**The tracker was read up to issue 1033 on 2026-12-05.** New since
1032: one report, about the size of the screen which does not follow
the window in a guest with a desktop after the guest was upgraded
(1033). As with 881 and 936 it takes a guest with a desktop and the
Guest Additions, which the simulation does not have, and it is not a
request. The same day the heads of upstream were looked at: `main`,
`VBox-7.2` and `VBox-7.1` are where they were (`b6bea721`, `edfe7955`,
`e307f442`), and the KVM backend of Cyberus Technology has no version
after the one of 2026-10-21 which the branches have. Later that day
one more report came (1034): the packages for Linux hosts install the
icons for VDI, VHD and VMDK images under names which the MIME database
of today does not ask for. It is about the installer for a host with a
desktop, the packages are not what the workflow here builds, and it is
not taken up.

**The tracker was read up to issue 1041 on 2026-12-11.** New since
1034, besides the two reports of this work (1035 and 1036): a guest
which crashes when the host sleeps (1037), menus of the user interface
of 7.2 (1038), one without a text (1039), and two about ARM guests on a
Windows host (1040, 1041). None is a request, and none is about a Linux
host with a device of the host. The heads of upstream have moved for
the first time since October: `main` is at `86d19210` (four commits:
zlib 1.4 in the place of zlib 1.3.2, and a testcase for it), `VBox-7.2`
at `3ae61806` (six commits: the same, an old libpng removed, a
multiplication and division in IPRT, and the reference time of the
Hyper-V interface, the last two taken from pull requests of the public
repository); `VBox-7.1` is where it was. None of it touches a file of
this work. The KVM backend of Cyberus Technology has no version after
the one of 2026-10-21. See the decisions of 2026-12-11 for what is done
with it. Later that day one more entry came (1042), a pull request
about USB transfers without data, which is not taken up here, and in
the evening one about the Guest Additions not building for one kernel
(1043), which is not for this work either. On 2026-12-12 three more
came, none of them for this work: a Windows guest which stops on a
Windows host with the engine of that host (1044), and two of one
reporter about NAT with Windows 11 on a Mac with an ARM processor (1045
and 1046).

**The tracker was read up to issue 1071 on 2026-12-24.** New since
1046, besides the entries which have a part of their own here (1053,
1055, 1057, 1066, 1067 and this work's 1071): a mouse pointer
which is not shown (1047, 1063), VRDP with a client for Android (1048),
disk plugins which do not load with hardening, with a pull request of
the reporter (1049, 1050), message boxes of the user interface while a
VM is paused (1051), a Windows guest on a Windows host which freezes
(1052), Windows 7 which does not take the Guest Additions of 7.2.24
(1054), what a Kali guest sees of the wireless network of the host
(1056), drag and drop and the file manager (1058, 1059), a pull request
for the manual (1061), a Proxmox guest which stops with nested
virtualization on 7.2.24 and not on 7.2.8, on an Arch host (1062), file
associations of the installer (1064, 1065), a Windows guest which
freezes with the engine of a Windows host, with a memory image read by
its reporter (1068), the TPM in the firmware's menu (1069), and a VM
with a TPM 1.2 which ends at its start on a Windows host (1070; the
driver of the emulated TPM was read without a finding, and the phase
`tpm` of the simulation starts such a VM on Linux once it is run). None is
a request, none is about a device of the host in a VM, and none was
looked into here but 1051, 1060 and 1069. Three name 7.2.24, the release the
7.2 lines here have (1052, 1054, 1062); none of the three has an answer.
For 1051 the place of the second of its two messages was read
(`UIMachineWindow.cpp`, `UISession.cpp`, `ConsoleImpl.cpp` of `main`):
when the window of a VM is closed, the user interface asks Main whether
the guest has entered ACPI mode, before it pauses the VM for the
dialog; `Console::getGuestEnteredACPIMode()` answers for a VM which
runs (or teleports, or takes a live snapshot) and returns an error for
a paused one, and `UISession::acquireWhetherGuestEnteredACPIMode()`
shows every error as a message. So closing the window of a VM which is
paused already should show that message each time; read, not tried,
and no change was written, as the builds here are without the user
interface (`configure --build-headless`). The first message of the
report (a query of the display) was not traced.
Report 1069 says that the choice of the TPM in the menu of the firmware
(2.0 or 1.2) is not kept. Read in the tree on 2026-12-24
(`src/VBox/Devices/EFI/Firmware/SecurityPkg/Tcg/Tcg2Config/Tcg2ConfigDriver.c`,
lines 342 to 387): at every boot the driver of that page sets the stored
choice to the TPM which the firmware detected and writes it back, so the
choice cannot stay; which TPM a VM has is its setting
(`modifyvm --tpm-type none|1.2|2.0`). The report got a comment saying so
(2026-12-24, about 21:25 UTC); nothing to change here.
Report 1060 says that Windows guests end after the login while a USB
headset is plugged into the Linux host, not attached to a VM. Its two
logs were read: the build is the one of Gentoo (7.2.22, kernel 7.3.8),
the sound of the host goes through ALSA to PipeWire, the list of ALSA
devices has 37 entries with the headset and 28 without, and the log of
the VM which ends stops with the line of the ALSA backend opening the
output (`ALSA: Using output device "default"`), where the other log
goes on. That says where the log ends and not why. The code which opens
a stream in `DrvHostAudioAlsa.cpp` was read without a finding, a
runner has no such device, and nothing was written to the report.

**Report 1015** (branch `fix/save-cancelled-usb-and-gui` @ `1811025c`,
two commits on `main` @ `ef93649c`, pushed on 2026-12-24, not built;
read by two readers; what the report says of the VM process is shown by
run 498, see the end of this part). A report of another reporter (Fedora 44
as the host, 7.2.12, no comment on it): a snapshot of a running VM is
cancelled in the Manager, the Manager ends with SIGSEGV, and when a
snapshot of the VM, which runs on, is taken after that, the VM process
ends. The report has a trace of each. Both were read from the sources on
2026-12-22; nothing of it was run.

The VM process (trace: `vusbHubDetach` called by `vusbR3RhSavePrep`).
Before a state is saved the USB root hub detaches every device which has
no saved state of its own (`DrvVUSBRootHub.cpp`, `vusbR3RhSavePrep`):
the devices of the host, and of the emulated ones all but the mass
storage device (it alone sets `PDM_USBREG_SAVED_STATE_SUPPORTED`), so
the tablet and the keyboard too. It keeps their pointers in its table
of ports for attaching them again and sets a flag which stops the
processing of frames. Attaching them again and clearing the flag is
done by `vusbRhResume`, and only when the VM is resumed with the reason
"a state was saved". When the saving fails or is cancelled, Main resumes
the VM it had paused with another reason (`Console::i_saveState`:
`VMRESUMEREASON_STATE_RESTORED`). What follows from the code: the guest
has lost those devices until the VM is started anew, the hub processes
no frames, and the next saving calls `vusbHubDetach` for a device whose
port is -1; the check at its start lets that pass unless a state is
being loaded, and the -1 goes on as the number of a port, to the
controller and into the bitmap of free ports. The commit: `vusbRhResume`
acts also when the flag of `vusbR3RhSavePrep` is still set, whatever the
reason of the resume; `vusbR3RhSavePrep` leaves a device alone which an
earlier call has detached (a VM which stayed paused between two
savings); `vusbHubDetach` returns for a device without a port in every
case.

What the first reader added (2026-12-24; a reader who had written none
of it, with the two traces and the sources), checked by me in the
sources where it is taken as a fact here:

- The first form of the commit said that a saving of a running VM which
  is cancelled has no resume and is not covered. There is no such case:
  the hub's part of a saving runs only with the VM suspended, so a
  resume always follows. The sentence is gone.
- The trouble is wider than the report. Main does not pause, and does
  not resume, a VM which the user had paused before the snapshot
  (`SnapshotImpl.cpp`: the task clears its pause flag for a paused VM),
  and the user's resume has the reason "user", which upstream's
  `vusbRhResume` passes by as well. So by the code "pause, snapshot,
  resume" loses the devices, and a snapshot after it ends like the
  report, with no cancelling at all. Not run yet; the phase gets rounds
  for it.
- With the resume attaching devices at any resume, two things which
  upstream has as well weigh more, because a VM can stay paused for
  long: a device plugged in while the VM is paused got the port of a
  kept device and overwrote its entry, and a kept device which is
  unplugged then stayed in the table as a pointer to nothing. The
  commit now has both: `vusbHubAttach` passes by a free port whose
  entry is taken, `vusbPDMHubDetachDevice` clears the entry, and the
  resume takes only devices which are detached. `vusbR3RhSavePrep` also
  gives back the reference of its lookup for a device with a saved
  state, which upstream keeps, one for each saving.
- In the Manager one more caller has the same shape and is guarded now
  (`UIChooserAbstractModel::stopCloudUpdates`, which deletes its task
  after the cancel call while a slot deletes it as well).

A second reader read these additions (the same day, another agent, the
additions and their interplay in five sequences of pause, snapshot,
plug and unplug): they hold, with no finding in them. What that reader
found beside them is upstream's and not touched by the commits; one of
it is noted for the list of things to tell upstream by mail.

The Manager (trace: `UINotificationProgress::close()`, then the
delivery of a Qt signal of an object which is gone). Closing the
notification of a progress cancels its task (`UIProgressTask::cancel()`),
and that calls `UIProgressObject::cancel()`, which waits in an event
loop of its own until the progress has ended. The events of the progress
arrive queued in the thread of the GUI, so they are handled inside that
loop; when the one which says that the listening has ended is among
them, the task takes the progress for finished and tells the
notification, which finds no error in a progress which was cancelled,
closes itself a second time, and is deleted by the model on that inner
call, with its task. Back from the loop the two outer functions go on
with objects which are gone: `cancel()` emits a signal, `close()` calls
its base class. `UIProgressObject::cancel()` guards itself against this
with a `QPointer`; the commit gives the two callers above it the same
guard. That both events arrive in one round of that loop is a matter of
timing, and it is reasoned from the code, not seen.

The simulation gets a phase for the first of the two (`savefail`, asked
for by name, `phase_savefail` in `sim/vbox-phases.sh`): a VM with the
OHCI controller and the USB tablet, its snapshot folder on a file system
of 8 MB, which the state does not fit in; a snapshot, which fails; then
the file system is made large and a second snapshot is taken. It tells
whether devices were attached again after the first (the log of the VM)
and whether the guest got its tablet back (the guest passes on what its
kernel says of USB devices), and whether the VM runs on after the
second. A tree without the change (told by its source) has what goes
wrong told and not counted.

**Run 498 shows the report for the VM process** (2026-12-24, the 7.2
line with the KVM backend, whose root hub is upstream's; no Manager and
no cancelling in it, the first saving fails for want of space):

- The snapshot fails (`VERR_DISK_FULL` while the memory is written),
  Main resumes the VM, the guest runs on.
- No device is attached again: the log of the VM has "VUSB: Attached"
  once, from the start. The kernel of the guest says "usb 1-1: USB
  disconnect" at the moment of the snapshot and nothing after it: the
  guest has lost its tablet.
- The second snapshot, 40 seconds later with room in the folder: the
  log of the VM ends at "Changing the VM state from 'SUSPENDED' to
  'SAVING'", `VBoxManage` fails, the VM is "aborted", and the kernel of
  the runner has "EMT[...]: segfault at 7fa1d3451410 ... in VBoxDD.so".
  That is the place the second trace of the report names, reached
  without the Manager.

The three stages tell that and are not counted on such a tree. What is
left: rounds for "pause, snapshot, resume, snapshot" in the phase; a
simulation run of the branch, which has to show the devices coming back
and the second snapshot taken; then the merge request, and a comment on
the report with the way to see it without the Manager and with what
the run of the branch showed. The Manager's part cannot be run here (no
display in the simulation); it stays read.

**Report 1067** (nothing built or run yet). A report of 2026-12-22 by
another reporter: where a guest has a boot menu (GRUB, the Boot Manager
of OS/2), the Enter key of the numeric keypad ends the countdown of the
menu and does not start the entry; the Enter key of the main block
does. Read from three sources, for a VM with BIOS firmware:

- The BIOS of VirtualBox (`src/VBox/Devices/PC/BIOS/keyboard.c`) puts
  the keypad key into the keyboard buffer with a scan code of E0h and
  the character 0Dh, by a table entry of its own for that key
  (`int09_function()`). That is what the functions for the enhanced
  keyboard are to return (INT 16h, 10h and 11h). The functions of
  before that keyboard, 00h and 01h, return the same: they change the
  character of some keys and no scan code.
- GRUB reads the keyboard with functions 01h and 00h
  (`grub-core/term/i386/pc/console.c`, `grub_console_getkey()`), and a
  control character counts as itself only where scan code and
  character are one of five pairs, 1C0Dh for Enter. Anything else below
  a blank becomes a letter with Ctrl: E00Dh is Ctrl+M to the menu, a
  key which ends the countdown and which the menu does nothing for.
- SeaBIOS returns 1C0Dh there (`src/kbd.c`, `dequeue_key()`): for the
  functions which are not the extended ones it turns E00Dh and E00Ah
  into 1Ch with the character, and E02Fh, the `/` of the keypad, into
  352Fh.

So the change is a few lines in the two functions of the BIOS, for
both keys. It is a commit of `keyboard.c` on the branch
`fix/bios-keypad-enter` (on `main` @ `9bdaee97`; on the fork at
`f40a3127` as looked up on 2026-12-24, not built; a second commit of
2026-12-22 on it lets the same two functions keep the character E0h
where it comes without a scan code, typed as a number with Alt, which
is from reading alone).
It is no change for a user yet, for how the BIOS is built: a build
without the 16-bit compiler (Open Watcom 1.9) assembles the BIOS from
three generated listings in the tree (`VBoxBiosAlternative*.asm`) and
checks the result against an MD5 sum next to each; only a build with
the compiler makes the BIOS from the C sources, and `kmk
update-pcbios-source` writes the listings anew from such a build. The
builds of this work had no such compiler. Since 2026-12-22 a run can
ask for it (`VBOX_WITH_OPEN_WATCOM=1` among the arguments for kmk): the
workflow fetches Open Watcom 1.9 from the release page of its project,
builds the BIOS from the sources, tells the MD5 sums of what it built
next to those of the tree, has the listings written anew and keeps
them with the logs. No run has gone through these steps yet. The plan:
one run of the branch with the compiler and the phase `kpenter` (the
BIOS it tests is the one the new listings give, which
`update-pcbios-source` checks by assembling them), then the listings
as a commit on top, a short build without the compiler (which checks
the sums), then the merge request.

An earlier form of this paragraph said that a build with the compiler
checks the listings against what it compiled, and that a commit of
`keyboard.c` alone would break that check. Neither is so, by the
makefile of the BIOS: the check is the one of the build without the
compiler, and it is against the sum in the tree.

Until then the simulation shows the report: the phase `kpenter`,
asked for by name, boots a CD with GRUB and BIOS firmware whose menu
waits 300 seconds, sends the scan codes of the keypad key (E0 1C),
looks whether the entry starts within 20 seconds, and if not sends the
key of the main block. A tree without the change has the outcome told
and not counted.

**Run 498 shows the report** (2026-12-24, the 7.2 line with the KVM
backend, which has upstream's BIOS): GRUB's menu is up, the scan codes
of the keypad key are sent, and no entry starts within 20 seconds; the
key of the main block starts it. The stage tells so and is not counted.
What is left: the run of `fix/bios-keypad-enter` with the 16-bit
compiler and this phase, which shows the change, and then the comment
on the report with both: what a comment says in public should have
been seen once.

**Reports 974, 1000 and 1043** (merge request #18 of the fork, branch
`fix/ga-kmod-distro-kernels` @ `81c3e204`, four commits on `main` @
`ef93649c`; the same tree as `scratch/kmod-v2` @ `7337d38a`, which the
runs built for the kernels of eight distributions on 2026-12-24, see
the runs at the end of this part; report 1071 to upstream for the host
driver, and comments on reports 974 and 1000).
Three reports of other reporters with the same shape: after an update
of the kernel of the guest the kernel modules of the Guest Additions do
not build any more. 974: Ubuntu 22.04 with the HWE kernel and 24.04,
kernels 6.8.0-149 and -155, "implicit declaration of function
'drm_fb_helper_alloc_info'" in `vbox_fb.c`. 1000: Debian 13 with
6.12.117, "too few arguments to function
'drm_fb_helper_restore_fbdev_mode_unlocked'" in `vbox_main.c`. 1043:
CentOS Stream 10 with 6.12.0-284 and later, modpost refuses
`__flush_tlb_all` as a symbol for KVM alone. 1000 has a comment of a
contributor of the repository (2026-11-23: a known problem, repaired
locally, still to be brought upstream), 1043 has comments of users with
a change of the version tests, 974 has none about the cause.

All three are changes of kernel 6.19 which came into older kernels,
and the sources test for 6.19. What was looked up on 2026-12-22:

- `include/drm/drm_fb_helper.h` of the stable tree at kernel.org,
  release by release (a small script which halves the range):
  `drm_fb_helper_alloc_info()` is gone from 6.18.44, from 6.12.103
  (which `vbox_fb.c` of `main` knows) and from 6.6.151; the second
  parameter of `drm_fb_helper_restore_fbdev_mode_unlocked()` is there
  from 6.18.55 and from 6.12.112 and not in 6.6 up to 6.6.166. The
  heads of 6.1 and 5.15 have neither. The other things which the
  sources tie to 6.19 (`ttm_bo_fini`, the pool flag of TTM, the export
  of `__flush_tlb_all`) are not in 6.18.70, 6.12.123 or 6.6.166.
- The changelog of Ubuntu's package `linux` for 24.04 (6.8.0-163): the
  change which removes `drm_fb_helper_alloc_info()` ("Allocate and
  release fb_info in single place") is listed under 6.8.0-148; the one
  with the second parameter is not in it.
- Not looked up, taken from the comments of report 1043: that the
  kernels of CentOS Stream 10 from -284 on call themselves RHEL 10.4.
  And not looked up: the version code of Ubuntu's 6.8 kernel, which
  the macro for Ubuntu compares with (taken as 6.8.12 in the commit).
  The first run prints both.

The commits: (1) `vbox_fb.c` takes the `fb_info` from the helper also
for 6.18 from .44, 6.6 from .151 and Ubuntu's 6.8 from -148 up to
numbers below 1000 (Ubuntu's kernels for clouds and OEM machines count
from 1000 with numbers of their own, which do not tell whether the
change is in; they stay as they were, which for those which have the
change is the build error of today and for the others the working
driver of today); (2) `vbox_main.c` passes the second argument also for
6.18 from .55 and 6.12 from .112; (3) the eight tests for 6.19 around
the pointer to `__flush_tlb_all` in the runtime for kernel modules
(`initterm-r0drv-linux.c`, `memobj-r0drv-linux.c`,
`the-linux-kernel.h`) take the kernels of RHEL 10.4 and later too, as
report 1043 proposes. The third is in files which the modules of the
host use as well.

To see it built there is a workflow of its own, `ga-kmod`
(`tools/ga-kmod.sh`): it exports the sources of the three modules from
a tree (`export_modules.sh`, as the tree has it) and builds them in a
container of each distribution with the headers of its kernel and the
compiler the kernel names: Debian 13, Ubuntu 24.04, Ubuntu 22.04 with
the HWE kernel, CentOS Stream 10 and Fedora by default; Debian 12,
AlmaLinux 8 to 10, openSUSE and more by name; and `kernel-<version>`
for a release of kernel.org with `defconfig`, which is a check of the
compiling alone and is there for the stable series no distribution of
the list ships (6.6). No kernel is started and no module loaded. From
kernel 7 on the video module is left out, as the makefile above the
modules does. A run is one job and takes minutes; it counts against
the budget for runs like the others (`ci-budget.pl` counts both
workflows since this day).

**The runs of 2026-12-24** (the session stood still on the 23rd).

*Run 1 of `ga-kmod`* (`main` @ `ef93649c`, upstream's code, the five
default targets, 4 minutes) shows the three reports as they are:

| target | kernel | vboxguest | vboxsf | vboxvideo |
|---|---|---|---|---|
| Debian 13 | 6.12.122 | ok | ok | FAILED: "too few arguments to function 'drm_fb_helper_restore_fbdev_mode_unlocked'" (`vbox_main.c`), report 1000 |
| Ubuntu 24.04, and 22.04 with the HWE kernel | 6.8.0-163 | ok | ok | FAILED: "implicit declaration of function 'drm_fb_helper_alloc_info'" (`vbox_fb.c`), report 974 |
| CentOS Stream 10 | 6.12.0-295.el10 | FAILED: modpost, "module vboxguest uses symbol __flush_tlb_all from namespace module:kvm,kvm-amd,kvm-intel, but does not import it", report 1043 | FAILED for want of vboxguest | FAILED, but see below |
| Fedora | 7.3.10 | ok | ok | left out (kernel 7) |

and the facts which were open: Ubuntu's 6.8.0-163 has the version code
of 6.8.12 and `UTS_UBUNTU_RELEASE_ABI` 163; the kernel of CentOS Stream
10 calls itself RHEL 10.4 (`RHEL_MAJOR` 10, `RHEL_MINOR` 4) with the
version code of 6.12.0.

Two things the run corrected:

- The first commit as it was written on the 22nd would not have
  compiled. The video module does not include the header of the runtime
  with the version macros: `vbox_drv.h` has a copy of them, and the copy
  has no macros for the numbers of Ubuntu. The commit now adds those to
  the copy (the same text as `iprt/linux/version.h`, with
  `generated/utsrelease.h` for the number).
- The video module failing on CentOS Stream 10 is no defect of the
  kind: upstream does not build it there. `vboxadd.sh` leaves
  `vboxvideo` out when the makefile of the kernel has a
  `RHEL_DRM_VERSION` of 7 or more (the DRM code of kernel 7 in a kernel
  which calls itself 6.12 or 5.14), as it does from kernel 7 on. The
  script of the workflow follows that rule since this run (it reads the
  number from the headers of the kernel it builds for; `vboxadd.sh`
  reads it from the kernel which runs).

*Run 2 of `ga-kmod`* (`scratch/kmod-v2` @ `229a206d`, ten targets, 8
minutes):

| target | kernel | vboxguest | vboxsf | vboxvideo |
|---|---|---|---|---|
| Debian 13 | 6.12.122 | ok | ok | ok |
| Ubuntu 24.04, and 22.04 with the HWE kernel | 6.8.0-163 | ok | ok | ok |
| CentOS Stream 10 | 6.12.0-295.el10 (RHEL 10.4, DRM 7) | ok | ok | left out |
| AlmaLinux 10 | 6.12.0-264.29.1.el10_3 (RHEL 10.3, DRM 7) | ok | ok | left out |
| CentOS Stream 9 | 5.14.0-775.el9 (RHEL 9.10, DRM 7) | ok | ok | left out |
| AlmaLinux 9 | 5.14.0-741.38.1.el9_9 (RHEL 9.9, DRM 7) | ok | ok | left out |
| Fedora | 7.3.10 | ok | ok | left out |
| kernel.org 6.6.166 and 6.18.70 | | FAILED | FAILED | FAILED |

So the three reports are repaired for the kernels they name, and the
kernels of RHEL 9 and of the released RHEL 10.3 build as before. The
two targets of kernel.org failed for a reason of the script, not of the
modules: a kernel tree which was only prepared has no list of exported
symbols, and modpost takes every symbol of the kernel for missing; and
`defconfig` has no fbdev emulation, so the lines in question were not
compiled the way a distribution compiles them. Both are repaired in the
script (a tree without that list is built with
`KBUILD_MODPOST_WARN=1`, and the fbdev emulation is switched on).

*Run 3 of `ga-kmod`* (the same commits, 2026-12-24, the repaired
script): for kernel.org's 6.6.166, 6.12.123 and 6.18.70 all three
modules build, with the fbdev emulation on (the headers say what the
ranges of the commits say: 6.6.166 has no `drm_fb_helper_alloc_info`
and one parameter, the other two have the second parameter). Modpost
checks no symbols there. For the two RHEL 10 kernels the run prints the
lines of `Module.symvers`: 6.12.0-264.29.1.el10_3 of AlmaLinux (RHEL
10.3) has `__flush_tlb_all`, `cr4_update_irqsoff` and `cr4_read_shadow`
without a namespace, 6.12.0-295.el10 of CentOS Stream (RHEL 10.4) has
all three for `module:kvm,kvm-amd,kvm-intel`.

A reader who had written none of it read the three commits against the
kernel sources (CentOS Stream's at its build numbers, kernel.org's
stable releases). Checked by me in the files the reader fetched: the
kernels of CentOS Stream 10 are RHEL 10.3 up to build 264 and 10.4
from 265 (that 10.3 begins with build 212 is the reader's); `__flush_tlb_all` is exported for KVM alone from build
254 in that source; `RHEL_DRM_VERSION` is 7 from build 264. The reader
proposed to begin the range for the pointer at 10.3 for that; not
taken, because the released 10.3 kernel of AlmaLinux (264.29.1) builds
with the direct call in run 2, and run 3 shows why: its list of exports
has the function without a namespace. The reader's other
findings are in the kernel's and upstream's code and not in the
commits; they are not checked by me and listed for later: on kernels
from 6.12 on `vbox_driver_lastclose` is never called; the stub of
`drm_fb_helper_restore_fbdev_mode_unlocked` for a kernel without fbdev
emulation keeps one parameter; in the video module of upstream a
suspend of the guest with 6.17 and later reads a NULL pointer of the
helper, and `fb_deferred_io_init` is called twice from 5.19 on.

**The modules of a Linux host.** The same reading found that the two
functions for CR4 (`cr4_update_irqsoff`, `cr4_read_shadow`) are
exported for KVM alone from build 254 of the CentOS Stream 10 kernel as
well (checked in the fetched `common.c` of builds 253 and 254), while
`SUPDrv-linux.c` takes them by a looked-up pointer for 6.19 and later
only. No report of upstream says so (searched on 2026-12-24). The
workflow builds the modules of a host as well since that day (input
`modules` = `host`: `vboxdrv`, `vboxnetflt`, `vboxnetadp`), and it
shows it:

*Run 4 of `ga-kmod`* (`main` @ `ef93649c`, upstream's code, the modules
of a host, 4 minutes): they build for AlmaLinux 10 (RHEL 10.3), Debian
13, Ubuntu 24.04 and Fedora (kernel 7.3.10); for CentOS Stream 10 (RHEL
10.4) modpost refuses `vboxdrv` for three symbols, "module vboxdrv uses
symbol cr4_update_irqsoff from namespace module:kvm,kvm-amd,kvm-intel,
but does not import it", the same for `cr4_read_shadow` and for
`__flush_tlb_all`, and the two network modules cannot be built without
it. So a host with a RHEL 10.4 kernel cannot build the host driver of
upstream as it is.

A fourth commit on the branch (`7337d38a`, `SUPDrv-linux.c`) sets the
define by which the driver takes the two CR4 functions by pointers for
RHEL 10.4 and later too. The function which looks a symbol up, and the
place which calls it when the module is loaded, were compiled for 6.15
and later only; they are compiled when that define is set as well, and
the two lookups which belong to 6.15 (`switch_fpu_return`, the entry
for FRED) stay under the condition they had. `__flush_tlb_all` is the
third commit, whose files the host modules share.

*Run 5 of `ga-kmod`* (`scratch/kmod-v2` @ `7337d38a`, the modules of a
host, 4 minutes): all three modules build for all five targets, the
RHEL 10.4 kernel among them, with no warning which the build of
upstream's code does not have. Nothing is loaded in these runs: whether
the lookups find their functions on a RHEL 10.4 kernel when the module
is loaded is not shown (they are the same lookups the driver does on
6.19, and where one fails the driver goes on with the register itself,
as upstream wrote it for 6.19).

Seen while reading and not looked into: on a kernel before 6.15 with
FRED active the lookup of the FRED entry is not compiled and the check
after it refuses to load the driver; that is upstream's code for every
such kernel and not changed here.

**The reading of the fourth commit** (2026-12-24, a reader who had
written none of it): no defect. The reader evaluated every `#if` of the
file for twelve kinds of kernel, before and after the commit (a small
model in perl, whose two tables I compared): the only rows which change
are those of RHEL 10.4, where the two pointers are declared and looked
up and no direct call is left; the lookups of 6.15 are compiled for the
kernels they were compiled for. Two of its points were about words: the
message said "the kernels of RHEL 10.4" where one kernel of CentOS
Stream 10 was seen, and "10.4 and later" where the range ends with RHEL
10. The branch of the merge request has the fourth commit with the
message put right (`81c3e204`, the same tree; `scratch/kmod-v2` was
pushed and stays as it is). Its third point, a kernel which calls
itself 10.4 and does not have the change, does not exist by the sources
looked at before (the change is in from build 254, the name 10.4 from
265); and the list of exports of the two RHEL kernels has both
functions as exports for GPL modules, which is what the first step of
the lookup needs by the reader's knowledge of the kernel (not checked
in the kernel's source by me). Beside the commit the reader saw two
things in upstream's code which are not looked into: a line of the
unload path for 6.15 and later names a variable which only x86 has (so
an arm64 host with such a kernel would not compile it, if that line is
compiled there), and the path which refuses to load with FRED active
leaves without undoing all it had set up.

**What went out on 2026-12-24.**

- Merge request #18 in the fork, with the four commits and the tables
  of the five runs.
- Report 1071 to upstream: `vboxdrv` does not build for the RHEL 10.4
  kernel of CentOS Stream 10, with the three lines of modpost, the lists
  of exports of the 10.3 and the 10.4 kernel, the place in the source,
  two lines to see it in a container, and the two commits. No report of
  upstream had it (searched again before filing). Decided here under the
  user's rule for what can be reproduced; it says that nothing was
  loaded.
- A comment on report 974 with the cause for Ubuntu (the change is in
  Ubuntu's 6.8 from build -148, a version test cannot tell it because
  the version code stays 6.8.12, and the video module lacks the macros
  for Ubuntu's number), the commit and the runs.
- A short comment on report 1000: it is report 918 of upstream, for
  which upstream has pull request 955; the runs; that 6.6 needs no test.
  Nothing on report 1043, which has the cause and the range in its
  comments; report 1071 names it.

**An ARM64 host with kernel 6.15 or later** (read on 2026-12-24, not
shown by a build yet). Of the two things the reader of the fourth
commit saw beside it, the first holds by the source: in
`VBoxDrvLinuxUnload()` the line which clears the pointer to
`switch_fpu_return` is compiled for every kernel from 6.15 on
(`# if RTLNX_VER_MIN(6,15,0)`, line 649 of `SUPDrv-linux.c` in `main`),
while the pointer is declared for x86 alone (line 248), and every other
use of it is in a part for x86 alone. So on an ARM64 host with such a
kernel the driver should not compile ("undeclared"). The line is the
same in `VBox-7.2` and `VBox-7.1`; the makefiles of the modules know
ARM64 as a machine; no report of upstream has it (searched). The
workflow `ga-kmod` can ask for a runner with ARM64 since that evening
(input `arch`; the containers and the kernels of the distributions are
those of the runner's machine), and the plan is one run of upstream's
`main` with the modules of a host there (Debian 13 and Ubuntu 24.04
with kernels before 6.15, which tell whether the driver builds on ARM64
at all, and Fedora with 7.3), then the change of that one line on a
branch and a run of it, then the merge request and, if the run of
`main` showed it, a report to upstream.

**Kernel 7.4** (looked at on 2026-12-24, nothing built yet). 7.4 is the
newest release of kernel.org since these days, and `main` of upstream
has no test for it (the newest one is for 7.3, in the shared folders).
Upstream has pull request 956 of a kernel developer for it, of
2026-11-05, not merged (its author has not signed Oracle's agreement):
four files of `vboxsf`, for `PageWriteback()` which is gone and for the
`mnt_idmap` which became `const` in the callbacks of a file system. Its
commit applies to today's `main` without a conflict; the branch
`scratch/linux-7.4` (`4af6f576`, pushed) is a merge of that commit as
its author made it (`b5e5161d`) into `main`. (A copy of the commit with
its author in it is what the push guard of this work refuses, rightly:
only the commits of upstream may leave with another identity than the
one of this work, and the commit of a pull request of upstream is one.)
The plan: one `ga-kmod` run of
that branch with the modules of guest and host together (the workflow
can do both in one run since that evening, input `modules` = `all`)
for 7.4 of kernel.org, openSUSE Tumbleweed and Fedora's development
branch (a new target, `rawhide`), which tells what else 7.4 takes, for
the Guest Additions and for a host; then what is missing on the branch,
and a merge request. To spend one run on it and not two, the run takes
`scratch/kmod-next` (`caa7e1ab`, pushed on 2026-12-24): the branch of
merge request 18 with that commit merged onto it, built for 7.4 and for
the releases on both sides of the version numbers the four commits of
the merge request test for.

**What the tracker had and this part did not know until that evening.**
The search by the names of the two functions, done before the comments,
found five more entries: report 812 (6.18.44, the `fb_info` change)
with pull request 886 of another contributor, which changes the test of
`vbox_fb.c` from 6.19 to 6.18.44 (its author has signed Oracle's
agreement on 2026-12-03); report 845 (6.12.107, repaired by upstream
with the range from 6.12.103); report 918 (6.12.113, the second
parameter) with pull request 955 of a third contributor, which has the
same two version numbers as the second commit here, 6.18.55 and
6.12.112. Neither is merged. So the first two commits here are those two pull requests
plus what they do not have: 6.6 from .151, Ubuntu's 6.8 with the macros
it takes, and one difference to 955: that one tests
`RTLNX_VER_MIN(6,12,112)`, which is true for 6.13 up to 6.18.54 as
well, kernels whose function has one parameter by the lookup of
2026-12-22; the commit here has the range up to 6.13. Looked up the
same evening in `drm_fb_helper.h` of the last release of each series at
kernel.org: 6.13.12, 6.14.11, 6.15.11, 6.16.12 and 6.17.13 have the
function with one parameter (and still have
`drm_fb_helper_alloc_info()`), 6.18.54 and 6.12.111 have one, 6.18.55
and 6.12.112 two. So that pull request as it is would break the video
module for 6.13 up to 6.18.54, and a note on it says so, with the table
and the range (posted on 2026-12-24; not built for such a kernel yet,
and the note says that too). Next: a `ga-kmod` run of the branch with
the releases just below and at each number (6.6.150 and .151, 6.12.102,
.103, .111 and .112, 6.18.43, .44, .54 and .55, and 6.17.13; all are at
kernel.org), which shows the ranges from both sides by builds. The
search of the tracker should have been done on the 22nd, before the
causes were looked up a second time.

**Report 1029 and pull request 1030 of upstream** (`scratch/main-next` @
`afe4e910`, pushed on 2026-12-24, not built). The report, of 2026-12-03:
`VBoxManage modifyvm --x2apic off` switches the APIC of the VM off as
well, and a VM for a guest of 64 bit, with more than one processor or
with an I/O APIC does not start without it. Read in the source on
2026-12-24: `PlatformX86::setCPUProperty()` in
`src/VBox/Main/src-server/PlatformX86Impl.cpp` gives `fAPIC` the value
it gives `fX2APIC`, on `main` and `VBox-7.2` (line 412 of both) and on
`VBox-7.1` (line 405). The pull request of the reporter has one commit
(`51e5b9b4`): the APIC is set only when the x2APIC is switched on, with
a testcase in `tstVBoxAPI.cpp` and an entry for the change log.
What is done here: the simulation has a phase for it, asked for by name
(`x2apic`). It switches the x2APIC of the VM off, reads the two
settings back from `showvminfo`, and on a tree where the APIC stays on
it boots the guest; a tree without the change, told by its source,
shows what the report says, which is told and not counted. And the
commit of the pull request is merged, as its author made it, onto the
branch for report 1015: that is `scratch/main-next`, for one run of the
simulation with the phases `savefail`, `tpm` and `x2apic`. The branch
for report 1057 (`fix/hda-position-buffer-upper-half`) is merged onto
it as well: its phase `hdapos` has not run yet, and it runs by itself
on a tree which has that change. The phase `x2apic` is not run yet;
its script was gone through on 2026-12-24 with a stand-in for
`VBoxManage`, in five cases (a tree with and without the change, the
x2APIC on and off to begin with, and a tree which claims the change and
does not have it). The lines for use do not get the change this way, as a
merge would bring `main` along; that is decided after the run.

**Reports 832 and 981** (a second cause found on 2026-12-25, by reading;
a change for it is written; nothing built or run yet). Two reports of
upstream's tracker, for 7.2.16 and 7.1.12, neither with an answer: after
a snapshot of a VM with EFI the boot entries which the guest had written
are gone, and going back to the newest of several snapshots leaves the VM
with the NVRAM of an older one, while the copy next to the snapshot is
right.
Read in the source of `main` on 2026-12-24, in
`src/VBox/Main/src-all/NvramStoreImpl.cpp`: the VM process holds the
content of the NVRAM in memory and writes the `.nvram` file when the last
driver instance of the store is destructed, unless the content counts as
saved. `NvramStore::i_SsmSaveExec()` sets that mark (`fSsmSaved`, line
1730) at every save of the state, nothing takes it back, and
`i_drvDestruct()` (lines 1880 to 1900) leaves the file alone then. A
snapshot of a running VM saves the state and the VM runs on
(`SSMAFTER_CONTINUE`, `VMR3.cpp` line 1781, `ConsoleImpl.cpp` line 7581),
so what the firmware and the guest write to the NVRAM in that run of the
VM, before the snapshot and after it, is not in the file after the power
off. The simulation has the phase `nvsnap` for it; a change for the code
is written, was read by a second reader and stays local until 2027-01-18
(Decisions).
Read on 2026-12-25, in the same file and in `MachineImpl.cpp`,
`SnapshotImpl.cpp` and `VirtualBoxImpl.cpp`, and this one fits both
reports as they are written, also for a VM which is off when the snapshot
is taken: every `NvramStore` object of the API server has a copy of its
own of the content (`m->mapNvram`), reads the file when it is asked for
the UEFI variable store and has nothing yet (`getUefiVariableStore()`,
lines 381 to 428), and never again. `NvramStore::i_saveSettings()` (1461
to 1479) writes that copy to the file with every save of the settings of
the machine, changed or not, and `Machine::i_saveSettings()` gets there
with every call (`i_copyMachineDataToSettings()`, line 9880, then
`i_saveHardware()`, line 10203). The object of the registered machine is
asked for the state of Secure Boot by the details of the Manager
(`UIDetailsGenerator.cpp` 366 to 381) and by the long listing of the VMs
(`VBoxManage list vms --long`, `VBoxManageList.cpp` 2383 to 2393, which
gets to `VBoxManageInfo.cpp` 1441 to 1447), and for a VM whose OS type
recommends Secure Boot it has the content from the creation of the VM
(`NvramStore::i_applyDefaults()`); it lives as long as the API server.
`VBoxManage showvminfo` does not ask it: that command asks the machine of
a session of its own (`VBoxManageInfo.cpp` 3327 to 3336), which is gone
with the command.
The file is written by others meanwhile: by the VM process at power off,
by a session which changes variables (`VBoxManage modifynvram` takes the
machine of its session, another object), and by the copy from the
snapshot when the machine goes back to one (`SnapshotImpl.cpp` 2450 to
2455). `VirtualBox::i_saveModifiedRegistries()` (`VirtualBoxImpl.cpp`
5966 to 6019) saves the settings by way of the registered machine's
object at the end of taking a snapshot, of going back to one and of
deleting one (`SnapshotImpl.cpp` 2206, 2632, 3630): always after deleting
one (the machine is marked at line 3588), and after the other two when a
differencing image was made or deleted whose parent is registered in the
settings file of this machine (`MediumImpl.cpp` 9102 and 5769), which is
the usual case. The old copy goes over the file then. The copy next to a
snapshot is made before that save, so the one of the first snapshot after
the file was changed is right. Operations on media and some others end in
the same call (the second reader of the change lists them; not followed
here).
What is done here: `fix/nvram-old-copy-of-the-api-server` @ `ba9f4917`
(one commit on `main` @ `ef93649c`, merge request #25 of the fork since
2026-12-31). The object
remembers whether the content was made or taken for writing by way of it
since it was last written (the store was made; the variable store was
taken for writing, which all eleven changing methods of
`UefiVariableStoreImpl.cpp` do; and once more when that store is given
back, which is when the changes get into the content) and
`i_saveSettings()` writes the file only then; the side of the VM process
is not touched. Not changed: an object which has read the file goes on
answering from its copy, so the Secure Boot line of the Manager can be an
old one until the API server ends, and a change made by way of such an
object starts from its copy. A second reader read the change twice, with
the verdict "fine with remarks" both times. From the first reading came
the mark at giving the variable store back, and the correction of the
phase (below). From the second: giving the store back now reads the data
of the object, which it did not before, so it registers as a caller of
the object first and does nothing but release the store when the object
was uninitialized meanwhile (a session closed by another client between
taking and giving back).
The simulation phase `nvrestore` was rewritten for it (`meta` `f7e7ce5`,
corrected in `78b1e57`): it ends the API server, keeps the new one running
with a client which asks it something every other second, asks it for its
VMs once with the long listing, changes the file by a command and by a
run of the guest with a snapshot after each, and goes back to each
snapshot; a last stage tells whether the server was the same process all
through. The first form of the phase asked with `showvminfo` and could
not have shown anything; the second reader of the change found that
before it was run. A tree with the Main of upstream is told and not
counted, a tree with the change (told by its source) fails. Gone through
with stand-ins for VirtualBox in three cases. Run 502 of 2026-12-31 is
the phase on the code of upstream, and it shows what both reports say
(see "The runs of 2026-12-31"); run 503 is the phase on the tree with
the change, where all nine stages pass. Next: a comment in both reports with the cause, the
commands and the branch. The same lines are in the 7.1 and 7.2 branches,
and the change to the source applies to all four product lines as it is
(checked with `git apply` on 2026-12-31; not merged there yet). The
change is merged onto `scratch/main-next` (`e4f32152`) for that run.

**2026-12-31, after six days.** The session which does this work stood
still from 2026-12-25, about 06:50 UTC, to 2026-12-31, 16:00 UTC (a
limit of its use, not a decision). Upstream did not move in that time:
`main` is at `ef93649c`, `VBox-7.2` at `2a9a6e32` and `VBox-7.1` at
`e307f442`, as on the 25th. Its tracker went from 1072 to 1106. What
went out on the 31st: merge requests #25 (reports 832 and 981) and #26
(the copy of a part of a file on a Linux host), both merged onto
`scratch/main-next` (`e4f32152`) together with the branch of merge
request #24; a run of the simulation on the code of upstream with the
parts `runner,nvme2,ga,nvrestore` and a build of the kernel modules of
`scratch/kmod-next` (`47fb956c`) for fifteen kernels, whose results are
written down where they belong when they are there.

**The runs of 2026-12-31, on the code of upstream.** Run 502 (`main` @
`ef93649c`, the simulation with the parts `runner,nvme2,ga,nvrestore`,
34 minutes, 51 stages) is the first run of three phases, and each shows
on the unchanged code of upstream what was read before:
- `nvrestore`, reports 832 and 981: with the API server running and
  asked once for its VMs with the long listing, a snapshot taken after a
  command had changed the NVRAM file put the file back to what the
  server had read (the file was `3886d828…` before the snapshot and
  `6d7556c5…`, the old content, after it), and so did a snapshot taken
  after a run of the guest had changed it (`f6f316d8…` before,
  `6d7556c5…` after). Going back to the second and to the third snapshot
  left the VM with that old content and not with the file of the
  snapshot; going back to the first, whose file is the old content, was
  right. The server was the same process all through. That is what the
  two reports say.
- `nvme2`: the second NVMe controller of the VM is at `03:00.0`, behind
  two bridges, and its driver in the guest (Linux 7.0 of Ubuntu 24.04)
  never got an interrupt: `nvme nvme1: I/O tag 24 (1018) QID 0 timeout,
  completion polled` after 60 seconds, no interrupt counted. The same
  log has a second thing, which was not known here before: `nvme nvme1:
  Duplicate cntlid 0 with nvme0, subsys nqn.2014.08.org.nvmexpress:…
  VB1234-56789 … ORCL-VBOX-NVME-VER12 …, rejecting` and `probe with
  driver nvme failed with error -22`. Every NVMe controller of a VM has
  the same serial number, model and controller ID, and Linux refuses the
  second for it. So two changes are needed for a second controller, see
  the rows for the walk and for report 828 above.
- `ga`, report 940: after `vboxguest.ko` of upstream was loaded by a
  process which keeps running, the kernel of the guest warned about RCU
  once.

The modules: run 7 of the kernel module workflow (`scratch/kmod-next` @
`47fb956c`: the change for report 940, the lookup check of merge request
#24 and the first form of the change for report 966; fifteen kernels,
11 minutes) built every module for thirteen of them, 6.6.150 to 7.4 and
the kernel of Fedora 45, and no module asks the kernel for
`__rcu_read_unlock` any more (on the code of upstream `vboxguest.ko`
did, run 6). Two targets failed, each for a reason of its own. openSUSE
Tumbleweed: the image has no `awk` any more and the kernel build needs
it; that was the script of this fork (`meta` `5d0d4c6`). Fedora Rawhide,
whose kernel is `7.5.0-0.rc0` of 2026-12-30, the merge window of 7.5:
two things which 7.5 takes away from modules, see the row "Linux 7.5"
above. Run 8 (`scratch/kmod-next` @ `7731cbf4`, with the second form of
the change for report 966 and the change for 7.5; seven kernels, 9
minutes) built every module for all seven: 6.6.151, 6.12.112, 6.18.55,
7.4, Fedora 45 (7.3.11), openSUSE Tumbleweed (7.4.0) and Fedora Rawhide
(7.5.0-0.rc0), the last three with the symbols checked against the list
of the kernel.

**Run 503, the same phases on a tree with the changes** (`scratch/main-next`
@ `5e5642ea`, the parts runner, `savefail`, `tpm`, `x2apic`, `nvsnap`,
`nvme2`, `ga` and `nvrestore`; 87 stages, 77 pass, 4 fail, the others
are told and not counted):

- `nvrestore`: all nine stages pass. With the change for reports 832 and
  981 a snapshot leaves the NVRAM file as it was in all three positions
  (nothing had changed it, a command had, a run of the VM had), and
  going back to each of the three snapshots gives the VM the file of
  that snapshot, with one API server process from the first snapshot to
  the end.
- `ga`: the part of a file copied inside the shared folder lands where
  it was asked for (the three blocks of the target read `Bxx`; upstream's
  code gave `xAx` in run 502), and the kernel does not warn about RCU
  after `vboxguest.ko` of the tree was loaded.
- `nvme2`, the walk: the controller behind the two bridges comes up at
  once, `nvme nvme1: 1/0/0 default/read/poll queues` 2.35 s after the
  start of the kernel, and its MSI-X interrupts are counted. The three
  stages which fail there fail for the other reason, the serial number:
  now that the controller behind the bridges is the faster one, Linux
  refuses the one on bus 0 ("Duplicate cntlid 0 with nvme1"), and the
  phase had been written for the first one being the one which works.
  The tree of that run did not have the change for the serial number
  yet; the next run of `scratch/main-next` has it.
- `tpm`, in its first run ever: a VM with a TPM 1.2 passes all seven
  stages (the guest finds it, the firmware has measured into it, a PCR
  the guest extends has the value which follows, saved and loaded state
  keep the PCRs, a second start finds it again). The same VM switched to
  a TPM 2.0 afterwards boots, and its TPM does not work: the emulation
  loads the permanent state which the TPM 1.2 left in the NVRAM file
  under the same name and fails with it ("DrvTpmEmuTpms#0: Failed to
  initialize TPM emulation with 0x101", "Failed to startup the TPM with
  257" in the log of the VM; the guest tells "A TPM error (257) occurred
  attempting the self test"). By reading, nothing in Main takes the
  state of the old TPM away when the type is changed
  (`TrustedPlatformModule::setType()`), and the driver keeps the state
  of both versions under the same names (`DrvTpmEmuTpms.cpp`). Whether
  a tree of upstream shows the same, or whether there the old copy of
  the API server happens to wipe the state (the defect of reports 832
  and 981, which this tree has repaired), is what run 504 is to show:
  the phase runs there on upstream's code.

**Run 504, the new phases on the code of upstream** (`main` @ `ef93649c`,
the parts runner, `ga`, `nvrename`, `tpm` and `ahci`; 58 stages, 49 pass,
2 fail, 7 are told and not counted):

- `tpm`: the same as in run 503. A VM with a TPM 1.2 passes its seven
  stages; switched to a TPM 2.0 it has a TPM which does not start, with
  the same three lines in the log of the VM. So this is the code of
  upstream and not something the changes of this fork bring out. The
  change for it is `fix/tpm-state-of-the-other-version` (see the row of
  the table), and the phase has a third round from `meta` @ `66dbeb0` on:
  back to the TPM 1.2, whose state is to be taken back.
- `ahci`, in its first run: the three commands of report 1075 come back
  as the report says, each with its own command code where the status
  is: STANDBY IMMEDIATE with `status=0xe0`, READ NATIVE MAX ADDRESS EXT
  with `status=0x27` and no address, READ LOG EXT with `status=0x2f`.
  The kernel of the guest tells of the link as up three times, once at
  boot and twice after these commands: two resets. It says nothing else
  about them, as it keeps quiet about commands which a program sent, so
  the count of the phase, which looked for its words about a reset and
  a failed command, was zero (changed in `66dbeb0`: the lines about a
  link which is up are counted). The check on the check failed, and for
  a reason of its own: IDENTIFY DEVICE came back with all its data and
  with `status=0x00`. For a command which gives data to the guest and
  does not fail, the Linux driver takes the status from the PIO setup
  FIS (`ahci_qc_fill_rtf()` in `drivers/ata/libahci.c`, read at v7.4:
  byte 15, the status at the end of the transfer), and the controller
  leaves that byte at zero (`ahciSendPioSetupFis()` in `DevAHCI.cpp`
  fills bytes 0 to 13, 16 and 17). A second commit sets it
  (`scratch/ahci-e-status` @ `ef67b497`, on top of the branch for the
  report), and the phase takes 0x00 for the check and asks for 0x50 in
  a stage of its own.
- `nvrename`, in its first run: all eight stages pass. On the code of
  upstream a setting changed by a command, a medium attached and taken
  off, and the VM renamed and renamed back all leave the NVRAM file as
  the guest left it, with one API server process from before the run of
  the guest to the end. So the guess that report 1101 is the old copy
  of the API server written over the file at a rename does not hold,
  and nothing is told in that report.
- `ga`: as in run 502. The part of a file copied inside the shared
  folder lands at the wrong offsets (`xAx`), and the kernel warns about
  RCU once after `vboxguest.ko` was loaded.

**Run 505, the first build of six changes, and a defect of one of them**
(`scratch/main-next` @ `d86da975`, the parts runner, `nvme2`, `nvrename`,
`tpm` and `ahci`, `meta` @ `66dbeb0`; 24 minutes; 56 stages, 46 pass,
7 fail, 3 are told and not counted):

- The tree builds with the changes for reports 828, 1074, 1075 and 1076,
  the count of waits of the shared folders and the TPM change, each in
  its first build. The testcase of the shared folders service passes with
  its new test ("Many waits for changes of the mappings in a row").
- `tpm`, the change at work: the VM which had a TPM 1.2 is started with
  a TPM 2.0, the log has "The permanent state found is the one of a TPM
  1.2, put aside as 'permall-tpm-1.2'", the guest finds the TPM 2.0, the
  firmware has measured into it, a PCR the guest extends has the value
  which follows, and a saved state keeps the PCRs. That is the half
  which upstream's code fails (run 504).
- `tpm`, the defect: at the start after that the VM did not start, and
  at no start after it: "NvramStore: 'TpmEmuTpms/permall-tpm-1.2'
  contains an invalid identifier", `VERR_INVALID_NAME`, "Failed to load
  the NVRAM store from the file". The NVRAM store takes any name from a
  driver when it writes, and when it loads its file it takes only names
  of letters and digits (`NvramStore::i_loadStoreFromTar()`,
  `NvramStoreImpl.cpp` 583 to 612). The two names of the change had a
  hyphen and a dot. I had read the functions the driver writes through
  and not the loader. A VM in that position has lost nothing, but it
  does not start until the entry is out of its NVRAM file, which no
  command does: worse than what the change repairs. Nothing of it was
  offered anywhere; the branch is local, and `scratch/main-next` on
  GitHub has it as a build branch only. The names become `permalltpm12`
  and `permalltpm20`, with the rule of the loader in a comment.
- The six other failed stages are the same file: the third round of
  `tpm`, `nvme2`, `ahci` and two phases of the runner part after them
  (`hdapos`, and `endpaused` with two stages) use the same VM, which no
  longer started. So this run tells nothing about
  the second NVMe controller and nothing about the SATA commands on a
  tree with the changes; both are for the next run. `nvrename` passes
  its eight stages again, as it starts with a variable store of its own.
- What the phase learns from it: the phase `tpm` keeps the NVRAM file of
  the VM as it finds it and puts it back at its end, so that a tree
  whose TPM code leaves a file the VM cannot load does not take the
  later phases with it (`meta` @ `c6597a3`).
- A lesson for the work here: before a change gives a store a new name
  or a new kind of entry, the path which reads the store back is read as
  well, not only the one which writes.

**Report 1066** (`fix/linux-uninstall-mime-umask` @ `e8afe6bb`, two
commits on `main` @ `9bdaee97`, merge request #17; not run). A report
of 2026-12-22 by another reporter: after the generic installer for
Linux was run with `uninstall`, every file of the shared MIME database
of the host was for root alone to read, and the desktop found the type
of no file any more. The report has the cause and a change of one
line. Read here against the tree and the released file of 7.2.24, all
three parts are as told: the self-extracting installer sets `umask
077` at its start (Makeself 2.7.1, line 7 of the file; the first 3000
bytes of it were fetched for that), `install.sh` sets `umask 022`
where it installs and not where it is called with `uninstall`, and
`uninstall.sh` runs `update-mime-database` with what it got. Report
522 of February is the same, with 7.2.6 and 7.0.14 on Debian, and had
taken it for a failure of that program; neither report named the
other.

The first commit is the reporter's change: the database is rebuilt in
a subshell with `umask 022`. The second is a line found while reading
the script: the test which decides whether "Uninstalling VirtualBox"
is told was of the name of a variable and not of its value, and never
true. Not changed and said so in the merge request: the uninstaller
does not run `update-desktop-database`, which the installer does.

Checked by reading and by `sh -n`. No run: no build of this work goes
through the generic installer (the builds for machines with real
hardware are not installed that way), and the budget for runs is for
the device. Told to upstream on 2026-12-22 as a comment on each
report: on 1066 that 522 is the same, that the three places are as
told, that the copy of the script in the installation directory does
the same for a root with such a umask, and where the branch is; on 522
that 1066 has the cause. Nothing was filed for the line of the second
commit by itself; the comment on 1066 names it.

**Issue 1012, the change** (`fix/nem-kvm-timer-deadline` @ `8cbc1493`,
two commits on `main` @ `9bdaee97`; not built, not run). Issue 1012 is
this work's own report of 2026-11-27 about the KVM backend of upstream:
the timers of a VM are served late, and a VM stops when its guest has
the timer interrupt come through the 8259A. Nobody of upstream has
answered it in 25 days, issue 1053 says why, and report 1018 of another
reporter, which named the same two causes and the same remedy on
2026-11-29, was closed by its author with no change following. So the
change was written here on 2026-12-22, where the decision of 2026-11-27
had been to leave that backend alone. It is for the fork, as a merge
request; upstream has the issue.

The first commit. The signal with which other threads get the thread of
a virtual CPU out of `KVM_RUN` stays blocked on that thread, and the
kernel lets it in for the time of `KVM_RUN` (`KVM_SET_SIGNAL_MASK`): one
which arrives between the look at the flags and `KVM_RUN` ends the
`KVM_RUN` and is no longer taken by a handler which does nothing. The
thread takes pending signals off itself afterwards. A sender sends none
while one of its own is pending, as a blocked real-time signal is
queued once for each time it is sent. A POSIX timer per virtual CPU
sends the same signal when the time the timer code told has passed; it
is set only when it is not set for that time or an earlier one.
`RTThreadPokeSignal()` is new in the runtime library.

The second commit. With the APIC in the kernel the backend handed every
interrupt of the PIC which it found in its run loop to the kernel with
`KVM_INTERRUPT`; the kernel has room for one, and its `EEXIST` to a
second was the guru meditation. Now the next one stays with the PIC,
and the interrupt window is asked for, from a hand-over until the
kernel has told that it takes one (`ready_for_interrupt_injection`). In
every other state the code does what it did.

What the change does not do, and says so in its messages: a thread
which sets a flag before the thread of the virtual CPU has said that it
runs the guest sends no signal, and the look at the flags before
`KVM_RUN` leaves out pending requests (the backends of upstream for
Windows and for Linux on ARM have the same look). With more than one
virtual CPU the threads which do not serve the timers are told 500 ms
whatever is due, and when one of them finds a timer due it sets the
flag of the serving thread without a signal, after which the look every
10 ms sends none either (the guard in `TMR3.cpp` of the development
line is for that). The kernel switches the signal mask at both ends of
each `KVM_RUN` under a lock which the threads of a process share.

Read three times on 2026-12-22 by a reader who did not write it, with
the sources of Linux 6.12 beside it (`x86.c`, `kvm_main.c`, `irq.c`).
The first reading: no hang and no lost wake-up, and ten things, of
which the weightiest were that a blocked real-time signal is queued
once for each time it is sent, and that the timer was set with a
system call before every `KVM_RUN`; both are in the change as it is
now (the flag of the senders, the remembered time of the timer). The
second: the first form of the second commit, which went by what the
kernel told alone, held an interrupt back in two states in which the
code before had woken a halted virtual CPU with it, so the member was
added which keeps the old way in every state but the one after a
hand-over. The third: nothing found in either commit; three lines of
comments were worded more exactly after it.

Read and not tried, found by the reader and then looked up by me in the
sources of VirtualBox and of Linux 6.12: EM takes an interrupt of the
PIC itself when it finds the flag set after it has served the timers
and the guest has its interrupts on (`TRPMR3InjectEvent()`), and the
backend gives that one to the kernel as an injected event
(`KVM_SET_VCPU_EVENTS`). By the code of the kernel such an event does
not make a virtual CPU runnable which has halted in the kernel
(`kvm_vcpu_has_events()`, `kvm_cpu_has_extint()`), where one handed
over with `KVM_INTERRUPT` does; and the backend sets the state of a
virtual CPU in the kernel when a saved state is loaded and for the
other processors at the start only. A guest which idles with HLT and
has its tick from the PIT through the 8259A alone would then stay
halted. No run has shown it: the guests of the simulation come up on
that backend. In the four minutes of the phase `intx` of run 497 EM's
way was gone 4 times and an event was found still pending in the
kernel on the way back 4 times (the counters `ExportPendingInterrupt`
and `ImportPendingInterrupt` of the VM). The change leaves that way as
it is and says so. The simulation has a phase for it now, `pictick`,
asked for by name with the part of that name: a guest with `nolapic`
on its command line, whether it comes up, whether its time goes on,
and the two counters. It has not run. The run of 2026-12-23 which
fetches the build of the 7.2 line is to have it too: that is the other
KVM backend, and tells whether such a guest comes up at all with this
firmware. Nothing of this is told to upstream before a run shows it.

Runs: `tests`, then `sim` with the parts `runner` and `pictick`, not
strict. `sim/run.sh` takes the tree for one whose backend enters the
guest with the deadline, by `timer_settime` in the x86 file of the
backend, so both rounds of the phase `devtime` count there. Not before
2026-12-25, for the budget. Whether the development line gets the
change is decided after these runs.

**Report 1057** (`fix/hda-position-buffer-upper-half` @ `ff481343`, one
commit on `main` @ `9bdaee97`). Not a request: a report of another
reporter, of 2026-12-17, with careful measurements. A Linux guest with
32 GB of memory and the emulated HDA sound device gets one to three
bytes changed at offset 32 to 35 of some pages while a desktop session
runs, seen in large files which are copied; not with AC97, not without a
desktop session. It was read on 2026-12-21, while a reader had the
change of that day, and the cause is in the source:

- `hdaRegWriteBase()` in `src/VBox/Devices/Audio/DevHda.cpp` sets the
  whole address of the DMA position buffer from the lower register when
  DPLBASE is written, so the upper half which DPUBASE had set is gone.
  `main`, `VBox-7.2` and `VBox-7.1` have the same line.
- The Linux driver writes DPLBASE and DPUBASE when the controller is set
  up, and DPLBASE once more, with the bit which switches the buffer on,
  when a stream is set up (`snd_hdac_bus_init_chip()` and
  `snd_hdac_stream_setup()`, read in the source of Linux on that day).
- From then on the device writes the position of every running stream to
  the address without its upper half, four bytes at eight times the
  number of the stream. The first output stream is number 4: offset 32.
  A guest with little memory has the buffer below 4 GB, where nothing is
  lost.

The commit builds the address from both registers, as the two places
which load a saved state do, and has an entry for the change log. It is
**not built and not run**: the simulation has no guest with a sound
driver. A device writing into another page of the same guest is nothing
a guest could not do to itself, so this was taken for a defect and not
for a matter for the security contact, and the comment went to the
public report:
<https://github.com/VirtualBox/virtualbox/issues/1057#issuecomment-7913684548>.
It says what was read, how the `VBox.log` of the VM tells (the two lines
`HDA: DP base (upper) set:` and `HDA: DP base (lower) set:`), the change,
and that nothing of it was run. A merge request in the fork comes after
a run which builds the branch.

**What was overlooked, and put right the same afternoon.** Only the
text of the report had been read, not its comments. The reporter had
written the same cause, the reason for offset 32 and the same change
there on 2026-12-18, three days earlier. The change is also upstream's
open pull request 1031 of 2026-12-03, made for issue 896 (sound which
stalls in a Linux guest with more than 4 GB), and a comment of
2026-12-08 on that issue has the cause as well. So the comment repeated
what was there. It was cut down at 14:03 UTC to what it adds, with a
line which says so:

- how a `VBox.log` tells, as above;
- why the writes go on after the driver has said `Invalid position
  buffer, using LPIB read method instead`: the driver reads elsewhere
  from then on and does not take back the bit which switches the buffer
  on, and the device writes for as long as that bit is set;
- that the way around it which the reporter named as not tested,
  `position_fix=1` for `snd_hda_intel`, holds by the source of the
  driver: `azx_bus_init()` sets `use_posbuf` only if a direction does
  not read LPIB, and without it neither `snd_hdac_bus_init_chip()` nor
  `snd_hdac_stream_setup()` writes the two registers (read in Linux
  `master` on that day, `sound/hda/common/controller.c`,
  `sound/hda/controllers/intel.c`, `sound/hda/core/`).

The branch of the fork has the change of pull request 1031 in other
words. It stays until upstream has merged that request, and goes with
the next sync after that. The rule from this: before anything is
written to a report of upstream, its comments are read and the open
pull requests and issues are searched for the function and the file
(the search of GitHub, `search/issues?q=repo:VirtualBox/virtualbox+…`).
For report 1055 that search finds nothing but the report, and its only
comment is the one of this work.

A phase of the simulation is written for it and has not run yet,
`hdapos` in the part on the runner. The guest, which has no sound
driver, writes the registers itself the way that driver does, with an
address above 4 GB and no stream running: the lower register, the upper
one, and the lower one again with the bit which switches the buffer on
(`sim/guest-init`, through `/dev/mem`). The log of the VM has what the
device took the address for after each write, and the phase looks at
the line after the third. It runs on a tree which has the change, told
by its source, and where a run asks for it by name (`hdapos` among the
parts), which shows what a tree without the change does and does not
count there. The scripts were gone through on 2026-12-21 with stand-ins
for VirtualBox and with log lines as the source has them, in seven
cases.

**Report 1055** (`fix/vmsvga-timestamp-query-reuse` @ `8123f865`, one
commit on `main` @ `9bdaee97`). A report of another reporter, of
2026-12-16, with a test program and a table: in a Windows guest with
VBoxSVGA and 3D acceleration, Direct3D timestamp queries which are used
a second time return the values of their first use, and new query
objects do not. Read on 2026-12-21:

- A timestamp query has no Begin. The driver of the Guest Additions
  sends an End for it each time (`vboxDXQueryEnd()` in
  `src/VBox/Additions/win/Graphics/Video/disp/wddm/dx/VBoxDX.cpp`).
- The device keeps a state for each query. `dxEndQuery()` in
  `src/VBox/Devices/Graphics/DevVGA-SVGA3d-dx.cpp` does something for a
  query which is active or idle, and nothing for one which has
  finished. The other kinds of queries leave that state with their
  Begin; `vmsvga3dDXBeginQuery()` returns at once for a timestamp query.
  So its second End is dropped, the status word in the memory shared
  with the guest still says succeeded, and the driver reads the old
  value.
- The backend for Direct3D 11 ends a query it has ended before like a
  new one (`vmsvga3dBackDXEndQuery()`), so nothing is in the way there.

The commit takes a timestamp query which has finished for one which was
not issued yet when its End comes, and has an entry for the change log.
`main` and `VBox-7.2` have the same code there. It was **not built and
not run** when the comment was written, and the comment
(<https://github.com/VirtualBox/virtualbox/issues/1055#issuecomment-7913985473>)
says so: no runner has a graphics card, and the build of the workflow
which has 3D acceleration is the one for packages. Since 2026-12-22 it
is compiled: the tests build compiles the changed file alone with the
switches of the 3D part (run 493, no warning in it), and the change is
merge request #16 of the fork. Not run in a guest still, and the
comment was left as it is. A guest getting an old value of its own
query is a defect
and nothing for the security contact.

### The 7.1 line and what the 7.2 line received after it (2026-11-20)

Upstream ended its support for 7.1 with 7.1.18 in April 2026. The
security updates it has published since then (July, August, September
and October 2026) are releases of 7.2 only. The public CVE database
(NVD, asked on 2026-11-20) has 62 numbers of Oracle for VirtualBox from
those four dates: 16, 21, 19 and 6, each naming a version of 7.2 as the
supported version affected and none saying anything about 7.1, which is
what "not supported" means and not that 7.1 is free of them. All have
the component "Core"; four are reached "via RDP", which on 7.1 is code
of the extension pack and not in the source tree. One more number of
that time, from another source, is about the PCnet device before 7.2.8;
that file is the same on upstream's 7.1 and 7.2 branches. Its 7.1 branch
in git went on
until 2026-09-25, with 115 commits after 7.1.18, most of them taken over
from the development line; the branches of this work for 7.1 are on the
head of that branch and so have them, which no release of 7.1 does.

What the 7.2 branch got from March 2026 on and the 7.1 branch did not
was looked up by the revisions the commits of both name, and each change
which is about code a Linux host runs was then tried on 7.1:

- Taken over to the 7.1 branch (`pci-passthrough-hotplug-7.1` @
  `ec8bcc46`; built in run 252, every changed file compiled for ring 3
  and for the kernel driver without a warning, the tests of the device
  pass; run in VMs on the branch with the KVM backend in run 254, where
  every check of the simulation passes with it): 25 changes as they are,
  to devices (VirtIO, USB, audio),
  the host services a guest talks to, the image formats (VMDK, VDI, GPT,
  ISO), the import of appliances and the console, two of them adapted in
  one place each; and r175241, with which the VMM keeps a device from
  reaching its own MMIO region by way of guest memory, 18 files, one
  place adapted. One further change was on the branch already under
  another revision. The commits list them with their revisions.
- Not taken:
  - Three changes to the execution engine in the kernel driver (r174867,
    r174869, r174871): 240 lines of the assembly which enters the guest,
    with a conflict, and nothing here runs that engine, so it could not
    be tried. They are for VMs on the kernel driver of VirtualBox, on
    which the device of this work does not run.
  - The move of the NAT library to the version of 7.2. 7.2 went from
    libslirp 4.8.0 to 4.9.5 and has changes of its own in it (r175239 is
    about code 7.1 does not have); the code around it differs between
    the lines by tens of thousands of lines, so the library cannot be
    exchanged. What its changelog lists under "Security" between the two
    versions was taken instead, see below.
  - What the source tree of 7.1 does not have: the remote desktop
    server and the USB webcam, card reader and network devices, which
    were in the extension pack then.
  - Windows hosts, the Guest Additions, the user interface, and the
    other libraries the tree carries, which a Linux build takes from the
    distribution.
- From the NAT library (added later on 2026-11-20): the four entries its
  changelog has under "Security" between 4.8.0 and 4.9.5, one of them
  with a CVE number of the library's own, and one fix which belongs with
  them, put into the copy of 4.8.0 as 7.2 has them in its copy of 4.9.5
  (urgent data of TCP, the header length of reassembled IP fragments,
  the length of IPv6 packets, OEM commands of NC-SI, the DHCPv6 reply).
  Built in run 256, where the copy of the library in the tree is what
  gets compiled, without a warning in a file which was changed, and run
  with a VM behind NAT in run 258.
- One more from Main, found on a second pass through what had been set
  aside by its subject line: r175077, with which the extra data of an
  appliance is imported only when the new import option `KeepExtraData`
  asks for it. Taken without its part for the user interface, which
  does not apply to 7.1 as it is and is not built here. The rest of
  that second pass was on 7.1 already under another revision, or about
  nothing but compiler warnings, or new features.
- A second pass on 2026-11-20, by the files and not by the commits: the
  sources of the devices on `backports-7.1` and on upstream's 7.2 branch
  were compared file by file, the lines about revision and copyright
  left aside (storage, bus, input, serial, VMMDev, VirtIO, audio, the
  TPM, USB, the PC devices, VGA and the smaller network devices, and
  outside of the devices the image formats and the host services; of
  the E1000, VMSVGA and the NAT driver only the history). What it
  showed:
  - Nothing among the changes since March 2026 which the first pass
    missed. The changes to graphics and to the firmware configuration
    device which 7.2 got from April to September are on upstream's own
    7.1 branch under the same revisions: upstream went on taking fixes
    to that branch after its last release of 7.1.
  - What 7.2 has beyond that is older than 2026 and was never taken to
    7.1 by upstream while it supported 7.1: the buffers of USB requests
    reworked (August 2025), the command buffer interface of the TPM
    reworked together with a change to how MMIO accesses of odd sizes
    reach a device (September 2025), a new variant of the E1000, the
    graphics device for 3D with DirectX 11, and many changes for
    compiler warnings. They are reworks of hundreds of lines which
    depend on each other and on the VMM of 7.2, not fixes which can be
    lifted out, and they are not taken here. This is the main reason
    why 7.1 with everything on these branches is still not what 7.2 is.
  - Taken: one check in the ACPI device, of the size of a table which
    the configuration of a VM names as a file, which on 7.1 was made and
    not acted on. Built in run 259.
  - The 2D video acceleration for guests, which 7.2 no longer has at
    all, is not in what is built here: `configure --build-headless`
    leaves it out on 7.1, in every run so far. `LocalConfig.kmk` has the
    switch (`VBOX_WITH_VIDEOHWACCEL`) as well since run 259, for whoever
    builds with the user interface; see [INSTALL.md](INSTALL.md).
- The KVM backend of the two lines compared (2026-11-20): the version
  for 7.1 is of 2025-11-03, the one for 7.2 of 2026-10-21, and its
  authors have published nothing newer. What the two patches add and
  remove was compared file by file: it is the same but for six files of
  the VMM and one register which upstream renamed between the lines, and
  a blank in a makefile. So the backend for 7.1 lacks no change which
  the one for 7.2 has, and the three changes of this work to the backend
  are on both branches.
- The same without the passthrough work: branch `backports-7.1`, nine
  commits on upstream's 7.1 branch (the 25 changes, r175241, the result
  of `Console::i_saveState`, the NAT library, r175077, the size check in
  the ACPI device, the testcase of the guest control service, and since
  2026-12-11 a multiplication and division in IPRT with the reference
  time count of the Hyper-V interface which uses it), which
  is merge request [#3](https://github.com/MarquisDeGris/virtualbox/pull/3)
  in the fork. It builds from nothing with its first five commits (run
  256); the sixth is built as part of the branch with the KVM backend
  (run 259), the seventh too (run 260), and the last two as part of
  `pci-passthrough-hotplug-7.1` and of the branch with the KVM backend
  (runs 470 and 471, see "What upstream has since October, merged"). Who
  is on 7.1 and does not want the passthrough work can take these alone.
- What has gone through what, on the branch with the KVM backend: the
  NAT library and the VirtIO network device with a VM behind NAT (runs
  258 and 259); the import of appliances with a VM exported and imported
  (run 259); the guest properties, the shared clipboard, the shared
  folders and the code the services share with the testcases of the tree
  (run 259); the guest control service with its rewritten testcase, the
  audio mixing buffer and the switch of the internal network with theirs
  (run 260); VDI with the disk of every VM of the simulation, VMDK with
  the appliance, and both with the testcases of the image formats (run
  260). Not gone through by anything here: the changes to drag and
  drop, to the host channel, to the HDA and SB16 devices, to VUSB and
  the USB capture, to GPT and ISO. The tree has no testcase for these
  which runs without a guest.
- For trying it: the simulation has a VM with a virtio network adapter
  behind NAT since then (an address by DHCP, a ping to the gateway, a
  file fetched from the runner and compared), which goes through the
  NAT library and the VirtIO network device; it passes on the branch
  with the KVM backend in run 258. A branch without an
  execution engine cannot run VMs in the workflow, so what is on
  `backports-7.1` is run as part of `pci-passthrough-hotplug-7.1-kvm`,
  which has the same commits.
- What this does not make of 7.1: the line which has what 7.2.22 has.
  Upstream does not say which change belongs to which of its advisories,
  the comparison goes by commit messages, and a change can depend on
  others in ways only its authors know. The line which gets the updates
  is 7.2. The branches of this work for 7.2 are on the newest state of
  that branch (after 7.2.22; upstream had nothing newer on 2026-11-20).

### The management and the review, 13 to 15 November

From 2026-11-13 to 2026-11-15 GitHub did not start workflow runs for this
repository: it had disabled the workflows of the fork, as it does to save
compute, after 215 runs in two days of which many failed on purpose. The
workflow is the only way this work gets built and tested. What follows was
written in that time, on `scratch/mgmt`, without a compiler, and reviewed
instead. The first build after it (run 216) found one mistake, a status
code which `VBoxManage` does not have, with all tests passing; run 217 is
the tree with that put right, run 218 the same with the sanitizers. It is
in the merge request as six commits since:

- The interfaces of the passthrough device are found at LUN 0 of the device
  instance, which is where Main looks for the interfaces of a device
  (`PDMR3QueryDeviceLun`); with a test.
- Host PCI addresses are ordered by their domain first
  (`PCIBusAddress::operator<`). With addresses from more than one domain
  the order was not a consistent one, and the configuration of a VM is
  built in that order. With a test.
- WP7, the management:
  - Hot-plug is switched on for a VM with the extra data item
    `VBoxInternal2/HostPCIHotPlug`. Main then gives the root port in front
    of each PCI device of the host the hot-plug capable slot and has the
    ACPI tables grant native hot-plug. The device has to be attached at
    guest address 01:00.0 or 02:00.0 and to be alone on that bus, so a VM
    has two such devices at most.
  - After the VM was created Main asks each passthrough device for its
    layout and stores it as extra data
    (`VBoxInternal2/HostPCILayout/<host address>`); it goes into the
    configuration at the next start, so the VM starts without the device.
  - `IConsole::plugHostPCIDevice`, `unplugHostPCIDevice` and
    `getHostPCIDeviceState`; `VBoxManage controlvm <vm> plugpci` and
    `unplugpci`, the state in `VBoxManage showvminfo`; man pages.
  - Main cannot be run in the test without hardware. What it does is
    part of the hardware test.
  - Changelog entries, and a topic for the security guide of the manual.
    The manual is not built by the workflow; the files are well-formed.

- A review of everything above and of the hot-plug code of WP5 and WP6:
  three independent readings, then each point checked against the code,
  and for the behaviour of guests and of the host kernel against the
  sources of Linux and QEMU. What it changed, with tests where the
  testcase reaches it, which makes it 55 tests and three random tests:
  - Root port: the attention button is pressed along with a device being
    put into the slot if that does not bring the link up. A Linux guest
    does not ask for being told about presence changes of a slot with a
    button and has the power of an empty slot off; it would not have
    noticed a device put into the running VM. The tests had a guest which
    asked for all events, there is one now which asks like Linux does.
  - Root port: the secondary bus reset of the bridge control register
    takes the link down for as long as it is set, which resets the device
    in the slot. Guests reset devices without a function level reset this
    way. A reset of the VM clears the bit.
  - Root port: all writes to its config space take the PCI lock. The
    guest comes with it, a reset of the VM and loading a saved state did
    not, while the device in the slot comes and goes on other threads.
  - Root port: if the device in its slot comes and goes, the port does not
    let the VM be built with anything else on its secondary bus. Main
    checks the same from the configuration (below); the port does not
    rely on that.
  - Passthrough device: a host which is short of interrupt vectors sets
    up none and tells how many it has. The device takes those instead of
    going without interrupts.
  - Passthrough device: taking the device out of the slot is one step for
    whoever puts a device in.
  - Passthrough device: INTx is raised on an EMT. The thread which waits
    for the interrupts did it and could wait for the PCI lock while the
    holder of that lock waited for the thread, which cost five seconds
    and the change of the interrupt setup the guest had asked for. INTx
    is lowered when the device cannot be the one raising it any more: the
    guest disabled it or uses MSI or MSI-X, the device was reset, or it
    is gone. INTx still does not work beyond the first interrupt (WP8).
    (Written on 15 November. It works since 2026-11-22, and the line is
    not left raised any more, see "INTx (WP8)".)
  - Passthrough device: an interrupt which the device raised under an
    earlier interrupt setup, and which nobody got around to, is no
    interrupt of the next setup or of the next device in the slot.
  - Passthrough device: a device which could not be let go of counts as
    still in use, so no state is saved. The time a guest was given for a
    device does not count for the next device in the slot.
  - Main: the check that the PCI device of the host is alone on its guest
    bus is made when all devices of the VM have their addresses, as some
    storage controllers and network adapters get theirs on guest bus 1
    and 2 as well. The VM does not start otherwise.
  - Main: hot-plug is a setting of the VM only, not of all VMs.
    `IConsole::unplugHostPCIDevice` waits for the guest in pieces, so the
    VM can be powered off while it waits.
  - `VBoxManage`: a host PCI address with a number which is out of range
    is invalid instead of standing for another device.
  - Looked at and left: a guest which has no MSI for the root port gets
    no slot events (the slot has no interrupt pin, see the decisions);
    memory of the device stays mapped in the VM process until the process
    ends, as before this work.

[HWTEST.md](HWTEST.md) has the procedure for the hardware test as a
draft.

What the review round wrote was read once more by three readers who had
not seen it, in place of the compiler and of a first test run: one for the
device code, one who went through every new and changed test step by step
against the code, one for Main and `VBoxManage`. None found anything which
would not compile, and the tests came out as written. What they did find
was looked at and changed:

- The interrupt eventfds are all emptied before an interrupt setup, not
  only as many as the setup has vectors, and they no longer make a reader
  wait. INTx is lowered before its setup is taken down, as that can fail.
- A check added in the first round is gone again: a port without the slot
  refusing the saved state of a port with one. It went by config space
  which the guest of such a port can write to, so a guest could have kept
  its own state from being loaded. A state which does not fit is refused
  by the passthrough device, which has a unit of its own in the state.
- The time a guest gets in `IConsole::unplugHostPCIDevice` counts from
  when it is asked. A mistake in the configuration of the PCI devices of
  the host ends the VM start with its message and without a release
  assertion. The message about a PCI bridge on the bus of the slot says
  what the bridge is there for.
- `VBoxManage`: the numbers of a host PCI address take no prefix, and
  `@` may follow the address only where a guest address can.
- A test which was there before could fail now and then (the reset count
  when the guest lets go of a device while another thread detaches it);
  it allows for both orders now.

That the readers found no mistake a compiler would have found, and that
the compiler then found one, in a line written after their reading, is
worth noting down: reading by somebody else is worth doing when nothing
can be built, and it is no build.

The six commits of the merge request for all of this, on top of the 27
it had: the interfaces of the device at LUN 0 (`98f2f08e`); the order of
host PCI addresses (`82a5f83b`); what the review changed in the root port
and the passthrough device, with the tests (`3c877103`); Main
(`f8ea63a1`); `VBoxManage` and its man pages (`e7fc29a1`); changelog and
manual (`3d9ea801`). The head is what was built and tested. The commits
before it were not built one by one, to keep the number of runs down; the
first three change the devices and their testcase only.

## Done

- WP0: reference build of unmodified upstream is green in CI: headless
  release build, 12.5 minutes, 871 compiler warnings in the unmodified tree.
  The build output of the base is cached; a test run takes about 100 seconds.
- WP1: test harness `tstDevPciVfio` (see below) compiles warning-free and
  passes against the unmodified device (run 9).
- WP2, part 1 (commits `778d8d88`, `eb637e18`):
  - interrupt setup tracked on the configuring side, derived in one place
    from command / MSI / MSI-X control registers; poller acknowledges mode
    switches by sequence number;
  - eventfds, poll array and the `VFIO_DEVICE_SET_IRQS` buffer sized by the
    vector counts of the device; devices with more vectors than supported
    are refused; the guest never gets more MSI vectors than the device has;
  - read-only bits of the MSI-X message control register are kept;
  - reset masks MSI-X vectors and brings the interrupt setup in line;
  - a passthrough device on the root bus gets the PCI helper pointer it
    needs for MSI-X delivery (it was only set behind a bridge).
- WP2, part 2 (commit `f31b5dda`):
  - the guest gets an MSI-X table and pending bit array of its own at the
    place where the device has them; the table of the physical device is no
    longer reachable by the guest;
  - memory BARs keep the size they have on the device and are made of
    segments which are mapped or trapped; the pages with the MSI-X table and
    pending bits are trapped, the rest of such a page is forwarded;
  - masked vectors become pending and are delivered on unmask (vector and
    function mask); the pending bits are read-only for the guest;
  - BARs which cannot be mapped (VFIO flag, sub-page size) are accessed
    through the device file descriptor instead of failing the VM start;
  - memory BARs are registered for the function they belong to.
- WP2, part 3 (commit `33ba49dc`):
  - capability lists may come in any order; the config space bytes each
    capability claims are tracked, so lists which loop and capabilities
    which overlap are refused at VM start;
  - the extended capability list is checked for loops and bad pointers;
  - a PCI Express capability of an unknown version is hidden.
- WP2, part 4 (commit `05617ea1`):
  - the MSI capability is emulated in the device with the layout the
    physical device has (32 or 64 bit address, with or without per-vector
    masking), so it never covers more config space than on the device;
  - per-vector masking with pending bits, delivery on unmask; the vector
    number goes into the message data when several vectors are enabled;
  - config space writes are taken apart by register: partial writes are
    merged with the current content, writes covering several registers
    reach each of them;
  - reset clears the MSI state.
- WP2, part 5 (commit `f3983a48`):
  - the guest memory is made available to the device when the VM is
    constructed: all of it, or the VM does not start and nothing stays
    mapped;
  - the guest cannot enable bus mastering on a device which has not got
    the guest memory;
  - mappings are removed explicitly when the device is destroyed;
  - the device requires the native execution engine (KVM), where guest
    memory stays at a fixed place for the life of the VM, and refuses to
    be constructed with another one.
- WP2, part 6 (commit `b27efb27`):
  - a device which does not answer reads as all ones and ignores writes on
    all guest access paths (I/O port BARs, legacy VGA ports and memory,
    memory BARs); no host error status reaches the instruction emulation;
  - the legacy VGA memory fill stays inside the video memory;
  - memory BARs are only mapped if they may be read and written;
  - config space handling settings replace each other instead of mixing;
    the device quirk for a config space range leaves capabilities alone;
  - no release assertion is left in the config space read path.
- WP2, part 7 (commit `cb26af23`):
  - the host address of a function has to be a PCI address before it is
    used in paths;
  - all file descriptors are close-on-exec;
  - the option for trapping memory BAR accesses is read where it is
    declared;
  - checks which are not system calls no longer take their status from
    errno;
  - the destructor only undoes what was set up.
- WP2, part 8 (commit `71037836`):
  - a reset of the VM first makes each function keep quiet (no interrupts,
    no bus mastering, no decoding), then resets it;
  - functions which cannot be reset on their own, as is common for devices
    with several functions like graphics cards, are reset through the bus
    they are on; if that is not possible either they stay disabled until
    the guest sets them up again;
  - when the guest clears the decode bits of the command register, the
    guest mappings of the BARs are removed before the device stops
    decoding;
  - trapped accesses to a memory BAR go through the device file, never
    through the mapping of the BAR in the VM process.
- WP2, part 9 (commit `f9f95548`): the documentation block of the device
  describes what is there now.
- CI has a `sanitize` flavor: the testcase, the device and the bus code
  compiled into it are built with AddressSanitizer and
  UndefinedBehaviorSanitizer; memory errors, leaks and undefined behaviour
  fail the run. All 29 tests pass with it (run 46).
- WP2, part 10 (commit `f4691957`): a function's MSI and MSI-X capability
  are taken once; further ones are left out of the guest's capability list.
  Found by the fuzz test with the leak check.
- T2 fuzz test (commit `680a21c5`): random device models (BARs, capability
  lists including broken ones, MSI and MSI-X layouts, extended capabilities,
  ROM, VGA ranges, devices without reset or IOMMU) with random guest
  accesses, interrupts, resets and a device which stops answering. Checked:
  the VM is constructed or nothing is left behind; guest memory mappings
  never change; no request to the kernel beyond the vectors and regions a
  function has; nothing left open or mapped afterwards. Model count and seed
  come from the environment, CI runs 2000 models, 20000 with sanitizers.
- The tests were checked against deliberate defects on throwaway branches:
  an unlimited MSI vector count is caught by its unit test (run 51); an
  off-by-one at the end of the MSI-X table was not caught at first (runs 52,
  55), which led to unit checks at the ends of table and pending bits and to
  the fuzz test aiming at such places; both now catch it (runs 54, 58).
- Harness (commit `7afa04ad`): the fake kernel has the legacy interface with
  container and group as an alternative; construction, guest memory mapping
  and its failure, BAR, MSI, reset, bus reset and descriptor inheritance are
  tested with it, and the fuzz test uses it for a part of its models.
- WP3 (commit `24515f86`): the host taking the device back.
  - the request and error notifications of VFIO are watched by a thread
    which works in every VM state;
  - a function the host wants back or reports an error of is taken out of
    service: guest accesses are answered locally (all ones, writes dropped),
    the device memory mapped into the guest is replaced in place by ordinary
    memory, the device file descriptor is replaced by one which refuses
    everything, which lets go of the device;
  - an EMT then removes the guest mappings; from there on the guest finds
    nothing where the function was;
  - other functions stay in service; a reset leaves such a function alone.
  - Not yet: asking the guest first when the host only asks politely. This
    needs the hot-plug slot of WP6; until then every removal is a surprise
    removal for the guest.
- WP4, first part (commit `f6a1395f`): saving the state of the VM and
  teleporting it are refused while a device is passed through, with a
  message for the user; loading a saved state into a VM which has the device
  is refused too. The second part (saving with an empty slot) comes with
  the hot-plug slot of WP6.
- WP5 (commits `2e543155`, `bd836fb5`): the guest side of hot-plug.
  - A PCI express root port configured with `HotPlug` has a slot for PCI
    express native hot-plug: power controller, attention button, the two
    indicators, hot-plug surprise; commands complete at once; slot events
    are signalled by MSI.
  - The PCI express capability of such a port has the access attributes of
    the specification (read-only, read-write, write-1-to-clear). Other
    bridges are unchanged.
  - While the link to the slot is down (no device, no power, link disabled)
    the guest gets no answer from what is behind the port.
  - A device which comes and goes registers with the port and is told about
    the link. The passthrough device does not do that yet (WP6).
  - Nothing new in the saved state; after loading, the guest is told what
    changed in the slot. A state of a port with another slot is refused.
  - ACPI: with the setting `PciExpressNativeHotPlug` of the ACPI device,
    `_OSC` grants the guest native hot-plug, PME, AER and the PCI express
    capability structure, and the PCI root bridge is a PCI express root
    bridge (`PNP0A08`). Without the setting nothing changes but a compatible
    ID being there.
  - Until WP7 both settings are extra data:
    `VBoxInternal/Devices/ich9pcibridge/<n>/Config/HotPlug` and
    `VBoxInternal/Devices/acpi/0/Config/PciExpressNativeHotPlug`.
- WP6, first part (commit `6176a66b`): the passthrough device behind a root
  port with a hot-plug capable slot is the device in the slot.
  - The guest switching the slot off, or disabling the link, disables and
    resets the device like a reset of the VM.
  - `pciVfioR3SlotDetach()` takes the device out of the slot: the guest is
    asked by the attention button and gets time to switch the slot off; if
    it does not, the device stays or goes the hard way, as the caller says.
    Nothing calls it yet (WP7).
  - The host wanting a function back: the guest is asked first if the
    device still answers and the slot is on, and gets `GuestReleaseTimeoutMs`
    (new setting, 15 seconds by default). An unplugged device, an error and
    a slot which is off empty the slot at once. The whole device goes and
    the guest is told that the slot is empty.
- WP6, second part (commit `defa244c`): `pciVfioR3SlotAttach()` puts the
  configured device into the empty slot while the VM runs.
  - The VM is built around the device it was started with (BARs, place of
    the MSI-X table, ROM, interrupts); a device which differs is refused.
  - The device file takes the place of the stand-in, the device memory is
    mapped where the guest mappings are, the config space the guest sees is
    put together anew; all functions or none.
  - The device starts out disabled and reset, the guest is told that the
    slot is occupied.
  - With the legacy interface the group stays with the VM while the slot
    is empty, so the host cannot use the device for something else.
  - Nothing calls it yet (WP7).
- WP6, third part (commit `949a5c03`): the VM can start without the device.
  - Each function can have a `Layout` node in its configuration which says
    what to build the VM from: BARs, ROM, interrupts, place of the MSI-X
    table. `pciVfioR3QueryLayout()` returns it for a VM which was started
    with the device; storing it is for the management to do (WP7).
  - If the device cannot be opened and there is a layout, the VM is built
    from it and the slot starts empty; `pciVfioR3SlotAttach()` puts the
    device in later if it matches.
  - Needs the hot-plug slot; all functions of a device are there or none;
    a device which is there at the start is what counts.
- A message of the PCI bus (commit `48f771d9`): a saved state which has a
  device with another vendor ID where the VM has one is refused with a
  message again. The message was given the IDs where its format takes the
  config spaces, so it could not be put together and loading did not get
  as far as refusing. Found by the tests of the fourth part of WP6.
- Loading a saved state leaves MMIO2 pages alone which are zero already
  (commit `2ef64145`, in PGM). The memory which keeps the place of the
  BARs of a device which is not there stays without host memory behind it
  when a state is loaded. The device testcase does not reach PGM, so this
  has no test of its own. Only a baseline build compiles it, which run 180
  did.
- WP6, fourth part, which is the second part of WP4 (commit `fb6dca3a`):
  the state of the VM can be saved and the VM can be teleported while the
  hot-plug slot is empty.
  - Refused while the device is in the slot, as before. With the slot
    empty, what an EMT has left to do about the device is done first and
    what the config space has of the device is cleared, so the PCI bus
    saves the same whether the VM was started with the device or without.
  - The saved state unit of the device has the layout the VM is built
    from. A state is only loaded into a VM which is built from the same.
  - If the VM which loads a state has the device, the device is taken out
    of the slot before anything is loaded and put back afterwards; the
    guest sees a device being plugged in. The reason is the memory: PGM
    reads all MMIO2 pages when it saves a state and writes to them when
    it loads one, and the BARs mapped into the guest are such pages. That
    has to be the ordinary memory keeping their place, never the memory
    of a device.
  - A device is put into the slot only while the VM is running or
    suspended, so not while a state is being saved or loaded.
  - One critical section for everything which is done about the slot
    being empty. This also closes two gaps of the second part for VMs
    with several virtual CPUs (the EMT part of a removal running next to
    a device being put in, or twice at the same time).
  - If ordinary memory cannot be put into the place of device memory when
    a device is let go of, no state is saved or loaded until the next
    device was put in and taken out.
  - Limit: a live save (teleportation, snapshot of a running VM) has PGM
    scan the memory keeping the place of the BARs in every pass, which
    takes time and bookkeeping memory in proportion to the size of the
    BARs.
- WP6, fifth part (commit `80a60fc9`): an interface for whoever manages the
  VM, `PDMIPCIPASSTHROUGHPORT` in `include/VBox/vmm/pdmifs.h`, which the
  device has on its base interface.
  - It tells whether the device is in a hot-plug capable slot, whether the
    PCI device of the host is in the VM and whether the guest can reach it;
    it puts the device into the slot and takes it out.
  - It tells the layout of a function as values with the names they have
    in the configuration. The management stores them and puts them into
    the configuration as they are, without knowing what they mean.
  - The tests get at the device through it, the way the management does.
- Interrupts after the VM was suspended and resumed (commit `07cbc95b`):
  the thread waiting for the interrupts of a function is entered anew each
  time the VM gets going and put together what to wait for only when the
  interrupt mode had changed. After a suspend and resume, which is also
  what a snapshot does, the interrupts of the device no longer reached the
  guest. The driver has had this all along; the random test below found
  it.
- WP6, sixth part (commit `c5cc9847`): a random test for the device in the
  slot. Guest, management, host and VM do things in random order: accesses,
  devices which come and go in every way there is, another kind of device
  plugged in, resets, suspending, saving and loading states. After each
  operation it checks what has to hold whatever happened, among it that a
  device in the slot is reached by the guest and gets its interrupts
  through. One case it does not get to has a test of its own: a state is
  loaded while the host waits for the device.
- Gap list G1 to G8 and the plan in `PLAN.md`.

## Test evidence

Each new test was run against the device without the fix it belongs to: one
by one before the fix up to run 215, the tests of the review together and
afterwards (run 219).

| Test | Before the fix | With fixes (run 217) |
|------|----------------|---------------------|
| Construct, config space, BAR, DMA map, destruct | pass; with the DMA mapping expectations of part 5: fails, 3 checks (run 33) | pass |
| MSI delivery | pass | pass |
| MSI vector count (all Multiple Message Enable encodings) | fails, then the process aborts (run 15) | pass |
| MSI-X, 64 vectors, dedicated BAR | fails, 8 checks (run 15) | pass |
| MSI-X, table and PBA inside a BAR with device registers | fails, 9 checks (run 20) | pass |
| Two functions, each with a memory BAR | fails, 3 checks (run 20) | pass |
| BAR which can not be mapped | VM construction fails (run 20) | pass |
| Capability list from high to low offsets | VM construction fails (run 26) | pass |
| Capability list which loops | pass | pass |
| Extended capability list which loops | never finishes (run 26) | pass |
| 32-bit MSI without masking, followed by another capability | fails (runs 23, 29) | pass |
| MSI with several vectors and per-vector masking | fails, 4 checks (run 29) | pass |
| Config space writes of all widths | fails, 9 checks (run 29) | pass |
| Reset with MSI enabled | fails, 1 check (run 15) | pass |
| Reset with MSI-X enabled | fails, 3 checks (run 15) | pass |
| Unknown device node | pass | pass |
| Execution engines without fixed guest memory | fails, 6 checks (run 33) | pass |
| Guest memory can not be made available to the device | fails, 10 checks (run 33) | pass |
| I/O port BAR, device which stops answering | fails, 3 checks (runs 37, 38) | pass |
| Legacy VGA ranges of a graphics device | fails, 8 checks (runs 37, 38) | pass |
| Device quirk for a config space range, with and without a capability in it | the process aborts (run 37) | pass |
| BAR which can not be written | the process crashes (run 38) | pass |
| File descriptors are not inherited by child processes | fails, 1 check (run 42) | pass |
| Memory BAR with all accesses trapped on request | fails, 1 check (run 42) | pass |
| Device without IOMMU, device which is not PCI | pass | pass |
| Host address which is not a PCI address | fails, 10 checks (run 42) | pass |
| Guest mappings are gone before the device stops decoding | fails, 2 checks (run 44) | pass |
| Reset of functions which can not be reset on their own | fails, 2 checks (run 44) | pass |
| Trapped BAR accesses do not need the mapping of the BAR | the process crashes (run 44) | pass |
| MSI and MSI-X capability more than once | fails, 8 checks, and leaks memory (run 64) | pass |
| Random device models and guest accesses | found the above (run 57) | pass |
| Legacy interface with container and group | not run against older states | pass |
| The host takes the device back while the VM runs | fails, 26 checks (run 81) | pass |
| Device taken back before power on, device error | fails, 16 checks (run 81) | pass |
| The host takes the device back while the guest is busy with it | fails (run 81) | pass |
| Saved state is refused | fails, 8 checks (run 87) | pass |
| Root port: registers of the hot-plug slot | new feature; deliberate defects are found (runs 92, 95, 98, 99) | pass |
| Root port: slot events and interrupts | new feature; deliberate defects are found (runs 92, 94, 97) | pass |
| Root port: device in the hot-plug slot | new feature; deliberate defects are found (runs 93, 97) | pass |
| Root port: hot-plug slot and saved state | new feature; deliberate defect is found (run 96) | pass |
| Root port: random guest accesses and slot events | new feature; deliberate defect is found (run 98) | pass |
| Hot-plug slot: the guest switches the slot off and on | new feature; deliberate defect is found (run 105) | pass |
| Hot-plug slot: the device is detached | new feature; deliberate defects are found (runs 106, 108, 114) | pass |
| Hot-plug slot: the host wants the device back | new feature; deliberate defects are found (runs 107, 108, 109, 115) | pass |
| Hot-plug slot: a device is put into the slot | new feature; deliberate defects are found (runs 120 to 126, 130) | pass |
| Hot-plug slot: the VM starts without the device | new feature; deliberate defects are found (runs 133, 134, 136 to 139, 141, 142) | pass |
| Hot-plug slot: saved state with the slot being empty | new feature; deliberate defects are found (runs 167 to 169, 171, 172) | pass |
| Hot-plug slot: saved states which are refused | new feature; deliberate defects are found (runs 166 to 168, 170 to 179) | pass |
| Hot-plug slot: a state is loaded while the host waits for the device | a deliberate defect which went unnoticed before (run 211) is found (run 214) | pass |
| Hot-plug slot: the interface for the management | new feature; deliberate defects are found (runs 185 to 192) | pass |
| Interrupts after the VM was suspended and resumed | fails, 14 checks (run 202) | pass |
| Hot-plug slot: random operations with devices coming and going | new test; found the interrupts lost after suspend and resume (run 195); deliberate defects are found (runs 207, 215) | pass |
| Order of PCI addresses | not run without the change | pass |
| Interrupts with a host which is short of vectors | fails, 3 checks (run 219) | pass |
| INTx: raised for the guest and lowered again | fails, 12 checks (run 219) | pass, until 2026-11-22. The test "INTx: a pulse for each interrupt, and the device is asked for the next" took its place then, with the device changed; that one passes and was not run against the device as it was |
| INTx: raised while the guest changes the interrupt setup | fails, 7 checks (run 219) | pass |
| Root port: a device is put into the slot of a guest going by the attention button | fails, 9 checks (run 219) | pass |
| Hot-plug slot: interrupts of a device which was taken out | fails, 3 checks (run 219) | pass |
| Root port tests which got new cases with the review (slot events, device in the slot, saved state) | fail with 56, 2 and 1 checks (run 219) | pass |
| Random device models and guest accesses, with the mock taking the PCI lock for an interrupt line like PDM does | runs into the time limit (run 219): each INTx raised while the guest changes the interrupt setup costs five seconds | pass |
| ACPI table: hardware ID of the root bridge and `_OSC`, executed with the ACPICA tools | without the change: ID and `_OSC` as before (first half of the check) | pass |

## Test harness (WP1)

One testcase binary, `tstDevPciVfio`, built with `VBOX_WITH_TESTCASES` on
Linux only:

- compiles the real `DevPciVfio.cpp`, `DevPciIch9.cpp`, `MsiCommon.cpp`,
  `MsixCommon.cpp` into the test, so guest config accesses run through the
  real ICH9 bus code;
- `tstDevPciVfioPdm.cpp`: a focused mock of the PDM device helpers these
  files use: CFGM tree, I/O port / MMIO / MMIO2 registries with map state and
  a guest access dispatcher (ECAM for config space), PCI bus registration,
  interrupt log, PDM threads on IPRT threads, VM reset, suspend and resume,
  the VM state. Saved states are saved and loaded for real, the way SSM
  does it: preparation, the data of each unit as a stream of typed items,
  completion, with a unit standing in for PGM which reads every MMIO2 page
  when saving and writes to every one when loading. A test can change an
  item of a state or take a unit out. Unimplemented helpers trap;
- `tstDevPciVfioKrnl.cpp`: a fake VFIO/IOMMUFD kernel in the test process,
  reached through linker `--wrap` of `open`, `close`, `ioctl`, `pread`,
  `pwrite`, `mmap`. Regions are backed by a memfd, interrupts by real eventfds, so
  the device's own poller thread and mappings run unmodified. Tracks open
  descriptors and DMA mappings for leak checks, can fail one ioctl on demand,
  can make a device "gone", and can fail or announce the mapping which puts
  ordinary memory into the place of device memory;
- `tstDevPciVfio.cpp`: the tests.

The root port (`ich9pcibridge`) in front of the device is part of the
harness since WP5, saved states since the fourth part of WP6.

## Next

1. The hardware test ([HWTEST.md](HWTEST.md)), which needs a person with
   the hardware. The merge request is marked ready for it;
   [INSTALL.md](INSTALL.md) says how to build and install.
2. With every change to the code: the simulation next to the tests and
   the sanitizers, with `sim_strict: yes` or `linux` once its scripts
   have been through a run as they are.
3. Done on 2026-11-19: the sanitizers on `f563e7f8` (run 233), and the
   two commits which are not about the device are in the merge request,
   with its description and HWTEST.md saying what they are for.
4. The maintenance branches, see "The maintenance branches": the work is
   on 7.2 and 7.1 as far as it goes there without KVM. Both build and
   their tests pass (runs 238 and 246), also with the sanitizers (runs
   262 and 263). Nothing is left of this item.
4a. Whether the hosts this is meant for can run VMs with KVM, or only
   with the VirtualBox kernel driver: not answered yet. Since 2026-11-20
   the work goes on as if they can, on the word of who this is for and
   until the answer is there (see the decisions). The branches with the
   KVM backend are what it goes on with then.
4b. The branches with the KVM backend of Cyberus Technology: 7.2 runs the
   simulation with the device (run 248), and so does 7.1, with all
   checks of the Linux guest (run 251). On both every check passes with
   the change to the backend about the Hyper-V registers in a saved
   state (runs 253 and 254), on 7.1 with what was taken over from 7.2.
   Done since: `backports-7.1` builds (run 256), the 7.1 one has run
   with the NAT library and a VM with a network (run 258), and the
   three branches have their merge requests in the fork (#2, #3, #4).
   Run 259 was the first with the size check in the ACPI device, with
   the testcases of the host services, with an appliance exported and
   imported, and with Windows in a VM with a TPM 2.0: all 172 checks
   pass, and run 260 built the rewritten testcase of the guest control
   service and ran 16 testcases of the tree, which all pass. Run 261 had
   the same checks on the branch for 7.2, on an AMD processor, which the
   VMs with a device had not run on since the changes about the
   register: all 172 pass. Runs 262 and 263 had the sanitizers on the
   branches without the backend. Nothing is left of this item which a
   run of the workflow can show; what is left is in items 1 and 5.
4c. A device with more than one function in the simulation, since
   2026-11-21: what this work is for is a graphics card, which is a
   device of several functions, and the simulation had a device of one.
   A part of its own (`mfhost`) has two NVMe controllers at one address
   behind the root port, in one IOMMU group, and goes through both
   functions passed through together, the device of two functions in
   the slot (taken out with the guest asked, put in by naming either
   function, taken by force), a start without it, a device of which one
   function is not to be had, a saved state, and the host taking both
   functions back. Its first run, 264 on the branch for 7.2 with the KVM
   backend, passes all of it: 59 checks, and so does run 265 on the
   branch for 7.1, which also has Windows with such a device (part
   `mfwinhost`, 41 checks, all pass). A phase about functions which the
   host cannot reset by themselves came with run 265 and showed what
   the root port of the simulated host does not do; with the port
   changed, run 266 on the branch for 7.2 passes all of it, 284 checks:
   the reset of the bus with the Linux guest, and Windows with a device
   of two functions which can only be reset together, and run 267 on
   the branch of the merge request passes the part with the Linux
   guest, 169 checks in all, and run 268 on the branch for 7.1 has the
   reset of the bus passing with the Linux guest. Windows with
   functions which can only be reset together on the branch for 7.1,
   where Windows did not get through its start in run 268 (see 4d),
   passes since run 437 of 2026-12-05 (the part `mfwinhost`, 89
   checks).
4d. Windows which does not get through its start in the VM inside the
   virtual machine standing in for a host, on AMD processors: once in
   run 265, three times out of three in run 268 (the branch for 7.1
   with the KVM backend), and since then in runs 278, 284, 332, 421
   and 429, in the last of them eight times out of eight. The parts
   which have Windows there are left out on the three AMD processors
   the runners have had (EPYC 7763, 9V74 and 9V45; the third since
   2026-12-04), so they tell something on runners with an Intel
   processor only. Run 268 measured what goes on: the guest
   leaves for the kernel 6300 times a second for 380 timer interrupts
   a second, which at that depth of virtualization is all the time
   there is. That is the simulation, not the device. Open: why a start
   gets through on such a processor sometimes (twice so far), and what
   the numbers are for a start which works; every start tells them from
   here on. Should the stop of run 251 come again, the same counters
   are read there.
5. Windows where the drive is: passed in runs 250, 253, 254, 258, 259,
   261 and 266 (and with the device of two functions in runs 265 and
   266) and stopped after the first removal in run 251, on the
   branches with the backend of Cyberus Technology; run 261 had an AMD
   processor, the others Intel ones. Every run on such a
   branch goes through it again and tells what the VM shows of the guest
   when it stops; until it is understood, the hardware test is where a
   Windows guest letting go of a device counts.
6. The two slow VMs of run 231: every VM reports its pace now; the next
   slow one is looked at.
4e. INTx (WP8), see "INTx (WP8)" above: done on 2026-11-22. It is on
   every branch of a merge request about the passthrough work, read by
   a second reader, built and tested on all three lines, and run in the
   simulation with a Linux guest and with Windows, neither using MSI
   (runs 269 to 283). Left for the hardware: a real device with INTx.
   Not planned: seeing the new test fail on the device as it was.
4g. Machines with real hardware, see the section of that name: waiting
   for a first inventory on `hw-results`. What can be prepared without
   it is there: the build to fetch and the scripts up to a first test.
   After a first result: a test with a guest which has a driver for the
   card, and a build with emulated 3D for the tests of that.
4f. Requests from the tracker of upstream, see the section of that
   name: 798 and the manual text for 674 and 904 are merge requests,
   and so are 944 (the setup of the firmware) and the report 996 about
   the manual, since 2026-11-27 request 580 (the KVM interface
   without its clock), since 2026-11-28 request 979 (the terminal
   emulator of a Debian system for the installer of the Guest
   Additions, merge request #11), and since 2026-12-03 a text for the
   manual about the time in the logs, which requests 390 and 131 are
   about (merge request #12).
   Request 402 (the IPv6 addresses of a guest among its guest
   properties) is written for Linux guests since 2026-12-15, on the
   branch `feat/guestinfo-net-ipv6`, and is merge request #13 since
   2026-12-21: read by a second reader, built, and its testcase
   passes (run 487), see the table of the requests. The workflow has
   the lines for it since 2026-12-18, in the step with the testcases
   of the tree: on a tree which has the testcase `tstVMInfoIfInet6`
   it is built and run, with its output at the level which tells the
   addresses it read, and the two files of the service which have the
   code are compiled alone. A tree without the testcase does nothing
   of it. Run 487 was the first with these lines, and both did what
   they are for. No guest has run the service with the change: the
   workflow builds no Guest Additions and the simulation has none in
   its guests.
   What could follow, each small and to be tested without a graphics
   card: other requests about `VBoxManage` and about settings. The two
   large ones about 3D are not planned.
4h. A device with gigabytes of memory, see the section of that name:
   done in the simulation on 2026-12-04. A Linux guest and Windows
   place such a device in the slot at their start, after it was taken
   out and put in, and in a slot which was empty when they started,
   also where the port has less than the device needs and the guest
   has to give it more, which is so on a host whose processor has 39
   bits of physical address (runs 421, 423 and 424). The parts
   `pmrhost39` and `pmrwinhost39` are in the flavor `allsim`. The one
   check of run 424 which read a line too early passes since (run
   425). Left: real hardware, where a graphics card has regions of
   more kinds. BIOS firmware stays outside, see the decisions.
7. Not planned for now: T3 (see the test tiers), events in the API for a
   device coming and going, and a device pulled without notice in the
   simulation, which the port it emulates cannot do. A device error in
   the simulation is done since 2026-11-24, with a device of one function
   and of two, see "An error of the device, in the simulation", and so
   is the device leaving the host and coming back by the host's own
   hot-plug, see "The device leaves the host and comes back, in the
   simulation". Both have run with a device of two functions and with
   Windows as the guest (runs 336, 337 and 343), and the unplugging
   on all three lines (runs 342, 344 and 345). A device which is
   plugged in again after an error is left for the hardware: no port
   of the emulator the runner has takes one then (runs 345 and 346).
   The part with the drive behind a switch (`swplughost`) passes since
   run 348, is a default one, has passed on all three lines (runs 348,
   350 and 352) and with the other nine parts in one run (run 349).
   The commit which has the testcase wait for the slot is on all five
   branches (runs 352 to 354). Nothing of this is left for the
   simulation; the plugging in after an error is for the hardware.
7a. From the second reading of 2026-11-25, see "A second reader for
   four later commits": the device waits with the PCI lock where a
   function goes away for the guest, and lets go of the lock of its slot
   before it tells the VM that a live state is refused, on all five
   branches. Left, and not urgent: with the KVM backend of upstream, the EMT for the timers
   could be notified at the first tick at which the flag is found set
   and not at the second, which halves a delay of 10 to 20 milliseconds
   for timers another EMT found expired. That is a change to the timer
   code and wants runs with guests of several CPUs on that backend; the
   branches for use have another backend, which does not go that way.
   Seen on 2026-11-27 with request 580: that backend does not enter the
   guest with the deadline of the next timer at all, so the tick is what
   serves every timer of a device there. See "Request 580" under
   "Requests from the tracker of upstream". Told to upstream on
   2026-11-27, issue 1012. A change for it was written on 2026-12-22,
   see "Issue 1012, the change" there; what is named first here, the
   notification at the first tick, is not part of it.
7b. From the reading of Main and the root port of 2026-11-25, see "Who
   waits for whom, in Main and in the root port": two changes to Main,
   which is code of upstream, on all five branches, after which the VM
   process ends and VirtualBox knows that the VM is off when a frontend
   is told to end with a device of the host in the VM. Left, and listed
   there: what the readers found and what was not changed. The
   simulation with these changes ran on the development line (run 381),
   and both things were shown with upstream's code alone (run 380) and
   told to upstream (issue 1009). The simulation ran with these changes
   on the 7.1 line as well (run 382), and with the sanitizers on the
   7.2 line (run 383).
7c. From run 389 of 2026-11-27, see "A drive which Windows does not
   start after an error the host takes for fatal": after such an error
   the device of a drive and an audio controller came back to Windows
   as a device it could not start, once, and the kernel of the host
   found the command register of the function empty when the device
   was opened again. Open: whether the device loses its memory
   addresses on the host when VirtualBox lets go of it before the
   kernel has reset the bus; the simulation has a check for it since,
   in both phases with an error. Run 394, the part again, passes with
   the addresses in place, so the case which fails has not been seen
   with the check yet: once in three runs of the part so far. Done the
   same day, without waiting for it: the machine which stands in for a
   host resets the bus by hand while nobody has the device, which is
   what the reading comes to, and a device which is awake then is left
   without its addresses and is dead to a guest (run 397); and the
   device tells a function none of whose BAR registers has an address
   when it opens it, and refuses it with a message which says what
   gets the addresses back, on all five branches (run 399).
7d. Done on 2026-11-27, see "Holding on to the device" in the section
   named under 7c: a device the host reported an error of is held on
   to with the guest cut off from it at once, until its time is up and
   it answers, and is let go of then, which is when what it had is put
   back. The questions asked here have their answers there and in the
   decisions of that day: two seconds and a look at the device, the
   host gets a device it asks for without waiting, and no device goes
   into the VM meanwhile. Two readers, three versions, on all five
   branches (runs 405 to 411). The reading of the kernel for it found
   that a device which was pulled could not be told from one which is
   there, which is the second commit.
7e. Left of 7d. Done on 2026-11-28: the random test of the slot runs a
   second time with a device held on to after an error, see "The
   random test with a device held on to" in the section named under
   7c (run 412). Done on 2026-12-04: the destructor waits for the
   watcher thread for as long as it takes, and the reading for it
   found that a device which goes while a VM is being destroyed could
   end the VM process, which is changed on all five branches, see "The
   end of a VM, and a device which goes at that moment". Done on
   2026-12-05: the simulation has the host ask for its device in the
   moment a VM is powered off or destroyed (the phase `offremove`,
   runs 438 to 445, on all three lines and once with the whole tree
   built with the sanitizers), and with a KVM backend the interrupt the change
   prevents ended no VM process there. Left, and not
   planned for the simulation: a port which takes its link down by
   itself on an error is in no test with a kernel, as the port the
   simulation has does not do that, so it is for the hardware; and the
   watcher thread waits with the lock of the slot for an EMT the
   kernel keeps waiting, which is a wait and ends with the kernel's.
8. Done on 2026-11-24: a register of a function which went out of
   service a moment ago is answered from what is kept of the function,
   and no line is written, see "The device does not ask a function
   which is out of service" under "VMs with the sanitizers". The build
   for a machine with real hardware has the change (run 321), and the
   simulation has fetched and used that build (run 322). Nothing is
   left of this.
9. From 2026-12-05, see "A reading of the whole device for security":
   two readers read all of the device as it is, one for what comes
   from the guest and the device and one for threads, locks and
   lifetimes. Six commits came of it, each with its test, read by a
   third reader and built with the sanitizers (runs 449 to 451). The
   simulation has run with them on all three lines (runs 452 to 460),
   and the branches of the merge requests are at them since 2026-12-11.
   Left: a build of that for a machine with real hardware, and what the
   readers noted and what was not changed, which is listed there.
10. From 2026-12-11, see "The host going to sleep with a device in a
   VM": what a sleep of the host does to a device in a VM was read in
   the sources, and the part of it which is to be had without a sleep
   runs in the simulation (the phases `hostreset` and `hostsleep`, runs
   473 and 474).
   [INSTALL.md](INSTALL.md) has a section about it and
   [HWTEST.md](HWTEST.md) asks for it in part L. Left for after that
   part of the hardware test: whether the device is to act on a sleep
   by itself, by going out of the slot and coming back, and for which
   kinds of device. Both rounds of the phase `hostsleep` have run with
   Windows as the guest since (the part `sleepwinhost`, run 476 of
   2026-12-14), and the second does not leave Windows with its device,
   see item 12.
11. From 2026-12-13 and 2026-12-18, see "What upstream has since
   2026-12-12, not merged" and "Release 7.2.24 of upstream": upstream
   is at `9bdaee97` on `main` and at `a6196b10` on `VBox-7.2`, which is
   its release 7.2.24: a newer OpenSSL, and fourteen changes to
   devices, an image format, the import, the RDP server and the VMM.
   Every merge is without a conflict. For the 7.2 lines the merge is
   made on branches of their own (`scratch/up7224-72` and `-72kvm`,
   2026-12-18), and the simulation passes on the one with the KVM
   backend (run 484: 581 of 584 checks pass, none fails, 3 are left out
   as before). The branch of the merge request for that line is at
   that head (`44d31378`) since 2026-12-21, after the run with Windows
   for the change to the port (run 488), and the fork's copy of
   `VBox-7.2` is at upstream's head. The three other merged heads were
   built the same day and their testcases pass (runs 489 to 491), and
   the branches are moved: `pci-passthrough-hotplug-v1` @ `dab7c2a3`,
   `-7.2` @ `3ac1f36b`, `-7.1` @ `01d2f4e2`, and the fork's copy of
   `main` is at upstream's head. For the 7.1 lines: two commits with
   the eleven of the fourteen changes which have code there, written
   and read, built and with the testcases of the tree passing (run 486
   of 2026-12-21); the one file of the eleven which is not part of a
   build without a user interface compiles when it is compiled alone
   (run 489). They are on `backports-7.1` and on
   `pci-passthrough-hotplug-7.1`. Open: the simulation on the 7.1 line
   with the KVM backend (`scratch/up7224p-71kvm`), after which that
   branch is moved, and a run of the simulation on the development
   line, which has had none with the release or with the change to the
   port. Upstream's two heads are not built by themselves.
12. From 2026-12-14, see "With Windows as the guest" under "The host
   going to sleep with a device in a VM": a device which is taken out
   by force and put in while the VM is paused leaves Windows without
   it. The slot tells of a pressed button, a device gone and a device
   there all at once then, which no slot of a real machine does unless
   somebody is that quick. Written on 2026-12-14, with a test of its
   own and a reader, see "The port tells of one thing after the other"
   in that section: a removal by force takes back a press of the
   button which the guest has not taken note of, and a device which is
   put in while the guest has not taken note of the last one going is
   shown to the guest two seconds after it has. The testcase passes
   with it (run 477, branch `scratch/slot-holdback-72kvm`). What was
   open after that, in this order: the part `sleepwinhost` once more
   and the phase `hostsleep` with the Linux guest, which goes through
   the same code; the same change on the other lines; the branches of
   the merge requests; INSTALL.md, section 7, and part L of HWTEST.md,
   which told of this way as one which does not work with Windows. Of
   it the runs, the branch for 7.2 with the KVM backend and the two
   texts are done on 2026-12-21, see the end of this item. The small
   thing left from the reading, a press which the port drops starting
   the ten seconds in which the passthrough device does not press
   again, is written as three commits on top
   (`scratch/slot-press-72kvm` @ `6f169830d6`), read by two readers.
   The run with the simulation takes that branch:
   every flavor but `baseline` builds the testcase and runs it before
   anything else, so one run shows both. It was planned as one run with
   the parts `win`, `sleepwinhost` and `errhost`, about an hour with
   one build (38 minutes for the first two in run 476, 31 for the last
   in run 474). Three starts of it on 2026-12-15 each got a runner with
   an AMD processor and were ended in their first seconds (runs 478 to
   480), and after three such the budget lets no run start on that
   day: nothing was built then. Since then it is two runs, see the
   decision of 2026-12-15: the part `errhost` first, which needs no
   kind of processor, builds the three commits and runs the test, then
   the parts `win` and `sleepwinhost`, tried at most three times on a
   day. Nothing was started on 2026-12-16 and 2026-12-17. The first is
   done (run 481 of 2026-12-18): the testcase passes with the three
   commits, and all 145 checks of the simulation pass, 48 of the part
   `runner` and 97 of the part `errhost`. The second got a runner with
   an AMD processor three times on 2026-12-18 and was ended at its
   start (runs 482, 483 and 485), so no further run was started on
   that day. With the three starts of 2026-12-15 that is six in a row.
   Two starts within a minute of each other got the same kind of
   processor both times (runs 478 and 479, 482 and 483), so the tries
   are hours apart from now on. The hour of the day tells little: of
   the earlier runs whose logs name their processor, 123 had an Intel
   one and 93 an AMD one (a start which was ended at once leaves no
   log and is not among them), and the six starts were at hours of
   the day at which earlier runs had got both.
   No run was started on 2026-12-19 and 2026-12-20. The first start of
   2026-12-21 got a runner with an Intel processor (run 488): Windows
   has its device after it was taken out by force and put in under the
   paused VM, as one which came anew, and reads from it. 125 checks
   pass and 1 fails: the first read after the host reset the device
   under the VM, which failed in run 476 as well and is the driver of
   Windows telling a program of an error once. The ten parts with the
   Linux guest pass with the change, on the head which has release
   7.2.24 merged as well (run 484). So the change is part of the merge
   request for 7.2 with the KVM backend since 2026-12-21
   (`pci-passthrough-hotplug-7.2-kvm` @ `44d31378`, with release
   7.2.24), and INSTALL.md, section 7, and part L of HWTEST.md tell of
   it. The six commits are picked onto the four other lines as
   branches (2026-12-14 and 2026-12-18): no conflict, and the same
   change on each, since the port and its test differ between the
   lines in nothing the change touches. Three of the four are built,
   the testcase passes on each with its 76 tests, and their branches
   are moved (runs 489 to 491 of 2026-12-21, see item 11). Open: the
   7.1 line with the KVM backend, after a run of the simulation; a run
   of the simulation on the development line; and a build for machines
   with real hardware of the new head of the 7.2 line with the KVM
   backend, as run 468 made one of the head before, with a run which
   fetches it as run 469 did.

## Decisions

| Date | Decision | Reason |
|------|----------|--------|
| 2026-11-11 | No pull request against upstream; merge request inside the fork plus an upstream issue | Upstream requires a signed contributor agreement |
| 2026-11-11 | IOMMU is mandatory, no-IOMMU mode is rejected | Without it a device can reach all host memory |
| 2026-11-11 | Hot-plug slot is bound to a device layout known at VM start | VMM cannot create memory or I/O ranges at run time |
| 2026-11-11 | Builds and tests run on the fork's GitHub Actions | No local Linux build environment |
| 2026-11-11 | Planning files and CI definitions live on `meta`, code on its own branch | Keeps the merge request free of unrelated files |
| 2026-11-11 | Own testcase binary with the real bus code linked in, instead of the generic `tstDevice` framework | Needs a fake kernel interface inside the process; the generic framework loads the real device module and is off by default |
| 2026-11-11 | CI builds the tree without testcases and then only the Devices testcases; build output of the upstream base is cached | Short runs, independent of unrelated testcases |
| 2026-11-11 | Every fix comes with a test that was seen failing against the unmodified device | Evidence that the test hits the defect |
| 2026-11-11 | The code branch is only ever fast-forwarded; no history rewriting on published branches until the merge request is prepared | Keeps the public history stable |
| 2026-11-11 | INTx stays armed as upstream does although it is not functional yet | Scope; handled in WP8 |
| 2026-11-11 | The MSI capability is emulated in the device instead of using the MSI support of the PCI bus | The bus code knows one capability layout only; the guest has to see the layout of the device |
| 2026-11-11 | The device requires the native execution engine (KVM) | Guest memory has to stay at a fixed place in the VM process while a device can access it; only this engine guarantees that |
| 2026-11-11 | Guest memory is mapped for the device when the VM is constructed, not when the guest enables bus mastering | A failure stops the VM start with a clear error instead of leaving a device which half works |
| 2026-11-11 | A device which does not answer never produces an error status in a guest access path | Same behaviour as an absent device; the guest cannot be blamed and the VM must keep running |
| 2026-11-12 | Trapped BAR accesses go through the device file, the mapping of a BAR is only used for mapping it into the guest | The host kernel invalidates the mapping at times; a file access fails cleanly where touching the mapping raises a signal |
| 2026-11-12 | A function which cannot be reset on its own is reset through its bus; without any reset it is left disabled | Devices with several functions usually have no function reset; state must not carry over a guest reboot unnoticed |
| 2026-11-12 | The fuzz test is part of the testcase binary and generates device models itself instead of mutating bytes | Most random bytes are refused early; made-up models which are valid most of the time reach the code behind the checks. Deterministic by seed, so a failure can be repeated |
| 2026-11-12 | Tests are checked against deliberate defects now and then | A test which cannot fail proves nothing |
| 2026-11-12 | The notifications of the host are watched by a thread of the device's own, not a PDM thread | PDM threads stand still while the VM is paused; the host waits for the device to be let go of |
| 2026-11-12 | Device memory mapped into the guest is replaced in place by ordinary memory when the device goes away; the file descriptor is replaced in place too | Everybody holding the address or the descriptor number stays valid without locking, and nothing can touch the device afterwards |
| 2026-11-12 | A function with an error the host cannot recover from is let go of, the VM keeps running | The alternative, stopping the VM, takes down everything else the guest does; the guest sees a device which failed |
| 2026-11-12 | The hot-plug slot has a power controller, an attention button, both indicators and is surprise capable; commands complete at once | This is the slot of the root ports of other virtual machines, which Windows and Linux guests are known to handle; a Windows guest cannot be tried before the hardware test |
| 2026-11-12 | Slot events are signalled by MSI only, the root port gets no interrupt pin | Allowed by the specification; passthrough depends on MSI anyway; no new interrupt routing |
| 2026-11-12 | Only root ports configured with `HotPlug` get the strict access attributes for the PCI express capability | The guest takes control of the capability with native hot-plug; all other bridges and with them all existing VMs stay as they are |
| 2026-11-12 | The port itself keeps the guest from what is behind it while the link is down | Does not depend on the device behind the port doing it right |
| 2026-11-12 | The slot adds nothing to the saved state; after loading, the port compares what is in the slot with what the guest saw last | The config space is all the guest knows; a device which was put in or taken out while the state was on disk is an ordinary hot-plug event |
| 2026-11-12 | `_OSC` grants native hot-plug, PME, AER and the capability structure together, and only with a setting of its own; the root bridge is `PNP0A08` then | Same as in other virtual machines Windows guests do native hot-plug with; VMs without the setting keep their ACPI behaviour |
| 2026-11-12 | The ACPI table is checked in CI by executing it with the ACPICA tools | The table is the one part of WP5 the device testcase cannot reach |
| 2026-11-12 | Before a device in a hot-plug slot is taken away the guest is asked by the attention button and gets a bounded time; then the device goes anyway if the host waits for it or the caller insists | The guest can stop using the device in an orderly way; a guest which does not react must not keep the host or the user waiting for ever |
| 2026-11-12 | The attention button is not pressed again within ten seconds | Guests take a second press within five seconds for the request being taken back, and a press on a slot which is off for a request to switch it on |
| 2026-11-12 | In a hot-plug slot the whole device goes when the host wants one function back or reports an error of one | A slot holds one device; the guest cannot be told about a part of it |
| 2026-11-12 | A device which no longer answers when the host wants it back is taken out of the slot at once | It was unplugged; there is nothing the guest could do in an orderly way |
| 2026-11-12 | The link to the slot going down resets the device | The guest expects a device in its reset state when it switches the slot on again, as after a power cycle |
| 2026-11-12 | A device put into the slot has to match the device the VM was started with in BARs, place of the MSI-X table, ROM size and interrupts | The VM is built around these at construction and cannot be rebuilt while it runs |
| 2026-11-12 | Putting a device into the slot is done on an EMT, with the functions out of service until everything is in place | Nothing of the VM can get in the way, and the paths of the guest stay closed by the means which closed them when the device went |
| 2026-11-12 | The device file of a device put into the slot takes the number of the stand-in | Everybody holding the number stays valid, as when the device went |
| 2026-11-12 | With the legacy interface the group stays with the VM while the slot is empty | The guest memory mapping belongs to the container and would be lost with the group; the current interface (IOMMUFD) has no such tie |
| 2026-11-12 | A VM which starts without the device takes what it is built from out of its configuration, in the form a VM started with the device reports | The exact view VFIO has of the device, not one derived from elsewhere; a device which does not match is refused when it is put in |
| 2026-11-12 | A device which is there when the VM starts is what counts, a configured layout is ignored then | The layout in the configuration may be out of date; the management stores a fresh one |
| 2026-11-12 | Starting without the device needs the hot-plug slot, and all functions of the device are there or none | Without the slot the guest could not be told when the device arrives; a slot holds one device |
| 2026-11-12 | The state of the VM is saved only while the hot-plug slot is empty; a device which is there is taken out of the slot before a state is loaded and put back afterwards | PGM reads all MMIO2 pages when saving and writes to them when loading, and the BARs mapped into the guest are such pages; this must never be the memory of a device |
| 2026-11-12 | Before a state is saved or loaded the config space of the functions of the empty slot has nothing of a device, the vendor ID reads 0xffff | The PCI bus saves the config space and refuses a state with another vendor ID; a VM started with the device and one started without it have to look the same |
| 2026-11-12 | The saved state unit of the device holds the layout of each function and nothing else; a state with another layout is refused | The VM is built around the layout; the PCI bus and PGM notice only some of the differences |
| 2026-11-12 | A device is put into the slot only in the VM states running and suspended | The VM state changes before the saved state callbacks run, which keeps the slot empty for as long as a state is saved or loaded |
| 2026-11-12 | One critical section serializes putting a device in, taking functions out of service, the EMT part of a removal and the saved state callbacks | Several EMTs and the watcher thread can be at these at the same time |
| 2026-11-12 | PGM leaves MMIO2 pages alone which are zero when a state is loaded | Writing zeros to the memory keeping the place of the BARs makes the host back it, which can be many gigabytes nobody needs |
| 2026-11-12 | The mock saves and loads states as a stream of typed items, with a unit standing in for PGM which writes to every MMIO2 page | A get which does not match its put shows, and so does a load which reaches device memory |
| 2026-11-12 | The management gets the layout of a function as values under the names they have in the configuration and stores them as they are | Nothing outside the device has to know what a layout consists of, and nothing has to change there when it gets another value |
| 2026-11-12 | A random test for the device in the slot with checks after every operation, next to the tests for single cases | The cases nobody thought of are sequences; the first run with interrupts in it found a defect the driver has had all along |
| 2026-11-13 | The attention button of the slot is pressed along with a device being put in when that does not bring the link up | A guest with a slot which has a button need not ask for presence changes, and Linux does not; other virtual machines press the button on insertion for the same reason. With the power of the slot on, the link coming up tells the guest and the button stays alone, as a press on a slot which is on asks for the opposite |
| 2026-11-13 | The slot keeps its attention button | Without it there is no way to ask the guest to let go of a device in an orderly way |
| 2026-11-13 | The secondary bus reset of the root port takes the link to the slot down | A guest which resets a device this way goes on as if the device had been reset; with the link going down it is |
| 2026-11-13 | INTx is raised on an EMT and lowered when the interrupt setup it came from ends or the device goes | The thread waiting for interrupts must not wait for a lock whose holder waits for it; a line raised by a device which is gone or uses another interrupt must not stay raised |
| 2026-11-13 | A host which has fewer interrupt vectors than asked for: the device takes what there is | The alternative is a device without any interrupt; guests mostly use the first vectors |
| 2026-11-13 | A PCI device of the host in a hot-plug slot has to be alone on its guest bus, checked when the VM starts | Everything on the bus of the slot comes and goes for the guest with the device; an emulated controller there would vanish with it |
| 2026-11-15 | Few workflow runs: one per batch of work, the whole log of a failed run is dealt with before the next one, sanitizer and full builds only for candidates for the merge request, no runs which fail on purpose | GitHub had disabled the workflows of the fork. A run which is to show that a test catches a defect is started with `expect: fail` and is green when the testcase fails; deliberate defects on throwaway branches are no longer run one by one |
| 2026-11-15 | The simulation tiers T3 and T4 are not run; the merge request goes to the hardware test without them | T3 does not fit a driver which takes PCI devices behind an IOMMU only. T4 would take many trial runs to set up, which is what the workflows of the fork were disabled for; its first finding would be what part G of the hardware test shows |
| 2026-11-15 | No build of the head from nothing | The `tests` flavor builds the tree on top of the cached build of `main` and compiles every file which differs; a build from nothing costs a long run and would tell the same |
| 2026-11-15 | A failed build of the tree does not end a `tests` run at once: the device testcases are built and run with what was built, and the run fails at its end | One run tells about the tree and about the testcase, where it took two before |
| 2026-11-16 | The system simulation (T4) is set up after all, which takes back the decision of 2026-11-15 for T4 | Everything else which was verified is compiled code and a testcase against a kernel interface written by the same hand; only the simulation shows the VMM, the kernel, a guest, Main and `VBoxManage` working together before hardware does. The cost in runs is kept down: the scripts are written in one go, a run which is for finding out succeeds whatever it finds, and each run is read completely before the next |
| 2026-11-17 | A reset which the host refuses because it is busy with the device is not followed by a reset of the bus, and neither that nor a write to a function which has just gone out of service is logged as a failure of the device | Seen in the simulation with a real kernel: the host has a device locked while it waits to get it back, and the guest letting go of the device resets it at that very moment. The bus reset would be refused for the same reason; the host resets the device when it has it. The log is what a person testing on hardware reads |
| 2026-11-17 | In the simulation the VM inside the virtual machine standing in for the host has the timers VirtualBox emulates at a twentieth of their speed, and its guest kernel keeps quiet on the serial port | Run 220: the guest of VirtualBox is at the third level of hardware virtualization at least there, an exit from it takes a millisecond, and its kernel does not get past its timer tick. Run 221: with the slow timers it does, and what follows runs at its normal speed. Emulating the host in software instead was tried in the same run and does not get VirtualBox to run a guest |
| 2026-11-16 | The simulated host has an NVMe drive as its device, the guest is a kernel with a script | A drive shows memory access by the device and interrupts in both directions with a checksum, and its driver is in every kernel. A Windows guest cannot be had in a workflow (taken back on 2026-11-17, see the next line) |
| 2026-11-17 | A Windows guest in the workflow: Windows Server from the evaluation image Microsoft offers for download, installed unattended into a VM with the empty hot-plug capable slot (flavor `winsim`). The image is fetched for the run and not kept; the VM has no network adapter | Windows is the guest the work is for and the one guest nothing had been tried with. The slot, the root bridge and the firmware tables were made after what Windows is known to handle elsewhere, which is not the same as Windows having handled them. The evaluation image is for trying things out, and this is that |
| 2026-11-17 | What a guest made of the slot is also read from the outside: the slot registers through the debug interface of the VM | It does not depend on what the guest tells, so it is the same check for Linux and Windows, and it is the one sign that the hot-plug driver of Windows runs the slot which can be had without a device |
| 2026-11-18 | A VM which stands still because the thread of its CPU missed the notification of a timer is dealt with here: the timer callback notifies again (a commit of its own, Linux hosts only), and the Windows part of the simulation watches for it | It is not part of PCI passthrough. But a guest with a device of the host runs on KVM, where this is, the guest the work is for is Windows, which ran into it, and a person testing on hardware would take a guest which stops for one the device broke. The smallest change which bounds it was chosen. Closing the window in the KVM backend takes one of the two ways KVM has for it (`immediate_exit`, or the signal blocked outside `KVM_RUN`); both change the loop every exit of every guest goes through, and nothing but the simulation is there for trying that |
| 2026-11-19 | The Windows guest of the simulation gets no paravirtualization interface (`--paravirt-provider none`) | With KVM the default for a Windows guest type ends as the minimal interface, with which Windows keeps its time by the HPET and takes seven times as long (run 228 against run 226). In the virtual machine standing in for a host, where an exit costs a millisecond, Windows does not get through a start that way. Run 228 stays as what is known about the default |
| 2026-11-19 | Level-triggered interrupts which stop after a saved state was loaded, with KVM, are dealt with here as well: the I/O APIC tells the APIC about the loaded entries (a commit of its own, Linux hosts with KVM only) | As with the timer: not part of PCI passthrough, but in the way of the guest the work is for, on the engine the work needs, and a check of the simulation fails because of it. A VM with an empty slot can be saved and loaded, which is part of this work, and its guest should have a power button afterwards |
| 2026-11-19 | Windows where the drive is (the fourth part of the simulation) runs on runners with an AMD processor only | Two runs on Intel processors spent 70 minutes each on a Windows which did not get through its start at that depth, with either paravirtualization setting. What is known of AMD is one run on the runner itself (226) |
| 2026-11-19 | The machine standing in for a host tells of an invariant time stamp counter when its guest is Windows; the one for the Linux guest stays as it is | Run 230: without it Windows keeps its time by the HPET and does not get through a start there. A real host tells of the counter, so the machine was the odd one out. The part with the Linux guest has passed as it is and is what a run fails for, so it is not changed along the way |
| 2026-11-19 | One run for the Linux guest and Windows (flavor `allsim`); with `sim_strict: linux` it fails for a check with the Linux guest only | Fewer runs: one build instead of two. The parts with Windows are still for finding out, and one of them depends on a download and on the processor the runner happens to have; a run which fails for those would tell nothing about the code |
| 2026-11-19 | In the virtual machine standing in for a host the checks wait three times as long for the guest, and a VM which is slow is asked why instead of being failed for it | Run 231 failed for four waits in two VMs which were slow for a reason not yet known, with every check about what the code does passing. A check is about what happens, not how fast, at a depth of virtualization no user has. What made the VMs slow is still looked for: each VM reports its pace now |
| 2026-11-19 | After a change to the scripts of the simulation the next run is for finding out (`sim_strict: no`), also when it is to show something about the code. What it shows is in its list of checks either way | Run 231 was the first to fail by the simulation itself, on the first run of changed scripts and a new flavor. A failed run tells GitHub and everybody looking at the fork that the code is broken, which was not what it found |
| 2026-11-19 | The work goes on with what comes after the hardware test, without waiting for it. Nothing is recorded as tested on hardware. More runs than usual on days of such work, still one after the other and each read before the next | The person this is for has time for development now and will not have it later. What a positive hardware test would leave to do does not depend on its result: the code has to be had on a line of VirtualBox which is released and maintained, and the development line it was written on is neither |
| 2026-11-19 | The maintenance branch 7.2 first, 7.1 after it if at all | 7.2 has the passthrough device already, 7.1 has not; what 7.2 lacks of upstream is a list of commits, what 7.1 lacks is the device and what it needs in the VMM. Everything done for 7.2 is on the way to 7.1 |
| 2026-11-20 | The first build of a branch or a base nothing is known about yet is started with `explore: yes`: the run counts as passed whatever happens in it, and what happened is read from its log and written down here | Run 234, the first build of the 7.2 branch, failed in `configure` for options of the workflow. That is a finding about the workflow, and a failed run says the code is broken. The same thought as `sim_strict: no` for the simulation, one level up |
| 2026-11-20 | The KVM backend of the development line is not taken to the maintenance branches. The branches for 7.2 and 7.1 are kept as the work and its tests on those bases, building, and are not given an execution engine | What made that backend build and work is some forty changes to the VMM which upstream has not released. A maintenance branch with them is no longer the released line somebody chose it for, and nothing here can stand in for the testing upstream gives its VMM |
| 2026-11-20 | Running the device on the VirtualBox kernel driver, which is what the maintenance branches offer, is not started before it is known that it is wanted | It gives up a security requirement as it stands (S11) for another way of meeting what it is for, in the memory management of VirtualBox, and it takes a simulation with the kernel driver loaded. That is weeks of the kind of work the last ones were, and the right thing only if the hosts this is for cannot have KVM |
| 2026-11-20 | No further runs on 2026-11-20 unless asked for. Before the first run on a base which is new to the workflow, its `configure`, its checkout and its makefiles are read for what the workflow assumes, and all of it is put right in one go | Ten runs in one morning, six of them stopped by the workflow itself within two minutes, each for one thing which reading the scripts of 7.2 and 7.1 would have shown: the options of the older `configure`, the translations, files a branch deletes, kBuild without `.gitmodules`, an option only 7.2 has, the place of kBuild. One run per finding is what was not to happen again after 2026-11-15, and it did |
| 2026-11-20 | The KVM backend Cyberus Technology publishes for VirtualBox is put onto branches of their own (`pci-passthrough-hotplug-7.2-kvm`, `-7.1-kvm`), as one commit which is their patch as it is, and whatever this work changes in it comes as commits after that one | It is the one KVM backend there is for the released lines, it is maintained by somebody else, and it gives the device what it asks of an engine. Kept apart, it can be replaced by a newer version of theirs, and what is theirs and what is not stays plain to see. The branches without it remain what the merge request would be against upstream's maintenance branches |
| 2026-11-20 | On a build with that backend the Windows guest of the simulation is left at its default paravirtualization interface (Hyper-V), and Windows where the drive is is tried on every processor, not on AMD only | Run 248: without the interface Windows keeps its time by the HPET on that backend and does not get through setup on an Intel processor. The backend gives a guest the interface through KVM, and a VM somebody creates for Windows has it. The reason for trying AMD only was that clock |
| 2026-11-20 | The change to that backend after run 247 (a register handed to the kernel for a guest processor which has it only) stays on the branches although run 248 could not show it is what was missing; no run is started for the sake of getting an AMD processor | It is right by itself: a guest processor without the register has nothing to hand over. Which processor a runner has cannot be chosen, and every run on these branches tells when it has one. Should the VMs stop there again, the log now names the call. (They did, in run 249, and it did: see the next line) |
| 2026-11-20 | Whether the register is handed to the kernel is decided by asking the kernel once when the VM is set up, not by the features of the guest processor | Run 249: the kernel of a host can offer guests a feature which is in the register and still not take the register, so nothing which is known about the guest tells. Asking keeps the backend as it is published on every host where the kernel takes the register, which the first change did not |
| 2026-11-20 | A Windows guest which does not go on after a saved state was loaded, with the Hyper-V interface on that backend, is written down as found and not looked into further for now. The simulation switches such a VM off, starts Windows once more and goes on | It is the backend's handling of that interface across a saved state, in a version of the backend which is a year old, and has nothing to do with the slot: the Linux guest and Windows without the interface go through the same round. The parts of the simulation which come after it need a Windows which was shut down properly |
| 2026-11-20 | On the branches for 7.1 `Console::i_saveState` returns its result, which is one line taken from the lines after 7.1 and the one change there to code which is not about the device or the engine | Run 250: the device refuses to have the state of the VM saved while it is in the VM, and on 7.1 a save which does not work out leaves the machine in a state nothing gets it out of, and a snapshot of a running VM without its state. That is how 7.1 is with any failed save; with this work a failed save is something a user meets, so the work has to bring what makes it end well |
| 2026-11-20 | The simulation tries a snapshot of the running VM with the device in it next to the saved state, and it ends the process of a VM which does not let itself be powered off | The snapshot goes the same way through the device and another way through Main, and that other way is where 7.1 differed. A VM stuck in a state cost the three phases after it in run 250, which were the ones the run was for |
| 2026-11-20 | The work goes on under the assumption that the hosts it is meant for can run VMs with KVM. Running the device on the VirtualBox kernel driver stays unstarted, and the branches with the KVM backend of Cyberus Technology are the ones the next steps are for | Who this is for has no answer to that question yet and said to assume it. It is an assumption: should the answer be the other one, what was done for these branches stays right for hosts with KVM, and the decision of the same day about the kernel driver is taken up again |
| 2026-11-20 | The Windows guest which does not go on after a saved state is loaded, on the KVM backend of Cyberus Technology, is looked into after all, which takes back the decision of the same day | Reading the backend showed where it comes from in a few lines: it saves and loads the registers of the Hyper-V interface as the first virtual CPU has them, and the reference time starts anew in the VM a state is loaded into. A VM with an empty slot can be saved and loaded, which is part of this work, and Windows is the guest it is for |
| 2026-11-20 | The branches for 7.1 take over from the 7.2 branch what upstream put there and not on 7.1, as far as it is about code a Linux host runs, applies, and can be built here; what was not taken is listed with the reason | 7.1 is the line this was asked for, upstream has ended its support, and its security updates since April 2026 are for 7.2 only. Nobody outside upstream can make 7.1 the equal of 7.2 in that, and the notes say so; what can be had by taking over single changes is had |
| 2026-11-20 | The reworks which 7.2 has from 2025 and 7.1 never got (the buffers of USB requests, the command buffer interface of the TPM with the change to the VMM it needs, the E1000, the 3D graphics) are not ported to the branches for 7.1 | They are hundreds of lines each, depend on each other and on the VMM of 7.2, upstream itself did not take them to 7.1 while it supported it, and nothing here could show that a port of them is right. The notes name them as what separates 7.1 from 7.2, and who can choose takes 7.2 |
| 2026-11-20 | The branches for 7.1 are built without the 2D video acceleration for guests (`VBOX_WITH_VIDEOHWACCEL` empty in `LocalConfig.kmk`) | The lines after 7.1 no longer have that code at all, a guest with a current Windows does not use it, and leaving it out is a switch of the build and no change to the source. Corrected after run 259: a headless build, which is what is built here, never had it; the switch is for a build with the user interface |
| 2026-11-20 | The testcase of the guest control service, which cannot run as upstream has it, is rewritten on the branches for 7.1 instead of being taken off the list; and a testcase which is new to the workflow is tried for a run before it counts | The service is one of those the changes taken over from 7.2 touch, and nothing else here goes through it: no guest of the simulation has the Guest Additions. A testcase nobody has seen passing here may fail for the runner and not for the code, and a run which fails for that says the wrong thing |
| 2026-11-21 | The simulation gets a device with two functions, as a part of its own next to the one with a device of one function, which stays as it is | A graphics card in an enclosure is a device with several functions which the host has in one IOMMU group, and that is what this work is for. Several functions were gone through by the testcase with its made-up kernel interface only; a real kernel, Main, `VBoxManage` and a guest had not seen such a device. It is the largest thing left which can be shown without hardware. The part with one function stays unchanged so that a failure in the new part does not take the old checks with it |
| 2026-11-21 | The machine of the simulation which has the device of two functions gets a root port for 2.5 GT/s, which does not claim to report whether its link is up; the machine with the device of one function keeps the port it had | The port QEMU emulates by default claims it and never reports the link up, so the kernel calls every reset of the bus behind it failed after doing it (run 265). A port of a real host reports its link. Without the change the reset of the bus, which is the reset a graphics card gets, can only be seen failing; with it the kernel does what it does on hardware. The other machine does not reset a bus and stays as the runs so far had it |
| 2026-11-21 | Windows with the device of two functions has functions which the host cannot reset by themselves, from the start of its VM | That is the device this work is for: a graphics card and its audio function are mostly reset together, by the reset of their bus, and Windows switching the slot off is such a reset. The device of one function with Windows, and the device of two functions with the Linux guest in its other phases, keep the reset of a function |
| 2026-11-21 | A Windows which is stuck early in its start is given up on after 15 minutes without a read from its disk, looked at, and started once more; the first start counts as failed | Run 265 waited an hour for such a start and learned little from it, and everything the part is for comes after the start. A second start which works tells that the first was chance and lets the checks about the device run; a second which is stuck too tells the opposite. The failure stays in the count either way |
| 2026-11-22 | WP8 is taken up: a function which uses INTx gets every interrupt through to the guest. Each interrupt is a pulse on the line of the guest, and the device is asked for its next one after a time which grows while it keeps answering with one | Reading the device showed that the first INTx interrupt left the line of the guest raised for good, which is worse than the notes had it, and the audio function of a graphics card in a Windows guest is a device which uses INTx. The way taken stays inside the device, where the testcase goes through every step of it; a callback from the I/O APIC or trapping the memory of the device would have changed parts which every VM uses and which nothing here can test alone |
| 2026-11-22 | The longest time between two questions to a device about its INTx interrupt is 2 milliseconds, not the 8 of the first version | It is the pace of a device with many interrupts as much as the bound for one nobody deals with. 500 pulses a second cost little on a host which is not a virtual machine; 125 interrupts a second would have been little for a graphics card whose driver uses INTx. What the right number is can only be told with such a device |
| 2026-11-22 | The INTx change was read by somebody who had not written it before it goes to the branches of the merge requests, and what that found is a commit of its own on the working branch | The testcase and one phase of the simulation were all that had seen the change, and whoever writes a test and the code it tests makes the same mistake in both. The reading found a check which could not fail and a request to a device which was gone |
| 2026-11-22 | Runs may overlap: a build of ten minutes next to a simulation, and two simulations at a time at most | One run at a time made a day of what three lines need, most of it waiting. The runs are no more for it |
| 2026-11-22 | Requests from the public tracker of upstream are taken up where they can be done and tested here, each as a branch from the development branch of upstream and a merge request inside the fork | Asked for by whom this work is for. The tracker has no priorities, so what is small and can be tested without a graphics card comes first. Nothing goes upstream from here |
| 2026-11-22 | The branches for 7.2 and 7.1 get the INTx change when a run has shown Windows using the line interrupt, not before | Run 278 had Windows read from the drives after its controllers were told not to use MSI, and could not tell which interrupt they had. That is what a Windows guest with the audio function of a graphics card comes to, so it is worth one more run |
| 2026-11-22 | The three changes of 7.2 to the execution engine in the kernel driver stay left out of the 7.1 branches | Looked at again: they can be tried here in principle, the runners have the hardware virtualization for a VM on the kernel driver of VirtualBox, but that takes a part of the simulation of its own, about a day of work and several runs. A host which runs VMs with KVM does not run that code. It is worth doing if the hosts this is meant for turn out not to use KVM |
| 2026-11-22 | What is to run on a machine with real hardware is scripts which need nobody to think, and their results come back through a branch of the fork | The machine which is offered for it has an assistant with little to spend and is not to be given a free hand. Scripts cost nothing to run, can be read before they are run, and what they find is worked out where the work is done. Only fields which were chosen leave the machine, as the fork is public |
| 2026-11-22 | A run which is about Windows two levels of virtualization deep is cancelled at its start when its runner has an AMD processor | Run 284 took 163 minutes to tell nothing: Windows does not get through its start there on such a runner, which is known since run 268 and is not about the device. A run which is cancelled in its first minute costs next to nothing |
| 2026-11-22 | The VirtualBox built by the workflow is published as a file of a pre-release of the fork, for machines with real hardware to fetch | Building on such a machine takes a toolchain, an hour and somebody who knows what to do when it fails; fetching takes a command. A file of a release can be fetched without an account, an artifact of a run cannot. It is named by the commit it was built from and says of itself that it is no release of Oracle |
| 2026-11-22 | A script which is to run on a machine with real hardware runs in the simulation first, with the drive in the place of the card | Its first run would otherwise be the one somebody has made time for. Run 287 found the first script ending at its first step |
| 2026-11-22 | The INTx change is not put on the branches of the merge requests before the simulation has run it with a guest | The branches are marked ready for the hardware test with what was verified on them. A change to how interrupts reach the guest which only the testcase has seen is not that, and the runs for it could not be started that day |
| 2026-11-22 | The simulation gets what a graphics card has and its drive has not, piece by piece: a device with four gigabytes of memory, a ROM, and the VGA adapter of an emulator as the device, with its legacy ranges | The hardware which is offered for a test is one machine and somebody's evening, and a path of the passthrough device which first runs with a guest there fails there. These had run with the stand-in for the kernel of the unit tests only, or not at all |
| 2026-11-23 | Every script which is to run on a machine with real hardware runs in the simulation, the fetching of the published build and the publishing of results too, the latter to a repository made for the run | The build which is fetched is the one such a machine gets, so it is the one the first test has to have passed with. Publishing is the one step which leaves the machine and has to be seen to send what it says it sends |
| 2026-11-23 | The parts with the device of four gigabytes and with the VGA adapter belong to every simulation from now on (`sim` and `allsim`) | Together they take ten minutes, and they are the only checks of large memory, of the ROM and of the legacy VGA ranges with a guest |
| 2026-11-23 | What takes root on a machine with real hardware is one command, `hw/linux/tests.sh` | Each command somebody has to type there can be mistyped or left out, and the person is not to have to know which comes next. The scripts it runs stay as they are and can be read and run one by one |
| 2026-11-23 | The issue which makes the work known to upstream is filed now and not after the test on hardware | Whom this work is for said yes to it and wants the code to be used. The defects of `main` it lists are of use to upstream whatever becomes of the rest, and the test on hardware has no date. That nothing ran on hardware is said there in so many words, with the promise to add the result |
| 2026-11-23 | The workflow can build with 3D acceleration for VMs, and the simulation has a VM with it, rendered in software on the runner | Whom this work is for asked for the requests and reports about 3D to be taken up, and none of them can be without a VM which has 3D acceleration. A software renderer is no graphics card, but the code of the graphics adapter which a guest reaches is the same with both |
| 2026-11-23 | The simulation can be run with a build which has the sanitizers in all of it, and what the address sanitizer finds in upstream's code is put right on a branch of its own | The testcase with the sanitizers covers the passthrough device against a stand-in for the kernel; this covers whatever a guest of the simulation reaches, with the kernel as it is. The first run found a defect of upstream within minutes, which is what such a run is for. A finding which is not about this work does not go into the branches of this work |
| 2026-11-23 | The workflow keeps the packages of the kernel the simulation runs from one run to the next | Fetching them took close to an hour in two runs of one day (308 and 311) and seconds in the others. A run which waits an hour for a mirror tells nothing in that hour, and a runner is not to be kept for it |
| 2026-11-23 | The build which a machine with real hardware fetches is the one with 3D acceleration | Run 302 had it go through the parts with a passed through device as the build without goes through them. One build for the passthrough and for VMs with 3D acceleration spares the person at the machine fetching twice and knowing which is in place. The build without stays published and can be named |
| 2026-11-23 | A build with 3D acceleration is asked for with a word among the arguments for kmk, not with an input of its own | The workflow has ten inputs, which was the most a workflow could have when it was written, and the word has to be there for kmk anyway |
| 2026-11-24 | From the moment a function is out of service until the guest is told, a read of a register the device passes on is answered from what is kept of the register, not by asking and not with ones | Asking reaches what stands in for the device, which has no answer; and the function is to stay as it was for the guest until the PCI bus has taken its mappings away, which is why reads are not all ones before that |
| 2026-11-24 | The simulation is not run again on the 7.1 line for that change | It is the same lines on every line. The testcase passes with it on 7.1 (run 318) and the whole simulation does on 7.2 (run 317); 50 minutes more would tell nothing new |
| 2026-11-24 | The simulation has the host report an error of the device, with the error made from the runner through the monitor of the emulated machine | What VirtualBox does about such an error was only tried against a kernel the testcase makes up. The kernel of the runners cannot make one up itself (run 326), the emulator can, and what it does is nearer to hardware. The script on the runner takes that one request and no other, so that the machine gets no way to its own emulator |
| 2026-11-24 | That part is one a run of the simulation has by default | 17 minutes of which most is the build; a change to how the device goes out of service is what it is there to catch |
| 2026-11-24 | Upstream is told of the defect in the event queue of Main, as a comment on the issue which is there already and not as an issue of its own | Who this work is for said yes to telling. The issue lists the defects of `main` which were found on the way, and this is one more of them; a second issue would be one more thing for upstream to sort |
| 2026-11-24 | A run which is about Windows in the machine standing in for a host is cancelled at once when its runner has an AMD processor, and started again | Run 332 took two and a half hours to show nothing new: on such runners Windows does not get through its start at that depth (item 4d). A run tells its processor in its first minute, and a cancelled run costs that minute |
| 2026-11-24 | Where the emulated port has lost the width of its link, the simulation does not plug the device in again, and says so in its result | Runs 340 to 345: once the emulated port was made to report an error it tells of a link without a width, and the kernel of the machine takes no device from it (the emulator overwrites the link capabilities of the port when it injects the error; no reset has to do with it). Nothing which can be done from inside that machine brings the width back. A check which can only fail tells nothing; one which is left out with its reason does |
| 2026-11-25 | The simulation gets a part with the device behind a switch (`swplughost`): the root port reports the error, the port of the switch has the slot | The emulator spoils the link of the port it reports an error for (QEMU 8.2.2, read in its source, fixed in its current one), so a device could not be plugged in again after an error. With a switch the slot is at another port, and it is how an enclosure on a cable is connected. No other emulator is built or installed on the runner for this: the runner keeps what its distribution has. Run 346: the port of that switch has no link width at all in this emulator, so the part is kept for what it can show, the errors and the unplugging with a switch in between, and the plugging in after an error is left for the hardware. A root port behind a root port would have a slot which works, and is not done: no machine is built like that |
| 2026-11-25 | The checklist script does not count a port the device is behind as another device in its IOMMU group; it says that the port is there | Run 346: a port of a switch without access control services is in the group of what is behind it. The kernel permits such a group and keeps its driver on the port, nothing of the port goes to the VM, and VirtualBox had the device. Another device in the group is counted as before, and so is a bridge which is not on the way to the device |
| 2026-11-25 | Before it unplugs, a phase clears a completed command which is pending at the port, and says so in the log | Runs 347 and 348: after the reset of everything below the root port the port of the emulated switch is left with that bit, and the kernel of the machine hears of nothing from the slot until it is cleared. It is a matter between that kernel and the emulator; VirtualBox is not part of it, and without this the part could not unplug after an error |
| 2026-11-25 | The part with the drive behind a switch is one a run of the simulation has by default | Run 348: it passes, in under five minutes. It is the only part in which the port which reports an error is not the one the device is in, a switch is reset with the device behind it, and the device is two buses down |
| 2026-11-25 | The testcase waits for the slot to be told that it is empty; the device keeps its order, letting go of the functions before the port is told | Run 351: the other order would have a guest hear of an empty slot while something of the device can still be reached. What failed was a check which took the two for one moment |
| 2026-11-25 | No new build for a machine with real hardware for that commit | It changes the testcase only; the build of `585a8166` is what the head has, but for the test |
| 2026-11-25 | The four commits which were written after the review round and had no reader who had not written them get one each, and every point is checked against the code before anything is changed | The decisions of 2026-11-13 and 2026-11-22 were kept for the INTx change and not for these four; two of them are in the device a guest talks to |
| 2026-11-25 | `pciVfioFunGoneOnEmt` takes the PCI lock, after the lock of the slot; a test comes with it which fails without it | A reader found it changing the command register and the mappings of the BARs while another EMT can be in a write of the guest which does the same. The order of the two locks is the one the device has elsewhere |
| 2026-11-25 | A reset which the host refuses because it is busy with the device is not tried again; the log no longer says that the host resets the device later | What holds the lock of a device for a moment only is rare, and the unbinding and the recovery from an error hold it for longer than a second try would wait. Whether the host resets a device it gets back is its matter and was never looked at here |
| 2026-11-25 | The EMT for the timers is still notified again at the second tick and not at the first | It would halve a delay which only the KVM backend of upstream has, in code every VM with that backend runs through; that wants runs of its own. Noted under "Next" |
| 2026-11-25 | The scripts for a machine with real hardware get a third test, in which the device leaves the guest and comes back while a driver of the guest has it; the one script for all runs it last | It is what the work is for, and no script did it with a guest whose driver has the device. Last, as a driver which does not take being left may leave the card in a state the other tests would trip over |
| 2026-11-25 | A new build for a machine with real hardware, of the head with the lock | The one which is published does not have it, and a machine there may have its device in the VM for good |
| 2026-11-25 | The commits which came of the second reading get a reader too, after the fact for the first three and before it goes to the branches for the fourth | They had gone to the branches without one, which the decisions of 2026-11-13 and 2026-11-22 do not allow for either. From here on no commit to the device or to the VMM goes to a branch of a merge request unread |
| 2026-11-25 | `pciVfioSaveCheck` lets go of the lock of the slot before the VM is told that its state cannot be saved; a test comes with it which fails without it | The thread which saves a live state waits for an EMT to do the telling, and an EMT with work of the device waits for that lock: found by the reader of the change before |
| 2026-11-25 | A second new build for a machine with real hardware on one day | The one of run 362 has the PCI lock and not this; a build which stands still at a live snapshot is not one to hand out when the next is twelve minutes away |
| 2026-11-25 | The simulation asks for a live snapshot with the device in the slot | The snapshot it had pauses the VM first and is refused on an EMT; the live one is refused by the thread which saves, which is where the VM could stand still |
| 2026-11-25 | Main and the root port are read for who waits for whom, as the device was | Both things found on that day were of that kind, and neither Main nor the port had been read that way |
| 2026-11-25 | `Console::i_releaseVMCaller()`, code of upstream, counts down also when the Console is being uninitialised | A command which takes a device out holds on to the VM for as long as the guest is given, and the VM process did not end when the frontend was told to end meanwhile (run 370). Changing how long the command holds on would only make the moment shorter |
| 2026-11-25 | The simulation gets a phase with a guest which uses no MSI and the device in the slot; that such a guest is not told of the slot stays as decided on 2026-11-12 | INTx through the port of the slot had run nowhere. The guests this is for use MSI for the port; a port which tells with INTx as well would be new interrupt routing for a guest nobody has |
| 2026-11-25 | Left as they are: the device being reset with the PCI lock held when the guest switches the slot off; a link which is down counting as the guest having let go; the message for a VM which was started paused | Each was looked at: the first costs the guest its own time, the second takes a device from a guest which was asked and whose slot can lose its device at any time, the third is a wrong word in a refusal |
| 2026-11-26 | `Console::uninit()`, code of upstream, tells the server that the VM is off when the state was left at "stopping" | The service kept a machine without a session in a busy state, and nothing took the VM any more (runs 371 and 374). It is where `VBoxHeadless` ends up whenever it is told to end with a device of the host in the VM |
| 2026-11-26 | That change is made in `uninit()` and not in the function which sets the state | A first version let that function through for every thread and every state while the object is being uninitialised. Its reader found that this reaches the undoing of a state save which failed, where a VM process could come to stand. The narrow one does one thing on one thread |
| 2026-11-26 | Left as they are, both older than this work and in code of upstream: the call to the server from the thread which closes the session can meet a setter of the server which waits for that session; and a session which is closed while a state save of a paused VM that failed is being undone leaves the machine paused without a session | The first needs settings of the VM changed in the moment its session closes, and the call which says "stopping" has the same; the second is what was there before, and the first version of the change made it worse |
| 2026-11-26 | A new build for a machine with real hardware, of the head with the two changes to Main | With the one before it, telling the frontend to end leaves a VM with a device which VirtualBox takes for busy; whoever tries the build on hardware ends a VM that way sooner or later |
| 2026-11-26 | Upstream is told of the two defects in Main in an issue of its own (1009), and only after they were shown with its code alone | Who this work is for said yes. Seen with a device of the host in the VM they could be taken for something of this work; the phase `endpaused` has them with a paused VM and nothing else, and run 380 with `main` as it is |
| 2026-11-26 | The two suspicions about the interrupt code of upstream were looked into, and upstream is told of them (issue 1008) as read and not tried | Who this work is for said yes to both. Both hold by reading, somebody who was not told what was suspected came to the same answers, and there is no host here to try the first one on |
| 2026-11-26 | Nothing is changed in the branches for those two | They are in `main` only; the lines for the target do not have the code. A change to the I/O APIC and the APIC of the development line would have no test which reaches it |
| 2026-11-26 | The phase `endpaused` runs in every simulation with the part on the runner, and a tree without the two changes to Main has what goes wrong told as skipped | It costs two or three starts of the guest. The branches for requests of the upstream tracker are `main` with one change each and do not have the two changes; their runs are not to fail for what is upstream's |
| 2026-11-27 | A run of VMs with the sanitizers on the head of the 7.2 line with the KVM backend (run 383) | The changes of 25 and 26 November to the locks of the device and to Main had run with the sanitizers in the testcase only, and those to Main in none |
| 2026-11-27 | Request 580 is taken up as a configuration value of the VMM which is set as extra data, not as a setting of the API | It is the smallest thing which does what is asked, it is where VirtualBox has its settings of this kind, and the simulation can check it. An attribute of the API reaches into Main, the settings file and the frontends |
| 2026-11-27 | The manual says to leave the clock offered for a VM which runs with KVM on a Linux host, and the checks of the time of the guest are told as skipped on a tree with the KVM backend of upstream | Runs 384 and 385: the guest without the clock runs several times too slow there, for what that backend does with the timers; run 386 has the same commit keeping time with the other backend. The backend of upstream is not changed with this request |
| 2026-11-27 | Upstream is not told of the timers of its KVM backend for now | The yes of 2026-11-26 was for two named things. Whether this goes to the tracker as well is on the list of questions for the user |
| 2026-11-27 | Upstream is told of the timers of its KVM backend: issue 1012 | The user said yes to it on 2026-11-27. As with issue 1009 it was shown with upstream's code alone first (runs 387 and 388) |
| 2026-11-27 | The guru meditation of a VM without a paravirtualization interface is told in issue 1012 as a second thing, not as an issue of its own | It came up when the first thing was tried on upstream's code, the report would not be true to what was tried without it, and the late timers are what brings a guest there. The yes was for this report; an issue of its own would want another one |
| 2026-11-27 | A phase of the simulation for a guest without a clock from an interface, on every tree (`devtime`) | On the branches for use it is a check that such a guest keeps time, which Windows guests with their time from the HPET depend on as well; on a tree with the backend of upstream it tells the numbers |
| 2026-11-27 | The open point "test-c with `HW_VGA`" is done as a test of the testcase and as a variant of the third script, and the device was read for it first | A card which shows a guest from its start and a card which comes and goes are both what this work is for, and nothing had run them together. See "A graphics card with its legacy VGA ranges in the slot" |
| 2026-11-27 | The device takes the kernel's refusal to tell of the legacy VGA region as "there is none" and says what the kernel lacks | The VM was refused before as well, with a message about region 8 and error 22. On a host built without `CONFIG_VFIO_PCI_VGA`, or with `disable_vga` set on purpose, that message costs somebody an afternoon. Which VM gets the ranges is unchanged; a second reader read it twice |
| 2026-11-27 | The legacy VGA ranges go on answering for a card which is in the VM while the guest has its slot switched off; left as it is | They follow whether the function is in service and nothing else, as upstream wrote them. It is the VM's own card and the guest gains nothing it does not have with the slot on. Holding them to the state of the link would be a change to every access through them for something no guest was seen to do |
| 2026-11-27 | INSTALL.md says to leave `ExposeVga` off where it is not needed, and names `disable_vga=1` for a host on which no VM is to have these ranges | With the ranges the guest has the kernel of the host arbitrate VGA between the cards with every access, and a card of the host without a driver which gives up the legacy ranges gets its decoding switched off. Read in the kernel, not tried; the target has to know it before it sets the option |
| 2026-11-27 | `hw/linux/tests.sh` runs the third script once more with `HW_VGA=yes` for a graphics card | The second script has had that variant since run 294, and the card leaving is what the work is about. `HW_SKIP_VGA=yes` leaves both variants out |
| 2026-11-27 | No new build for machines with real hardware for the change to the device | It changes a message which shows only on a host whose kernel does not give the ranges away. The scripts run with the build which is published; the next build which is made for another reason has it |
| 2026-11-27 | Upstream is told what a VM with `ExposeVga` says on a host whose kernel gives no legacy VGA ranges away: issue 1013 | The user's answer of 2026-11-27: tell it if it can be shown, and not if it comes of the setup here. It was shown with upstream's code alone (run 396, a part of the simulation of its own, `vganohost`), and it follows from what the kernel answers, not from the machine being an emulated one |
| 2026-11-27 | The bus of the device is reset by hand in the simulation with nobody having the device, asleep and awake (the phase `lostaddr`, in the parts errhost and mferrhost) | What run 389 is read as came once in three runs and cannot be waited for. The reset by hand is what the kernel does itself about an error, and it shows what becomes of the device and what a guest gets (run 397) |
| 2026-11-27 | The device refuses a function none of whose BAR registers has an address, at the start of a VM and at the slot, and says what has the host set the device up again | A guest got a dead device without a word from anybody (run 397). The device can tell when it opens the device of the host, and the host can cure it |
| 2026-11-27 | That is done only for a device sysfs shows as an ordinary function and only on an x86 host, and a setting of the function switches it off (`SkipHostAddressCheck`) | A virtual function (SR-IOV) has no addresses in its BAR registers at any time and would have been refused: found when the change was read against the source of the kernel, before it was pushed. Refusing a device which works is worse than taking one which does not |
| 2026-11-27 | The status for it is `VERR_IO_NOT_READY`, and Main has words of its own for it | `plugpci` gets a status from the device and no message, and this status comes from nowhere else on that way |
| 2026-11-27 | Keeping hold of a device for a moment after an error, which would keep it out of that state, is not done with this change | It changes how a device is let go of, which the host waits for in other cases. The state is told now and cured by hand; this is the next step (Next 7d) |
| 2026-11-27 | The checklist script tells a device whose BAR registers are empty: as missing if it is awake, as to be checked if it sleeps | A sleeping device gets its addresses back when it is opened if it had them when it fell asleep (run 397), so from outside it cannot be told which it is |
| 2026-11-27 | The commit went to a branch of its own first (`scratch/lostaddr`), was built and tested there, and then to the five branches | It touches the device, Main and a header, and could not be built on this machine. The branch is left where it is |
| 2026-11-27 | A device the host reported an error of is held on to: its function goes out of service at once, its file is closed by the watcher thread later, when `ErrorHoldMs` is up (2000) and the device answers, after `ErrorHoldMaxMs` at the latest (15000) | The kernel resets right after it has told of an error it takes for fatal and puts nothing back; `vfio-pci` puts back what the device had when the device is closed, and that is lost on a device which is closed before the reset or during it (read in the source of the kernel, see "Holding on to the device"). The kernel does not say when it is done, so it is a time, and a look at whether the device answers |
| 2026-11-27 | Whether a device answers is told by the register with its revision and class, here and where the host wants a device back | `vfio-pci` answers for the IDs and for one bit of the command register by itself. The first version went by the command register, which a reader found; the check for a device which was pulled went by the vendor ID since it was written, which reading the kernel for this found |
| 2026-11-27 | A device which is held on to is kept quiet by the watcher thread, at once and again every tenth of a second: interrupts ended, no decoding, no bus mastering. It is not taken out of the I/O address space before it is closed | What an EMT had on its way into the kernel can switch it on again (a reader). Closing takes the device out of the address space as before; doing that by hand earlier would be one more thing asked of the kernel while it is busy with the device, and the legacy interface has no way to do it for one device |
| 2026-11-27 | `plugpci` is refused while a device is held on to (`VERR_RESOURCE_IN_USE`, in the API `VBOX_E_INVALID_OBJECT_STATE`), not made to wait | The device is put in on an EMT, which would stand still for seconds. A second open is refused by the kernel with the device nodes, and with the legacy interface it would keep the closing from putting anything back |
| 2026-11-27 | The state of a VM is saved and loaded as before while a device is held on to | Nothing of the device is mapped anywhere and the guest has no way to it, which is what saving and loading need. What the device writes by itself until it is told to keep quiet goes to the buffers of a driver which has lost its device. Refusing would be a refusal for seconds with words of its own |
| 2026-11-27 | The host gets a device it asks for without the time being up, all functions, also during power-off; power-off waits for what is left of `ErrorHoldMs` | The host waits with a lock held otherwise, and it cannot ask while the bus is being reset. A VM which is powered off right after an error is likely, and without the wait its device would be left as before |
| 2026-11-27 | `unplugpci` and the state of the slot tell of an empty slot while a device is held on to | The slot is empty for the guest and for whoever wants to put a device in; that the device is not free for others for seconds is said where the interface is described and in INSTALL.md |
| 2026-11-27 | The destructor waits ten times 30 seconds for the watcher thread and goes on then as it did after 30 | The kernel can keep that thread waiting for as long as it has a device locked. A device cannot keep its instance from being freed, so the rest of that weakness stays and is written down |
| 2026-11-27 | The testcase lets go of a device at once unless a test sets the time | Some sixty tests go by the device being closed right after an error. The time which ships is gone through by the tests of the hold and by the simulation |
| 2026-11-27 | Three versions on branches of their own (`scratch/hold`, `-hold2`, `-hold3`), each built by the workflow, the first two read by one reader each | It could not be built here, and it changes how a device is let go of. The first did not build, which cost a run; the one change to the device in the third was not read again |
| 2026-11-28 | The random test of the slot runs twice, the second time with 30 ms for holding on to a device, 150 ms at most, and the host resetting the bus for half of the errors | It was the one random test in which nothing could go on while a device is held on to: what it checks after each operation went by a device being closed at once, so it ran like the tests before the change. The times are short for many operations to fall into them |
| 2026-11-28 | A build for machines with real hardware is made and published now (`vbox-17f8e83b630c-3d`), though no run needed one | Three changes of 2026-11-27 are about what real hardware does and the simulation does not or seldom: a kernel without legacy VGA ranges for a card, a device left without its addresses, and holding on to a device through the kernel's reset. Whoever tests next should test with them |
| 2026-11-28 | Request 979, one entry in a shell script, was tried with the shell on this machine and by no run of the workflow | The workflow builds no disk with Guest Additions and starts no installer, so a run would have built VirtualBox to try nothing of the change. The function was run with terminal emulators which are made up; a Debian system with its own shell has not run it, and the merge request says so |
| 2026-11-28 | The whole simulation was run once more on the heads for use and for the merge request, though the parts with an error had passed | The second commit changed how a device is told to be gone when the host wants it back, which the parts with an error do not go through, and item 2 under Next asks for the simulation with every change to the code. Two long runs, none of which failed |
| 2026-12-03 | The inventory of a machine tells the port in front of each card and whether the kernel contains errors on that port by itself (version 2 of the script) | The kernel deals with an error of a device in two ways, a reset of the bus or a link the port has taken down, and only the first is in the simulation. Which one a machine has can be read without root and tells how to read what is seen there after an error |
| 2026-12-03 | A run is asked for once at a time and a one-shot timer wakes the session; nothing waits in the background | On 2026-11-28 Claude Code stopped the two waits for runs 416 and 417 for lack of memory on this machine, and the work stood still until 2026-12-03 |
| 2026-12-03 | A device with gigabytes of memory is tried in a slot which was empty when the guest started, with a Linux guest and with Windows (parts `pmrhost` and `pmrwinhost`), and then on a processor with 39 bits of physical address (`pmrhost39`, `pmrwinhost39`) | It is what connecting an enclosure with a graphics card to a running VM comes to, and no run had it. The firmware sets memory aside for the empty port by the address bits of the processor, 32 GB on the runners and 256 MB on many PCs, so the runners alone do not tell what a PC does |
| 2026-12-03 | The change to the set-up of the PCI buses for BIOS firmware (`scratch/slotwin`) is not taken over, and EFI stays the only firmware for a VM with a device of the host | VMs with EFI firmware do not use that set-up, and by what was read it reaches no bridge in upstream's code, so the change would move nothing without a second one to code of upstream which every VM with BIOS firmware and a bridge runs. [INSTALL.md](INSTALL.md) asks for EFI (V1) |
| 2026-12-03 | Parts with Windows in the machine which stands in for a host are skipped on runners with an AMD EPYC 7763 or 9V74 | Windows does not get through its start there (runs 278, 284, 332, 421), whatever is in the slot; each start is waited for for twenty minutes, twice. `WIN_NESTED_ALWAYS=yes` has them run. Which processor a run gets is not ours to choose, so a run about Windows may have to be started again |
| 2026-12-03 | What was read in the code of upstream about its set-up of the PCI buses for BIOS firmware and about where its EFI firmware puts 64 bit BARs is written down here and not reported | Neither is a matter of security. Reporting to upstream is for who this is for to say yes to, each time; it is on the list of questions |
| 2026-12-04 | The parts `pmrhost39` and `pmrwinhost39` are in what the flavor `allsim` runs by itself; `pmrhost` and `pmrwinhost` stay parts to ask for | The two with 39 bits ask the most of a guest: the firmware sets 256 MB aside for the port and the guest has to make four gigabytes of them, which is what a PC with such a processor and a graphics card comes to. The other two differ from them by what the firmware does only, and a part which no flavor runs is one that gets forgotten. `allsim` is the flavor a head is run through before it counts as good; it takes longer by the two parts |
| 2026-12-04 | One short run for three changes which no run had seen, and not a run of `allsim` for them (run 425, the parts `pmrhost39` and `vgahost`) | The check which read a line too early, the workflow file after its change and the new line of the inventory were each written and not run. A workflow file which is not well-formed shows at the next start only, and that would have been the run of a head. One run of half an hour shows all three; a run of everything takes two hours for the same |
| 2026-12-04 | No line in the log and no refusal for a device of the host in a VM with BIOS firmware; [INSTALL.md](INSTALL.md) says under V1 that EFI is the only firmware this was tried with | It would be a change to the code on five branches, each with a reader and its runs, for a configuration the instructions exclude and which no run has had. A refusal would also be a change of behaviour nobody asked for, for guests which set up their bridges themselves. What is for is a guest with Windows 11, which needs EFI anyway |
| 2026-12-04 | The destructor of the passthrough device waits for its watcher thread without a limit, which takes back the decision of 2026-11-27 to go on after ten times 30 seconds | Going on frees the instance under a thread which runs. A wait which does not end is a VM which stays in the state "stopping", with a line in the log which says what it waits for; that is the smaller harm, and a kernel which keeps the thread keeps the device as well |
| 2026-12-04 | The watcher thread stays a thread which works in every state of the VM; the root port and the passthrough device are told when the VM is powered off and involve nothing of the VM from then on | The host waits for its device in a VM which is off as in one which runs, so the thread cannot be one of those PDM suspends. What it did for a guest has no guest after power-off, and what it used for that is destroyed before the device is |
| 2026-12-04 | The third version of that change went to the branches without a third reading | What it adds to the second are the two things its reader asked for, a return at the top of a function and one more condition of a loop; run 428 built and tested it |
| 2026-12-04 | The window at the end of a VM is not reported to upstream | It is in the code of this work: upstream has no thread of a device which works while the VM is being destroyed |
| 2026-12-04 | What the stand-in for PDM in the testcase does at the end of a VM goes by what was read in the VMM: the order of powering off and of destroying, and which VMs are powered off | The stand-in had the reverse order by assumption, and with it no test could show the window |
| 2026-12-04 | Parts with Windows in the machine which stands in for a host are left out on runners with an AMD EPYC 9V45 as well | Run 429: Windows did not get through its start there in any of the four parts, as in run 268 on that processor, and the waiting took three and a half hours of a run which ended 90 seconds before its limit. Every AMD processor a runner has had so far is on the list with that, so such parts tell something on runners with an Intel processor only |
| 2026-12-04 | The build for machines with real hardware of the head with the change about the end of a VM is not published before a run has had Windows with a device on that head | The change is in what every VM with a device goes through at its end, and the parts which have Windows with a device did not get to the device in run 429. The parts with the Linux guest pass and the code does not know its guest, so this is caution. Nobody waits for the build, and the one which is published stays the one which is fetched |
| 2026-12-04 | The first new test of the change about the end of a VM is run on the code as it was, on a branch made for that (`scratch/vmoff-old`, run 436) | A fix comes with a test which was seen failing against the device as it was (2026-11-11), and what a reader works out is not a run. A run which is to fail shows it without a failed run |
| 2026-12-05 | The parts with Windows are run on the 7.1 line with the KVM backend after all, on a runner with an Intel processor (run 437) | Windows with a device had last run on that line on 2026-11-21, before the errors of the host, the device held on to, the audio controller, the large drive and the change about the end of a VM. The code of the device is the same on both lines; the VMM and Main under it are not |
| 2026-12-05 | The simulation gets a phase in which the host asks for its device in the moment a VM is powered off or destroyed, placed by the log of the VM (`offremove`) | It was what no run with a kernel had of the change of 2026-12-04. Powering off takes a millisecond and destroying 30 to 80, so nothing but the log of the VM places the asking |
| 2026-12-05 | The phase is run on the code as it was (run 439) and, as that passes it, on two branches made for it with the port as it was and the device as it is (runs 441 and 442) | A check is worth what it fails on. The code as it was does not tell the port late when a host asks; the two branches do in three rounds of six, which is the moment the reading of 2026-12-04 was about |
| 2026-12-05 | The change about the end of a VM stays as it is, although the interrupt it prevents ended no VM process with a KVM backend in six rounds | For a VM whose processor the kernel driver of VirtualBox runs the reading stands, read and not seen; and a port has no business with a guest once the VM is powered off |
| 2026-12-05 | Four rounds of the phase are in the part `plughost`; the six stay in a part to ask for, `offhost` | Every run with a change to the code has them then, for about 400 seconds. The rounds after the fourth went as the fourth in five runs |
| 2026-12-05 | The part `plughost` is run on the 7.1 line with the KVM backend (run 444) and once with the whole tree built with the sanitizers (run 445), both without a change to the code | The phase had run on two of the three lines. And what the last two changes to the device are about, a thread which lets go of a device while the VM is destroyed and a device held on to after an error, had been with the sanitizers in the testcase only, whose stand-in for PDM is not PDM; no part about the hot-plug of the host or about an error had run with them in a VM |
| 2026-12-05 | A run with the sanitizers checks by itself that the VM process and VBoxSVC have the address sanitizer in them (meta `4532b14`), and Windows with the device of two functions is run that way once (run 446) | Such a run told that its programs have the sanitizers by how its tree was built only, which is a conclusion and not something seen in the run. And of what the simulation has, Windows with a device of two functions is nearest to what this is for; it had not run with the sanitizers, and Windows with the drive alone had last on the head of 2026-11-24 |
| 2026-12-05 | The whole device is read before the hardware test by two readers who wrote none of it, one for what comes from the guest and from the device, one for threads, locks and lifetimes, and every finding is checked against the code before anything is changed | Each change had its reader; what the changes do to each other nobody had read, and the device is what a hostile guest and a hostile device on a cable get to. Two readers with one question each read the whole file each, where one with both questions would have read it thinner |
| 2026-12-05 | What the readers found is changed in six commits, each with its test, and the tests are run on the device as it was (run 450). The one about the sizes of config space accesses is not among those: the tree of that run has that change | The rule of 2026-11-11 for a fix. Run 450 shows the use of freed memory with the address sanitizer and four other failures, see "A reading of the whole device for security" |
| 2026-12-05 | The MSI-X table of the guest is allocated once and the handler goes by the layout the VM was built from, where an access which is on its way could have been waited for instead | Waiting takes a lock in every access of the guest to the trapped pages, or all EMTs gathered for putting a device in. Memory which stays makes a late access harmless without either |
| 2026-12-06 | The watcher thread takes a notification and notes down which device it is about with the lock of the slot held | The first version looked at the number of the device after taking the notification, which the reader of the change found to leave a window of a few instructions. With the lock the two are one step for whoever puts a device in; the thread needs that lock a moment later anyway |
| 2026-12-06 | The six commits are on branches of their own first, and the branches of the merge requests are moved to them when the simulation has run with them (runs 452 and following) | They change the watcher thread, the putting in of a device and the destructor. The testcase has all of that; the simulation has it with a kernel, and the branches of the merge requests are what a machine with real hardware fetches |
| 2026-12-06 | What the readers noted and what is not changed stays for after the hardware test: a memory BAR smaller than a page, the setting of the host about interrupt remapping which the device does not look at, and three waits | None is a way into the VM process or into the host; each is bounded, or a matter of how the host is set up. They are listed in the section |
| 2026-12-06 | Upstream is told of two things read in its code on 2026-12-03: where the EFI firmware puts large regions, and the set-up of the PCI buses for BIOS firmware, the second once it was shown with the code of upstream alone | Who this is for said yes to both on 2026-12-06. Neither is a matter of security. The first shows in the runs; the second was read only so far |
| 2026-12-06 | The two things are shown without a device of the host: the sample device of the tree with a BAR of four gigabytes for the first, a network adapter behind a root port for the second, in two phases on the runner which are asked for by name | The device model of upstream takes neither of the devices with four gigabytes the simulation has (runs 456 and 457), and what is to be shown is in the firmware and in the bus, not in the passthrough device. For BIOS firmware the guest boots from a CD with ISOLINUX, as its disk is for EFI firmware only |
| 2026-12-06 | Upstream is told of both: issues 1035 and 1036 | Both show with `main` as it is (run 458), and who this is for said yes |
| 2026-12-11 | The branches of the five merge requests are moved to the six commits of the reading | Every run asked for before that has passed: the testcase with the sanitizers on the tree (run 451), the simulation with every check counting on all three lines (runs 452, 459 and 460), Windows with a device (run 453), and the tests on the lines without a KVM backend (runs 454 and 455) |
| 2026-12-11 | What upstream has since 2026-10-20 is merged into the branches for the development line and for 7.2, after this and as a step of its own with its own runs; for 7.1 nothing of it is taken for now | It is a newer zlib on both lines, which a Linux build takes from the distribution and not from the tree, and on the 7.2 line two small fixes, to a multiplication in IPRT and to the reference time of the Hyper-V interface; none touches a file of this work, and the merges have no conflict. The two fixes do not apply to the 7.1 line as they are (the makefile of IPRT and a testcase differ), and the 7.1 branch of upstream did not get them |
| 2026-12-11 | The checklist script tells of a host which is set to hand out devices without interrupt remapping or without an IOMMU, and counts it as a missing item; the device model is left as it is | The reading noted that the device relies on the kernel refusing and looks at neither setting. The script is what is run on a host before a device is given to a VM, it only reads, and a check there costs no code in the VM process. Whether the device should refuse to work on such a host as well is left for after the hardware test |
| 2026-12-11 | The build which a machine with real hardware fetches is the one of run 468, from the head with the six commits of the reading and with what upstream has since October | It is what the branches are at. It was published when Windows with a device and the Linux guest with every check counting had run on that commit (runs 463 and 464), by the rule of 2026-12-04 |
| 2026-12-11 | The two small changes upstream's 7.2 branch got in December 2026 are taken over to the 7.1 lines and to `backports-7.1`; of the testcase of IPRT which has their checks, the part with those checks counts in the workflow and the rest is told | The rule for 7.1 is to try what 7.2 gets and a Linux host runs, and these apply but for three lists of a makefile and the lines with the revisions. The testcase as a whole fails on the runners in a part which is about their virtual processor, differently on two of them, so counting it would fail runs for nothing of this work |
| 2026-12-11 | A sleep of the host with a device in a VM: what it does was read and written down, the simulation has a reset of the device by the host in its place (the phase `hostreset`), INSTALL.md tells the two ways there are for a host which is to sleep, and part L of the hardware test asks for both cases. The device itself is not changed for it now | Nothing was written down about a device which stays on the host through a sleep, and nothing was tried. Whether the device should go out of the slot and come back by itself depends on what the driver of a graphics card does with a card which lost its power under it, which only hardware shows; for a drive it would be the worse way, as its driver gets over the reset by itself (run 473). Nothing in it is about what a device may reach: the kernel has the IOMMU working before a device has its registers again |
| 2026-12-12 | The two rounds about a sleep of the host get Windows as the guest, in a part which is asked for by name (`sleepwinhost`), and the script in the guest takes a word for reading from its drive once more | What this is for is a Windows guest, and INSTALL.md tells of a script of the host which takes the device out and puts it in around a sleep, which only a Linux guest has been through. By name, as a start of Windows where the device is takes long and the parts a run has by default have four of them |
| 2026-12-12 | While GitHub refuses to start runs, the branches of the merge requests stay where they are, what is written is marked as not run, a start is tried a few times a day, and runs are not looked for anywhere else | The switch is the fork owner's, as on 2026-11-15, and the rule of that day stands. The last four runs before it all passed, so what set it off this time is not known here |
| 2026-12-13 | What upstream has since 2026-12-12, a newer OpenSSL on both lines, is merged when runs can be made again and not before; the fork's copies of upstream's branches stay where they are until then | A merge of upstream is a step with its own runs, and there are none to be had. It is a library a Linux build takes from the distribution, so nothing a VM runs waits for it. The merges were computed and have no conflict |
| 2026-12-14 | A budget for runs of the workflow: at most ten hours of a runner in seven days and at most three runs on a day. The script which starts a run adds up the list of runs first and does not start one which does not fit. A script of the simulation is gone through with stand-ins before a run tries it, and upstream's head is not built by itself where upstream changed nothing a Linux build compiles | GitHub names the scale of the use as its reason for the stop, see "CI runs": 160 hours in a month, 81 of them in one week. Ten hours in seven days is about a quarter of that month. Which amount GitHub stops at is told nowhere, so the number is a guess to the low side. What waits fits into it: one run with Windows of about two hours, and the merge of upstream with three or four runs once the runs of 2026-12-11 are older than seven days |
| 2026-12-14 | With a Windows guest the way with a script of the host around a sleep is told as one which does not work, in INSTALL.md and in part L of the hardware test. The port is to tell a guest of a device gone and of a device put in one after the other, and to take back a press of the button which nobody answered when the device is taken by force | Run 476: Windows ends without the device where it finds the button pressed, a device gone and a device there all at once. A slot of a real machine does not tell that unless somebody is very quick, so it is the port of this work which is to do better. It is code of the device model: a test of its own, a reader, and runs within the budget before it goes to the branches of the merge requests |
| 2026-12-14 | The root port keeps a device which is put into the slot from a guest which has not taken note of the last one going, and shows it two seconds of the VM's time after the guest's last write to the port from then on; the time starts anew a hundred times at most. A press of the button which nobody answered goes with the device it was about, and a press for a device which is not shown is dropped. None of it is in the saved state | A guest which finds a device gone, a device there and a pressed button at once lets go of the device (Windows, run 476) or may take it for the one it had. Two seconds because a guest does things to a slot whose device went, and a device which appears in the middle of them is part of the old story to it: the hot-plug driver of Linux switches the slot off, waits a second and looks again. A time by the clock of the VM and not a list of what a guest has to have done, because that is the guest's own business and differs. The bound so that no guest waits without end. A guest which has taken note before the device comes gets it at once, as before: how long there is between the two is up to who puts the device in |
| 2026-12-14 | The next run with the simulation is started on `scratch/slot-press-72kvm`, which is the port change with three small commits on top: the port tells who presses the button whether the press was dropped. | Every flavor but `baseline` builds and runs the testcase first, so one run shows the three commits and the simulation, and the budget has room for about two hours until 2026-12-18. The risk is a run which ends early on a compile error or on a check of the test which is wrong; two readers found neither by reading. |
| 2026-12-15 | What needs no kind of processor runs first and by itself: the simulation of the port change is two runs, the part `errhost` and then the parts `win` and `sleepwinhost`. A run which is ended at its start on an AMD processor has no part in it which could run there. The rule of the budget stays as it is: after three starts on a day which were ended at once, no run is started on that day | Three starts on 2026-12-15 with all three parts each got an AMD processor and were ended in their first seconds (runs 478 to 480). The script which starts a run then refused the part `errhost` by itself as well, which would have run on any processor, and it was not started another way: starts which end at once are to stay few, GitHub stopped the workflow for the scale of its use, and a rule which is changed on the day it is in the way is none. So nothing was built on that day. Two runs cost about ten minutes of a runner more than one with everything, and the first tells whether the three commits compile and the test passes before the longer one is spent. Letting a run with everything go on on an AMD processor is no way either: with a part besides those with Windows it installs Windows there, forty minutes which tell nothing (`win_for_nothing` in `sim/run.sh`) |
| 2026-12-15 | Request 402 of the tracker (the IPv6 addresses of a guest among its guest properties) is written for Linux guests only, with numbered properties below the entry of an interface (`V6/Count`, `V6/<m>/IP`, `V6/<m>/Prefix`), and with limits: 8 addresses of an interface, 16 of the guest of which at most 8 link-local ones, 8 entries for interfaces without an IPv4 address, none for an interface with link-local addresses only. The reading of the kernel's text is in a file of its own with a testcase of the host. | The other guest systems cannot be tried here. Numbered properties fit the tree the IPv4 addresses are in. A VM has 256 guest properties at most and a property too many is refused, also one of another writer; a guest can have an interface for each container, so what the addresses can take has an upper bound (48 properties, and 24 more for the entries of interfaces without IPv4). The order of the entries does not follow the order of the kernel's text, which can be another one after each start. A testcase which needs no guest and no Guest Additions can run in the workflow as it is. The branch is not built yet: the run for it comes after those for the port and for the merge of upstream |
| 2026-12-18 | Release 7.2.24 of upstream is merged on branches of their own first, the 7.2 line with the KVM backend before the others, and upstream's heads are not built by themselves unless a merged head fails in a way which does not name its cause. The 7.1 lines get those of its fourteen changes which have code there, read by a second reader before they are pushed anywhere | The changes are small and in files this work does not touch, and a build by itself is half an hour of the ten the week has; the line with the KVM backend is the one the simulation runs on. Upstream gave its 7.1 branch none of the changes; since 2026-11-20 the 7.1 lines here get what the 7.2 line gets and what has code there |
| 2026-12-18 | The run with Windows for the change to the port is tried on two more days, 2026-12-19 and 2026-12-20, with three starts a day at most. If none of them gets a runner on which Windows runs at that depth, release 7.2.24 goes onto the branches of the merge requests without the change to the port, merged by itself and with a run of its own for each line, and the change to the port stays on its branches until a run with Windows has passed (provisional) | Six starts in a row got an AMD processor (runs 478 to 480, 482, 483 and 485), and which processor a run gets is not ours to choose. The merge of the release was put on top of the change to the port, which is right while that change is a day from its last run and wrong when it keeps the fixes of a release off the branches for longer. Those fixes are in files this work does not touch, and run 484 passed with both. The rule stays that the change to the port becomes part of a merge request only after the simulation with Windows has passed with it |
| 2026-12-18 | The branch with the changes of release 7.2.24 for 7.1 is pushed, and its build with the testcases of the tree is the first run of 2026-12-19, before the runs for the merge of upstream and before the tries with Windows | These are the fixes of a release for a line which this work keeps, and nothing about them waits for the run with Windows, which is about another change. A run which needs no kind of processor comes before the tries with Windows in any case, see the decision of 2026-12-15 |
| 2026-12-18 | The runs of 2026-12-19 are, in this order: the changes of release 7.2.24 on the branch for 7.1, the branch of request 402, then the tries with Windows, hours apart. The runs for the lines of this work with the release merged wait until it is known how the run with Windows ended | A run on a head which has the change to the port is worth nothing if the run with Windows shows that the change has to be altered, and the head without it is another tree. The two runs before it cannot lose their worth that way. Which of the two trees a line is run with is decided when the run with Windows has passed, or has not come about by the end of 2026-12-20; both are prepared as branches, see "Release 7.2.24 of upstream" |
| 2026-12-21 | `backports-7.1` is moved to the head which has the changes of release 7.2.24, although one of its eleven files, `DevVGA-SVGA3d.cpp`, is compiled by no build of this workflow. The description of the merge request says so, and the workflow compiles that file alone from here on, tried, wherever the build is without the 3D part of the graphics device | The build without a user interface has no 3D part on any line, so no run before compiled that file either; what changed in it is a few lines, read by two. Keeping the ten other files off the branch for it would be the worse of the two |
| 2026-12-21 | The testcase of request 402 and the compiling of the two files of the guest service count in the workflow, after one run in which they passed | As with the testcases before: a thing which is new is tried once and counts once it has passed |
| 2026-12-21 | The change to the port becomes part of the merge request for 7.2 with the KVM backend, together with release 7.2.24 (`44d31378`), without a run of the parts with Windows on the head which has the release merged. The other lines get both after a run each, and a build for machines with real hardware of the new head follows those runs | Run 488 has the parts with Windows on the tree which the first of the two merges gives, and run 484 the ten parts with the Linux guest on the head itself; the release changes no file of this work. The bound of 2026-12-20 was reckoned with six starts, which did not come about as no run was started on those two days, and the first start after it got a runner on which Windows runs at that depth. Of the three runs a day has, the lines which have no run with the change come before a second run of the line which has two |
| 2026-12-21 | The branches of the development line, of 7.2 and of 7.1 take release 7.2.24 and the change to the port after a run of the tests each (runs 489 to 491), without a run of the simulation on them; the branch for 7.1 with the KVM backend waits for a run of the simulation | It is the change and the merge which went through the simulation on the 7.2 line with the KVM backend (runs 481, 484 and 488), and the port and its test are the same on every line. The line for 7.1 with the KVM backend is the one on which the simulation runs the device for 7.1, so that is what it is moved by; a run of the simulation on the development line follows as well |
| 2026-12-21 | The runs of a day are six at most, where they were three. The ten runner hours in seven days stay, and so do the three starts ended at their start after which no run starts on a day | The hours are what the use of the fork is counted by. The count of a day was a second brake of mine, and it made the plan of one day take three, with the build for the hardware test waiting behind the runs of the lines. The six of the first day were used, and the seventh run waited for the next day |
| 2026-12-21 | The cause of report 1057 of the tracker of upstream (HDA sound, bytes changed in a guest) is written to that report as a comment, and the change is a branch of the fork. It is a report of somebody else and nothing of this work, the cause was found by reading while a reader had other work, and nothing of it was run here; the comment says so | It is a defect which loses data of users and whose cause is one line; the people who maintain the device get it with the least work for them this way. It is not a matter for the security contact: the device writes into the memory of the guest which programmed it, and the report with its measurements is public already. The user's word of 2026-12-06 and 2026-12-18 covers reporting what is found, without asking first |
| 2026-12-21 | The same is done with report 1055 (Direct3D timestamp queries which a guest uses again): a comment on the report with what was read and the change, and a branch of the fork. Nothing of it was built or run, and the comment says so | 3D is what the user named first for this side of the work (2026-11-22). The cause is a state the device never leaves for one kind of query, plain from the source of the device and of the driver, and the reporter has a test program which tells in seconds whether the change is right |
| 2026-12-21 | The device looks at `allow_unsafe_interrupts` itself and takes no device while it is on or cannot be read, with `VERR_PERMISSION_DENIED` and a message which names the file. The parameter of iommufd is read each time a function is opened (VM start and `plugpci`), before the kernel is asked for the device and once more when it has handed the device out, also with the legacy interface where sysfs has the file. The parameter of `vfio_iommu_type1` is read when the VM is built, before the group is touched and once more when the group has its IOMMU, and the VM does not start. A new key `AllowUnsafeInterrupts` takes a device all the same and leaves a line in the log. This was put off until after the hardware test on 2026-12-06 and is taken up now | The target must not rest on a host being set right, the hardware test is not in sight, and on a host which is set right the check costs two small reads. The first reader found that reading only when a function is opened leaves a hole with `vfio_iommu_type1` and a slot which starts empty (the kernel looks once, when the group gets its IOMMU); the second found nothing of weight and seven small things, among them a container which iommufd serves next to the other module, which is why both files are read there. The third found two things of middle weight: with iommufd the parameter could go on between the look of the device model and the look of the kernel, at every open, so it is read a second time and the device is closed again if it is on then; and a process which is shown the file of one module and not of the other is told wrong, which the texts say now where they said the opposite. The fourth found nothing of weight. A file which cannot be read counts as on: no device from a host of which it cannot be told. The key is not named in the error messages, it is in the manual text of the device and in INSTALL.md |
| 2026-12-21 | Request 810 (OEM strings of one's own in the DMI table) is taken up after all, within the table as it is: up to eight short strings, no larger table | The reason it was left on 2026-11-24, that any more strings need a larger table, was wrong for short ones; a name or an address is what the request asks for first, and that fits. The runs for it wait for the budget; the runs of the passthrough work go first |
| 2026-12-22 | The check of the device for `allow_unsafe_interrupts` goes onto the three branches without the KVM backend as soon as its tests pass on each, and onto the branches with the KVM backend only after a run of the simulation with it; the 7.2 line with the KVM backend first | The tests run the device against a kernel which is made up; the simulation is the only place where it meets a real kernel with real parameters, and a device which refused there by mistake would refuse on the machine of the hardware test as well. The 7.2 line with the KVM backend is the one the package for that machine is built from |
| 2026-12-22 | Of the two runs which are left of the day after the tests, the simulation of the 7.2 line with the KVM backend goes first and the one of the development line second; the 7.1 line with the KVM backend, which waits for its simulation since 2026-12-21, waits a day more | The 7.2 line with the KVM backend is what the package for the hardware test is built from, and the development line is the one of merge request 1; nobody waits for a package of the 7.1 line |
| 2026-12-22 | A wait for a run is a background task of the session which reports back, not an alarm set for a later time | On the night to 2026-12-22 the session stood still from 00:00 to 04:39 UTC: an alarm set for 00:07 arrived with the next timer run only, and no run was started in that time. Four of the hours of the day were lost for runs, none of the work |
| 2026-12-22 | The simulation gets a phase which runs the device with the legacy interface of VFIO, container and group, against a real kernel (`legacy`, the last phase of the part `simhost`; meta `4aba94f`, not run yet) | A host whose kernel has no iommufd takes that interface. The testcase has it with a kernel which is made up, the simulation had it not at all. And the setting of `vfio_iommu_type1` for a host without interrupt remapping counts when a VM is built with that interface and nowhere else, so that is where the refusal of the device is tried. A fallback which the stage `unsafe_refused` had for some hours on this day took a later `plugpci` for that place, which was wrong, and is taken back (meta `628ecb9`); no run got to it |
| 2026-12-22 | The one failure of run 497 (phase `intxslot`: a guest which uses no MSI did not come up with the device in the hot-plug capable slot) gets no run for trying it again, and nothing in the device is changed for it. The simulation notes more for a guest which does not come up (`diag_busy`: where the processor of the guest is, five times; I/O APIC, APIC, clocks and timers of the VM; the counters of the VM and of KVM which move within five seconds; and the kernel of the guest is asked by SysRq, from the keyboard of the VM, for the backtrace of its processor and its blocked tasks) | The logs of the run cannot tell whether interrupts of the drive kept the guest busy, or its timer, or something else, and a change to the device for a cause which is not shown would be a guess. The phase had passed 22 times before and is part of every run with the part simhost, so when it happens again the log has what tells those apart. The six runs of the day were used. Later the same day the counters of the run were held against the earlier runs, and a reader who had not written the code went through the INTx path and the KVM backend of upstream: no cause, and a flood of interrupts of the drive is ruled out, so the device stays as it is. The simulation got three more notes for such a guest: the time of each thread of the VM process with the part of it the guest ran, the names of the kernel functions the processor of the guest is in, and the threads of the VM process as a debugger sees them |
| 2026-12-22 | The KVM backend of upstream gets a change for its timers and for the interrupt of the PIC after all, in the fork (`fix/nem-kvm-timer-deadline`, a merge request against `main` once it is built and run) | The decision of 2026-11-27 was to tell upstream and leave the code. Issue 1012 has had no answer in 25 days, issue 1053 says that the team is mostly gone, and report 1018 with the same remedy was closed by its author with nothing following. The check for it exists (phase `devtime`), and the development line runs on that backend in every simulation. The user's word of 2026-12-18 covers deciding it here. Nothing goes upstream but the issue which is there: no pull request is sent (the contributor agreement). What the reader found beside it in that backend (EM's own way for an interrupt of the PIC) is tried in a run before anything is said of it |
| 2026-12-22 | The notes which the simulation takes of a guest which does not come up (`diag_busy`) get a phase which takes them of a guest which is well: `diagself`, asked for by name with the part of that name. The run of 2026-12-23 which fetches the build has it | Those notes are written where a guest does not come up, which was once in 23 runs of the phase concerned, so no run has gone through them on a runner, and the day they are needed is the wrong day to find a mistake in them. The phase shows that each part works there (the registers and the names for them, the counters, the threads, SysRq, the debugger), gives what they say of a guest which idles to hold another against, and checks that the guest goes on after the look, which stops the process of the VM for a moment. About two minutes of a run |
| 2026-12-22 | Report 1066 of upstream (the uninstaller for Linux leaves the MIME database of the host for root alone to read) is taken up as merge request #17, and it and report 522 each get a short comment | The cause can be read in full and was, the change is one line, and the two reports are the same without either naming the other, which is what the comments add. No run is spent on it: no build of this work goes through that installer. Comments of this kind on reports of others are decided here since the user's word of 2026-12-18, as on 2026-12-21; both reports had no comment, and the tracker was searched before (which is how report 522 was found) |
| 2026-12-22 | Report 1067 of upstream (the Enter key of the numeric keypad in a boot menu): the cause is read and written down, the simulation gets a phase which shows it (`kpenter`), the comment on the report waits for that run, and the change waits for a build with the 16-bit compiler | The cause fits the report in every part and rests on three sources, but nothing here has seen it, and the frontend of the reporter could send something other than the scan codes assumed; one phase in a run which is made anyway settles that. The change itself is three lines, and it is no change unless the generated listings of the BIOS are made anew, which the builds of this work cannot do yet; a commit of `keyboard.c` alone would break the check of every build which can |
| 2026-12-22 | The work does not stop for want of planned work or of runs: when the list is empty or the runs of the day are used, it goes on with what advances VirtualBox as a whole. In this order: reading the code a guest reaches for defects (kept private, as the rules of upstream ask), reports and requests of the tracker, then what else is useful and can be checked. The timer of the session fires every hour, where it was every five | The user's word of 2026-12-22: go on until a limit ends it, and where nothing is planned, advance VirtualBox as a whole. It lifts none of the rules: no real name, nothing installed on the machine the work is done on, the budget of runner hours, nothing about a possible vulnerability in public text, and only what can be reproduced is reported upstream |
| 2026-12-22 | A run can build the BIOS of a VM from its C sources: with `VBOX_WITH_OPEN_WATCOM=1` among the arguments for kmk the workflow fetches Open Watcom 1.9, builds with it, has the listings of the BIOS written anew and keeps them with the logs. The change for report 1067 is a commit on the branch `fix/bios-keypad-enter` (local), and one run with the compiler and the phase `kpenter` is to build it, test it and make its listings (2026-12-25 or later, by the budget) | A change of the BIOS is no change for a build without the compiler unless the listings come with it, and nothing here could make them. The tree is for Open Watcom 1.9, which its project offers as a release file; it is fetched inside the run only. The file is not held to a hash before its first run, which prints the hash; that follows. A build with the compiler does not save its output for the builds which reuse output. What STATUS said on the same day about a check of the listings in a build with the compiler was wrong and is corrected in the section |
| 2026-12-22 | The reports about kernel modules of the Guest Additions which do not build after a kernel update of the guest (974, 1000, 1043 of upstream) are taken up, with a workflow of its own which builds the modules for the kernels of the distributions in containers (`ga-kmod`). Its runs count against the same budget. Where a version number cannot tell whether a kernel has a change (Ubuntu's kernels with numbers of their own) the code stays as it was (decided here, provisional) | Many guests are hit by each of them, the causes are known from the kernel's own history, and nobody of the project has answered. A build of VirtualBox does not show them: the modules are built in the guest, for its kernel. A wrong guess for a kernel without the change would be a driver which takes a null pointer when it starts, which is worse than a module which is not built. |
| 2026-12-24 | Report 1015 of upstream (the Manager and then the VM process end after a snapshot was cancelled) is taken up as an ordinary bug: two repairs on a branch of the fork, a phase of the simulation which makes a saving fail (`savefail`, asked for by name). The copies of upstream's branches in the fork (`main`, `VBox-7.2`) are brought up to upstream by GitHub's own function for forks from now on (`fork-sync.sh`), not by a push from this machine (decided here, provisional) | Both traces of the report are of code the owner of the VM reaches from the host alone (a snapshot and its cancelling), and the report is public with them, so nothing is given away by repairing it in the open. A saving which fails is something the simulation can make happen without a race: a folder too small for the state. A copy of a branch has no commits of its own, so bringing it up is a fast-forward wherever it is done, and done by GitHub no objects have to come through this machine, whose clone has no file contents of its own |
| 2026-12-24 | Upstream's update of the TPM library (libtpms 0.10.3) is merged into the two 7.2 lines and the development line on the day it came. For the 7.1 lines, which upstream gave nothing, the library's own release 0.9.8 (the same eight advisories) is brought in as a commit of this fork, by the rule of 2026-11-20 | A library with public advisories is not left in a line which is offered for use. Decided here, provisional |
| 2026-12-24 | The host driver not building for the RHEL 10.4 kernel of CentOS Stream 10 is reported to upstream (report 1071), and reports 974 and 1000 got a comment each | It is upstream's code, it is seen in a run of this fork with upstream's `main` and nothing of this work in it (`ga-kmod` run 4), anyone can see it with two lines in a container, and no report had it: the user's rule of 2026-11-27 for what can be reproduced and is not a matter of this setup. It is a build failure and no matter of security. The comments say what the runs showed and name the entries of upstream which already have parts of it (812 and 886, 918 and 955), found by a search before writing; the comment on 1000 was cut down to that cross-reference and the data for it. Decided here, provisional |
| 2026-12-24 | A change of an open pull request of upstream which a run here can check is taken into a branch of the fork by a merge of its author's own commit (fetched under `refs/remotes/upstream/pr-<number>`), never as a copy under another name, and with a phase of the simulation which shows the defect on a tree without it. First: pull request 1030 (report 1029, the x2APIC switched off), on `scratch/main-next` together with the branch for report 1015, so that one run has both | A check by a run is what this work can add to a change somebody else wrote, and the reports it is for stay open meanwhile. One run for two changes because of the hours of a week. Provisional: decided without the user, as asked on 2026-12-22 |
| 2026-12-24 | The builds of the maintenance lines (7.1, 7.2) compile the TPM library of the tree from now on (`--build-libtpms` in the workflow; `VBOX_SYSTEM_LIBTPMS=1` among the arguments for kmk asks for the one of the distribution). The other libraries which `configure` finds stay those of the distribution | Until now every such build had the TPM library of Ubuntu in it (0.9.3 on the runner) and none had compiled the one of the tree, which a sentence of this file had claimed for run 498. The TPM is what a guest talks to, the changes for the advisories of December are in the tree, and what is merged should be what is built and tested. The other libraries get their repairs with the distribution. Provisional: decided without the user, as asked on 2026-12-22 |
| 2026-12-24 | The change for reports 832 and 981 of upstream (the NVRAM file after a snapshot of a running VM) stays local until 2027-01-18; until then the simulation only shows what the code of upstream does | A part of it goes with the changes which are held back until that date. Provisional: decided without the user, as asked on 2026-12-22 |
| 2026-12-31 | The branch for Linux 7.5 (`fix/linux-kernel-7.5`) stays local until the first release candidate of 7.5, and is not offered as a merge request before a kernel of 7.5 was booted with its modules somewhere. Provisional | The second reader found that the first form of the branch would have left a loaded image without the right to execute where `vmap()` of 7.5 maps with larger entries, which would be a fault in the kernel of the host at the first call into the image. The branch maps executable memory with `vm_map_ram()` since then, which is read off the kernel source of one day in the merge window and neither built nor run; a build is not a test of that |
| 2026-12-31 | A change of the TPM type of a VM keeps the state of the TPM it had (put aside under a name of its own, taken back at a change back) instead of removing it | Removing it would have been less code and is what a new chip in a machine does. But the only way to get there is a setting which is changed in a moment, and a user who changes it by mistake would lose the keys the TPM holds for good (a Windows guest with BitLocker asks for the recovery key then) |
| 2026-12-31 | The status at the end of a PIO command with data (`E_Status` in the PIO setup FIS) is set in the same branch as the change for report 1075, as a commit of its own; the direction bit of that FIS and its two bytes of transfer count, which the second reader also names as not what a drive sends, are left as they are | Without the byte the Linux driver tells a program the status 0x00 for READ LOG EXT after the change for the report, so the report's own command would still not come back as from a drive. For the two other things no guest is known which looks at them, and nothing here can show a difference |
| 2026-11-23 | No second run is started for a branch and a flavor while one is in flight | The workflow cancels the older one then, which is what happened to run 298. Two runs of the same code at a time take two names for the commit |
| 2026-11-20 | The simulation gets checks for what is not part of the work and a VM for it needs all the same: a network behind NAT, an appliance exported and imported, a TPM 2.0 in the VM with Windows; and the workflow runs the testcases of the host services | The branches for 7.1 carry changes to these parts taken over from 7.2, which no check went through; and a Windows 11 guest, which is what the hot-plug is for, does not run without a TPM |
| 2026-11-13 | Unbuilt code is reviewed by independent readers and every point is checked against the code before anything is changed | No compiler and no test run are to be had for now; a second pair of eyes finds what the author no longer sees, and a reviewer can be wrong (one point was: the lock of a getter in Main) |

## Test tiers (see PLAN.md section 6)

| Tier | State | Commit | Note |
|------|-------|--------|------|
| T1 unit | running in CI, 71 tests, ACPI table check | `d3c17b14` | all pass with ASan, LSan and UBSan (run 451, on a branch with the tree the head has) and without them (run 452). For the head as it was on 2026-11-19, `f563e7f8` with 56 tests: runs 233 and 232 |
| T2 fuzz | running in CI | `d3c17b14` | four random tests: per run 2000 device models, 400000 operations on the root port and 40000 on the device in the slot, the last a second time with a device held on to after an error (since run 412); with the sanitizers 20000 models, 2000000 and 100000 operations (run 451; run 233 for the head of 2026-11-19, with three random tests); 200000 models with another seed and sanitizers (run 70, before WP3) |
| T3 kernel simulation | not run | | The driver takes PCI devices behind an IOMMU and refuses everything else; the sample devices of the kernel are not such devices, and the runners have no IOMMU. What T3 was to show of the kernel interface is what the hardware test shows |
| T4 system simulation | passes | `d3c17b14` | Run 452 on this head, in which every check counts: 527 checks with the Linux guest in ten parts, the drive, a device of two functions, a device with four gigabytes of memory, a graphics card, errors of the device, the hot-plug of the host and a switch. Windows with a device runs on the lines with the KVM backend of Cyberus Technology (run 453 for the 7.2 line). How it got there: run 232, 80 checks with the Linux guest and 27 with Windows on the runner, all pass (a run for finding out; run 231 before it failed for four waits of the simulation, see there). For the head before the last two commits: run 224, 79 checks, a run which fails if one of them does, with a Linux guest and an emulated NVMe drive behind an emulated IOMMU: passthrough with memory access by the device and MSI-X interrupts, pause and resume, the refused saved state, the hot-plug capable slot with `unplugpci` and `plugpci` (the guest being asked, and forced), the host asking for the device back, a start without the device, saved states with the empty slot. One device with one function. Windows as the guest so far with the empty slot only (run 226, 40 of 41 checks, not part of the strict run). See "Installation and the simulation" above. Since run 264, on the branch for 7.2 with the KVM backend of Cyberus Technology: a device with two functions in one IOMMU group, 59 checks with a Linux guest; the same on the head of the merge request in run 267 (169 checks in all, with the reset of the bus for functions which have no reset of their own), and with Windows on the branches for 7.2 and 7.1 (runs 265 and 266) |
| T5 hardware | not run | | needs a human with hardware, see [HWTEST.md](HWTEST.md) |

## Security requirements and what shows them

The requirements are in PLAN.md, section 4.

| | Shown by |
|---|----------|
| S1 | Test "Device without IOMMU, device which is not PCI". The interface the driver uses by default (IOMMUFD) has no mode without an IOMMU |
| S2 | The tests for MSI vector counts, the MSI-X table, capability lists and the layout from the configuration; the random test with made-up device models, with the sanitizers; "Interrupts with a host which is short of vectors". The fake kernel counts every request which is out of bounds, and every test checks that count |
| S3 | "Guest memory can not be made available to the device", also with the legacy interface |
| S4 | "The host takes the device back ...", "Hot-plug slot: the device is detached", "... interrupts of a device which was taken out", and after every operation of the random test of the slot: nothing of an absent device mapped into the guest or answering, the device file closed, no file descriptor more than before. The mapping of the guest memory is not removed with the device: it stays for the life of the VM (S11) and for the next device, while the device is taken out of the address space when it is let go of |
| S5 | The tests with a device which stops answering on every guest access path; the random tests; "INTx: raised while the guest changes the interrupt setup" for the one wait an EMT has, which is bounded |
| S6 | "Host address which is not a PCI address" |
| S7 | "I/O port BAR, device which stops answering", "Legacy VGA ranges ...", "Hot-plug slot: a graphics device with its legacy VGA ranges" (nothing answers at these ranges while the slot is empty, and nothing takes what is written), "Trapped BAR accesses do not need the mapping of the BAR", the removal tests |
| S8 | "Saved state is refused", "Hot-plug slot: saved states which are refused" |
| S9 | Review; part 1 of the hardware test says what the user of the VM needs |
| S10 | Runs 217 and 218; no compiler warning in a file this work changes |
| S11 | "Execution engines without fixed guest memory" |

## Ready for the hardware test

By the definition in PLAN.md, section 7:

1. WP0 to WP7 are done. WP8 (INTx), which was allowed to be missing, is
   done since 2026-11-22, another way than planned, see "INTx (WP8)".
2. T1 and T2 are green on the head of the merge request, with and without
   the sanitizers (runs 451 and 452; run 451 on a branch with the tree
   the head has). For earlier heads: runs 277 and 276 for the one with
   INTx, runs 232 and 233 for the one before it.
3. T4 passes on the head of the merge request (run 452, in which every
   check counts; run 277 for the head with INTx, run 232 for the one
   before it, run 224 for the one before the two commits ahead of
   that). T3 was not run; the table above says why.
4. The security requirements are mapped to tests, see above. S9 is a
   matter of the hardware test.
5. The tree builds without a compiler warning in a file this work changes.
   The manual and the man pages are updated; the manual itself is not
   built by the workflow.
6. HWTEST.md has the procedure, with what to expect and what to look at.

What the simulation has shown since this was written: a Linux guest
using the slot, Main and `VBoxManage` doing what they were written to do,
the kernel interface of a real kernel. And since run 226: Windows taking the root bridge,
the firmware tables and the empty slot; since run 250 Windows with a
device in the slot, on the branches with the KVM backend of Cyberus
Technology; since run 264 a device with two functions, with a Linux
guest, and since run 267 functions which the host can only reset
together; since run 327 an error of the device as the kernel of the
host reports it, and since run 333 the device leaving the host and
coming back by the host's own hot-plug, both with a Linux guest and
with Windows; since run 346 a device behind a switch, with a Linux
guest; since run 473 the host resetting the device under a Linux
guest, which is what a sleep of the host does to a device, and since
run 474 VirtualBox pausing the VM with the device for a sleep it is
told of. What the
hardware test is still the first to show: a
real device, a graphics card with its driver in the guest,
Thunderbolt, a cable which is pulled without the host being asked, an
IOMMU of AMD, a host which sleeps, and what a host does which is not
a virtual machine.

## CI runs

| Run | Ref | Flavor | Result | Note |
|-----|-----|--------|--------|------|
| 1 to 4 | `main` | baseline | failed | workflow problems (kBuild bootstrap not needed, libstdc++ header mix on the runner, script errors) |
| 5 | `main` | baseline | passed | reference: 12.5 min build, 871 warnings |
| 6 | code branch | tests | failed | build needs the product revision, which fork commits do not carry; now passed in by the workflow |
| 7 | `main` | baseline | passed | fills the build cache |
| 8 | code branch @ `7a9aba7f` | tests | failed | one compile error in the harness |
| 9 | code branch @ `5ee30cb8` | tests | passed | harness green against the unmodified device, 100 s |
| 10 | `scratch/irq-vectors` | tests | failed as intended | MSI vector count test against the unmodified device |
| 11 to 14 | `scratch/irq-vectors` | tests | mixed | development of the interrupt rework |
| 15 | `scratch/red-evidence` | tests | failed as intended | all new tests against the unmodified device |
| 16 | code branch @ `eb637e18` | tests | passed | 7 tests |
| 17 | `scratch/msix-shared-bar` | tests | failed as intended | MSI-X shared BAR test before the fix |
| 18, 19 | `scratch/msix-shared-bar` | tests | passed | development of the MSI-X and BAR rework |
| 20 | `scratch/red-evidence-2` | tests | failed as intended | three new tests against the driver before the rework, 13 failed checks |
| 21 | code branch @ `f31b5dda` | tests | passed | 10 tests |
| 22, 24 | `scratch/caps` | tests | failed | development of the capability list handling |
| 23 | `scratch/red-evidence-3` | tests | failed as intended | small MSI capability test against the driver before the change |
| 25 | `scratch/caps` | tests | passed | 13 tests |
| 26 | `scratch/red-evidence-4` | tests | failed as intended | capability list tests against the driver before the change; ran into the time limit |
| 27 | code branch @ `33ba49dc` | tests | passed | 13 tests |
| 28 | code branch @ `05617ea1` (as `scratch/msi`) | tests | passed | 16 tests |
| 29 | `scratch/red-evidence-5` | tests | failed as intended | three new tests against the driver before the MSI emulation, 14 failed checks |
| 30 | code branch @ `05617ea1` | tests | passed | 16 tests; first run with the watchdog for hanging tests |
| 31 | `scratch/red-evidence-4` | tests | failed as intended | hanging test stopped after three minutes with a backtrace |
| 32 | code branch @ `f3983a48` (as `scratch/dma`) | tests | passed | 18 tests |
| 33 | `scratch/red-evidence-6` | tests | failed as intended | DMA mapping tests against the driver before the change, 19 failed checks |
| 34 | code branch @ `b27efb27` (as `scratch/access`) | tests | passed | 22 tests |
| 35, 36 | `scratch/red-evidence-7`, `-8` | tests | cancelled | superseded by 37 and 38 |
| 37 | `scratch/red-evidence-7` | tests | failed as intended | access path tests against the driver before the change, quirk test last |
| 38 | `scratch/red-evidence-8` | tests | failed as intended | same with the read-only BAR test last |
| 39, 40 | `scratch/config`, `scratch/red-evidence-9` | tests | failed | a mistake in the fake kernel (copies of eventfds lost a flag) |
| 41 | code branch @ `cb26af23` (as `scratch/config`) | tests | passed | 26 tests |
| 42 | `scratch/red-evidence-9` | tests | failed as intended | configuration tests against the driver before the change, 12 failed checks |
| 43 | code branch @ `71037836` (as `scratch/reset`) | tests | passed | 29 tests |
| 44 | `scratch/red-evidence-10` | tests | failed as intended | reset and command register tests against the driver before the change |
| 45 | code branch @ `f9f95548` (as `scratch/docs`) | tests | passed | 29 tests |
| 46 | code branch @ `f9f95548` (as `scratch/docs`) | sanitize | passed | 29 tests, no reports from the sanitizers |
| 47 to 50 | `scratch/fuzz` | tests, sanitize | passed | first version of the fuzz test, up to 20000 models |
| 51 | `scratch/mutant-1` | sanitize | failed as intended | deliberate defect, caught by a unit test |
| 52, 55 | `scratch/mutant-2`, `-2b` | sanitize, tests | passed | deliberate defect not caught: tests improved |
| 53 | `scratch/fuzz` | sanitize | failed | configure ran into a time limit on the runner; it gets three attempts now |
| 54, 58 | `scratch/mutant-2c`, `-2d` | tests | failed as intended | the deliberate defect is caught by the unit test and by the fuzz test alone |
| 56 | `scratch/fuzz` | sanitize | passed | fuzz test aiming at edges |
| 57 | `scratch/fuzz` | sanitize | failed | the fuzz test found a leak with a capability being there twice |
| 59 to 61 | `scratch/dupcaps`, `scratch/red-evidence-12` | tests, sanitize | failed | compile error in the new test |
| 62, 63 | code branch @ `f4691957` (as `scratch/dupcaps`) | tests, sanitize | passed | 30 tests |
| 64 | `scratch/red-evidence-12` | sanitize | failed as intended | duplicate capability test against the driver before the change |
| 65 to 67 | `scratch/fuzz2` | tests, sanitize | failed, cancelled | a merge done wrong |
| 68, 69 | code branch @ `680a21c5` (as `scratch/fuzz2`) | tests, sanitize | passed | 30 tests and the fuzz test |
| 70 | code branch @ `680a21c5` | sanitize | passed | 200000 random device models with another seed |
| 71, 72 | code branch @ `7afa04ad` (as `scratch/legacy`) | tests, sanitize | passed | 31 tests and the fuzz test |
| 73 to 78 | `scratch/removal` | tests, sanitize | failed, cancelled | development of WP3 |
| 79, 80 | `scratch/removal` | tests, sanitize | passed | 34 tests and the fuzz test |
| 81 | `scratch/red-evidence-13` | tests | failed as intended | removal tests against the driver before the change |
| 82 | `scratch/mutant-3` | tests | failed as intended | deliberate defect (device memory mappings not replaced), caught |
| 83, 84 | code branch @ `24515f86` | tests, sanitize | passed | 34 tests and the fuzz test |
| 85, 86 | code branch @ `f6a1395f` (as `scratch/ssm`) | tests, sanitize | passed | 35 tests and the fuzz test |
| 87 | `scratch/red-evidence-14` | tests | failed as intended | saved state test against the driver before the change |
| 88 to 90 | `scratch/hotplug` | tests | failed | development of WP5 (test did not compile; a check of the new fuzz test was too strict; option of a CI tool) |
| 91, 100 | `scratch/hotplug` | tests, sanitize | passed | 39 tests, two fuzz tests, ACPI table check |
| 92 to 99 | `scratch/mutant-hp1` to `scratch/mutant-hp8` | tests | failed as intended | eight deliberate defects in the hot-plug slot, each one caught |
| 101, 102 | code branch @ `bd836fb5` | tests, sanitize | passed | 39 tests, two fuzz tests, ACPI table check |
| 103 | `scratch/slotclient` | tests | passed | first part of WP6, 42 tests |
| 104 | `scratch/slotclient` | sanitize | failed | a gap of the test harness: with the sanitizers the compiler uses a variant of `pread` the fake kernel did not catch |
| 105 to 109 | `scratch/mutant-sc1` to `scratch/mutant-sc5` | tests | failed as intended | five deliberate defects in the slot handling of the passthrough device, each one caught |
| 110, 111 | `scratch/mutant-sc6`, `scratch/mutant-sc7` | tests | failed to build | the two defects did not compile |
| 112, 113 | code branch @ `6176a66b` (as `scratch/slotclient`) | tests, sanitize | passed | 42 tests, two fuzz tests, ACPI table check |
| 114, 115 | `scratch/mutant-sc6b`, `scratch/mutant-sc7b` | tests | failed as intended | the two defects again, each one caught |
| 116 to 119 | `scratch/slotattach` | tests, sanitize | passed | second part of WP6, 43 tests |
| 120 to 126 | `scratch/mutant-sa1` to `scratch/mutant-sa7` | tests | failed as intended | seven deliberate defects in putting a device into the slot, each one caught |
| 127 | `scratch/mutant-sa8` | tests | passed | an eighth defect went unnoticed: the test did not have a device unplugged which was put in after an unplugging |
| 128, 129 | code branch @ `defa244c` (as `scratch/slotattach`) | tests, sanitize | passed | 43 tests with the missing case, two fuzz tests, ACPI table check |
| 130 | `scratch/mutant-sa8b` | tests | failed as intended | the eighth defect, caught now |
| 131, 132 | code branch @ `949a5c03` (as `scratch/slotempty`) | tests, sanitize | passed | third part of WP6, 44 tests, two fuzz tests, ACPI table check |
| 133 to 142 | `scratch/mutant-se1` to `scratch/mutant-se8`, `-se3b`, `-se8b` | tests | failed as intended | eight deliberate defects in starting with an empty slot, each one caught (runs 135 and 140 did not build, repeated as 141 and 142) |
| 143, 144 | `scratch/slotstate` | tests, sanitize | passed | fourth part of WP6, 46 tests |
| 145 to 147 | `scratch/slotstate` | tests, sanitize | passed | more cases: device memory which stays mapped, a state without the unit of the device |
| 148 to 160 | `scratch/mutant-st1` to `scratch/mutant-st13` | tests | failed as intended, 154 passed | thirteen deliberate defects in the saved state support. Twelve caught, two of these (149, 153) by a crash in the message of the PCI bus about another vendor ID, which is a defect of its own and got fixed. The seventh (154) changed nothing a guest or a state could tell and was replaced |
| 161, 162 | `scratch/slotstate` | tests, sanitize | passed | a device is let go of under the critical section of the slot, with a test |
| 163 | `scratch/mutant-st14` | tests | failed as intended | a fourteenth defect (a device is let go of without the critical section), caught |
| 164, 165 | `scratch/slotstate` | tests, sanitize | passed | with the message of the PCI bus fixed and a state with another vendor ID as a test; the tree of the code branch @ `fb6dca3a` |
| 166 to 179 | `scratch/mutant-su1` to `scratch/mutant-su14` | tests | failed as intended | all fourteen deliberate defects on the final tree, each one caught by a failing test, none by a crash |
| 181, 182 | code branch @ `fb6dca3a` | tests, sanitize | passed | 46 tests, two fuzz tests, ACPI table check |
| 180 | code branch @ `fb6dca3a` | baseline | passed | full build, the only kind which compiles the PGM change. 875 warning lines, none in a file the branch changes; `main` had 871 and 874 in runs 5 and 7, the number depends on how lines of parallel jobs fall together |
| 183, 184 | `scratch/slotifc` | tests, sanitize | passed | fifth part of WP6, 47 tests; the tree of the code branch @ `80a60fc9` |
| 185 to 192 | `scratch/mutant-if1` to `scratch/mutant-if8` | tests | failed as intended | eight deliberate defects in the interface for the management, each one caught |
| 193, 194 | `scratch/slotfuzz` | tests, sanitize | passed | first version of the third random test |
| 195, 196 | `scratch/slotfuzz` | tests, sanitize | failed | the random test with interrupts of the device in it: one did not arrive after the VM was suspended and resumed |
| 197 to 201 | `scratch/mutant-fz1` to `scratch/mutant-fz5` | tests | failed | of no use: started before run 195 was looked at, they fail for its reason |
| 202 | `scratch/red-evidence-15` | tests | failed as intended | the test for interrupts after suspend and resume against the driver without the fix |
| 203, 204 | `scratch/irqresume` | tests, sanitize | passed | with the fix, 48 tests; the tree of the code branch @ `07cbc95b` |
| 205, 206 | `scratch/slotfuzz2` | tests, sanitize | passed | the random test on top of the fix; 40000 operations in run 205: the device put in 1034 times, taken by the host 503 times, 837 states saved, 844 loaded, 713 interrupts of the device |
| 207 to 211 | `scratch/mutant-fy1` to `scratch/mutant-fy5` | tests | 207, 209, 210 failed as intended; 208, 211 passed | five deliberate defects which take a sequence of events to show. One is caught by the random test alone (207), two by other tests (209, 210). One changes nothing (208: the hold-off of the attention button is cleared when the link goes down as well). One went unnoticed (211: the watcher thread is not woken when a device is put back after a state was loaded), no test got to that |
| 212, 213 | `scratch/slotfuzz2` | tests, sanitize | passed | with a test for that case: 49 tests and three random tests; the tree of the code branch @ `c5cc9847` |
| 214, 215 | `scratch/mutant-fy5b`, `scratch/mutant-fy1b` | tests | failed as intended | the defect which went unnoticed is caught by the new test, the other one by the random test again |
| 216 | `scratch/mgmt` @ `6e85def2` | tests | failed | the first build of what was written from 13 to 15 November: one error in the tree (a status code `VBoxManage` does not have); the testcase was built and run nevertheless, 55 tests and three random tests passed |
| 217 | `scratch/mgmt` @ `a8da0d19` | tests | passed | the tree builds, 55 tests and three random tests pass; no compiler warning in a file this work changes |
| 218 | `scratch/mgmt` @ `a69d5a89` | sanitize | passed | the tree of the head of the merge request (`3d9ea801`); no reports from the sanitizers |
| 219 | `scratch/red-evidence-18` | tests, testcase expected to fail | failed | the testcase against root port and device as they were before the review: eight tests fail as they are to, then the random test of the device ran into the time limit, which a run cannot expect. The reason is the defect the INTx change is about, see the evidence table |
| 220 | `pci-passthrough-hotplug-v1` @ `3d9ea801` | sim, not strict | passed | first run of the simulation, 53 minutes. On the runner: 14 checks, all pass (VM with an empty hot-plug capable slot, the guest takes the slot, `plugpci` refused for a device which is not there, saved state). In the virtual machine standing in for the host: set-up passes (nested KVM, IOMMU, drive bound to `vfio-pci`), VMs with the drive start, their guest does not get through its start in three attempts of ten minutes each; the test setup is too slow at that depth of nesting, see above |
| 221 | `pci-passthrough-hotplug-v1` @ `3d9ea801` | sim, not strict | passed | 17 minutes. On the runner as in run 220, all pass. Host emulated in software: the VM of VirtualBox ends with a triple fault at once in all five phases. Host on KVM with slow timers in the VM: 15 checks, all pass: a guest reads from and writes to the passed through drive, MSI-X interrupts, pause and resume, saving the state refused |
| 222 | `pci-passthrough-hotplug-v1` @ `3d9ea801` | sim, not strict | passed | 24 minutes, a runner of another kind (Azure; 220 and 221 were on AWS). 67 checks, 65 pass: all of run 221 with the host on KVM, and the device in the hot-plug capable slot: `unplugpci`, `plugpci`, forced removal, the host asking for the device back, a start without the device, a saved state with the empty slot. The two which fail are one wrong expectation of the check: a device which is there when a state is loaded is put into the slot by itself |
| 223 | `pci-passthrough-hotplug-v1` @ `3d9ea801` | sim, not strict | passed | 20 minutes, AWS. 77 checks, all pass, none skipped: everything of run 222 with the corrected check, a state loaded with and without the device, and the script of the checklist of INSTALL.md on the runner and in the simulated host |
| 224 | `scratch/quiet-reset` @ `dd43ddf3` | sim, strict | passed | the head of the merge request with the commit about the log of a device on its way out: the tree builds without a warning in a file this work changes, 56 tests and three random tests pass, the simulation passes with 79 checks, 20 minutes, AWS |
| 225 | `scratch/quiet-reset` @ `dd43ddf3` | sanitize | passed | the same commit; no reports from the sanitizers |
| 226 | `pci-passthrough-hotplug-v1` @ `dd43ddf3` | winsim, not strict | passed | 31 minutes. The first Windows guest: Windows Server 2025 installed unattended into a VM with the empty hot-plug capable slot, on the runner. 41 checks, 40 pass: the root bridge is `PNP0A08` to Windows, the firmware hands native hot-plug over, the PCI driver of Windows runs the port, the slot registers show its hot-plug driver running the slot (the same check for the Linux guest passes too), saved state, second start. One fails: Windows did not shut down when the power button was pressed; not yet known why. See "A Windows guest" above |
| 227 | `pci-passthrough-hotplug-v1` @ `dd43ddf3` | winsim, not strict | passed | 74 minutes. The part with the Linux guest passes with its new checks: the slot registers read from the outside, and the power button, whose press arrives in the guest with and without the slot and after a saved state. The installation of Windows stood still 40 seconds after the VM was started and was given up after 50 minutes: the thread of the CPU had missed the notification of a timer, which is in VirtualBox as it is without this work (see run 227 under "Installation and the simulation"). Windows with the drive in the slot was not reached |
| 228 | `scratch/timer-wakeup` @ `20fd927d` | winsim, not strict | passed | 161 minutes, AWS. The head of the merge request plus the commit about the timer: builds, the 56 tests pass, the part with the Linux guest passes. Windows installs with no VM standing still, VirtualBox making up for a missed notification every ten to twenty seconds. Windows is seven times as slow as in run 226 (the paravirtualization interface, see run 228 under "Installation and the simulation"). The power button: Windows does not shut down in the VM with the slot and does in one without. Windows in the virtual machine standing in for a host did not get to its report in 50 minutes |
| 229 | `scratch/timer-wakeup` @ `20fd927d` | winsim, not strict | passed | 72 minutes, AWS. The Windows VM without a paravirtualization interface: setup in 569 seconds, a start in 63. The power button: Windows shuts down in the VM with the slot and in three VMs for comparison, and does not after a saved state was loaded, where the entry of the I/O APIC for the interrupt of the ACPI hardware has its remote IRR bit left set (see run 229 under "Installation and the simulation"). Windows in the virtual machine standing in for a host did not get to its report in 50 minutes again |
| 230 | `scratch/timer-wakeup` @ `f563e7f8` | winsim, not strict | passed | 106 minutes, Azure, an AMD processor. The commit about the I/O APIC on top: builds without a warning, the 56 tests pass, and Windows shuts down on the power button after a saved state was loaded. All 47 checks on the runner pass, with the Linux guest and with Windows (setup in 414 seconds, a start in 37). Windows in the virtual machine standing in for a host ran on an AMD processor for the first time and did not get to its report in 50 minutes: that machine did not tell of an invariant time stamp counter, so Windows read the time from the HPET (see run 230 under "Installation and the simulation") |
| 231 | `scratch/timer-wakeup` @ `f563e7f8` | allsim, strict for the Linux guest | **failed** | 93 minutes, Azure, an AMD processor. The first run of the flavor and of the changed scripts. Builds, the 56 tests pass, everything on the runner passes with the Linux guest and with Windows. Where the drive is, 60 of 64 checks with the Linux guest pass and four fail, all four waits which ended too early: two of the six VMs were three to eight times as slow as usual, with the emulated timers seconds behind, for a reason not yet known. Windows where the drive is no longer reads the HPET, shows its start screen and was not at its disk driver after 40 minutes (see run 231 under "Installation and the simulation") |
| 232 | `scratch/timer-wakeup` @ `f563e7f8` | allsim, not strict | passed | 43 minutes, AWS, an Intel processor. The simulation as changed after run 231. All 112 checks pass: 80 with the Linux guest (16 on the runner, 64 where the drive is, in 690 seconds), 27 with Windows on the runner (setup in 560 seconds, a start in 72). Windows where the drive is was skipped for the processor. The tree builds, the 56 tests pass |
| 233 | `scratch/timer-wakeup` @ `f563e7f8` | sanitize | passed | 9 minutes. The head with the two commits which are not about the device: the 56 tests and the random tests with 20000 device models, no reports from the sanitizers. The merge request was moved to this commit after it |
| 234 | `VBox-7.2` @ `edfe7955` | baseline | **failed** | 5 minutes. The first build of the maintenance branch 7.2 as upstream has it, for a build to compare with and to build on. It did not get to building: the `configure` of that branch does not know two options the workflow passes, which are of the `configure` of the development line. The workflow tells the two apart now |
| 235 | `VBox-7.2` @ `edfe7955` | baseline, exploring | passed (the build failed) | 5 minutes. `configure` passes with its own options. The build stops after a minute and a half at the translations of Main, which take a tool of Qt the runner does not have; the `configure` of the development line switches them off by itself in that case, the older one does not. The workflow does it for it now |
| 236 | `VBox-7.2` @ `edfe7955` | baseline, exploring | passed | 10 minutes. The maintenance branch 7.2 as upstream has it builds here, in 7 minutes 41 seconds; its output is kept for the builds of the branch with this work |
| 237 | `pci-passthrough-hotplug-7.2` @ `7374d28c` | tests, exploring | passed (stopped before the build) | 1 minute. The workflow marks the files which differ from the base as new and stumbled over the ones the branch deletes. Fixed in the workflow |
| 238 | `pci-passthrough-hotplug-7.2` @ `7374d28c` | tests, exploring | passed | 12 minutes. The first build of the work on the maintenance branch 7.2: the tree builds without a compiler warning in a file the work changes, the 56 tests and the three random tests pass, the ACPI table check passes |
| 239 | `pci-passthrough-hotplug-7.2` @ `7374d28c` | allsim, exploring | passed (no VM started) | 12 minutes. Builds, the tests pass. No VM of the simulation starts, on the runner or in the virtual machine standing in for a host: VirtualBox asks for its kernel driver. The 7.2 branch does not build its KVM backend for Linux on x86 and does not let a VM start without the support driver there; the development line does both since February 2026 (see "The maintenance branches") |
| 240 | `pci-passthrough-hotplug-7.2` @ `4b35fd22` | allsim, exploring | passed (the build failed) | 5 minutes. The same with the change of the development line which builds the KVM backend for Linux on x86: the backend of the 7.2 branch does not compile. It is the backend as it was before upstream made it build and work in January and February 2026. The change is taken back on the branch |
| 241 | `VBox-7.1` @ `e307f442` | baseline, exploring | passed (stopped at the checkout) | 1 minute. The 7.1 branch names the commit of kBuild in its tree and has no `.gitmodules` saying where to get it. The workflow fetches it itself now |
| 242 | `VBox-7.1` @ `e307f442` | baseline, exploring | passed (stopped in `configure`) | 2 minutes. kBuild is there. The `configure` of 7.1 does not know one of the options the one of 7.2 takes. The workflow asks the script which of them it knows now |
| 243 | `VBox-7.1` @ `e307f442` | baseline, exploring | passed (stopped in `configure`) | 2 minutes. The `configure` of 7.1 looks for kBuild one directory above where its repository has it. The workflow tells it where it is |
| 244 | `VBox-7.1` @ `e307f442` | baseline, exploring | passed | 13 minutes. The maintenance branch 7.1 as upstream has it builds here, in 10 minutes 55 seconds; its output is kept for the builds of the branch with this work |
| 245 | `pci-passthrough-hotplug-7.1` @ `ddd0b06f` | tests, exploring | passed (one file does not compile, one test fails) | 7 minutes. The first build of the work on the 7.1 branch. One file does not compile: the part taken from 7.2 uses a name for the page size of the host which 7.1 does not have. 58 of the 59 tests of the device pass; the one for a start without the device fails with a device whose MSI-X table has a BAR of its own, because two changes to the helpers of the device which the 7.2 branch has were not taken over (they do not touch the file of the device). Both put right on the branch |
| 246 | `pci-passthrough-hotplug-7.1` @ `bbf47bc0` | tests, exploring | passed | 7 minutes. The work on the 7.1 branch builds, the 56 tests and the three random tests pass, the ACPI table check passes |
| 247 | `pci-passthrough-hotplug-7.2-kvm` @ `2139a88e` | allsim, exploring | passed (seven checks of the simulation fail) | 27 minutes, AMD EPYC 9V74. The first build of the 7.2 branch with the KVM backend of Cyberus Technology: it builds with `--with-kvm` in 7 minutes 18 seconds and the tests of the device pass. On the runner every check with the Linux guest and with Windows passes on that backend (60 passed, 7 failed, none skipped). Every VM inside the virtual machine standing in for a host stops at its first step with `VERR_NEM_IPE_3` and nothing more in its log; see "Run 247" |
| 248 | `pci-passthrough-hotplug-7.2-kvm` @ `e45e74e1` | allsim, exploring | passed (one check of the simulation fails) | 74 minutes, Intel Xeon 6975P-C. With the change after run 247. Inside the virtual machine standing in for a host all 64 checks with the Linux guest pass on the backend of Cyberus Technology: the device passed through, in the slot, taken out and put in, a start without it, saved states with the empty slot. The 20 checks with the Linux guest on the runner pass. Windows does not get through its setup in 50 minutes there, keeping its time by the HPET (57 million reads), so Windows where the drive is was skipped. 87 passed, 1 failed, 1 skipped; see "Run 248" |
| 249 | `pci-passthrough-hotplug-7.1-kvm` @ `160d83a6` | allsim, exploring | passed (ten checks of the simulation fail) | 36 minutes, AMD EPYC 9V45. The first build of the 7.1 branch with the KVM backend of Cyberus Technology: it builds in 6 minutes 52 seconds, the tests of the device pass, the 19 checks with the Linux guest on the runner pass. Windows with the Hyper-V interface is installed in 276 seconds and does not go on after a saved state is loaded. Every VM inside the virtual machine standing in for a host stops at its first step, as in run 247, and the log names the register now. 67 passed, 10 failed; see "Run 249" |
| 250 | `pci-passthrough-hotplug-7.1-kvm` @ `2aaddf20` | allsim, exploring | passed (six checks of the simulation fail) | 54 minutes, Intel Xeon 6975P-C. Windows where the drive is passes for the first time, all 35 checks: Windows starts with the drive in the hot-plug capable slot, reads from it, lets go of it when asked, takes it again, has it taken by force and takes it once more. With the Linux guest the device runs passed through on the 7.1 line. After the refused save of the state the VM stays in the state Saving on that line and the three phases after it do not start (four checks); Windows on the runner says nothing after its saved state is loaded (two checks). 95 passed, 6 failed; see "Run 250" |
| 251 | `pci-passthrough-hotplug-7.1-kvm` @ `3b085eca` | allsim, exploring | passed (twelve checks of the simulation fail) | 124 minutes, Intel Xeon Platinum 8573C. With `Console::i_saveState` returning its result: all 67 checks with the Linux guest inside the virtual machine standing in for a host pass on the 7.1 line, the three new ones about a snapshot among them. Windows on the runner goes on after its saved state is loaded and does not shut down (two checks). Windows where the drive is starts, reads from the drive, lets go of it when asked and then says nothing any more (ten checks, 70 minutes of waiting); not understood. 148 passed, 12 failed; see "Run 251" |
| 252 | `scratch/71-hardening` @ `ec8bcc46` | tests, exploring | passed | 8 minutes. The 7.1 branch with what was taken over from the 7.2 branch (26 changes, see "The 7.1 line and what the 7.2 line received after it"): it builds, every file the changes touch is compiled for ring 3 and for the kernel driver, without a warning in one of them; the tests of the device pass, the ACPI table check passes. The 7.1 branch was moved to this commit after it |
| 253 | `pci-passthrough-hotplug-7.2-kvm` @ `e759aa6f` | allsim, exploring | passed | 39 minutes, Intel Xeon 6975P-C. With the change to the KVM backend of Cyberus Technology about the Hyper-V registers in a saved state. Every check passes, 150 of them: the Linux guest on the runner and inside the virtual machine standing in for a host (67 there), Windows on the runner, which now goes on after its saved state is loaded and shuts down on the power button, and Windows where the drive is (35), which takes the drive, lets go of it, takes it again, has it taken by force and takes it once more. See "Run 253" |
| 254 | `pci-passthrough-hotplug-7.1-kvm` @ `65feb364` | allsim, exploring | passed | 63 minutes, Intel Xeon 6975P-C. The 7.1 branch with the same change to the backend and with the 26 changes taken over from the 7.2 branch. Every check passes here too, 150 of them: what was taken over has run in VMs, Windows goes on after a loaded state and shuts down, Windows where the drive is passes. See "Run 254" |
| 255 | `backports-7.1` @ `0bf9d4e6` | baseline, exploring | cancelled in its first minute | By mistake: the new way of reading the processor of the runner through the API was tried on this run with the option which cancels a run on the wrong kind of processor. Nothing was built. It showed that the reading and the cancelling work |
| 256 | `backports-7.1` @ `0bf9d4e6` | baseline, exploring | passed | 10 minutes. The 7.1 branch with the five commits taken over from the 7.2 line and nothing of the passthrough work builds from nothing (7 minutes 22 seconds), every part is linked. The copy of libslirp in the tree is compiled, without a warning in the files which were changed. The first run of the workflow with the steps which tell the processor of the runner |
| 257 | `pci-passthrough-hotplug-7.1-kvm` @ `1bfd163b` | allsim, exploring | passed (nothing was built) | One minute. The workflow takes the revision of the product from the newest commit of upstream it finds among the newest 50 of the branch, and this branch has 51 of its own since the last ones were merged in. A limit of the workflow, raised to 300 after it; nothing about the code |
| 258 | `pci-passthrough-hotplug-7.1-kvm` @ `1bfd163b` | allsim, exploring | passed | 42 minutes, Intel Xeon Platinum 8573C. The same head as run 257. Every check passes, 155 of them: the five new ones with a VM behind NAT (address, ping, a file fetched through the NAT library with the fixes taken over from 7.2), the Linux guest with the device, Windows with the empty slot, and Windows where the drive is, which passes for the fourth time in five runs. See "Run 258" |
| 259 | `pci-passthrough-hotplug-7.1-kvm` @ `9e858a53` | allsim, exploring | passed; one testcase outside of the simulation did not run | 57 minutes, Intel Xeon 6975P-C. With the size check in the ACPI device. Every check of the simulation passes, 172 of them: new are an appliance exported and imported (8) and Windows in a VM with a TPM 2.0 (9); Windows where the drive is passes for the fifth time in six runs. Seven of the eight testcases of the host services pass; `tstGuestControlSvc` ends in its first connect, as it does on every branch of upstream, and was rewritten after the run. See "Run 259" |
| 260 | `pci-passthrough-hotplug-7.1-kvm` @ `7f324666` | tests, exploring | passed | 15 minutes, AMD EPYC 7763. The build and the testcases, no simulation. The first build of the rewritten `tstGuestControlSvc`: it passes. All 16 testcases of the tree which the workflow runs since this run pass (host services, image formats, the audio mixing buffer, the USB mouse, the switch of the internal network), and the device testcase. See "Run 260" |
| 261 | `pci-passthrough-hotplug-7.2-kvm` @ `e759aa6f` | allsim, exploring | passed | 38 minutes, AMD EPYC 9V45. Every check passes, 172 of them, the first time for this branch with the VM behind NAT, the appliance, the TPM 2.0 and the testcases of the tree (15 pass). The first run on an AMD processor in which the VMs inside the virtual machine standing in for a host run on this backend: the second change about the register does what it is for, and Windows where the drive is passes there too, for the sixth time in seven runs. See "Run 261" |
| 262 | `pci-passthrough-hotplug-7.1` @ `80d2f488` | sanitize, exploring | passed | 11 minutes, Intel Xeon 6975P-C. The device testcase with the sanitizers on the 7.1 line: the 56 tests and the three random tests in full length pass, no report. 16 testcases of the tree pass, the rewritten `tstGuestControlSvc` among them |
| 263 | `pci-passthrough-hotplug-7.2` @ `5d633ceb` | sanitize, exploring | passed | 13 minutes, Intel Xeon Platinum 8573C. The same on the 7.2 line: the 56 tests and the three random tests pass, no report. 15 testcases of the tree pass |
| 264 | `pci-passthrough-hotplug-7.2-kvm` @ `e759aa6f` | sim, exploring | passed | 34 minutes, Intel Xeon 6975P-C. The first run of the simulation with a device of two functions (two NVMe controllers at one address, in one IOMMU group). Every check passes, 160 of them; 59 are the new part: both functions passed through, the device in the slot taken out and put in by naming either function, a start without it, a device of which one function is missing refused, a saved state, the host taking both functions back. See "Run 264" |
| 265 | `pci-passthrough-hotplug-7.1-kvm` @ `7f324666` | allsim, exploring | passed (two checks of the simulation fail) | 128 minutes, AMD EPYC 7763. 253 checks pass. New and passing: the device of two functions on the 7.1 line (59 checks), and Windows with such a device (41 checks: both controllers with the driver of Windows, both drives read, taken out, put in by naming the second function, taken by force, put in again). Failing: the kernel of the simulated host calls a reset of the bus failed which it has done, because the emulated root port never reports its link up (the phase about functions without a reset of their own, 8 of 9 pass); and Windows with the device of one function was stuck early in its start, once, for the hour the run gave it. See "Run 265" |
| 266 | `pci-passthrough-hotplug-7.2-kvm` @ `e759aa6f` | allsim, exploring | passed | 68 minutes, Intel Xeon 6975P-C. Every check passes, 284 of them. With the changed root port of the simulated host the kernel does the reset of the bus which the device asks for and reports it done: with the Linux guest (9 checks) and with Windows, whose device of two functions can only be reset together from the start (43 checks). Windows with the device of one function passes again; no start was stuck. See "Run 266" |
| 267 | `pci-passthrough-hotplug-v1` @ `f563e7f8` | sim, exploring | passed | 38 minutes, Intel Xeon 6975P-C. The branch of the merge request with what the simulation has got since run 232. Every check passes, 169 of them: the device of two functions (68, with the reset of the bus), the device of one function (67), and on the runner the VM behind NAT and the appliance for the first time on this branch. 12 testcases of the tree pass. See "Run 267" |
| 268 | `pci-passthrough-hotplug-7.1-kvm` @ `7f324666` | allsim, exploring | passed (four checks of the simulation fail) | 145 minutes, AMD EPYC 9V45. 222 checks pass: everything with the Linux guest, with the reset of the bus now reported done on the 7.1 line too, and Windows on the runner. Windows in the VMs inside the virtual machine standing in for a host does not get through its start, three times out of three, which is the four failures. The counters of KVM tell what it is busy with: 6300 exits a second for 380 timer interrupts a second, which at that depth is all the time there is. See "Run 268" |
| 269 | `scratch/intx` @ `42d73998` | tests, exploring | passed | 10 minutes, Intel Xeon 6975P-C. The first build of the INTx change (WP8): it builds without a warning in a changed file, the tests pass, the rewritten INTx test among them. See "INTx (WP8)" |
| 270 | `scratch/intx` @ `42d73998` | sanitize, exploring | passed | 11 minutes. The same with the sanitizers and the random tests in full length: all pass, no report |
| 271 | `scratch/intx` @ `b2b6e1ee` | tests, exploring | passed | 10 minutes, AMD EPYC 7763. The second commit of the INTx change (the longest time between asking the device is 2 milliseconds): it builds, all tests pass |
| 272 | `scratch/intx` @ `b2b6e1ee` | sanitize, exploring | passed | 10 minutes, AMD EPYC 9V45. The same with the sanitizers and the random tests in full length: all pass, no report |
| 273 | `scratch/intx` @ `b2b6e1ee` | sim, exploring | passed | 45 minutes, Intel Xeon 6975P-C. 177 checks, none failed. The first run of the phase `intx`: a Linux guest which does not use MSI uses the drive with its line interrupt, through pause and resume and a reset of the VM. See "INTx (WP8)" |
| 274 | `scratch/intx-7.2` @ `601e7710` | tests, exploring | passed | 10 minutes, Intel Xeon 6975P-C. The INTx change on the 7.2 line: it builds, all tests pass |
| 275 | `scratch/intx-7.1` @ `97f447c7` | tests, exploring | passed | 8 minutes, AMD EPYC 9V45. The INTx change on the 7.1 line: it builds, all tests pass |
| 276 | `scratch/intx` @ `6fe456f0` | sanitize, exploring | passed | 13 minutes, Intel Xeon Platinum 8573C. The third commit, written after the change was read by a second reader: it builds, 60 tests pass with the sanitizers, no report |
| 277 | `scratch/intx` @ `6fe456f0` | sim, exploring | passed | 45 minutes, AMD EPYC 7763. 177 checks, none failed, the phase `intx` with the third commit among them. `pci-passthrough-hotplug-v1` has the INTx change as one commit after this run (`4add131b`) |
| 278 | `scratch/intx-7.2-kvm` @ `26e4045a` | allsim, exploring | passed | 133 minutes, AMD EPYC 7763. 264 checks pass, 5 fail, none for the device: Windows with one function stuck in its start twice (see "Run 268"), and the new step with Windows and INTx, which could not tell the kind of interrupt and after which the guest did not see the DVD telling it to shut down. Everything with the Linux guest passes, the phase `intx` with the KVM backend among it. See "Run 278" |
| 279 | `scratch/intx-7.1-kvm` @ `9f8f5cba` | allsim, exploring | passed | 110 minutes, Intel Xeon 6975P-C. 292 checks pass, 5 fail, the same five as in run 278 and for the step itself: the kind of interrupt not told, the DVD for shutting down not seen. Everything with the Linux guest passes, the phase `intx` among it, and both parts with Windows get through their steps with the slot. See "Run 279" |
| 280 | `feat/modifyvm-graphics-order` @ `ca3e5b3b` | tests, exploring | passed | 5 minutes. A branch from `main` without the passthrough work: it builds, the step for the testcase of the device ends well without one, and the two command line checks which need no 3D acceleration pass. See "Requests from the tracker of upstream" |
| 281 | `feat/modifyvm-graphics-order` @ `ca3e5b3b` | tests with `VBOX_WITH_3D_ACCELERATION=1`, exploring | passed | 7 minutes. All six command line checks for `modifyvm` pass |
| 282 | `scratch/intx-7.2-kvm` @ `26e4045a` | winsim, exploring | passed | 46 minutes, Intel Xeon 6975P-C. All 155 checks pass. Windows runs the controllers of both drives with a line interrupt, which the host shows as `vfio-intx` for both functions on one line, reads what is on the drives and shuts down when told to. See "Run 282" |
| 283 | `scratch/intx-7.1-kvm` @ `9f8f5cba` | winsim, exploring | passed | 42 minutes, Intel Xeon 6975P-C. All 155 checks pass: the same on the 7.1 line as run 282 on 7.2. Every branch of a merge request about the passthrough work has the INTx change after this run |
| 284 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | winsim, exploring | passed | 163 minutes, AMD EPYC 9V74. 93 checks pass, 5 fail, 1 skipped. The first run with the part `hdawinhost`, and on a runner on which Windows does not get through its start at that depth: all three parts with Windows in the simulated host waited for it in vain. See "Run 284" |
| 285 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | winsim with the parts runner, win and hdawinhost, exploring | passed | 60 minutes, Intel Xeon 6975P-C. 116 checks pass, 3 fail, 2 skipped. Windows goes through every step with the slot with a drive and an audio controller as the two functions of the device. The three which failed are about the driver of Windows for the audio controller, which the Windows of the simulation does not have. See "Run 285" |
| 286 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | package, exploring | passed | 11 minutes, AMD EPYC 9V74. The first package of a build, 110 MB; the release workflow published it in the release `hw-builds`. See "Machines with real hardware" |
| 287 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | sim, exploring | passed | 42 minutes, Intel Xeon 6975P-C. 177 checks pass, 2 fail: the first script for a machine with real hardware, run for the first time, ends at creating its VM. Everything else passes |
| 288 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | sim with the parts runner and simhost, exploring | passed | 29 minutes, Intel Xeon 6975P-C. All 109 checks pass, the script for a machine with real hardware among them with its 15 checks |
| 289 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | sim with the parts runner and simhost, exploring | passed | 33 minutes, Intel Xeon 6975P-C. 109 checks pass, 1 fails: the second script for a machine with real hardware, run for the first time, whose guest does not start. See "A second test" |
| 290 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | the same | passed | 48 minutes, AMD EPYC 7763. 109 pass, 1 fails: the guest of the second script is a unified kernel image now and says nothing in ten minutes |
| 291 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the part barhost, exploring | passed | 26 minutes, Intel Xeon 6975P-C. 38 pass, 2 fail. The first run with the device of four gigabytes: the first script goes through its 15 checks with it; the guest of the second says nothing, as in run 290 |
| 292 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the parts simhost and barhost, exploring | passed | 39 minutes, AMD EPYC 7763. 117 pass, 1 fails. With one CPU and slowed time the guest of the second script starts: 12 checks pass with the drive. With the device of four gigabytes the guest has the memory with its full size above four gigabytes, and what it wrote to both ends is in the file; the one check which failed expected a driver for a device which has none |
| 293 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the part barhost, exploring | passed | 19 minutes, Intel Xeon 6975P-C. All 40 pass. Both scripts for a machine with real hardware go through their checks with the device of four gigabytes, 15 and 12, and what the guest wrote to both ends of the memory is in the file |
| 294 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the parts barhost and vgahost, exploring | passed | 24 minutes, Intel Xeon Platinum 8573C. All 49 pass. The device of four gigabytes has a ROM, which the script binding the device and the guest read as the file is (13 checks of the second script). The new part with the VGA adapter of QEMU as the device: the first script 15, the second 16, the second with the legacy VGA ranges given to the guest 20. See "The ROM of the device" and "A graphics card, as far as the simulation has one" |
| 295 | `scratch/intx-7.2-kvm` @ `26e4045a` | the same | passed | 24 minutes, Intel Xeon 6975P-C. All 58 pass. The other scripts for a machine with real hardware run for the first time: the build as it is published is fetched and is the one listed, and the first script passes with it; the inventory, the checklist, and the publishing of a result to a repository made for the run. See "Every script once" |
| 296 | `pci-passthrough-hotplug-v1` @ `4add131b` | the same | passed | 24 minutes, Intel Xeon 6975P-C. All 58 pass: the development line, with its own KVM backend, does with the device of four gigabytes, its ROM and the VGA adapter what the branch for 7.2 does. The build which is fetched there is the published one, of the branch for 7.2 |
| 297 | `pci-passthrough-hotplug-7.1-kvm` @ `9f8f5cba` | the same | passed | 28 minutes, AMD EPYC 7763. All 59 pass: the branch for 7.1 with the KVM backend does the same with the device of four gigabytes, its ROM and the VGA adapter. New in the run: the script which binds the device gives it back to the host at the end (`bind.sh --undo`) |
| 298 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with its parts as they are by default now, exploring | cancelled | After 28 minutes, by the start of run 299: the workflow lets one run at a time be in flight for a branch and a flavor and cancels the older one. A mistake in starting the runs; it had got through the part on the runner. Run 300 is the same on another name of the same commit |
| 299 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the part barhost, exploring | passed | 24 minutes, Intel Xeon 6975P-C. All 50 pass. New: the one script for all which takes root (`hw/linux/tests.sh`) binds the device and has both tests pass, and the script with the checklist finds what the second test puts its guest together with |
| 300 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | sim with its parts as they are by default now (runner, simhost, mfhost, barhost, vgahost), exploring | passed | 62 minutes, Intel Xeon 6975P-C. All 211 pass: what the simulation had before, with the drive and with the device of two functions, and the two new parts after it, with the scripts as they are since run 299 |
| 301 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the part on the runner, built with 3D acceleration for VMs, exploring | passed | 20 minutes, AMD EPYC 7763. 37 pass, 2 fail. The first build with 3D acceleration and the first VM with it, see "3D acceleration for VMs". The two checks which fail were wrong themselves |
| 302 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the parts runner, barhost and vgahost, built with 3D acceleration, exploring | passed | 31 minutes, Intel Xeon Platinum 8573C. All 69 pass: the phase with 3D acceleration with its checks put right, the picture of the screen being what the guest wrote, and the two parts with a passed through device with this build |
| 303 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | package, built with 3D acceleration | passed | 15 minutes, AMD EPYC 9V74. The package `vbox-26e4045afd60-3d-ubuntu2404.tar.zst`, 155 MB, published in the pre-release next to the one without 3D acceleration |
| 304 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | sim with the part on the runner, the whole tree built with the sanitizers of GCC and with 3D acceleration, exploring | passed, the job having stopped | 25 minutes, AMD EPYC 9V74. The tree builds that way, in 22 minutes. The job stopped at the step after: the testcase of the passthrough device does not link with the sanitizers put in for the whole tree, as it puts functions of its own in the place of some of the C library, which the library of the address sanitizer wants too. The simulation did not run. A run of this kind leaves the steps with testcases out since |
| 305 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | the same | passed | 37 minutes, Intel Xeon 6975P-C. 35 pass, 2 fail. The first VMs with the sanitizers in the whole build: they run, the phase with 3D acceleration passes, and the address sanitizer has one finding, in the event queue of Main and not about a guest, which also is why a VM with a saved state was gone too early. See "VMs with the sanitizers" |
| 306 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the parts runner and win, built with 3D acceleration, exploring | passed | 47 minutes, Intel Xeon 6975P-C. All 86 pass. Windows with 3D acceleration for the first time: the Guest Additions installed in the guest, Windows started with 3D acceleration, the screen changed forty times, see "Windows with 3D acceleration" |
| 307 | `fix/event-queue-delete-type` @ `8e1ab048` | sim with the part on the runner, the whole tree built with the sanitizers, exploring | passed | 22 minutes, AMD EPYC 9V74. All 20 pass. The development line of upstream with the one correction to the event queue of Main: it builds with the sanitizers, its VMs run, and the address sanitizer has nothing to say where it had six reports without the correction (run 305) |
| 308 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the parts runner and win, the whole tree built with the sanitizers and with 3D acceleration, exploring | passed | 99 minutes, Intel Xeon 6975P-C; 58 of them the runner took to fetch the packages of a kernel. All 88 pass. Windows with 3D acceleration and everything else the part with Windows on the runner does, with the sanitizers: they wrote nothing |
| 309 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | sim with the parts runner, simhost and barhost, the whole tree built with the sanitizers and with 3D acceleration, exploring | passed | 61 minutes, AMD EPYC 7763. 135 pass, 2 fail. The parts with a passed through device with the sanitizers for the first time: the sanitizers wrote nothing. The two checks which fail are not about a finding of theirs, see "The parts with a passed through device, with the sanitizers" |
| 310 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | sim with the part barhost, built the same way, exploring | passed | 41 minutes, Intel Xeon 6975P-C. 57 pass, 1 fails. The part of run 309 once more: the test which counted twelve lines there passes, twice, and the sanitizers wrote nothing. The check which fails is the one which keeps names out of a result, set off by a path of the runner in what the fetched build says of itself |
| 311 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the part barhost, exploring | passed | 86 minutes, Intel Xeon 6975P-C; 53 of them the runner took to fetch the packages of a kernel, as in run 308. All 50 pass. The build which is fetched is the published one with 3D acceleration: it is fetched, is the one listed, and the first script for a machine with real hardware passes with it |
| 312 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the part vgahost, exploring | passed | 24 minutes, Intel Xeon 6975P-C. All 47 pass. The first run with the workflow keeping the packages of the kernel: none were kept yet, they were fetched in 5 seconds and are kept now |
| 313 | `pci-passthrough-hotplug-7.2-kvm` @ `26e4045a` | sim with the parts runner, mfhost and vgahost, the whole tree built with the sanitizers and with 3D acceleration, exploring | passed | 52 minutes, AMD EPYC 7763. 127 pass, 1 fails. The device of two functions and the VGA adapter with the sanitizers: they wrote nothing. The check which fails counted three lines of the device which say "Failed" and are the answer to a register read while a function was on its way out; they explain the twelve of run 309, see "The device of two functions and the VGA adapter, with the sanitizers" |
| 314 | `pci-passthrough-hotplug-v1` @ `4add131b` | sim with the parts runner, simhost and barhost, the whole tree built with the sanitizers, exploring | passed | 46 minutes, AMD EPYC 9V45. 130 pass, 1 fails. The development line with the sanitizers: they wrote nothing. The check which fails found a defect of the scripts for a machine with real hardware: a test started before the service of the test before it was gone, see "The development line, with the sanitizers" |
| 315 | `scratch/intx-7.2-kvm` @ `26e4045a` | sim with the part barhost, exploring | passed | 34 minutes, Intel Xeon 6975P-C. All 50 pass. The scripts for a machine with real hardware after their correction: the script which runs every test runs them one after the other, 15 and 14 checks. No line of a register read from a function on its way out was written, so nothing was there for the new count |
| 316 | `scratch/cfg-gone` @ `432ae816` | sanitize | passed | 12 minutes. The change which has the device not ask a function which is out of service, on the development line: the 57 tests, the one of a device taken back with its two new parts among them, and the three random tests in full length pass with the sanitizers, no report. AMD EPYC 7763 |
| 317 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | sim, not strict | passed | 49 minutes, AMD EPYC 9V45. The change on the 7.2 line with the KVM backend: the testcase passes, and all 211 checks of the simulation with a Linux guest do, in every part it has |
| 318 | `scratch/cfg-gone-7.1-kvm` @ `656e0e59` | tests | passed | 15 minutes, Intel Xeon 6975P-C. The change on the 7.1 line with the KVM backend: it builds, the 57 tests and the three random tests pass |
| 319 | `scratch/mutant-cg1` @ `9f19ab15` | tests | failed as intended | 8 minutes, AMD EPYC 9V45. A deliberate defect in the change: a read which fails is not looked at again for the function having gone out of service meanwhile. The part of the test which pulls the plug from inside a read fails, twice, and nothing else does |
| 320 | `scratch/mutant-cg2` @ `deaac27b` | tests | failed as intended | 12 minutes, Intel Xeon Platinum 8573C. A second deliberate defect: the device asks whether the function is in service or not. The read of the whole configuration space of a function which is out of service counts 65 reads which reach what stands in for the device, and the part with the plug pulled from inside a read counts two where one was under way. Nothing else fails |
| 321 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | package, built with 3D acceleration | passed | 37 minutes, Intel Xeon 6975P-C. The package `vbox-585a816662b0-3d-ubuntu2404.tar.zst`, 155 MB, with the change of 2026-11-24 to the device: the testcase passes on the head of the branch, and the release workflow published the package next to the two before it. `hw/builds.txt` has it as the build which is fetched |
| 322 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the part barhost, not strict | passed | 24 minutes, Intel Xeon Platinum 8573C. All 50 pass. The first run which fetches the package of run 321: the script gets the file which is listed, and the first test of the scripts for a machine with real hardware goes through its 15 checks with that build |
| 323 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | sim with the parts runner, win and winhost, the whole tree built with the sanitizers, exploring | passed | 62 minutes, Intel Xeon 6975P-C. All 110 pass. Windows Server 2025 with the drive in the hot-plug capable slot, VBoxSVC and the VM process built with both sanitizers: 32 checks with Windows and the drive, and the sanitizers wrote nothing in any part. See "Windows with a device in the slot, with the sanitizers" |
| 324 | `feat/nvram-firmware-setup` @ `83aa0765` | sim with the part runner, exploring | passed | 25 minutes, Intel Xeon 6975P-C. A branch from `main` for request 944 of the tracker of upstream. It builds; all 24 checks of the simulation pass, the new phase `fwsetup` among them: the firmware enters its setup when asked and takes the request back. One of the eight new command line checks passes, the others fail with a variable store which was just made. See "Requests from the tracker of upstream" |
| 325 | `feat/nvram-firmware-setup` @ `acd8fb87` | sim with the part runner, not strict | passed | 9 minutes, AMD EPYC 7763. The second commit of that branch: all eight command line checks pass, and all 24 of the simulation again |
| 326 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the part errhost, exploring | passed | 16 minutes. The first run of a part about the host reporting an error of the device. Its phase was skipped: the kernel of the runners has no module for making up such an error. See "An error of the device, in the simulation" |
| 327 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the part errhost, exploring | passed | 18 minutes, Intel Xeon Platinum 8573C. All 59 pass. The error is made from the runner, at the port in front of the device: 20 checks, with an error which is not fatal and with one which is. VirtualBox takes the device out of service, the guest notices, the VM runs on, the device is put back. After the fatal error the kernel of the machine called its own recovery failed, for what the emulated port does not tell |
| 328 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the part errhost, not strict | passed | 17 minutes, Intel Xeon 6975P-C. All 59 pass. The same with a port which lets the reset of the bus get through: the kernel's recovery succeeds after both errors, and the 20 checks pass again |
| 329 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the parts errhost and mferrhost, not strict | passed | 19 minutes, Intel Xeon 6975P-C. All 89 pass. The error of the device with a device of two functions: the kernel tells both drivers, each function is taken out of service once, the guest loses both drives and has them again after `plugpci`: 22 checks, and the 20 with one function again |
| 330 | `pci-passthrough-hotplug-v1` @ `432ae816` | sim with the parts errhost and mferrhost, not strict | passed | 15 minutes, AMD EPYC 9V45. All 89 pass. The two parts about an error of the device on the branch of the merge request: 20 and 22 checks |
| 331 | `pci-passthrough-hotplug-7.1-kvm` @ `656e0e59` | sim with the parts errhost and mferrhost, not strict | passed | 21 minutes, AMD EPYC 7763. All 89 pass. The same on the branch for 7.1 with the KVM backend |
| 332 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | winsim, exploring | passed (11 checks of the simulation fail) | 149 minutes, AMD EPYC 7763. 104 pass. Meant for the error of the device with Windows as the guest, which it did not get to: Windows did not get through its start in the machine standing in for a host with the drive and with the audio function, and stood still with the device of two functions, as on such runners before (item 4d under "Next"). Nothing of it is about the new step |
| 333 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the part plughost, exploring | passed | 14 minutes, AMD EPYC 9V45. All 55 pass. The device is unplugged from the host and plugged in again, by the hot-plug of the host's own kernel: 16 checks at their first run. See "The device leaves the host and comes back, in the simulation" |
| 334, 335 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | winsim, exploring | cancelled | Each within a minute, for having a runner of the kind run 332 had; the run after them is the one which was kept |
| 336 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | winsim, exploring | passed | 61 minutes, Intel Xeon 6975P-C. 258 pass, none fails, 1 is left out. The host reports an error of the device with Windows as the guest, in all three parts with Windows and a device: the device goes out of the VM, Windows runs on, takes it again after `plugpci` and reads from the drive, after an error which is not fatal and after one which is |
| 337 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the parts plughost and mfplughost, exploring | passed | 19 minutes, Intel Xeon 6975P-C. All 79 pass. The device of two functions is unplugged from the host and plugged in again: 16 checks at their first run, and the 16 with the drive again |
| 338 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim, not strict | passed | 72 minutes, Intel Xeon 6975P-C. All 315 pass. The first run of the simulation with its nine parts as they are by default now, the two about an error and the two about the device being unplugged among them; the testcase of the device passes in it |
| 339 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | winsim, exploring | cancelled | Within a minute, for its runner, as runs 334 and 335 |
| 340 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | winsim with the parts runner, win and mfwinhost, exploring | passed (1 check of the simulation fails) | 36 minutes, Intel Xeon 6975P-C. 147 pass. The device of two functions is unplugged from the host while Windows uses it: the host loses it, Windows finds it gone and runs on. Plugged in again it does not come back to the host, whose kernel cannot train the link of the port |
| 341 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | sim with the parts plughost and mfplughost, exploring | passed (2 checks of the simulation fail) | 32 minutes, Intel Xeon 6975P-C. 141 pass. The unplugging, an error, and the unplugging once more: the emulated port has lost the speed and width of its link after the phase with the errors (link status 2011 before, 2000 after), and a device which is plugged into it then is not taken. That is what failed in run 340, and it is the emulator |
| 342 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | sim with the parts plughost and mfplughost, exploring | passed | 29 minutes, Intel Xeon 6975P-C. 139 pass, none fails, 2 are left out with their reason: after the errors the device is unplugged once more, and is not plugged into the port which has no link width then. Both parts, the drive and the device of two functions |
| 343 | `scratch/cfg-gone-7.2-kvm` @ `585a8166` | winsim with the parts runner, win, winhost and mfwinhost, exploring | passed | 49 minutes, Intel Xeon 6975P-C. All 223 pass, none is left out. With Windows as the guest the device is unplugged from the host and plugged in again, with the drive (13 checks) and with the device of two functions (15): Windows finds it gone and runs on, and takes it and reads from the drive when it is back. The two errors after that pass as in run 336. The port has its link after the resets of the bus which the device of two functions needs |
| 344 | `pci-passthrough-hotplug-v1` @ `432ae816` | sim with the parts plughost and mfplughost, not strict | passed | 27 minutes, AMD EPYC 9V74. 139 pass, none fails, 2 are left out with their reason, as in run 342: the device is unplugged from the host and plugged in again, with the drive and with the device of two functions, on the development line |
| 345 | `pci-passthrough-hotplug-7.1-kvm` @ `656e0e59` | sim with the parts plughost and mfplughost, not strict | passed | 29 minutes, Intel Xeon 6975P-C. 139 pass, none fails, 2 are left out with their reason: the same on the 7.1 line. The first run which looks at the port before and after each error: link status 2011 before the error which is not fatal and 2000 after it, with nothing reset. It is the error injection of the emulator, see "What takes the width of the link" |
| 346 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the part swplughost, exploring | passed (3 checks of the simulation fail) | 17 minutes, Intel Xeon 6975P-C. 47 pass, 1 is left out. The first run with the drive behind a switch: the VM has it, the guest reads from it, and it is unplugged from the port of the switch (gone after 12 s). The port of the emulated switch has no link width from the start, so the drive is not plugged in again, and the two phases after that had no device. The third: the checklist script took the port in the IOMMU group of the drive for another device, which was the script |
| 347 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the part swplughost, exploring | passed (3 checks of the simulation fail) | 25 minutes, Intel Xeon 6975P-C. 63 pass, 1 is left out. With the drive behind a switch both errors go as without one: the root port reports, the driver of the drive two ports below is told, VirtualBox takes the drive out of service, and it is put back, also after the kernel reset the whole switch. The link capabilities of the root port are 00300604 before the first error and 00300000 after it: the defect of the emulator, seen. The unplugging after that fails: the port of the switch has a completed command pending since the reset and its kernel does not hear of the request |
| 348 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim with the part swplughost, exploring | passed | 19 minutes, Intel Xeon 6975P-C. All 68 pass, 1 is left out (the plugging in, which the port of the emulated switch cannot take). The drive behind a switch: both errors, the reset of the switch after the second, and the unplugging from the port of the switch after the phase cleared what the reset had left pending there. 37 checks in the part, the one which is left out among them |
| 349 | `pci-passthrough-hotplug-7.2-kvm` @ `585a8166` | sim, not strict | passed | 84 minutes, Intel Xeon 6975P-C. All 411 pass, 3 are left out with their reason. The first run of the simulation with its ten parts, the one with the drive behind a switch among them, and the first of all parts since the phases they share were changed for that one |
| 350 | `pci-passthrough-hotplug-v1` @ `432ae816` | sim with the part swplughost, not strict | passed | 19 minutes, Intel Xeon 6975P-C. All 68 pass, 1 is left out, as in run 348: the drive behind a switch on the development line |
| 351 | `pci-passthrough-hotplug-7.1-kvm` @ `656e0e59` | sim with the part swplughost, not strict | **failed** | 10 minutes, Intel Xeon 6975P-C. Not the simulation, which it did not get to: one test of `tstDevPciVfio` failed, "a state is loaded while the host waits for the device", and passed when it was run again in the same run. A check of the testcase which came too early, see the section of that name |
| 352 | `pci-passthrough-hotplug-7.1-kvm` @ `68c5b765` | sim with the part swplughost, not strict | passed | 22 minutes, AMD EPYC 7763. The head with the testcase waiting for the slot: the testcase passes, and all 68 checks of the simulation, 1 left out. The drive behind a switch on the 7.1 line |
| 353 | `pci-passthrough-hotplug-v1` @ `20438da2` | tests | passed | 10 minutes, AMD EPYC 7763. The same change of the testcase on the development line: it builds and `tstDevPciVfio` passes |
| 354 | `pci-passthrough-hotplug-7.2-kvm` @ `05f1d33a` | tests | passed | 11 minutes, AMD EPYC 9V74. The same change of the testcase on the 7.2 line with the KVM backend, which has it by a merge of the 7.2 line: it builds and `tstDevPciVfio` passes |
| 355 | `pci-passthrough-hotplug-v1` @ `20438da2` | sanitize | passed | 11 minutes, Intel Xeon 6975P-C. The head of the development line with the testcase waiting for the slot: the 57 tests and the three random tests in full length pass with the sanitizers, no report |
| 356 | `fix/doc-modifymedium-compact` @ `5476f2d7` | tests | passed | 5 minutes, AMD EPYC 7763. The correction of the text about `modifymedium --compact` (report 996 of the upstream tracker): it builds, and the help of `VBoxManage` has the corrected text, which a new command line check looks at |
| 357 | `pci-passthrough-hotplug-7.2-kvm` @ `05f1d33a` | sim with the parts simhost, mfhost, barhost and vgahost, not strict | passed | 67 minutes, AMD EPYC 9V74. All 215 pass. The first run with the third script for a machine with real hardware, in which the device leaves the guest and comes back while a driver of the guest has it: it passes with the drive (25 checks), with the device of two functions (27), with the device of four gigabytes (26, and once more from the one script for all) and with the graphics adapter of the emulator (31), whose driver takes the card again with its connector. See "Machines with real hardware" |
| 358 | `scratch/red-evidence-19` @ `c365019f` | tests, testcase expected to fail | failed as intended | 10 minutes, AMD EPYC 7763. The test for a function which is taken back during a write of the guest to its config space, against the device without the PCI lock at that place: the check it is about fails in both variants. Two more checks failed which expected an access that does not happen; they were taken out of the test afterwards. See "A second reader for four later commits" |
| 359 | `pci-passthrough-hotplug-v1` @ `2e4e6786` | sanitize | passed | 11 minutes, Intel Xeon 6975P-C. The head of the development line with the three commits which came of the second reading: the 58 tests and the three random tests pass with the sanitizers, without a report |
| 360 | `pci-passthrough-hotplug-7.1-kvm` @ `625a36ed` | tests | passed | 12 minutes, Intel Xeon 6975P-C. The two commits about the device on the 7.1 line with the KVM backend, which has them by a merge of the 7.1 line: it builds and `tstDevPciVfio` passes with its 58 tests |
| 361 | `pci-passthrough-hotplug-7.2-kvm` @ `572356d1` | sim, strict | passed | 103 minutes, Intel Xeon 6975P-C. 415 pass, none fails, 3 are left out with their reason. The simulation with its ten parts on the head which has the PCI lock where a function goes away for the guest, and the first run of all ten parts with the third script for a machine with real hardware |
| 362 | `pci-passthrough-hotplug-7.2-kvm` @ `572356d1` | package, built with 3D acceleration | passed | 12 minutes, AMD EPYC 9V45. The package `vbox-572356d18f9e-3d-ubuntu2404.tar.zst`, 155 MB, of the head with the PCI lock where a function goes away for the guest: the testcase passes in the run, the release workflow published the package next to the three before it, and `hw/builds.txt` had it as the build which is fetched until the one of run 366 |
| 363 | `scratch/red-evidence-20` @ `5a8518a8` | tests, testcase expected to fail | failed as intended | 11 minutes, AMD EPYC 7763. The test for a live state which is refused while an EMT has work of the device, against the device which holds the lock of its slot while the VM is told: the one check it is about fails, nothing else does |
| 364 | `pci-passthrough-hotplug-v1` @ `d85a8eed` | sanitize | passed | 11 minutes, Intel Xeon 6975P-C. The head of the development line with the change about a live state which is refused, and the texts: the 59 tests and the three random tests pass with the sanitizers, without a report |
| 365 | `pci-passthrough-hotplug-7.1-kvm` @ `4220a8d5` | tests | passed | 13 minutes, Intel Xeon 6975P-C. The same on the 7.1 line with the KVM backend: it builds and `tstDevPciVfio` passes with its 59 tests |
| 366 | `pci-passthrough-hotplug-7.2-kvm` @ `cc3dc981` | package, built with 3D acceleration | passed | 16 minutes, AMD EPYC 9V74. The package `vbox-cc3dc981fd82-3d-ubuntu2404.tar.zst`, 155 MB, of the head with both changes of the day: the testcase passes in the run with its 59 tests, the release workflow published the package, and `hw/builds.txt` had it as the build which is fetched until the one of run 378 |
| 367 | `pci-passthrough-hotplug-7.2-kvm` @ `cc3dc981` | sim with the parts runner, simhost and barhost, strict | passed | 49 minutes, AMD EPYC 9V74. All 130 pass. The simulation on the head with both changes of the day, and the first run which fetches the package of run 366: the script gets the file which is listed, and the first test of the scripts for a machine with real hardware goes through its 15 checks with that build |
| 368 | `pci-passthrough-hotplug-7.2-kvm` @ `cc3dc981` | sim with the part simhost, not strict | passed | 39 minutes, AMD EPYC 7763. All 114 pass. The first run in which the part with the device in the slot asks for a snapshot for which the VM is not paused: it is refused, nothing of it is left, and the VM runs on |
| 369 | `pci-passthrough-hotplug-7.2-kvm` @ `cc3dc981` | sim with the part simhost, exploring | passed (4 checks of the simulation fail) | 47 minutes, Intel Xeon 6975P-C. 122 pass. The first run of the phase with a guest which uses no MSI and the device in the hot-plug capable slot: the guest reads from the drive with INTx through the port, and a live snapshot is refused. The four are the phase expecting the guest to let go of the device when asked, which a guest without MSI is not told; the phase was wrong, see "Who waits for whom, in Main and in the root port" |
| 370 | `pci-passthrough-hotplug-7.2-kvm` @ `cc3dc981` | sim with the part simhost, exploring | passed (1 check of the simulation fails) | 44 minutes, AMD EPYC 7763. 125 pass. The phase as it is since, on the head without the change to Main: the VM process, told to end while a command waits for the guest to let go of a device, is still there 90 seconds later. That one is the check which fails, and what the change to Main is for |
| 371 | `pci-passthrough-hotplug-7.2-kvm` @ `d9083189` | sim with the part simhost, not strict | passed | 37 minutes, Intel Xeon 6975P-C. All 126 pass. The head with the change to Main: the VM process ends within a second, with the VM powered off in order. What the run also shows and no check looked at: the service takes the VM for one with a session afterwards, see the same section |
| 372 | `pci-passthrough-hotplug-v1` @ `d8d44eb9` | tests | passed | 10 minutes, AMD EPYC 7763. The development line with the change to Main: it builds and the tests pass |
| 373 | `pci-passthrough-hotplug-7.1-kvm` @ `2c7878c5` | tests | passed | 21 minutes, AMD EPYC 9V45. The same on the 7.1 line with the KVM backend |
| 374 | `pci-passthrough-hotplug-7.2-kvm` @ `d9083189` | sim with the part simhost, exploring | passed (2 checks of the simulation fail) | 41 minutes, Intel Xeon 6975P-C. 129 pass. The VM process is told to end twice, with nothing else going on and while a device is being taken out: it ends within a second both times, and both times the service does not know a minute later that the VM is off, which are the two checks. It is waiting for nothing; the state of the machine was left at "stopping". What the second change to Main is for |
| 375 | `pci-passthrough-hotplug-7.2-kvm` @ `b1136fa2` | sim with the part simhost, not strict | passed | 43 minutes, Intel Xeon 6975P-C. All 131 pass. The head with both changes to Main: the VM process ends within a second when it is told to, with nothing else going on and while a device is being taken out, and the service knows at once that the VM is off |
| 376 | `pci-passthrough-hotplug-v1` @ `2409b39e` | tests | passed | 9 minutes, Intel Xeon 6975P-C. The development line with both changes to Main: it builds and the tests pass |
| 377 | `pci-passthrough-hotplug-7.1-kvm` @ `6d552882` | tests | passed | 15 minutes, Intel Xeon 6975P-C. The same on the 7.1 line with the KVM backend |
| 378 | `pci-passthrough-hotplug-7.2-kvm` @ `b1136fa2` | package, built with 3D acceleration | passed | 20 minutes, Intel Xeon 6975P-C. The package `vbox-b1136fa26e96-3d-ubuntu2404.tar.zst`, 155 MB, of the head with the two changes to Main: the testcase passes in the run, the release workflow published the package, and `hw/builds.txt` has it as the build which is fetched. Run 379 fetched it |
| 379 | `pci-passthrough-hotplug-7.2-kvm` @ `b1136fa2` | sim with the parts runner and barhost, strict | passed | 29 minutes, AMD EPYC 9V74. All 51 pass. The first run which fetches the package of run 378: the script gets the file which is listed, its VBoxManage runs, and the first test of the scripts for a machine with real hardware goes through its 15 checks with that build |
| 380 | `main` @ `b6bea721` | sim with the part runner, exploring | passed | 10 minutes, AMD EPYC 7763. Upstream's code without any change, with the new phase `endpaused`: 23 checks pass and 2 are told as skipped, which are the two things in Main. With the VM paused and its process told to end, `showvminfo` fails afterwards until the service is started anew; with the memory of the guest being written to a file in that moment, the VM process is still there after 90 seconds, its main thread in `Console::i_powerDown()` |
| 381 | `pci-passthrough-hotplug-v1` @ `2409b39e` | sim with the parts runner and simhost | passed | 44 minutes, Intel Xeon 6975P-C. All 137 pass, none skipped. The same phase with the two changes to Main: the process ends within two seconds both times and the service has the VM as powered off at once. The first simulation of the development line with the two changes |
| 382 | `pci-passthrough-hotplug-7.1-kvm` @ `6d552882` | sim with the parts runner and simhost | passed | 46 minutes, AMD EPYC 7763. All 137 pass, none skipped. The first simulation of the 7.1 line with the two changes to Main, and the first time the phase `endpaused` runs with the KVM backend of Cyberus Technology: the process ends within two seconds both times, the second time with the file still being written when the session got closed, and the service has the VM as powered off at once. In the part with the drive the frontend is told to end with the device in the VM and while it is being taken out, and both end in order |
| 383 | `pci-passthrough-hotplug-7.2-kvm` @ `b1136fa2` | sim with the parts runner, simhost and mfhost, the whole tree built with the sanitizers, exploring | passed | 60 minutes, Intel Xeon 6975P-C. All 212 pass, none skipped, and the sanitizers wrote nothing, no file in any part. The first VMs with the sanitizers on the head which has the PCI lock where a function goes away for the guest, the lock of the slot let go of before a live state is refused, and the two changes to Main: the VM process told to end with the VM paused, with its memory being written to a file, with a device of the host in the VM and while one is being taken out |
| 384 | `feat/gim-kvm-clock-option` @ `e9f4b6c8` | sim with the part runner, exploring | passed (2 checks of the simulation fail) | 15 minutes, Intel Xeon 6975P-C. Request 580 of the upstream tracker, the KVM paravirtualization interface without its clock: it builds, 33 pass, 2 are the things of Main told as skipped. The guest sets the clock up where it is offered and not where it is not, and a saved state goes on either way. The two which fail: the guest without the clock runs with its time too slow, for what the KVM backend of upstream does with the timers of a VM. See "Request 580" |
| 385 | `feat/gim-kvm-clock-option` @ `e9f4b6c8` | sim with the part runner, exploring | passed | 20 minutes, Intel Xeon Platinum 8573C. 34 pass, none fails, 4 skipped: the two things of Main and the two about the time of the guest, which the phase takes now. With the clock 10 seconds of the guest take 11, without it 91 |
| 386 | `scratch/kvm-clock-7.2-kvm` @ `aba26798` | sim with the part runner, exploring | passed | 17 minutes, Intel Xeon 6975P-C. The same commit on the head of the 7.2 line with the KVM backend of Cyberus Technology: all 51 pass, none skipped. Without the clock the guest takes the TSC and keeps time, 10 seconds of it in 9 |
| 387 | `main` @ `b6bea721` | sim with the part runner, exploring | passed (1 check of the simulation fails) | 10 minutes, AMD EPYC 7763. Upstream's code without any change, with the new phase `devtime` and a VM which is told to have no paravirtualization interface: 23 pass, 2 are the things of Main told as skipped. The guest does not get through its start: its kernel finds the timer not ticking through the I/O APIC, and the VM stops with a guru meditation in the KVM backend of upstream, `VERR_NEM_IPE_5` |
| 388 | `main` @ `b6bea721` | sim with the part runner, exploring | passed | 15 minutes, Intel Xeon 6975P-C. The same code with the phase as it is now: 25 pass, none fails, 4 skipped. A guest with `no-kvmclock` takes the HPET as its clock source and 10 seconds of it take 91; the VM without an interface stops with the same guru meditation, told as skipped on such a tree. What issue 1012 tells upstream |
| 389 | `pci-passthrough-hotplug-7.2-kvm` @ `b1136fa2` | allsim, not strict | passed (2 checks of the simulation fail) | 177 minutes, Intel Xeon 6975P-C. 700 pass, 4 are left out with their reasons as before. The parts with the Linux guest and the parts with Windows in one run: the first with Windows since the changes of 25 and 26 November to the device and to Main, and the first of the phase `devtime` on a line for use, where a guest told not to use the clock of the interface and a guest in a VM without an interface both take the HPET and keep time, 11 seconds of the guest in 10. The two which fail are in the part with Windows and the device of a drive and an audio controller (`hdawinhost`): after the error which the kernel of the host takes for fatal the device is put back and Windows cannot start the drive (problem 10). The same step passes in the other two parts with Windows and in the two with the Linux guest. See "A drive which Windows does not start after an error the host takes for fatal" |
| 390 | `pci-passthrough-hotplug-v1` @ `5732c720` | tests | passed | 9 minutes, AMD EPYC 9V74. The development line with the two commits about the legacy VGA ranges of a graphics card: it builds, and the testcase passes with its 60 tests, the device for which the kernel has no such ranges (`tstVga`) and the graphics device with them in the slot (`tstSlotVga`) among them |
| 391 | `pci-passthrough-hotplug-7.1-kvm` @ `903f9a65` | tests | passed | 12 minutes, AMD EPYC 9V74. The same two commits on the 7.1 line with the KVM backend: it builds and the testcase passes |
| 392 | `pci-passthrough-hotplug-7.2-kvm` @ `c5e9ca0e` | sim with the part vgahost, exploring | passed | 24 minutes, AMD EPYC 9V74. All 62 pass. The first run of the third script for a machine with real hardware with `HW_VGA=yes`: 37 checks. The guest reads 0x67 from a register of the VGA adapter through the legacy ports, 0xff while the adapter is out of the VM, and 0x67 again when it is back, in both rounds. The checklist and the inventory tell that the kernel gives these ranges away. The testcase passes on this line too |
| 393 | `pci-passthrough-hotplug-v1` @ `5732c720` | sanitize | passed | 12 minutes, Intel Xeon Platinum 8573C. The same head with the sanitizers and the random tests in full length (20000 device models, 2000000 and 100000 operations): the testcase passes, the two tests about the legacy VGA ranges among its 60, and the sanitizers have no report |
| 394 | `pci-passthrough-hotplug-7.2-kvm` @ `c5e9ca0e` | winsim with the parts runner, win and hdawinhost, exploring | passed | 34 minutes, Intel Xeon Platinum 8573C. All 147 pass, 1 is left out as before. The part of run 389 which had two checks fail, again, on the head with the two commits about the legacy VGA ranges and with the new check of the memory addresses of the device on the host: after the error which is fatal the BAR registers of both functions are what they were, and Windows starts the drive and reads from it. The failure of run 389 did not come again |
| 395 | `pci-passthrough-hotplug-v1` @ `5732c720` | sim with the part vganohost, exploring | passed | 18 minutes, Intel Xeon 6975P-C. 50 pass, 2 are told as skipped on this tree as before (the two about the time of a guest without the clock, for the KVM backend of upstream). The first run of the part: the graphics card in a machine whose kernel is told not to give legacy VGA ranges away. A VM with `ExposeVga` does not start and says what the kernel lacks, naming the option and the parameter |
| 396 | `main` @ `b6bea721` | sim with the part vganohost, exploring | passed | 16 minutes, Intel Xeon 6975P-C. Upstream's code without any change: 34 pass, 5 are told as skipped (the two things of Main, the two about the time of the guest, and this one). The VM does not start either and says "Getting information for region 8 of opened VFIO device failed with 22 (VERR_INVALID_PARAMETER)". What issue 1013 tells upstream |
| 397 | `pci-passthrough-hotplug-v1` @ `5732c720` | sim with the part errhost, exploring | passed | 25 minutes, AMD EPYC 7763. 84 pass, 3 are told as skipped (the two about the time of a guest as before, and one of the new phase, which this build has nothing for). The first run of the phase `lostaddr`: the bus of the device is reset by hand while nobody has the device. Asleep, the device has its addresses again when it is woken up, and the guest reads from the drive. Awake, its BAR registers stay empty, the kernel says "enabling device (0000 -> 0002)" when the device is opened, `plugpci` takes it and the guest cannot start it ("Device not ready; aborting initialisation"). Removed and found anew on the host, it has its addresses and the guest reads from the drive |
| 398 | `scratch/lostaddr` @ `dd03eb1c` | tests | passed | 10 minutes, Intel Xeon 6975P-C. The commit which has the device refuse a function without addresses, before it went to the branches: it builds, and the testcase passes with its 62 tests and three random ones, the two new ones among them |
| 399 | `pci-passthrough-hotplug-v1` @ `dd03eb1c` | sim with the parts errhost and mferrhost, exploring | passed | 25 minutes, AMD EPYC 9V45. 137 pass, 2 are told as skipped as before (the two about the time of a guest). The phase `lostaddr` with a build which tells such a device, with the device of one function and of two: after the reset with the device awake `plugpci` refuses the device and says what to do, the release log names the file to write to, the slot stays empty and the VM runs on; removed, found anew and bound again, the device is taken and the guest reads from the drive, or from both |
| 400 | `pci-passthrough-hotplug-v1` @ `dd03eb1c` | sanitize | passed | 10 minutes, AMD EPYC 9V74. The same head with the sanitizers and the random tests in full length: 62 tests and three random ones, no report |
| 401 | `pci-passthrough-hotplug-7.1-kvm` @ `1259a688` | tests | **failed** | 1 minute. Not the code: the run was started with `main` as the branch whose build is reused, which is for the development line, and the step which marks the files that differ from it gave up on the name of a file. Started again as run 403 with `VBox-7.1` |
| 402 | `pci-passthrough-hotplug-7.2-kvm` @ `a349b046` | sim with the part errhost, exploring | passed | 21 minutes, Intel Xeon 6975P-C. All 92 pass. The change on the 7.2 line with the KVM backend: it builds, the testcase passes with its 62 tests, and the phase `lostaddr` goes as in run 399: the device without addresses is refused with the words, set up again on the host and taken, and the guest reads from the drive |
| 403 | `pci-passthrough-hotplug-7.1-kvm` @ `1259a688` | tests | passed | 13 minutes, AMD EPYC 9V74. The change on the 7.1 line with the KVM backend: it builds and the testcase passes with its 62 tests and three random ones |
| 404 | `scratch/hold` @ `f0bb6c9c` | tests | **failed** | 4 minutes. The first version of the two commits about holding on to a device did not build: a pointer to a constant function where an atomic read takes none, in the watcher thread. No test ran. Mine, and what building on a branch of its own first is for |
| 405 | `scratch/hold2` @ `e49de4ef` | tests | passed | 10 minutes, Intel Xeon 6975P-C. The second version, after the first reader: it builds, and the testcase passes with its 64 tests and three random ones |
| 406 | `scratch/hold2` @ `e49de4ef` | sim with the parts errhost and mferrhost, exploring | passed | 30 minutes, Intel Xeon 6975P-C. 141 pass, 2 are told as skipped as before (the two about the time of a guest). The first run of the phases which wait for a device to be let go of. With the kernel of the machine which stands in for the host the device is held on to for 2.1 seconds after the error which is not fatal and for 2.2 after the one which is, has its addresses then, is put in again and the guest reads; the same with the device of two functions. See "Holding on to the device" |
| 407 | `scratch/hold3` @ `69ae4877` | tests | passed | 9 minutes, Intel Xeon 6975P-C. The third version, after the second reader, which is what the branches have: 64 tests and three random ones, no warning of the compiler for the files of the device |
| 408 | `pci-passthrough-hotplug-v1` @ `69ae4877` | sanitize | passed | 12 minutes, AMD EPYC 7763. The same with the sanitizers and the random tests in full length, no report |
| 409 | `pci-passthrough-hotplug-7.2-kvm` @ `6876af7e` | sim with the part errhost | passed | 21 minutes, Intel Xeon 6975P-C. All 94 pass. The third version on the 7.2 line with the KVM backend: it builds, the testcase passes, and after both errors the device is held on to (2.1 and 2.2 seconds), has its addresses, is put in again and the guest reads |
| 410 | `pci-passthrough-hotplug-7.1-kvm` @ `16f2acff` | tests | passed | 12 minutes, Intel Xeon 6975P-C. The change on the 7.1 line with the KVM backend: it builds and the testcase passes with its 64 tests and three random ones |
| 411 | `pci-passthrough-hotplug-7.2-kvm` @ `6876af7e` | winsim with the parts runner, win and hdawinhost, exploring | passed (1 check of the simulation fails) | 53 minutes, Intel Xeon 6975P-C. 149 pass, 1 is left out as before. Windows with the device of a drive and an audio controller, the part of run 389: after the error which the kernel takes for fatal both functions are held on to (2.1 and 2.3 seconds), the device has its addresses, is put in again, and Windows has the drive with its driver and reads from it. The one which fails is before the errors and of the script: it went on with half a line of the guest, the one about the second function after `plugpci`, which was complete a moment later. Fixed in the script, not run again |
| 412 | `scratch/fuzzhold` @ `177dc429` | sanitize | passed | 11 minutes, Intel Xeon 6975P-C. The commit which has the random test of the slot run a second time with a device held on to, before it went to the branches; it is the head of the merge request since. 64 tests and four random ones, no report. The second pass in full length: 100000 operations, the device put in 2198 times, taken by the host 1072 times, 2388 states saved and 1951 loaded |
| 413 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | package, built with 3D acceleration | passed | 14 minutes, Intel Xeon 6975P-C. The package `vbox-17f8e83b630c-3d-ubuntu2404.tar.zst`, 154 MB, of the head with the changes of 2026-11-27: the testcase passes in the run with its 64 tests and four random ones, the release workflow published the package, and `hw/builds.txt` has it as the build which is fetched |
| 414 | `pci-passthrough-hotplug-7.1-kvm` @ `8b96d45e` | tests | passed | 15 minutes, AMD EPYC 7763. The commit to the testcase on the 7.1 line with the KVM backend: 64 tests and four random ones |
| 415 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | sim with the parts runner and barhost, strict | passed | 34 minutes, Intel Xeon 6975P-C. All 64 pass. The first run which fetches the package of run 413: the script gets the file which is listed, its VBoxManage runs, and the first test of the scripts for a machine with real hardware goes through its 15 checks with that build |
| 416 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | allsim, strict for the parts with the Linux guest | passed | 120 minutes, Intel Xeon Platinum 8573C. 771 pass, none fails, 4 are left out with their reasons as before. The whole simulation, thirteen parts, on the head with the device held on to after an error and the other changes of 27 and 28 November: in the eight parts with an error the device is held on to sixteen times, has its addresses and goes into the guest again, with the Linux guest and with Windows. The check of the script which failed in run 411 passes |
| 417 | `pci-passthrough-hotplug-v1` @ `177dc429` | sim, strict | passed | 132 minutes, Intel Xeon 6975P-C. 500 pass, none fails, 5 are left out with their reasons as before. The ten parts with the Linux guest on the head of the merge request, every check counting |
| 418 | `feat/doc-log-time-stamps` @ `94c480ce` | sim with the part runner, not strict | passed | 17 minutes, Intel Xeon 6975P-C. 28 pass, 4 are left out with their reasons as before (the tree is the one of upstream). The first run of the phase `logtime`, which tries what the text for the manual of this branch says: a VM started with `--putenv VBOX_RELEASE_LOG_FLAGS=time` has the time of day in UTC in front of all 2300 lines of its log, and the line `Log opened` tells the same time |
| 419 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | sim with the parts runner and barhost, not strict | passed | 37 minutes, Intel Xeon Platinum 8573C. All 67 pass. The phase `logtime` on a line for use, and version 2 of the inventory script on the runner and on the machine which stands in for a host. Neither has a graphics card, so the new line about the port in front of one was not written there; run 420 is for that |
| 420 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | sim with the part vgahost, not strict | passed | 29 minutes, AMD EPYC 7763. All 65 pass. The part with an emulated graphics card: the inventory has the port in front of the card and what the kernel runs on that port (`pme aer`), the line which is new in version 2 |
| 421 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | winsim with the parts win, pmrhost and pmrwinhost, not strict | passed (two checks of the simulation fail) | 72 minutes, AMD EPYC 7763. 159 pass, 2 fail. The first run of the two parts with a drive which has four gigabytes of memory. With the Linux guest all 67 checks pass: the device passed through, in the slot at the start, taken out and put in, and put into a slot which was empty when the guest started, where the kernel finds no space twice, gives the port a window of four gigabytes and places the region. Windows did not get through its start in the machine which stands in for a host, twice, as on this processor before, and told nothing of the device. See "A device with gigabytes of memory" |
| 422 | `scratch/slotwin` @ `923509bd` | tests | **failed** | 7 minutes. A change to the set-up of the PCI buses for BIOS firmware which was not taken over. It builds and the 64 tests which were there pass; its new test fails with 21 errors, as its write to the port which starts the set-up is not passed on by the stand-in for PDM. See the same section |
| 423 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | winsim with the parts win and pmrwinhost, not strict | passed | 39 minutes, Intel Xeon 6975P-C. All 131 pass. Windows has the drive with four gigabytes of memory in the slot at its start, takes it in a slot which was empty at its start, lets go of it when asked and takes it again; the port had 32 GB for prefetchable memory while its slot was empty, which goes by the 46 bits of physical address of that processor. The first run with the rule that parts with Windows in such a machine are skipped on two processors, which did not apply here |
| 424 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | winsim with the parts win, pmrhost39 and pmrwinhost39, not strict | passed (one check of the simulation fails) | 44 minutes, Intel Xeon 6975P-C. 185 pass, 1 fails. The first run of the two parts in a machine which tells of 39 bits of physical address, where the firmware sets 256 MB aside for the port with the empty slot and not 32 GB. Both guests give the port four gigabytes when the drive with four gigabytes of memory comes into the slot which was empty at their start, the Linux guest from two megabytes and Windows from 256 MB; Windows has the drive with its driver, without a problem code, and reads from it. The check which fails is the script's: it read the line in which the Linux guest tells of its resources when half of it had arrived (changed with meta `26cce90`). See "A device with gigabytes of memory" |
| 425 | `pci-passthrough-hotplug-7.2-kvm` @ `17f8e83b` | sim with the parts pmrhost39 and vgahost, not strict | passed | 29 minutes, Intel Xeon Platinum 8573C. All 120 pass. A run for three changes which no run had seen: the line in which the Linux guest tells of its resources is whole each time and the check which failed in run 424 passes (meta `26cce90`); the workflow file as it is since `3ca7b4d` starts a run; and the inventory has the bits of physical address of the processor, the line which is new in version 3 (`cpu-address-bits: 48 bits physical, 57 bits virtual`) |
| 426 | `scratch/vmoff` @ `4f5fae0f` | sanitize | passed | 12 minutes, AMD EPYC 9V74. The first version of the change about the end of a VM, see "The end of a VM, and a device which goes at that moment": it builds, 70 pass (66 tests and four random ones, the random tests in full length), no report. The stand-in for PDM destroys devices in the order PDM does from this run on, and no other test fails for that |
| 427 | `scratch/vmoff2` @ `16109197` | sim with the parts simhost, plughost and errhost, not strict | passed | 46 minutes, Intel Xeon Platinum 8370C. The second version, after the first reading, on the development line: the testcase passes with its 70, and 247 checks pass, none fails, 3 are left out as before (two about the time of a guest with the KVM backend of upstream, and the plugging in after an error). The guest is asked and lets go, the host gets its device back, and the VM process ends with a device of the host in the VM |
| 428 | `scratch/vmoff3` @ `ad2c2e53` | sanitize | passed | 13 minutes, AMD EPYC 7763. The third version, which is the head of the merge request since: 70 pass, no report |
| 429 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | allsim, not strict | passed (8 checks of the simulation fail) | 308 minutes, AMD EPYC 9V45. The change about the end of a VM on the 7.2 line with the KVM backend, and the first run of `allsim` with the parts `pmrhost39` and `pmrwinhost39`, fifteen parts. The testcase passes with its 70. The eleven parts before those with Windows in the machine which stands in for a host pass: 600 checks, none fails, 3 are left out as before (a device plugged in again at a port which tells of a link without a width, three times); Windows on the runner is among them. In the four parts after them Windows does not get through its start, twice each, before anything about the device, with the numbers of the earlier runs on AMD processors (next to nothing read from its disk after the first 1300, 6400 exits a second for 400 interrupts): the 8 failures, and nothing told of Windows with a device. Those parts waited for three and a half hours between them, and the simulation ended 90 seconds before its limit of 300 minutes. That processor is among those on which such parts are left out since (meta `9de4eeb`) |
| 430 | `pci-passthrough-hotplug-7.1-kvm` @ `2a7823a8` | sim with the parts simhost, plughost and errhost, not strict | passed | 49 minutes, AMD EPYC 9V74. The change about the end of a VM on the 7.1 line with the KVM backend: it builds, the testcase passes with its 70, and 252 checks pass, none fails, 1 is left out as before (the plugging in after an error). The guest is asked and lets go, the host gets its device back, and the VM process ends with a device of the host in the VM |
| 431 | `pci-passthrough-hotplug-7.2` @ `e5c7d0dd` | tests | passed | 10 minutes, AMD EPYC 9V45. The change about the end of a VM on the 7.2 line without a KVM backend: it builds, the testcase passes with its 70, no warning of the compiler for the files of the device |
| 432 | `pci-passthrough-hotplug-7.1` @ `6424e2a0` | tests | passed | 10 minutes, AMD EPYC 9V74. The same on the 7.1 line without a KVM backend: it builds, the testcase passes with its 70, no warning of the compiler for the files of the device |
| 433 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | package, built with 3D acceleration | passed | 12 minutes, AMD EPYC 9V45. The package `vbox-68ff1d2edd41-3d-ubuntu2404.tar.zst`, 155 MB, of the head with the change about the end of a VM: the testcase passes in the run with its 66 tests and four random ones. Not published with the run: it waited for a run which has Windows with a device on this head, see the decisions of 2026-12-04. Published after run 434, and `hw/builds.txt` has it as the build which is fetched since |
| 434 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | winsim with the part pmrwinhost39 added, not strict | passed | 74 minutes, Intel Xeon 6975P-C. What run 429 did not get to: Windows with a device on the head with the change about the end of a VM. 360 checks pass, none fails, 1 is left out as before (Windows has no driver for the audio controller). In each of the four parts Windows starts with the device in the slot, lets go of it when asked, takes it again, reads from the drive and shuts down. In the three parts with the drive alone, the device of two functions and the drive with an audio controller, the device is also taken by force and the host reports its two errors, after each of which the device is held on to, let go of and taken again by Windows; in the first two the device is unplugged from the host and comes back. With the four gigabytes on a processor of 39 bits Windows takes the device into the slot which was empty (46 checks). No log of a VM in the run has a line about requests left pending or about a wait for the watcher thread. The first run with meta `9de4eeb` |
| 435 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | sim with the parts runner and barhost, strict | passed | 37 minutes, Intel Xeon 6975P-C. All 67 pass. The first run which fetches the package of run 433: the script gets the file which is listed, its VBoxManage runs, and the first test of the scripts for a machine with real hardware goes through its 15 checks with that build |
| 436 | `scratch/vmoff-old` @ `02def1ee` | tests, to fail | passed (the testcase fails, as it is to) | 11 minutes, AMD EPYC 7763. The testcase of the change about the end of a VM with the device and the root port as they were before it: the first new test fails with 9 errors, three in each of its variants (the port tells a guest of a VM which is powered off and sends an interrupt, requests are made for an EMT, a guest which is not there is waited for); the 69 others pass |
| 437 | `pci-passthrough-hotplug-7.1-kvm` @ `2a7823a8` | winsim with the part pmrwinhost39 added, not strict | passed | 72 minutes, Intel Xeon 6975P-C. Windows with a device on the 7.1 line with the KVM backend, on the head with the change about the end of a VM, and the first run of these parts on that line since run 268 of 2026-11-21. 360 checks pass, none fails, 1 is left out as before (Windows has no driver for the audio controller): the runner 85, `winhost` 73, `mfwinhost` 89, `hdawinhost` 67, `pmrwinhost39` 46. First on this line: the device unplugged from the host and plugged in again and the two errors of the host with Windows as the guest, the device held on to after an error, the parts `hdawinhost` and `pmrwinhost39`, and Windows with two functions which the host can only reset together, which run 268 did not get to. In each of the four parts Windows starts with the device in the slot, lets go of it when asked, takes it again and shuts down; the logs of the VMs have no line about requests left pending and none about a wait for the watcher thread. See "The end of a VM, and a device which goes at that moment" |
| 438 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | sim with the part offhost, not strict | passed | 36 minutes, AMD EPYC 7763. The first run of the phase `offremove`, in which the host asks for its device in the moment a VM is powered off or destroyed (meta `29d4db6` and `40dd084`). All 97 checks pass, 39 of them the phase. In three rounds of six the function is taken out of service 0.6 to 1.8 ms after the VM began to be destroyed and the port is told of the empty slot 38 to 42 ms after it began, with the port and the interrupt controllers destroyed by then; the VM ends in order each time. In the other three the destructor of the device closes it before the host is heard. See "The end of a VM, and a device which goes at that moment" |
| 439 | `scratch/vmoff-old` @ `02def1ee` | sim with the part offhost, not strict, the testcase to fail | passed (the testcase fails, as it is to) | 38 minutes, AMD EPYC 7763. The phase on the device and the port as they were before the change. 92 checks pass, none fails, 2 are left out as before on the development line; the 39 of the phase pass. The thread as it was presses the attention button when the host asks, also 0.3 ms after the VM is off and 0.6 ms after it began to be destroyed, and waits for a guest; no function is taken out of service, and the destructor closes the device. The port is not told late, so this run does not have what the reading of 2026-12-04 was about |
| 440 | `pci-passthrough-hotplug-v1` @ `ad2c2e53` | sim with the part offhost, not strict | passed | 37 minutes, Intel Xeon 6975P-C. The phase on the head of the merge request. 92 checks pass, none fails, 2 are left out as before; the 39 of the phase pass. As in run 438: the port is told 29 to 37 ms after the VM began to be destroyed in three rounds, once with the function taken out of service in the millisecond of powering off |
| 441 | `scratch/vmoff-oldport` @ `c39d3544` | sim with the part offhost, not strict, exploring, the testcase to fail | passed (the testcase fails, as it is to) | 37 minutes, Intel Xeon 6975P-C. The development line with the port as it was before the change, without its power-off notification, and the device as it is, which tells the port late. The first new test of the testcase fails with 6 errors. 92 checks pass, none fails, 2 are left out as before: in three rounds the port as it was is told 32 to 34 ms after the VM began to be destroyed, and the VM process ends in order every time |
| 442 | `scratch/vmoff-oldport-72kvm` @ `beea63d1` | sim with the part offhost, not strict, exploring, the testcase to fail | passed (the testcase fails, as it is to) | 27 minutes, Intel Xeon Platinum 8573C. The same on the 7.2 line with the KVM backend. The first new test fails with 6 errors. All 97 checks pass: the port as it was is told 33 to 38 ms after the VM began to be destroyed in three rounds, and the VM process ends in order every time. With run 441: with a KVM backend the interrupt of the port in that moment ended no VM process |
| 443 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | sim with the part plughost, not strict | passed | 30 minutes, Intel Xeon 6975P-C. The first run of the part `plughost` with four rounds of the phase `offremove` in front of its three phases (meta `96d720b`). 128 checks pass, none fails, 1 is left out as before (the plugging in after an error). The 24 checks of the phase pass: the function is taken out of service while the VM is being destroyed in two rounds and with the VM off and not yet being destroyed in one, and in the fourth the destructor closes the device; the three phases after it go as before (16, 24 and 9 checks). The part took 791 seconds, where it took 331 on average before |
| 444 | `pci-passthrough-hotplug-7.1-kvm` @ `2a7823a8` | sim with the part plughost, strict for the Linux guest | passed | 31 minutes, Intel Xeon 6975P-C. The phase `offremove` on the 7.1 line with the KVM backend, which had not had it: 128 checks pass, none fails, 1 is left out as before (the plugging in after an error). The 24 checks of the phase pass: the function is taken out of service while the VM is being destroyed in two rounds and with the VM off and not yet being destroyed in one, the port is told 35 to 39 ms after the VM began to be destroyed, and in the fourth round the destructor closes the device. The three phases after it go as before (16, 24 and 9 checks). The part took 841 seconds. With this run the phase has run on all three lines |
| 445 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | sim with the part plughost, the whole tree built with the sanitizers, exploring | passed | 31 minutes, Intel Xeon 6975P-C. 130 checks pass, none fails, 1 is left out as before, and the sanitizers wrote nothing, no file, on the runner and in the machine standing in for a host. The first VMs with the sanitizers on the head with the change about the end of a VM, and the first time the phases about the hot-plug of the host and about an error of the device ran with them: the host asks for its device in the moment a VM is powered off or destroyed (four rounds, the port told 38 to 41 ms after the VM began to be destroyed in three), the device is unplugged on the host and put back, and it is held on to after an error. The build took 11 minutes 32 seconds and the part 797 seconds |
| 446 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | sim with the parts win and mfwinhost, the whole tree built with the sanitizers, exploring | passed | 41 minutes, Intel Xeon Platinum 8573C. All 180 checks pass, none is left out, and the sanitizers wrote nothing, no file, on the runner with the Linux guest, on the runner with Windows and in the machine standing in for a host. Windows Server 2025 with the device of two functions in the hot-plug capable slot, VBoxSVC and the VM process built with both sanitizers: 90 checks in that part, the device taken out when asked, put in, taken by force, unplugged from the host and plugged in again, and held on to after each of the two errors of the host. The first run with the check that the library of the address sanitizer is mapped into the VM process and into VBoxSVC (meta `4532b14`), which passes in all three places. The build took 15 minutes 10 seconds, the installation of Windows 447 seconds and the part 484 seconds |
| 447 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | sim with the parts simhost, mfhost, barhost, vgahost, errhost, mferrhost, mfplughost, swplughost and pmrhost39, the whole tree built with the sanitizers, exploring | passed | 119 minutes, Intel Xeon 6975P-C. 526 checks pass, none fails, 2 are left out as before (the plugging in after an error, with the device of two functions and behind the switch). The parts with the Linux guest which had not run with the sanitizers on the head with the change about the end of a VM. The sanitizers wrote nothing, no file, on the runner and in each of the nine machines standing in for a host; the check that the library of the address sanitizer is mapped passes in eight places, all but the two parts which run the scripts for real hardware |
| 448 | `pci-passthrough-hotplug-7.2-kvm` @ `68ff1d2e` | winsim with the parts win, winhost, hdawinhost and pmrwinhost39, the whole tree built with the sanitizers, exploring | passed | 67 minutes, Intel Xeon 6975P-C. 281 checks pass, none fails, 1 is left out as before (Windows has no driver for the audio controller). Windows with the drive, with the drive and an audio controller, and with the drive with four gigabytes of memory on a host of 39 bits of physical address, VBoxSVC and the VM process built with both sanitizers. They wrote nothing, no file in five places, and the check of the library passes in all five. The flavor is `winsim` so that the run could go next to run 447 |
| 449 | `scratch/secread` @ `cc1c08ae` | sanitize | passed | 13 minutes, Intel Xeon Platinum 8573C. The six changes which came of the reading of the whole device, see "A reading of the whole device for security", in one commit for a first build: it builds without a warning for the files of the device, and 75 pass (71 tests and four random ones, the random tests in full length), no report. The new test with the guest at the MSI-X table did 2000 rounds of taking the device out and putting it in, with 8.3 million accesses of twelve threads meanwhile |
| 450 | `scratch/secread-old` @ `fd265ea4` | sanitize, to fail | passed (the testcase fails, as it is to) | 9 minutes, AMD EPYC 9V45. The new tests with the device as it was, but for the check of the size of a config space access. 50 tests fail and 20 pass before the address sanitizer ends the testcase in the test with the guest at the MSI-X table: a use of freed memory, the pending bits read by a thread which plays a virtual CPU after the device was put in again. The test of an error while a device is put in fails in each of its three rounds, the device stays in service; the tests of the command register and of the size of the ROM fail; and the new check of the fixture finds device memory mapped after the VM is gone in every test which ends with a mapped BAR, 111 times |
| 451 | `scratch/secread` @ `1e0fb859` | sanitize | passed | 13 minutes, AMD EPYC 7763. The second version, after the reading of the change: the watcher thread takes a notification with the critical section of the slot held, the port answers a read of more than four bytes at once, and four things in the testcase. 75 pass, no report; 2000 rounds and 21.9 million accesses in the test with the guest at the MSI-X table. This tree is what the six commits come to |
| 452 | `scratch/secread-v1` @ `d3c17b14` | sim, strict for the Linux guest | passed | 137 minutes, Intel Xeon 6975P-C. The six commits of the reading of the whole device on the development line, on a branch of their own before the branch of the merge request is moved: the ten parts with the Linux guest, every check counting. 527 pass, none fails, 5 are left out with their reasons as before (run 417, one commit earlier, had 500; the four rounds at the end of a VM came since). In the round in which the destructor closes the device before the host is heard, the host has its device 30 ms after it asked, where it had it after 112 to 140 ms in runs 438 to 444: the destructor lets go of the mapped device memory now |
| 453 | `scratch/secread-72kvm` @ `b3b0ae5f` | winsim with the part pmrwinhost39 added, not strict | passed | 70 minutes, Intel Xeon 6975P-C. The same six commits on the 7.2 line with the KVM backend: Windows with a device. 360 checks pass, none fails, 1 is left out as before (Windows has no driver for the audio controller), the same numbers as run 434. No log has "Requests pending" or a wait for the watcher thread |
| 454 | `scratch/secread-72` @ `815b0edb` | tests | passed | 9 minutes, AMD EPYC 9V45. The six commits on the 7.2 line without a KVM backend: it builds, the testcase passes with its 75 (71 tests and four random ones), no warning of the compiler for the files of the device |
| 455 | `scratch/secread-71` @ `8e2219ab` | tests | passed | 9 minutes, Intel Xeon 6975P-C. The same on the 7.1 line: it builds, 75 pass, no warning for the files of the device |
| 456 | `main` @ `b6bea721` | sim with the part fwwinhost, exploring | passed | 16 minutes. Upstream's code without any change, for showing where the EFI firmware puts a large region. It does not get there: the VM does not start with the drive of the simulation passed through, "Next capability pointer points backwards or inside the current capability (next offset 0x60)" |
| 457 | `main` @ `b6bea721` | sim with the parts fwwinhost and biosbus, exploring | passed | 16 minutes. The same with the device of the part barhost, which the device model of upstream does not take either (it fails to construct, without a message), and the first run of the phase `biosbus`: the guest boots with BIOS firmware from the CD with ISOLINUX, and a ninth network adapter by itself is at `00:03.0`, so there is no bridge to look at |
| 458 | `main` @ `b6bea721` | sim with the parts fwwin and biosbus, exploring | passed | 17 minutes. Both shown with upstream's code alone, on the runner and without a device of the host. `fwwindow`: the sample device of the tree with a prefetchable BAR of four gigabytes is placed at `0xe000000000` by the EFI firmware, the guest is told of `0x100000000` to `0xfffffffff`, and its kernel says "can't claim; no compatible bridge window" and places the BAR at 4 GB. `biosbus`: with BIOS firmware the kernel finds the bridge without bus numbers and windows ("bridge configuration invalid ([bus 00-00]), reconfiguring") and sets it up itself, with EFI firmware it finds it set up. Told to upstream as issues 1035 and 1036 |
| 459 | `scratch/secread-72kvm` @ `b3b0ae5f` | sim with the part pmrhost39 added, strict for the Linux guest | passed | 129 minutes, Intel Xeon 6975P-C. The eleven parts with the Linux guest on the 7.2 line with the KVM backend, every check counting: 587 pass, none fails, 3 are left out as before (the plugging in after an error). The host has its device 31 ms after it asked in the round in which the destructor is first, as in run 452 |
| 460 | `scratch/secread-71kvm` @ `1c98a956` | sim with the parts simhost, plughost and errhost, strict for the Linux guest | passed | 45 minutes, Intel Xeon Platinum 8573C. The six commits of the reading on the 7.1 line with the KVM backend, the last run before the branches of the merge requests were moved: 277 checks pass, none fails, 1 is left out as before (the plugging in after an error). The host has its device 29 ms after it asked in the round in which the destructor is first. With this run the five branches are at the commits these runs were made on |
| 461 | `main` @ `86d19210` | baseline, exploring | passed | 12 minutes, AMD EPYC 9V45. Upstream's `main` as it is since it moved, four commits after `b6bea721`, all about zlib 1.4: it builds here, in 10 minutes 31 seconds, and its output is kept for the builds on top of it |
| 462 | `VBox-7.2` @ `3ae61806` | baseline, exploring | passed | 9 minutes, Intel Xeon 6975P-C. The 7.2 branch of upstream as it is since it moved, six commits after `edfe7955`: it builds, in 7 minutes 5 seconds, and its output is kept |
| 463 | `scratch/up-72kvm` @ `73fdaf95` | winsim with the part pmrwinhost39 added, not strict | passed | 69 minutes, Intel Xeon 6975P-C. The head of the merge request for 7.2 with the KVM backend with upstream's `VBox-7.2` merged, on a branch of its own first: Windows with a device. 360 checks pass, none fails, 1 is left out as before, the numbers of runs 434 and 453. The change to the reference time of the Hyper-V interface which the merge has is in a file which the VMM of a build with the KVM backend is made without; it is in the ring-0 module only, which a VM with the backend does not load |
| 464 | `scratch/up-72kvm` @ `73fdaf95` | sim with the parts simhost, plughost and errhost, strict for the Linux guest | passed | 46 minutes, AMD EPYC 9V45. The same head with the Linux guest, every check counting: 276 pass, none fails, 1 is left out as before |
| 465 | `scratch/up-v1` @ `26cb501a` | tests | passed | 11 minutes, Intel Xeon Platinum 8573C. The head of the merge request with upstream's `main` merged into it, on a branch of its own first: it builds, the testcase passes with its 75, no warning of the compiler for the files of the device |
| 466 | `scratch/up-72` @ `15ead291` | tests | passed | 9 minutes, AMD EPYC 9V45. The same for the 7.2 line without a KVM backend, with upstream's `VBox-7.2` merged: it builds, 75 pass, no warning for the files of the device |
| 467 | `scratch/up-72kvm` @ `73fdaf95` | sim with the part simhost, not strict | passed | 46 minutes, AMD EPYC 7763. The first run with the checklist script telling of a host which is set to go on without interrupt remapping or without an IOMMU (meta `f4c24eb`). All 148 checks pass, none is left out, the new one among them: with `allow_unsafe_interrupts` set for a moment in the machine standing in for a host the script says "MISSING" for it and ends with 1 |
| 468 | `pci-passthrough-hotplug-7.2-kvm` @ `73fdaf95` | package, built with 3D acceleration | passed | 18 minutes, AMD EPYC 9V74. The package `vbox-73fdaf9596d4-3d-ubuntu2404.tar.zst`, 155 MB, of the head with the six commits of the reading and with what upstream has on the 7.2 line since October; the testcase passes in the run with its 71 tests and four random ones. Published the same hour, as runs 463 and 464 had Windows with a device and the Linux guest on that commit |
| 469 | `pci-passthrough-hotplug-7.2-kvm` @ `73fdaf95` | sim with the parts runner and barhost, strict | passed | 36 minutes, Intel Xeon 6975P-C. All 67 pass, the numbers of run 435. The first run which fetches the package of run 468: the script gets the file which is listed, its VBoxManage runs, and the first test of the scripts for a machine with real hardware goes through its 15 checks with that build |
| 470 | `scratch/bp71-reftime` @ `d7990d14` | tests | passed | 15 minutes, Intel Xeon Platinum 8573C. The 7.1 line with the two small changes upstream's 7.2 branch got in December 2026, on a branch of its own first: it builds, the testcase of the device passes with its 75, no warning for the files which changed. The first run in which the workflow builds and runs `tstRTInlineAsm`: its part "Math", with the checks for the new function, passes; the testcase reports one error, in its part about CPUID ("ASMGetApicIdExt8000001E() -> 0x0 vs ASMGetApicId() -> 0x3"), which is about the virtual processor of the runner |
| 471 | `scratch/bp71-reftime-kvm` @ `47236edc` | tests | passed | 15 minutes, Intel Xeon 6975P-C. The same merged into the 7.1 line with the KVM backend: it builds, 75 pass, no warning. `tstRTInlineAsm`: the part "Math" passes; one error in the part about CPUID here too, another one (leaf 0x1f read twice: "expected 2 got 0") |
| 472 | `pci-passthrough-hotplug-v1` @ `26cb501a` | tests | passed | 12 minutes, Intel Xeon 6975P-C. The first run in which the part "Math" of `tstRTInlineAsm` counts (meta `8246af9`), on the development line, which has the function from upstream: the part passes and is told as one which counts; the testcase as a whole reports its one error about CPUID and is told as tried. The other testcases of the tree as in run 465, the testcase of the device passes with its 75 |
| 473 | `pci-passthrough-hotplug-7.2-kvm` @ `73fdaf95` | sim with the part errhost, not strict | passed | 31 minutes, AMD EPYC 9V74. The first run with the phase `hostreset` (scripts of meta `edc7985`): the host resets the device while the guest uses it, which is what a sleep of the host does to a device. All 122 checks pass, none is left out: 48 on the runner and 74 in `errhost`, 25 of them the new phase. The NVMe driver of the guest sets its controller up again a good minute after the reset, and the read which was under way comes back right; the device goes out of the slot and in again around a reset, once with the guest asked and once with the VM paused. See "The host going to sleep with a device in a VM" |
| 474 | `pci-passthrough-hotplug-7.2-kvm` @ `73fdaf95` | sim with the part errhost, not strict | passed | 31 minutes, Intel Xeon 6975P-C. The first run with the phase `hostsleep` (scripts of meta `ed3629e`): `VBoxSVC` is told on a system bus which is started for it what the login manager tells before a sleep of the host and after it. All 145 checks pass, none is left out: 48 on the runner and 97 in `errhost`, 23 of them the new phase. `VBoxSVC` pauses the VM by itself and lets it run again, a resume by hand is refused in between, the guest gets over a reset of the device under the paused VM, and the device is taken out of the VM which is paused for the host and put in before it runs again. See "The host going to sleep with a device in a VM" |
| 475 | `pci-passthrough-hotplug-7.2-kvm` @ `73fdaf95` | sim with the parts win and sleepwinhost, not strict | passed | 20 minutes, AMD EPYC 7763. The first run after the stop by GitHub, and it tells nothing of Windows: its runner has a processor on which the parts with Windows where the device is are left out. What it shows is that a run which has nothing else to do with an installed Windows does not install one there (meta `6ee3e2f`, here for the first time): "Windows is installed: skipped", which is forty minutes less. The 48 checks on the runner pass, 2 are told as skipped. A run which is about such a part is cancelled in its first minute from here on when its runner has an AMD processor |
| 476 | `pci-passthrough-hotplug-7.2-kvm` @ `73fdaf95` | sim with the parts win and sleepwinhost, not strict | passed (5 checks of the simulation fail) | 38 minutes, Intel Xeon 6975P-C. The first run of the part `sleepwinhost` (scripts of meta `fd90e6b`): Windows with the drive in the slot and a host which tells of its sleep. 122 checks pass, 5 fail, none is left out. With the device reset under the VM which is paused for the host, Windows runs on: one read fails with an I/O error, the next is right, and the controller is the one Windows had. With the device taken out by force and put in while the VM is paused, Windows ends without the device and with the slot switched off, which is four of the five checks; the fifth is the read which fails. Windows is installed in five and a half minutes on this runner. See "The host going to sleep with a device in a VM" |
| 477 | `scratch/slot-holdback-72kvm` @ `79efc00c` | tests | passed | 16 minutes, AMD EPYC 7763. The root port which tells a guest of a device gone and of a device put in one after the other, see "The port tells of one thing after the other" under "The host going to sleep with a device in a VM": the device modules and the testcase build without a warning in the files which were changed, and the testcase passes, 76 tests of 76, with the new `tstPortSlotGoneAndBack` and the three random tests. The simulation with this port has not run. The third and last run of 2026-12-14 by the budget |
| 478 to 480 | `scratch/slot-press-72kvm` @ `6f169830` | sim with the parts win, sleepwinhost and errhost, not strict | cancelled in their first seconds | Started on 2026-12-15 at 04:53, 04:54 and 05:52 UTC, each ended after about 15 seconds: each got a runner with an AMD processor, on which the part with Windows where the device is is left out. Nothing was built. After the third the budget let no run start on that day, see the decision of 2026-12-15 |
| 481 | `scratch/slot-press-72kvm` @ `6f169830` | sim with the part errhost, not strict | passed | 32 minutes, Intel Xeon 6975P-C. The three commits on top of the port which tells of one thing after the other (a press which the port drops does not start the ten seconds in which the passthrough device does not press again), built for the first time: the testcase passes, 76 tests of 76, and all 145 checks of the simulation pass, 48 of the part `runner` and 97 of the part `errhost`, which has the phases `hostreset` and `hostsleep` with the Linux guest. The first run since 2026-12-15; nothing was started on the two days between |
| 482 and 483 | `scratch/slot-press-72kvm` @ `6f169830` | sim with the parts win and sleepwinhost, not strict | cancelled in their first seconds | Started on 2026-12-18 at 09:20 UTC, one after the other, each ended after about 20 seconds: each got a runner with an AMD processor. Nothing was built. Two of the three such starts a day allows; the third try was put after run 484, which needs no kind of processor |
| 484 | `scratch/up7224-72kvm` @ `44d31378` | sim, not strict | passed | 133 minutes, Intel Xeon 6975P-C. Upstream's release 7.2.24 merged into the 7.2 line with the KVM backend and the change to the port, on a branch of its own before the branches of the merge requests are moved: the ten parts with the Linux guest. The build tells of itself as 7.2.25, the testcase passes, 76 tests of 76, no testcase of the tree which counts fails, and of the 584 checks of the simulation 581 pass, none fails, 3 are left out where the emulated port has lost the width of its link (`plughost`, `mfplughost`, `swplughost`). By part: runner 54, simhost 99, mfhost 71, barhost 15, vgahost 14, errhost 97, mferrhost 52, plughost 81, mfplughost 60, swplughost 41. Every check of run 481 is there with the same result. The run was started without naming parts and reckoned as an hour; a run of the ten parts takes two hours and a quarter (runs 417 and 452 did), and the script for the budget reckons so since |
| 485 | `scratch/slot-press-72kvm` @ `6f169830` | sim with the parts win and sleepwinhost, not strict | cancelled in its first seconds | Started on 2026-12-18 at 11:51 UTC, after run 484 had ended, and ended after 17 seconds: an AMD processor again. The third such start of the day, after which the budget lets no run start on that day. Nothing was built |
| 486 | `scratch/bp71-7224` @ `6819a383` | tests | passed | 11 minutes, AMD EPYC 9V45. The eleven changes of release 7.2.24 which have code on 7.1, and the commit which completes the part for VMSVGA, on top of `backports-7.1`: the tree builds, ten of the eleven files are compiled, without a warning, and the seventeen testcases of the tree which the workflow runs pass, `tstRTInlineAsm` as a whole among them on this runner. `DevVGA-SVGA3d.cpp` is not part of a build without a user interface and was not compiled. `backports-7.1` is at this head since. The first run since 2026-12-18; nothing was started on the two days between |
| 487 | `feat/guestinfo-net-ipv6` @ `7e5959cb` | tests | passed | 5 minutes, AMD EPYC 9V74. Request 402, the IPv6 addresses of a Linux guest among its guest properties, and the first run with the lines of the workflow for it (meta `cb2d2ba`): `tstVMInfoIfInet6` is built and passes with its four parts; the one which reads `/proc/net/if_inet6` of the runner finds the loopback address, which is not told, and one link-local address. The two files of the guest service which have the change compile for a Linux guest, without a warning. The testcases of the tree which this tree has pass. Merge request #13 since |
| 488 | `scratch/slot-press-72kvm` @ `6f169830` | sim with the parts win and sleepwinhost, not strict | passed (1 check of the simulation fails) | 33 minutes, Intel Xeon 6973P-C. The run with Windows for the root port which tells of one thing after the other, at the seventh start. The testcase passes, 76 tests of 76. Of the 126 checks 125 pass and 1 fails, none is left out: 85 on the runner, those with Windows there among them, and 41 of the part `sleepwinhost`, which had 5 failing in run 476. With the device taken out by force and put in while the VM is paused for the host, Windows has the device as one which came anew and reads from it at the first try, and the four checks of that pass. The one which fails is the first read after the host reset the device under the paused VM, an I/O error to the program in the guest as in run 476; the second read is right. See "The port tells of one thing after the other". `pci-passthrough-hotplug-7.2-kvm` was moved to `44d31378` after this run. The third and last run of 2026-12-21 by the budget |
| 489 | `scratch/up7224p-71` @ `01d2f4e2` | tests | passed | 16 minutes, Intel Xeon Platinum 8370C. The 7.1 line with the eleven changes of release 7.2.24 which have code there and with the six commits of the change to the port: it builds, the testcase of the device passes with its 76, the testcases of the tree pass as in run 486, no warning for the files of this work. The first run with the lines of meta `3c2ce01`: `DevVGA-SVGA3d.cpp`, which a build without a user interface leaves out, compiles when it is compiled alone with the 3D part switched on, without a warning which names it (a thing which is tried). `pci-passthrough-hotplug-7.1` was moved to this head after it |
| 490 | `scratch/up7224-72` @ `3ac1f36b` | tests | passed | 12 minutes, AMD EPYC 9V45. The 7.2 line with upstream's release 7.2.24 merged and with the change to the port, built from nothing as the fork's copy of `VBox-7.2` had moved: 76 pass, the testcases of the tree which count pass, no warning for the files of this work, and the one file of the 3D part compiles alone. `pci-passthrough-hotplug-7.2` was moved to this head after it |
| 491 | `scratch/up7224-v1` @ `dab7c2a3` | tests | passed | 16 minutes, Intel Xeon Platinum 8573C. The development line with upstream's `main` of 2026-12-15 merged and with the change to the port: 76 pass, the testcases of the tree which count pass (`tstRTInlineAsm` as a whole reports an error and does not count, as on runners before, and its part "Math" passes), no warning for the files of this work, the one file of the 3D part compiles alone. `pci-passthrough-hotplug-v1` and the fork's copy of `main` were moved after it |
| 492 | `scratch/unsafeirq-72` @ `ffc174db` | tests | passed | 13 minutes, AMD EPYC 9V74. The 7.2 line with the commit which makes the device look at the host's setting for interrupt remapping: 79 pass (75 tests and four random ones), the three new ones among them, the testcases of the tree which count pass, no warning for the files of this work. `pci-passthrough-hotplug-7.2` was moved to this head |
| 493 | `fix/vmsvga-timestamp-query-reuse` @ `8123f865` | tests | passed | 14 minutes, AMD EPYC 9V45. Nothing of the passthrough work: the change for report 1055 on `main`. The changed file of the 3D part compiles alone with the switches of that part, without a warning; the testcases of the tree which count pass. Merge request #16 of the fork came of it |
| 494 | `scratch/unsafeirq-v1` @ `67b9f7f8` | tests | passed | 22 minutes, AMD EPYC 7763. The development line with the same commit: 79 pass, the testcases of the tree which count pass, no warning for the files of this work. `pci-passthrough-hotplug-v1` was moved to this head |
| 495 | `scratch/unsafeirq-71` @ `9906df62` | tests | passed | 14 minutes, Intel Xeon 6975P-C. The 7.1 line with the same commit: 79 pass, the testcases of the tree which count pass (`tstRTInlineAsm` reports an error and does not count, as before), no warning for the files of this work. `pci-passthrough-hotplug-7.1` was moved to this head |
| 496 | `scratch/unsafeirq-72kvm` @ `53af654e` | sim with the parts simhost and errhost, not strict | passed | 53 minutes, AMD EPYC 9V74. The 7.2 line with the KVM backend and the device check merged in: 249 stages, none failed, none left out. The first run of the stage which switches `allow_unsafe_interrupts` of iommufd on for one `plugpci` with the slot empty: it is refused, `VBoxManage` names the parameter, the log of the VM names the file, the slot stays empty; every other phase ran with the check in the device and the parameter off. `pci-passthrough-hotplug-7.2-kvm` was moved to this head |
| 497 | `pci-passthrough-hotplug-v1` @ `67b9f7f8` | sim with the parts simhost and errhost, not strict | passed (1 check of the simulation fails) | 86 minutes, AMD EPYC 7763. The development line with the device check: 240 stages pass, 1 fails, 2 are left out as before (the two about the time of a guest, for the KVM backend of upstream). The first run of the phase `legacy`, and its 13 stages pass: a VM which cannot open the node of iommufd has the container and the group of the legacy interface open (`/dev/vfio/vfio` and `/dev/vfio/5`, not `/dev/iommu`; the kernel of the simulated host has `CONFIG_VFIO_CONTAINER=y`), the guest reads from the drive, `unplugpci` and `plugpci` go through and the group stays with the VM while the slot is empty, and with `allow_unsafe_interrupts` of `vfio_iommu_type1` on the VM does not start and names the file. The stage for the refusal at `plugpci` with the parameter of iommufd passes on this line as well. What fails: in the phase `intxslot` the guest which uses no MSI did not come up within 600 seconds with the device in the hot-plug capable slot, for the first time in the 23 runs with the phase whose logs are at hand. It told nothing after its list of PCI devices, with the NVMe driver bound, and the VM process used a whole processor until it was powered off. Not understood, see "What is left" |
| 498 | `pci-passthrough-hotplug-7.2-kvm` @ `a420c6e0` | sim with the parts runner, barhost, diagself, pictick, kpenter and savefail, not strict | passed | 41 minutes, Intel Xeon 6975P-C, 2026-12-24. The first build of the tree with upstream's libtpms 0.10.3 merged in, which did not compile that library (the build took the one of Ubuntu, 0.9.3, see "Merged the same day"): it builds, 79 device testcases pass, the testcases of the tree which count pass. 81 stages: 77 pass, none fails, 4 are left out and tell of two reports of upstream on a tree which has upstream's code there. The first run of the phase `kpenter`: GRUB's entry does not start for the Enter key of the numeric keypad and starts for the one of the main block (report 1067). The first run of the phase `savefail`: a snapshot fails for want of space, the VM runs on without its USB tablet, and at the next snapshot the VM process ends with a segfault in `VBoxDD.so` (report 1015). The phases `pictick` and `diagself` pass |
| 499 | `fix/vd-discard-after-dropped-block` @ `53ed6f11` | tests | passed | 17 minutes, Intel Xeon 6975P-C, 2026-12-25. The development branch of upstream with the change for report 897: the 13 testcases of the tree which count pass, among them `tstVDIo`, whose `tstVDDiscard` has the new part with a discard in a block which the discard state has just dropped. The first run of the step `vd-discard-drop` of the workflow, the same as a script with a limit of 90 seconds: it comes back and ends with SUCCESS |
| 500 | `main` @ `ef93649c` | tests | passed | 19 minutes, AMD EPYC 9V74, 2026-12-25. The development branch of upstream unchanged, for report 897: the script of the step `vd-discard-drop` does not come back within 90 seconds and is ended, which is told and does not count on a tree without the change. Its last lines are those of filling the image; the line the script prints between its two discard requests is not among them, which may be the output of the program not written out when it was ended. The 12 other testcases which count pass |
| 501 | `pci-passthrough-hotplug-7.2-kvm` @ `a420c6e0` | package, built with 3D acceleration | passed | 17 minutes, AMD EPYC 9V74, 2026-12-25. The package `vbox-a420c6e0f09e-3d-ubuntu2404.tar.zst`, 147 MB, of the head with what upstream has on the 7.2 line up to `2a9a6e32` (its switch to version 0.10.3 of the TPM library). The first package with the TPM library of the tree: configure ran with `--build-libtpms`, and the build log has the files of `src/libs/libtpms-0.10.3` compiled and `VBox-libtpms` linked (the runner has version 0.9.3 of its distribution installed as well; this time `configure` has no line about looking for it and `AutoConfig.kmk` names no library of the system). `tstDevPciVfio` passes with its random parts; 15 testcases of the tree which count pass. The step `vd-discard-drop` is ended after 90 seconds, as on the development branch of upstream in run 500: this line has the storage code of upstream, without the change for report 897 (told, does not count). Not published as a file of the release yet |
| `ga-kmod` 1 | `main` @ `ef93649c` (upstream's code) | the modules of the Guest Additions for the kernels of Debian 13, Ubuntu 24.04, Ubuntu 22.04 HWE, CentOS Stream 10 and Fedora, not strict | passed (the builds which fail are the result) | 4 minutes, 2026-12-24. The first run of this workflow; its runs have numbers of their own. `vboxvideo` does not build for Debian's 6.12.122 (report 1000 of upstream) and Ubuntu's 6.8.0-163 (report 974), `vboxguest` does not pass modpost for 6.12.0-295.el10 (report 1043). See "Reports 974, 1000 and 1043" |
| `ga-kmod` 2 | `scratch/kmod-v2` @ `229a206d` | the same and CentOS Stream 9, AlmaLinux 9 and 10, kernel.org 6.6.166 and 6.18.70, not strict | passed (the two of kernel.org fail for a reason of the script) | 8 minutes, 2026-12-24. With the three commits all modules build for the kernels of the three reports and for RHEL 9.9, 9.10 and 10.3 (the video module is left out where the kernel has the DRM code of kernel 7, as upstream's installer does). The two targets of kernel.org need a repaired script |
| `ga-kmod` 3 | `scratch/kmod-v2` @ `229a206d` | the modules of the Guest Additions for kernel.org 6.6.166, 6.12.123 and 6.18.70, AlmaLinux 10 and CentOS Stream 10, not strict | passed | 3 minutes, 2026-12-24. With the repaired script all modules build for the three releases of kernel.org (compiling alone, no symbol check). The exports of the two RHEL 10 kernels: 10.3 without a namespace, 10.4 for KVM alone |
| `ga-kmod` 4 | `main` @ `ef93649c` (upstream's code) | the modules of a Linux host for CentOS Stream 10, AlmaLinux 10, Debian 13, Ubuntu 24.04 and Fedora, not strict | passed (the build which fails is the result) | 4 minutes, 2026-12-24. The first run of the host modules. `vboxdrv` does not pass modpost for 6.12.0-295.el10 (RHEL 10.4): three symbols which that kernel exports to KVM alone. The other four build |
| `ga-kmod` 5 | `scratch/kmod-v2` @ `7337d38a` | the same | passed | 4 minutes, 2026-12-24. With the fourth commit the three host modules build for all five |
| `ga-kmod` 6 | `main` @ `ef93649c` (upstream's code) | the modules of the Guest Additions for the kernels of Fedora (7.3.11), CentOS Stream 10 (6.12.0-295.el10), AlmaLinux 9 (5.14.0-741.38.1.el9_9) and Ubuntu 24.04 HWE (7.0.0-56), not strict | passed (the build which fails does not count) | 4 minutes, 2026-12-25. The first run which tells what a built module asks the kernel for of the RCU read lock: `vboxguest.ko` of upstream asks for `__rcu_read_unlock` and not for `__rcu_read_lock` on all three kernels it builds for, which is the check report 940 of upstream gives for its cause, and it is so on the newest kernel of RHEL 9 as well. `vboxsf.ko` asks for neither. For CentOS Stream 10 the two modules do not build, as in run 1 (report 1043 of upstream). About the video module the run tells nothing new: the kernel of the runner is 7.0 and all four kernels are ones for which the module is left out anyway |
| 502 | `main` @ `ef93649c` (upstream's code) | sim, the parts `runner,nvme2,ga,nvrestore`, not strict | passed (51 stages; what a tree of upstream shows is told and not counted) | 34 minutes, 2026-12-31. The first run of the phases `nvrestore` and `nvme2` and of the look for the RCU warning in `ga`. All three show on the code of upstream what was read: the API server puts an old copy of the NVRAM over the file at a snapshot (reports 832 and 981), the second NVMe controller gets no interrupt behind two bridges, and the kernel of the guest warns about RCU after `vboxguest.ko` was loaded (report 940). New from the log of the guest: Linux refuses the second NVMe controller for its serial number, which is the one of the first. See "The runs of 2026-12-31" |
| `ga-kmod` 7 | `scratch/kmod-next` @ `47fb956c` | all modules, guest and host, for fifteen kernels on x86_64 (6.6.150/151, 6.12.102/103/111/112, 6.17.13, 6.18.43/44/54/55, 7.4, Fedora 45, openSUSE Tumbleweed, Fedora Rawhide), not strict | passed (the builds which fail do not count) | 11 minutes, 2026-12-31. Thirteen kernels: every module builds, with the change for report 940, the lookup check and the first form of the change for report 966; no module asks the kernel for `__rcu_read_unlock`. Tumbleweed: no `awk` in the image (the script of the fork, put right). Rawhide (`7.5.0-0.rc0`): `apply_to_page_range` is for named modules only, `find_lock_page()` is gone |
| `ga-kmod` 8 | `scratch/kmod-next` @ `7731cbf4` | the same for seven kernels (6.6.151, 6.12.112, 6.18.55, 7.4, Fedora 45, openSUSE Tumbleweed, Fedora Rawhide), not strict | passed | 9 minutes, 2026-12-31. With the second form of the change for report 966 and the change for Linux 7.5: every module builds for all seven, for the three kernels of distributions with the symbols checked against the list of the kernel |
| 503 | `scratch/main-next` @ `5e5642ea` (upstream's `main` with the changes of this fork for it) | sim, the parts `runner,savefail,tpm,x2apic,nvsnap,nvme2,ga,nvrestore`, not strict | passed (87 stages: 77 pass, 4 fail, 6 are told and not counted) | 42 minutes, AMD EPYC 7763, 2026-12-31. `nvrestore` passes in all nine stages with the change for reports 832 and 981; `ga`: the copy of a part of a file is right (`Bxx`) and no RCU warning; `nvme2`: the controller behind two bridges gets its interrupts and comes up at once, and the three failing stages are the serial number both controllers share (the change for it was not in this tree yet); `tpm`, in its first run: TPM 1.2 passes, the same VM switched to TPM 2.0 has a TPM which does not start, as the state of the old one is still in the NVRAM file. See "Run 503" in the section of the tracker requests |
| 504 | `main` @ `ef93649c` (upstream's code) | sim, the parts `runner,ga,nvrename,tpm,ahci`, not strict | passed (58 stages: 49 pass, 2 fail, 7 are told and not counted) | 35 minutes, AMD EPYC 7763, 2026-12-31. `tpm`: the VM switched from a TPM 1.2 to a TPM 2.0 has a TPM which does not start on the code of upstream as well; `ahci`, first run: the three commands of report 1075 come back with their command codes as the status (0xe0, 0x27, 0x2f) and the guest resets the link twice, and IDENTIFY DEVICE comes back with the status 0x00, which failed the check on the check of the phase; `nvrename`, first run: all eight stages pass, a rename does not touch the NVRAM file; `ga` as in run 502. See "Run 504" in the section of the tracker requests |
| 505 | `scratch/main-next` @ `d86da975` | sim, the parts `runner,nvme2,nvrename,tpm,ahci`, not strict | passed (56 stages: 46 pass, 7 fail, 3 are told and not counted) | 24 minutes, 2026-12-31; the sixth and last run of the day. The first build of the changes for reports 828, 1074, 1075 and 1076, of the count of waits of the shared folders (its new test passes) and of the TPM change. `tpm`: the change works at the first start after the type was changed (the state of the TPM 1.2 is put aside, the guest finds the TPM 2.0), **and has a defect which this run found:** the names it puts the state aside under have a hyphen and a dot, which the NVRAM store refuses when it loads its file, so the VM did not start again. All seven failed stages are that file (the second start of the TPM 2.0 round, the round back to 1.2, `nvme2`, `ahci`, `hdapos` and two of `endpaused`): no result for the second NVMe controller and none for the SATA commands. `nvrename` 8 of 8. See "Run 505" above |


Since 2026-12-12 GitHub refuses to start a run of the workflow, with
the words `Actions has been disabled for this repository.`, as it did
from 2026-11-13 to 2026-11-15; seen first at about 05:00 UTC, and run 474 is
the last before it. Nothing else shows of it: the workflow is told as
active, and the fork is there for everybody. Every start tried since
was refused with the same words, the last on 2026-12-14 at 07:06 UTC.
It takes the owner of the fork to switch the workflows on again, who
did on 2026-12-14: run 475 was started at 07:14 UTC. Nothing was built
and nothing was run in between, and what was written then said that it
had not run.

The reason, as the page of the workflows tells it to the owner of the
fork (read there on 2026-12-14): "Workflows are not currently being run
on this fork due to the scale of GitHub Actions usage. A repository
maintainer can choose to re-enable these." The scale, added up from the
list of runs: 474 runs of the `build` workflow from 2026-11-11 to
2026-12-11, about 160 hours of a runner in all. By weeks of seven days:
16 hours from 2026-11-12 on (173 runs, most of them short), 81 from
2026-11-19 on (147 runs), 23 from 2026-11-26 on, 31 from 2026-12-03 on,
and under seven on 2026-12-11, the one day with runs after that, which
had 15 of them. 139 of the runs ended as failed, nearly all of those in
November. There is a budget for runs from here on, see the decision of
2026-12-14.

Run numbers are those GitHub shows for the `build` workflow; the runs
of the `ga-kmod` workflow have numbers of their own and are named with
it.
