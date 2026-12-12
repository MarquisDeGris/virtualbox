# Part of the simulation, see ../run.sh: runs in the Windows guest and tells
# on the serial port what Windows made of the PCI root bridge and of the
# hot-plug capable slot.  Every line starts with "WIN: ".  After the report
# it keeps saying that it is alive, and tells when a device comes to the bus
# behind a bridge or goes from it.
#
# It only reads.  Started by first.cmd once Windows is installed, and by a
# scheduled task at each later start.
#
#   report.ps1 [-Port COM1] [-AliveSeconds 7200] [-Console]
#
# With -Console the lines go to the console instead of the serial port, for
# trying the script on a Windows which is at hand.

param(
    [string]$Port = 'COM1',
    [int]$AliveSeconds = 7200,
    [switch]$Console
)

$ErrorActionPreference = 'Continue'

$serial = $null
if (-not $Console) {
    for ($try = 0; $try -lt 20 -and -not $serial; $try++) {
        try {
            $p = New-Object System.IO.Ports.SerialPort $Port, 115200, ([System.IO.Ports.Parity]::None), 8, ([System.IO.Ports.StopBits]::One)
            $p.WriteTimeout = 5000
            $p.NewLine = "`r`n"
            $p.Open()
            $serial = $p
        } catch {
            Start-Sleep -Seconds 3
        }
    }
}

function Say([string]$Text) {
    $line = 'WIN: ' + ($Text -replace '[\r\n\t]+', ' ')
    if ($line.Length -gt 300) { $line = $line.Substring(0, 300) }
    if ($script:serial) {
        try { $script:serial.WriteLine($line) } catch { }
    } else {
        [Console]::Out.WriteLine($line)
    }
}

function Prop([string]$InstanceId, [string]$KeyName) {
    try {
        $v = (Get-PnpDeviceProperty -InstanceId $InstanceId -KeyName $KeyName -ErrorAction Stop).Data
        if ($null -eq $v) { return '' }
        return [string]$v
    } catch {
        return ''
    }
}

# The properties of a device whose names match, one line each.
function Show-Props([string]$What, [string]$InstanceId, [string]$Pattern) {
    try {
        $props = @(Get-PnpDeviceProperty -InstanceId $InstanceId -ErrorAction Stop | Where-Object { $_.KeyName -match $Pattern })
    } catch {
        Say ("{0}-PROPS failed: {1}" -f $What, $_.Exception.Message)
        return
    }
    foreach ($pr in $props) {
        Say ("{0}-PROP {1}={2}" -f $What, $pr.KeyName, (@($pr.Data) -join ','))
    }
    Say ("{0}-PROPS n={1}" -f $What, $props.Count)
}

function Problem-Code($Device) {
    try { return [int]$Device.ConfigManagerErrorCode } catch { return -1 }
}

# The PCI devices which are there, as "bus.device.function id" lines.
function Pci-Devices {
    $list = @()
    $devs = @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { $_.InstanceId -like 'PCI\*' })
    if ($devs.Count -eq 0) { return $list }
    # Bus number and address of all of them with one question each.
    $busOf = @{}
    $adrOf = @{}
    $ids = @($devs | ForEach-Object { $_.InstanceId })
    foreach ($pr in @(Get-PnpDeviceProperty -InstanceId $ids -KeyName 'DEVPKEY_Device_BusNumber', 'DEVPKEY_Device_Address' -ErrorAction SilentlyContinue)) {
        if ($null -eq $pr.Data) { continue }
        if ($pr.KeyName -eq 'DEVPKEY_Device_BusNumber') { $busOf[$pr.InstanceId] = [string]$pr.Data }
        else                                             { $adrOf[$pr.InstanceId] = [uint32]$pr.Data }
    }
    foreach ($d in $devs) {
        $bus = ''
        $dev = ''
        $fun = ''
        if ($busOf.ContainsKey($d.InstanceId)) { $bus = $busOf[$d.InstanceId] }
        if ($adrOf.ContainsKey($d.InstanceId)) {
            $dev = ($adrOf[$d.InstanceId] -shr 16) -band 0xffff
            $fun = $adrOf[$d.InstanceId] -band 0xffff
        }
        $list += New-Object PSObject -Property @{
            Where   = ("{0}.{1}.{2}" -f $bus, $dev, $fun)
            Bus     = $bus
            Device  = $d
        }
    }
    return $list
}


Say 'UP'
$os = Get-CimInstance Win32_OperatingSystem
Say ("OS={0} {1}" -f $os.Caption, $os.Version)
Say ("CPUS={0} MEM_MB={1} UPTIME_S={2}" -f [Environment]::ProcessorCount, [int]($os.TotalVisibleMemorySize / 1024), [int]((Get-Date) - $os.LastBootUpTime).TotalSeconds)

# The root bridge: PNP0A08 is PCI Express, PNP0A03 is PCI.  Its properties
# tell what the firmware handed over when Windows asked (_OSC).
$roots = @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { $_.InstanceId -match '^ACPI\\PNP0A0[38]\\' })
foreach ($r in $roots) {
    Say ("ROOTBUS id={0} status={1} problem={2} service={3}" -f $r.InstanceId, $r.Status, (Problem-Code $r), (Prop $r.InstanceId 'DEVPKEY_Device_Service'))
    Show-Props 'ROOTBUS' $r.InstanceId '^DEVPKEY_PciRootBus_|^\{D817FC28'
}
Say ("ROOTBUSES n={0}" -f $roots.Count)

# All PCI devices, and more about the bridges.
$pci = @(Pci-Devices)
$ports = 0
foreach ($e in $pci) {
    $d = $e.Device
    $ids = @($d.HardwareID) -join ' '
    $cc = ''
    if ($ids -match 'CC_([0-9A-Fa-f]{4})') { $cc = $Matches[1] }
    Say ("DEV at={0} id={1} cc={2} class={3} status={4} problem={5} service={6} name={7}" -f $e.Where, $d.InstanceId, $cc, $d.Class, $d.Status, (Problem-Code $d), (Prop $d.InstanceId 'DEVPKEY_Device_Service'), $d.FriendlyName)
    if ($cc -eq '0604') {
        $ports++
        Say ("PORT at={0} id={1} status={2} problem={3} service={4}" -f $e.Where, $d.InstanceId, $d.Status, (Problem-Code $d), (Prop $d.InstanceId 'DEVPKEY_Device_Service'))
        Show-Props 'PORT' $d.InstanceId '^DEVPKEY_PciDevice_|^DEVPKEY_Device_(DriverInfPath|DriverVersion|LocationInfo|ProblemStatus|DevNodeStatus)$'
    }
}
Say ("DEVS n={0} ports={1}" -f $pci.Count, $ports)

# Devices of any kind which Windows has a problem with.
$bad = @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { (Problem-Code $_) -ne 0 })
foreach ($d in $bad) {
    Say ("PROBLEM code={0} id={1} class={2} name={3}" -f (Problem-Code $d), $d.InstanceId, $d.Class, $d.FriendlyName)
}
Say ("PROBLEMS n={0}" -f $bad.Count)

# What the system log has from the parts which deal with the firmware tables
# and the PCI bus, and whether Windows crashed since it was installed.
$ev = @(Get-WinEvent -FilterHashtable @{ LogName = 'System'; Level = 1, 2, 3 } -MaxEvents 500 -ErrorAction SilentlyContinue |
        Where-Object { $_.ProviderName -match 'ACPI|^pci$|PCI|WHEA|Kernel-PnP|BugCheck' })
foreach ($e in ($ev | Select-Object -First 15)) {
    Say ("EVENT id={0} level={1} provider={2} text={3}" -f $e.Id, $e.Level, $e.ProviderName, $e.Message)
}
Say ("EVENTS n={0}" -f $ev.Count)
$crash = @(Get-WinEvent -FilterHashtable @{ LogName = 'System'; ProviderName = 'Microsoft-Windows-WER-SystemErrorReporting' } -MaxEvents 20 -ErrorAction SilentlyContinue)
foreach ($e in ($crash | Select-Object -First 3)) {
    Say ("BUGCHECK id={0} text={1}" -f $e.Id, $e.Message)
}
Say ("BUGCHECKS n={0}" -f $crash.Count)

# The power button as Windows has it, and what Windows does when it is
# pressed (0 nothing, 1 sleep, 2 hibernate, 3 shut down, 4 display off).
foreach ($b in @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { $_.InstanceId -match '^ACPI\\(FixedButton|PNP0C0C|PNP0C0E)' })) {
    Say ("BUTTON id={0} status={1} problem={2} name={3}" -f $b.InstanceId, $b.Status, (Problem-Code $b), $b.FriendlyName)
}
try {
    $q = (& powercfg.exe /qh SCHEME_CURRENT SUB_BUTTONS PBUTTONACTION 2>&1 | Out-String)
    $idx = [regex]::Matches($q, '0x[0-9a-fA-F]{8}')
    if ($idx.Count -ge 2) {
        Say ("BUTTON-ACTION ac={0} dc={1}" -f $idx[$idx.Count - 2].Value, $idx[$idx.Count - 1].Value)
    } else {
        Say 'BUTTON-ACTION unknown'
    }
} catch {
    Say ("BUTTON-ACTION failed: {0}" -f $_.Exception.Message)
}

# The TPM, where the VM has one: what Windows has made of it.  Asking for
# it has Windows send commands to the TPM.
# A TPM which Windows sees for the first time takes a moment until its
# driver has it, so where the firmware tables have one, this waits for it.
$tpmRe = '^ACPI\\(MSFT0101|PNP0C31)'
$tpmNodes = @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { $_.InstanceId -match $tpmRe })
$tpm = @()
$tpmErr = ''
for ($try = 0; $try -lt 18; $try++) {
    try {
        $tpm = @(Get-CimInstance -Namespace 'root/cimv2/Security/MicrosoftTpm' -ClassName Win32_Tpm -ErrorAction Stop)
        $tpmErr = ''
    } catch {
        $tpmErr = $_.Exception.Message
    }
    if ($tpm.Count -gt 0 -or $tpmNodes.Count -eq 0) { break }
    Start-Sleep -Seconds 5
}
if ($tpm.Count -gt 0) {
    Say ("TPM present=1 spec={0} manufacturer={1} version={2} enabled={3} activated={4}" -f $tpm[0].SpecVersion, $tpm[0].ManufacturerIdTxt, $tpm[0].ManufacturerVersion, $tpm[0].IsEnabled_InitialValue, $tpm[0].IsActivated_InitialValue)
} else {
    Say ("TPM present=0 nodes={0} {1}" -f $tpmNodes.Count, $tpmErr)
}
foreach ($t in @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { $_.InstanceId -match $tpmRe })) {
    Say ("TPMDEV id={0} status={1} problem={2} service={3}" -f $t.InstanceId, $t.Status, (Problem-Code $t), (Prop $t.InstanceId 'DEVPKEY_Device_Service'))
}

# The graphics adapter as Windows has it: its name, the version of its driver
# and whether it works, and whether the program which puts the windows on the
# screen is running.
function Report-Video([string]$When) {
    try {
        foreach ($v in @(Get-CimInstance -ClassName Win32_VideoController -ErrorAction Stop)) {
            Say ("VIDEO {0} name={1} driver={2} status={3} mode={4}x{5}" -f $When, ($v.Name -replace '\s+', '_'), $v.DriverVersion, $v.Status, $v.CurrentHorizontalResolution, $v.CurrentVerticalResolution)
        }
        Say ("VIDEO {0} dwm={1}" -f $When, @(Get-Process -Name dwm -ErrorAction SilentlyContinue).Count)
    } catch {
        Say ("VIDEO {0} failed: {1}" -f $When, $_.Exception.Message)
    }
}
Report-Video 'start'
Say 'REPORT-END'

# Keeps running: says that it is alive, tells when a device behind a bridge
# comes or goes, reads from an NVMe drive which came, and shuts Windows down
# when the outside asks for it.
function Behind-Bridges {
    $now = @{}
    foreach ($e in @(Pci-Devices)) {
        if ($e.Bus -ne '' -and $e.Bus -ne '0') {
            $now[$e.Where] = ("{0} status={1} problem={2} service={3}" -f $e.Device.InstanceId, $e.Device.Status, (Problem-Code $e.Device), (Prop $e.Device.InstanceId 'DEVPKEY_Device_Service'))
        }
    }
    return $now
}

# The MD5 checksum of the first bytes of a file or of a drive, read past any
# cache: a megabyte at a time, which a drive takes as it is.
function Md5-OfStart([string]$Path, [int]$Bytes) {
    try {
        $fs = New-Object System.IO.FileStream($Path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite, 1048576)
        try {
            $md5 = [System.Security.Cryptography.MD5]::Create()
            $buf = New-Object byte[] 1048576
            $left = $Bytes
            while ($left -gt 0) {
                $n = $fs.Read($buf, 0, [Math]::Min($buf.Length, $left))
                if ($n -le 0) { break }
                [void]$md5.TransformBlock($buf, 0, $n, $null, 0)
                $left -= $n
            }
            [void]$md5.TransformFinalBlock($buf, 0, 0)
            $sum = ($md5.Hash | ForEach-Object { $_.ToString('x2') }) -join ''
            if ($left -gt 0) { return ("{0} short-by-{1}" -f $sum, $left) }
            return $sum
        } finally {
            $fs.Close()
        }
    } catch {
        return ("failed: {0}" -f $_.Exception.Message)
    }
}

# Reads from the drive of an NVMe controller once Windows has made a disk of
# it.  The controller is given by where it is ("bus.device.function") and by
# its instance ID: a device with two functions has two controllers and two
# disks, and the disk of a controller is the one whose parent it is.  The
# lines about a function other than the first have a 2 after their first
# word (READ2, DRIVE2, NODRIVE2).
function Read-Drive([int]$Round, [string]$Where, [string]$Controller, [string]$Word = 'READ') {
    $tag = ''
    if ($Where -notmatch '\.0$') { $tag = '2' }
    $disk = $null
    $seenParents = ''
    for ($t = 0; $t -lt 20 -and -not $disk; $t++) {
        $all = @(Get-CimInstance Win32_DiskDrive -ErrorAction SilentlyContinue |
                 Where-Object { $_.PNPDeviceID -match 'VEN_NVME' -or $_.Model -match 'NVMe' })
        $parents = @()
        foreach ($c in $all) {
            $parent = Prop $c.PNPDeviceID 'DEVPKEY_Device_Parent'
            if ($parent -ne '') { $parents += $parent }
            if ($parent -ne '' -and $parent -eq $Controller -and -not $disk) { $disk = $c }
        }
        $seenParents = $parents -join ','
        # Nothing says whose disk the one disk is, or it names somebody else:
        # the first function takes it, as it did when there was nothing to
        # choose from, and the line below tells.
        if (-not $disk -and $all.Count -eq 1 -and $tag -eq '' -and $t -ge 3) { $disk = $all[0] }
        if (-not $disk) { Start-Sleep -Seconds 3 }
    }
    if (-not $disk) {
        Say ("NODRIVE{0} {1} controller={2} parents={3}" -f $tag, $Round, $Controller, $seenParents)
        return
    }
    if ((Prop $disk.PNPDeviceID 'DEVPKEY_Device_Parent') -ne $Controller) {
        Say ("DRIVE-NOTE {0} the disk does not name the controller as its parent: controller={1} parents={2}" -f $Round, $Controller, $seenParents)
    }
    Say ("DRIVE{0} {1} {2} model={3} size={4}" -f $tag, $Round, $disk.DeviceID, $disk.Model, $disk.Size)
    Say ("{0}{1} {2} md5={3}" -f $Word, $tag, $Round, (Md5-OfStart $disk.DeviceID 8388608))
}
# When Windows last took a device, as a number which is larger for a later
# time.
function Arrival([string]$InstanceId) {
    try {
        $v = (Get-PnpDeviceProperty -InstanceId $InstanceId -KeyName 'DEVPKEY_Device_LastArrivalDate' -ErrorAction Stop).Data
        if ($v -is [DateTime]) { return $v.ToString('yyyyMMddHHmmss') }
        return 'none'
    } catch {
        return 'unknown'
    }
}
# Reads once more from the drive of every NVMe controller behind a bridge,
# in whatever state the controller is, and tells that state and when Windows
# last took the controller (REREAD, with RESTATE before it and REREAD-DONE
# after all of them).  The outside asks for it after something was done to
# the device of which Windows was not told.
function Reread-Drives([int]$Round) {
    $now = Behind-Bridges
    $n = 0
    foreach ($k in @($now.Keys)) {
        if ($now[$k] -notmatch 'service=stornvme') { continue }
        $id = ($now[$k] -split ' status=')[0]
        Say ("RESTATE {0} at={1} id={2} arrived={3}" -f $Round, $k, $now[$k], (Arrival $id))
        Read-Drive $Round $k $id 'REREAD'
        $n++
    }
    Say ("REREAD-DONE {0} controllers={1}" -f $Round, $n)
}

# What the outside asks for: a DVD with the directory simcmd in the drive.
function Host-Command {
    try {
        foreach ($dr in [System.IO.DriveInfo]::GetDrives()) {
            if ($dr.DriveType -eq [System.IO.DriveType]::CDRom -and $dr.IsReady) {
                if (Test-Path -LiteralPath (Join-Path $dr.RootDirectory.FullName 'simcmd\shutdown')) { return 'shutdown' }
                if (Test-Path -LiteralPath (Join-Path $dr.RootDirectory.FullName 'simcmd\intx')) { return 'intx' }
                if (Test-Path -LiteralPath (Join-Path $dr.RootDirectory.FullName 'simcmd\audio')) { return 'audio' }
                if (Test-Path -LiteralPath (Join-Path $dr.RootDirectory.FullName 'simcmd\additions')) { return 'additions' }
                if (Test-Path -LiteralPath (Join-Path $dr.RootDirectory.FullName 'simcmd\reread')) { return 'reread' }
            }
        }
    } catch { }
    return ''
}

# Installs the Guest Additions from the DVD which has them, without a
# question asked.  Their drivers are signed by their maker, whom Windows is
# told to trust first, as their own tool for it does.
function Install-Additions {
    $exe = $null
    foreach ($dr in [System.IO.DriveInfo]::GetDrives()) {
        if ($dr.DriveType -eq [System.IO.DriveType]::CDRom -and $dr.IsReady) {
            $p = Join-Path $dr.RootDirectory.FullName 'VBoxWindowsAdditions.exe'
            if (Test-Path -LiteralPath $p) { $exe = $p }
        }
    }
    if (-not $exe) {
        Say 'ADDITIONS failed: no DVD which has them'
        return
    }
    try {
        $dir = Split-Path -Parent $exe
        $util = Join-Path $dir 'cert\VBoxCertUtil.exe'
        if (Test-Path -LiteralPath $util) {
            foreach ($c in @(Get-ChildItem -Path (Join-Path $dir 'cert') -Filter 'vbox*.cer' -ErrorAction SilentlyContinue)) {
                $o = (& $util add-trusted-publisher $c.FullName --root $c.FullName 2>&1 | Out-String) -replace '\s+', ' '
                Say ("ADDITIONS-CERT {0} {1}" -f $c.Name, $o.Trim())
            }
        }
        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        $proc = Start-Process -FilePath $exe -ArgumentList '/S' -Wait -PassThru -ErrorAction Stop
        $sw.Stop()
        Say ("ADDITIONS exit={0} seconds={1}" -f $proc.ExitCode, [int]$sw.Elapsed.TotalSeconds)
    } catch {
        Say ("ADDITIONS failed: {0}" -f $_.Exception.Message)
    }
    Report-Video 'after-additions'
}

# The interrupts Windows has given a device, as numbers with commas between: a
# line interrupt has a small number, the messages of MSI and MSI-X have very
# large ones.
function Irq-Numbers([string]$InstanceId) {
    # All the resources Windows has given out are gone through: asking for
    # those of one device by its name found nothing (run 278).
    try {
        $all = @(Get-CimInstance -ClassName Win32_PnPAllocatedResource -ErrorAction Stop)
        $irqs = @()
        foreach ($a in $all) {
            if ($a.Dependent.DeviceID -eq $InstanceId -and $a.Antecedent.CimSystemProperties.ClassName -eq 'Win32_IRQResource') {
                $irqs += [uint32]$a.Antecedent.IRQNumber
            }
        }
        if ($irqs.Count -eq 0) { return ('none-of-' + $all.Count) }
        return (($irqs | Sort-Object | Select-Object -First 4) -join ',')
    } catch {
        return ('failed-' + ($_.Exception.Message -replace '\s+', '_'))
    }
}

# The memory Windows has given a device, as "first-last" addresses in
# hexadecimal with commas between, the largest range first: where the BARs
# of a device are, and for a bridge what it passes on.  The list of what a
# device has names a range by its first address only, so the ranges are asked
# for by themselves.  A range of four gigabytes or more may be missing from
# what Windows tells here though the device has it.
function Mem-Ranges([string]$InstanceId) {
    try {
        $last = @{}
        foreach ($m in @(Get-CimInstance -ClassName Win32_DeviceMemoryAddress -ErrorAction Stop)) {
            $last[[uint64]$m.StartingAddress] = [uint64]$m.EndingAddress
        }
        $all = @(Get-CimInstance -ClassName Win32_PnPAllocatedResource -ErrorAction Stop)
        $r = @()
        foreach ($a in $all) {
            if ($a.Dependent.DeviceID -eq $InstanceId -and $a.Antecedent.CimSystemProperties.ClassName -eq 'Win32_DeviceMemoryAddress') {
                $s = [uint64]$a.Antecedent.StartingAddress
                $e = $s
                if ($last.ContainsKey($s)) { $e = $last[$s] }
                $r += New-Object PSObject -Property @{ First = $s; Last = $e; Size = ($e - $s) }
            }
        }
        if ($r.Count -eq 0) { return ('none-of-' + $all.Count) }
        return ((@($r | Sort-Object -Property Size -Descending | Select-Object -First 6) | ForEach-Object { '{0:x}-{1:x}' -f $_.First, $_.Last }) -join ',')
    } catch {
        return ('failed-' + ($_.Exception.Message -replace '\s+', '_'))
    }
}

# Tells of the memory of a device behind a bridge and of that bridge.
function Report-Mem([int]$Round, [string]$Where, [string]$InstanceId) {
    $parent = Prop $InstanceId 'DEVPKEY_Device_Parent'
    $port = 'unknown'
    if ($parent -ne '') { $port = Mem-Ranges $parent }
    Say ("MEM {0} at={1} dev={2} port={3}" -f $Round, $Where, (Mem-Ranges $InstanceId), $port)
}

# Has Windows run the NVMe controllers behind a bridge with a line interrupt
# (INTx) instead of MSI-X: the setting for that is written for each, the device
# is started anew, and it tells of the interrupt it has then and reads from the
# drive again.
function Use-LineInterrupt([int]$Round) {
    $now = Behind-Bridges
    foreach ($k in ($now.Keys | Sort-Object)) {
        if ($now[$k] -notmatch 'service=stornvme') { continue }
        $id = ($now[$k] -split ' status=')[0]
        Say ("INTX-BEFORE {0} at={1} irqs={2}" -f $Round, $k, (Irq-Numbers $id))
        try {
            $key = 'HKLM:\SYSTEM\CurrentControlSet\Enum\' + $id + '\Device Parameters\Interrupt Management\MessageSignaledInterruptProperties'
            if (-not (Test-Path -LiteralPath $key)) { New-Item -Path $key -Force -ErrorAction Stop | Out-Null }
            Set-ItemProperty -LiteralPath $key -Name 'MSISupported' -Value 0 -Type DWord -ErrorAction Stop
        } catch {
            Say ("INTX-FAILED {0} at={1} setting: {2}" -f $Round, $k, $_.Exception.Message)
            continue
        }
        $out = (& pnputil.exe /restart-device $id 2>&1 | Out-String) -replace '\s+', ' '
        Say ("INTX-RESTART {0} at={1} {2}" -f $Round, $k, $out.Trim())
        $status = 'gone'
        for ($t = 0; $t -lt 45; $t++) {
            Start-Sleep -Seconds 2
            $d = Get-PnpDevice -InstanceId $id -ErrorAction SilentlyContinue
            if ($d) { $status = $d.Status }
            if ($status -eq 'OK') { break }
        }
        Say ("INTX {0} at={1} status={2} irqs={3}" -f $Round, $k, $status, (Irq-Numbers $id))
        if ($status -eq 'OK') { Read-Drive $Round $k $id }
    }
    Say ("INTX-DONE {0}" -f $Round)
}

# A High Definition Audio controller behind a bridge: the codecs behind it
# are devices of their own to Windows, children of the controller.  Its bus
# driver finds them by sending commands to the controller and getting answers.
function Report-Audio([int]$Round, [string]$Where, [string]$Controller) {
    $codecs = @()
    for ($t = 0; $t -lt 20 -and $codecs.Count -eq 0; $t++) {
        $codecs = @(Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue |
                    Where-Object { $_.InstanceId -like 'HDAUDIO\*' -and (Prop $_.InstanceId 'DEVPKEY_Device_Parent') -eq $Controller })
        if ($codecs.Count -eq 0) { Start-Sleep -Seconds 3 }
    }
    foreach ($c in $codecs) {
        Say ("AUDIO-CODEC {0} at={1} id={2} status={3} problem={4} service={5}" -f $Round, $Where, $c.InstanceId, $c.Status, (Problem-Code $c), (Prop $c.InstanceId 'DEVPKEY_Device_Service'))
    }
    Say ("AUDIO {0} at={1} codecs={2} irqs={3}" -f $Round, $Where, $codecs.Count, (Irq-Numbers $Controller))
}

# Plays three seconds of silence with what Windows has for playing sound, and
# tells how long that took.  The services for sound do not run by themselves
# on a server.  Playing is given a minute, in a thread of its own.
function Play-Sound([int]$Round) {
    try {
        foreach ($svc in 'AudioEndpointBuilder', 'Audiosrv') {
            try {
                Set-Service -Name $svc -StartupType Manual -ErrorAction Stop
                Start-Service -Name $svc -ErrorAction Stop
            } catch {
                Say ("AUDIO-SERVICE {0} {1}: {2}" -f $Round, $svc, $_.Exception.Message)
            }
        }
        $ep = @(Get-PnpDevice -PresentOnly -Class AudioEndpoint -ErrorAction SilentlyContinue)
        Say ("AUDIO-ENDPOINTS {0} n={1} {2}" -f $Round, $ep.Count, (($ep | ForEach-Object { $_.FriendlyName + '/' + $_.Status }) -join ';'))
        # A WAV file: 48000 samples a second, two channels of 16 bits, all zero.
        $rate = 48000
        $secs = 3
        $cbData = $rate * $secs * 4
        $wav = New-Object byte[] (44 + $cbData)
        [Text.Encoding]::ASCII.GetBytes('RIFF').CopyTo($wav, 0)
        [BitConverter]::GetBytes([int32](36 + $cbData)).CopyTo($wav, 4)
        [Text.Encoding]::ASCII.GetBytes('WAVEfmt ').CopyTo($wav, 8)
        [BitConverter]::GetBytes([int32]16).CopyTo($wav, 16)
        [BitConverter]::GetBytes([int16]1).CopyTo($wav, 20)
        [BitConverter]::GetBytes([int16]2).CopyTo($wav, 22)
        [BitConverter]::GetBytes([int32]$rate).CopyTo($wav, 24)
        [BitConverter]::GetBytes([int32]($rate * 4)).CopyTo($wav, 28)
        [BitConverter]::GetBytes([int16]4).CopyTo($wav, 32)
        [BitConverter]::GetBytes([int16]16).CopyTo($wav, 34)
        [Text.Encoding]::ASCII.GetBytes('data').CopyTo($wav, 36)
        [BitConverter]::GetBytes([int32]$cbData).CopyTo($wav, 40)
        $path = Join-Path $env:TEMP 'simsound.wav'
        [System.IO.File]::WriteAllBytes($path, $wav)
        $ps = [PowerShell]::Create().AddScript({ param($p) (New-Object System.Media.SoundPlayer $p).PlaySync() }).AddArgument($path)
        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        $h = $ps.BeginInvoke()
        $done = $h.AsyncWaitHandle.WaitOne(60000)
        $sw.Stop()
        if ($done) {
            $err = ''
            try { [void]$ps.EndInvoke($h) } catch { $err = $_.Exception.Message }
            if ($ps.Streams.Error.Count -gt 0) { $err = $err + ' ' + $ps.Streams.Error[0].ToString() }
            Say ("AUDIO-PLAY {0} ms={1} seconds={2} {3}" -f $Round, $sw.ElapsedMilliseconds, $secs, $err)
        } else {
            Say ("AUDIO-PLAY {0} failed: not done after a minute" -f $Round)
            try { $ps.Stop() } catch { }
        }
    } catch {
        Say ("AUDIO-PLAY {0} failed: {1}" -f $Round, $_.Exception.Message)
    }
}

$intxDone = $false
$additionsDone = $false
$audioBusy = $false
$rereadBusy = $false
$seen = Behind-Bridges
foreach ($k in $seen.Keys) {
    Say ("PRESENT 0 at={0} id={1}" -f $k, $seen[$k])
    if ($seen[$k] -match 'status=OK problem=0 service=stornvme') {
        Read-Drive 0 $k (($seen[$k] -split ' status=')[0])
        Report-Mem 0 $k (($seen[$k] -split ' status=')[0])
    }
    if ($seen[$k] -match 'status=OK problem=0 service=HDAudBus') { Report-Audio 0 $k (($seen[$k] -split ' status=')[0]) }
}
$rounds = [int]($AliveSeconds / 5)
for ($i = 1; $i -le $rounds; $i++) {
    Say ("ALIVE {0}" -f $i)
    Start-Sleep -Seconds 5
    $cmd = Host-Command
    if ($cmd -eq 'audio') {
        # Once for each time the DVD is put in.
        if (-not $audioBusy) {
            $audioBusy = $true
            Play-Sound $i
        }
        continue
    }
    $audioBusy = $false
    if ($cmd -eq 'reread') {
        # Once for each time the DVD is put in.  What came or went meanwhile
        # is told further down, as at any other time.
        if (-not $rereadBusy) {
            $rereadBusy = $true
            Reread-Drives $i
        }
    } else {
        $rereadBusy = $false
    }
    if ($cmd -eq 'intx' -and -not $intxDone) {
        $intxDone = $true
        Use-LineInterrupt $i
        $seen = Behind-Bridges
        continue
    }
    if ($cmd -eq 'additions') {
        if (-not $additionsDone) {
            $additionsDone = $true
            Install-Additions
        }
        continue
    }
    if ($cmd -eq 'shutdown') {
        Say 'SHUTDOWN'
        & shutdown.exe /s /t 0 /f
        break
    }
    $now = Behind-Bridges
    foreach ($k in $now.Keys) {
        if (-not $seen.ContainsKey($k) -or $seen[$k] -ne $now[$k]) {
            Say ("PRESENT {0} at={1} id={2}" -f $i, $k, $now[$k])
            if ($now[$k] -match 'status=OK problem=0 service=stornvme') {
                Read-Drive $i $k (($now[$k] -split ' status=')[0])
                Report-Mem $i $k (($now[$k] -split ' status=')[0])
            }
            if ($now[$k] -match 'status=OK problem=0 service=HDAudBus') { Report-Audio $i $k (($now[$k] -split ' status=')[0]) }
        }
    }
    foreach ($k in $seen.Keys) {
        if (-not $now.ContainsKey($k)) { Say ("GONE {0} at={1}" -f $i, $k) }
    }
    $seen = $now
}
if ($serial) { $serial.Close() }
