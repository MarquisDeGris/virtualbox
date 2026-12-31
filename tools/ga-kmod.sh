#!/bin/bash
# usage: ga-kmod.sh <folder with the exported module sources> <output folder> [target ...]
#
# Builds the kernel modules of the Guest Additions for Linux (vboxguest,
# vboxsf, vboxvideo) for the kernels which distributions ship today, each in
# a container of that distribution: the headers of its kernel, its compiler.
# No kernel is started and no module is loaded.  This tells whether the
# modules compile and link (modpost) for that kernel, which is what the
# installer of the Guest Additions does in a guest after a kernel update.
#
# The sources are what src/VBox/Additions/linux/export_modules.sh --folder
# writes.  With what src/VBox/HostDrivers/linux/export_modules.sh --folder
# writes it is the modules of a Linux host instead (vboxdrv, vboxnetflt,
# vboxnetadp), for the same kernels: the folder tells which.
# A target is a name from target_def below; without targets those of
# DEFAULT are taken.  A target kernel-<version>, such as kernel-6.6.166, is
# that release of kernel.org, configured with defconfig and prepared for
# modules: the modules are compiled for it, and as it has no list of the
# symbols of a built kernel, what they use of the kernel is not checked.
# GA_KMOD_EXTRA has packages to install in addition, as
# words of the form target=package[,package]: for a kernel which is not the
# newest of its distribution.  The modules are built for every kernel whose
# headers are there after the install.
# GA_KMOD_TREE is the source tree the modules come from.  With it and the
# guest modules, the script of the Guest Additions which builds the modules
# in a guest (vboxadd.sh) is tried as well: its rule for the video module on
# the headers of each kernel, and the script itself for each kernel of a
# distribution, see ga_trial below.
#
# The result is <output folder>/summary.txt with a line for each target,
# kernel and module, the logs are next to it.  Exit code 0, unless
# GA_KMOD_STRICT is yes and a module did not build or a target could not be
# tried.
#
# Needs docker.  Runs in the workflow ga-kmod.yml.

DEFAULT="debian13 ubuntu2404 ubuntu2204hwe centos10 fedora"

# The containers have the machine of the runner (the workflow can ask for a
# runner with ARM64).  Debian names the machine in its package of headers.
MACHINE=$(uname -m)
case "$MACHINE" in aarch64|arm64) DEBARCH=arm64 ;; *) DEBARCH=amd64 ;; esac

target_def()
{
    case "$1" in
        debian13)      IMAGE=debian:trixie;   KIND=apt; PKGS="linux-headers-$DEBARCH" ;;
        debian12)      IMAGE=debian:bookworm; KIND=apt; PKGS="linux-headers-$DEBARCH" ;;
        ubuntu2404)    IMAGE=ubuntu:24.04;    KIND=apt; PKGS="linux-headers-generic" ;;
        ubuntu2404hwe) IMAGE=ubuntu:24.04;    KIND=apt; PKGS="linux-headers-generic-hwe-24.04" ;;
        ubuntu2204)    IMAGE=ubuntu:22.04;    KIND=apt; PKGS="linux-headers-generic" ;;
        # The kernel of this one is built with gcc-12, which its headers ask for by name.
        ubuntu2204hwe) IMAGE=ubuntu:22.04;    KIND=apt; PKGS="linux-headers-generic-hwe-22.04 gcc-12" ;;
        centos10)      IMAGE=quay.io/centos/centos:stream10; KIND=dnf; PKGS="kernel-devel" ;;
        centos9)       IMAGE=quay.io/centos/centos:stream9;  KIND=dnf; PKGS="kernel-devel" ;;
        alma10)        IMAGE=almalinux:10;    KIND=dnf; PKGS="kernel-devel" ;;
        alma9)         IMAGE=almalinux:9;     KIND=dnf; PKGS="kernel-devel" ;;
        alma8)         IMAGE=almalinux:8;     KIND=dnf; PKGS="kernel-devel" ;;
        fedora)        IMAGE=fedora:latest;   KIND=dnf; PKGS="kernel-devel" ;;
        # What Fedora will ship next: the kernel is a release candidate or newer.
        rawhide)       IMAGE=fedora:rawhide;  KIND=dnf; PKGS="kernel-devel" ;;
        leap156)       IMAGE=opensuse/leap:15.6;    KIND=zypper; PKGS="kernel-default-devel" ;;
        leap160)       IMAGE=opensuse/leap:16.0;    KIND=zypper; PKGS="kernel-default-devel" ;;
        tumbleweed)    IMAGE=opensuse/tumbleweed;   KIND=zypper; PKGS="kernel-default-devel" ;;
        kernel-[0-9]*.[0-9]*) IMAGE=debian:trixie;  KIND=vanilla; PKGS="${1#kernel-}" ;;
        *) return 1 ;;
    esac
}

SRC=$1; OUT=$2
if { [ ! -d "$SRC/vboxguest" ] && [ ! -d "$SRC/vboxdrv" ]; } || [ -z "$OUT" ]; then
    echo "usage: $0 <folder with the exported module sources> <output folder> [target ...]" >&2
    exit 2
fi
shift 2
targets="$*"
[ -n "$targets" ] || targets=$DEFAULT
mkdir -p "$OUT"
: > "$OUT/summary.txt"
echo "==== machine: $MACHINE"

# The two scripts of the tree which build the modules in a guest.
gamount=
if [ -d "$SRC/vboxguest" ] && [ -f "${GA_KMOD_TREE:-}/src/VBox/Additions/linux/installer/vboxadd.sh" ] \
   && [ -f "$GA_KMOD_TREE/src/VBox/HostDrivers/linux/build_in_tmp" ]; then
    mkdir -p "$OUT/ga-script"
    cp "$GA_KMOD_TREE/src/VBox/Additions/linux/installer/vboxadd.sh" "$GA_KMOD_TREE/src/VBox/HostDrivers/linux/build_in_tmp" "$OUT/ga-script/"
    gamount="-v $OUT/ga-script:/ga-script:ro"
    echo "==== vboxadd.sh of the tree is tried as well"
fi

# What runs in each container.  /src has the sources (read only), /out takes
# the logs.  Arguments: the kind of the package manager, then the packages.
cat > "$OUT/inner.sh" << 'INNER'
#!/bin/sh
kind=$1; shift

# Releases of kernel.org by their versions, ready for the build of modules.
vanilla()
{
    for v in "$@"; do
        d=/usr/src/vanilla/$v
        mkdir -p "$d" || return 1
        curl -sS -L --fail --retry 3 -o /tmp/linux.tar.xz \
            "https://cdn.kernel.org/pub/linux/kernel/v${v%%.*}.x/linux-$v.tar.xz" || return 1
        tar -xJf /tmp/linux.tar.xz -C "$d" --strip-components=1 || return 1
        rm -f /tmp/linux.tar.xz
        make -C "$d" -s defconfig || return 1
        # defconfig has no framebuffer devices and with that no fbdev
        # emulation of DRM, which every kernel of a distribution has and
        # which the video module is written for.
        "$d/scripts/config" --file "$d/.config" --enable FB --enable DRM_FBDEV_EMULATION || return 1
        make -C "$d" -s olddefconfig || return 1
        make -C "$d" -s -j"$(nproc)" modules_prepare || return 1
    done
}

case "$kind" in
    vanilla)
        export DEBIAN_FRONTEND=noninteractive
        { apt-get update -q && apt-get install -y -q --no-install-recommends make gcc libc6-dev flex bison bc \
              libelf-dev libssl-dev xz-utils curl ca-certificates && vanilla "$@"; } > /out/install.log 2>&1
        ;;
    apt)
        export DEBIAN_FRONTEND=noninteractive
        { apt-get update -q && apt-get install -y -q --no-install-recommends make gcc libc6-dev "$@"; } > /out/install.log 2>&1
        ;;
    dnf)
        dnf -y -q install make gcc elfutils-libelf-devel "$@" > /out/install.log 2>&1
        ;;
    zypper)
        zypper -n -q install make gcc gawk libelf-devel "$@" > /out/install.log 2>&1
        ;;
    *)
        echo "unknown kind $kind" > /out/install.log; false
        ;;
esac
if [ $? != 0 ]; then
    echo "INSTALL-FAILED"
    tail -n 15 /out/install.log
    exit 3
fi

# vboxadd.sh of the tree, if it was handed in.  A tree with the function
# kernel_has_vboxvideo_build tells for a kernel by its version whether the
# video module is built for it; the function is taken out of the script to
# be asked here.  A tree without it decides by the kernel which runs.
: > /tmp/ga-rule.sh
if [ -e /ga-script/vboxadd.sh ] && [ -d /src/vboxguest ]; then
    awk '/^kernel_has_vboxvideo_build\(\)/ { f = 1 } f { print } f && /^}/ { exit }' /ga-script/vboxadd.sh > /tmp/ga-rule.sh
    if [ -s /tmp/ga-rule.sh ]; then
        echo "NOTE vboxadd.sh of this tree has a rule for the video module by the version of a kernel"
    else
        echo "NOTE vboxadd.sh of this tree decides about the video module by the kernel which runs, here $(uname -r): told, not counted"
    fi
fi

ga_has() # <kernel version> <module>: the module is installed for that kernel
{
    for ga_f in "/lib/modules/$1/misc/$2".ko*; do
        [ -e "$ga_f" ] && return 0
    done
    return 1
}

# vboxadd.sh itself, as the hook for a kernel which was just installed calls
# it ("quicksetup <version>"), with an installation of the Guest Additions
# which is the module sources and the two scripts and nothing else.  The
# kernel which runs here is the one of the runner, so this is a build for
# another kernel than the running one.  What the script does about the video
# module is compared with what is right for that kernel ($2), and counted
# for a tree which has the rule by version.  The rest is told: in a container
# the script cannot do all it does in a guest.
ga_trial() # <kernel version> <build|leave-out>
{
    ga=/opt/VBoxGuestAdditions-trial
    if [ ! -e /var/lib/VBoxGuestAdditions/config ]; then
        mkdir -p "$ga/src/vboxguest-trial" "$ga/other" /var/lib/VBoxGuestAdditions \
            && cp -r /src/vboxguest /src/vboxsf /src/vboxvideo "$ga/src/vboxguest-trial/" \
            && cp /ga-script/build_in_tmp "$ga/src/vboxguest-trial/build_in_tmp" \
            && chmod 755 "$ga/src/vboxguest-trial/build_in_tmp" \
            && printf '#!/bin/sh\nexit 0\n' > "$ga/other/check_module_dependencies.sh" \
            && chmod 755 "$ga/other/check_module_dependencies.sh" \
            && printf 'INSTALL_DIR=%s\nINSTALL_VER=trial\n' "$ga" > /var/lib/VBoxGuestAdditions/config \
            || { echo "FACT $1 vboxadd.sh quicksetup: not tried, the stand-in for an installation could not be made"; return 0; }
    fi
    rm -f /var/log/vboxadd-setup.log /tmp/vboxguest-Module.symvers
    timeout -k 10 420 sh /ga-script/vboxadd.sh quicksetup "$1" > "/out/$1-vboxadd.log" 2>&1
    garc=$?
    { echo "---- /var/log/vboxadd-setup.log"; cat /var/log/vboxadd-setup.log; } >> "/out/$1-vboxadd.log" 2>&1
    gamain=no; ga_has "$1" vboxguest && gamain=yes
    gasf=no; ga_has "$1" vboxsf && gasf=yes
    gavideo=no; ga_has "$1" vboxvideo && gavideo=yes
    if grep -q 'Building the graphics driver module' "/out/$1-vboxadd.log"; then gatried=build; else gatried=leave-out; fi
    echo "FACT $1 vboxadd.sh quicksetup with kernel $(uname -r) running: exit code $garc; installed: vboxguest $gamain, vboxsf $gasf, vboxvideo $gavideo; the video module: $gatried"
    # The file for depmod is one for all kernels; the script writes it anew
    # at each build.
    echo "FACT $1 vboxadd.sh quicksetup left /etc/depmod.d/vboxvideo-upstream.conf as: $(tr '\n' ';' < /etc/depmod.d/vboxvideo-upstream.conf 2> /dev/null)"
    if [ "$gasf" != yes ]; then
        # The script ends before the video module when one of the first two
        # does not build.
        echo "FACT $1 vboxadd.sh quicksetup did not get to the video module"
        grep -E 'error:|ERROR:|\*\*\*' "/out/$1-vboxadd.log" | head -n 5 | while read -r line; do echo "WHY $1 vboxadd-quicksetup: $line"; done
    elif [ ! -s /tmp/ga-rule.sh ]; then
        echo "FACT $1 vboxadd.sh quicksetup: right for this kernel is $2 (told, not counted)"
    elif [ "$gatried" = "$2" ]; then
        echo "RESULT $1 vboxadd-quicksetup ok"
    else
        echo "RESULT $1 vboxadd-quicksetup FAILED"
        echo "WHY $1 vboxadd-quicksetup: right for this kernel is $2, the script did $gatried"
    fi
    return 0
}

n=0
seen=
for kdir in /lib/modules/*/build /usr/src/kernels/* /usr/src/vanilla/*; do
    [ -e "$kdir/Makefile" ] || continue
    case "$kdir" in
        */build) kver=${kdir%/build}; kver=${kver##*/} ;;
        *)       kver=${kdir##*/} ;;
    esac
    # The same kernel by both of its paths is built once.
    case " $seen " in *" $kver "*) continue ;; esac
    seen="$seen $kver"
    n=$((n + 1))
    # The compiler the kernel was built with, if it is there by that name
    # (Ubuntu's HWE kernels are built with a newer one than the default).
    cc=$(grep -s '^CONFIG_CC_VERSION_TEXT=' "$kdir/.config" | awk -F'"' '{ print $2 }' | awk '{ print $1 }')
    command -v "$cc" > /dev/null 2>&1 || cc=gcc
    echo "KERNEL $kver at $kdir, $cc: $($cc --version | head -n 1)"
    # What the version tests of the sources go by.
    for f in "$kdir/include/generated/uapi/linux/version.h" "$kdir/include/generated/utsrelease.h"; do
        [ -e "$f" ] && grep -E 'define +(LINUX_VERSION_CODE|RHEL_MAJOR|RHEL_MINOR|RHEL_RELEASE|UTS_UBUNTU_RELEASE_ABI|UTS_RELEASE) ' "$f" | while read -r line; do echo "FACT $kver $line"; done
    done
    grep -E '^CONFIG_(SUSE_VERSION|SUSE_PATCHLEVEL|DRM_FBDEV_EMULATION)=' "$kdir/.config" 2> /dev/null | while read -r line; do echo "FACT $kver $line"; done
    # Two functions of the kernel which stable and distribution kernels have
    # changed under an old version number.
    for inc in "$kdir/include" "$kdir/source/include" "/lib/modules/$kver/source/include"; do
        f="$inc/drm/drm_fb_helper.h"
        [ -e "$f" ] || continue
        echo "FACT $kver drm_fb_helper.h names drm_fb_helper_alloc_info: $(grep -c 'drm_fb_helper_alloc_info' "$f")"
        echo "FACT $kver $(grep -A 1 'int drm_fb_helper_restore_fbdev_mode_unlocked' "$f" | head -n 2 | tr -s ' \t\n' ' ')"
        break
    done
    # The kernels of RHEL take the graphics stack of newer kernels and tell
    # its level in their Makefile; vboxadd.sh goes by that, see below.
    grep -s -h 'RHEL_DRM_' "$kdir/Makefile" "$kdir/Makefile.rhelver" | while read -r line; do echo "FACT $kver $line"; done
    rdrm=$(grep -s -h -E '^RHEL_DRM_VERSION *=' "$kdir/Makefile" "$kdir/Makefile.rhelver" | awk -F= '{ gsub(/ /, "", $2); print $2; exit }')
    # How the kernel exports three functions which the modules of VirtualBox
    # call and which kernel 6.19 exports to KVM alone: the third field is
    # the namespace.  A kernel of kernel.org as it is prepared here has no
    # such list, and what its modules use of the kernel is not checked.
    mpw=
    if [ -s "$kdir/Module.symvers" ]; then
        for s in __flush_tlb_all cr4_update_irqsoff cr4_read_shadow; do
            echo "FACT $kver Module.symvers: $(awk -v s="$s" '$2 == s { print $2, $4, ($5 == "" ? "(no namespace)" : $5); f = 1 } END { if (!f) print s, "is not exported" }' "$kdir/Module.symvers")"
        done
    else
        echo "FACT $kver no Module.symvers: the symbols the modules use are not checked"
        mpw="KBUILD_MODPOST_WARN=1"
    fi
    work=/work$n
    cp -r /src "$work"
    for m in vboxguest vboxsf vboxvideo vboxdrv vboxnetflt vboxnetadp; do
        [ -d "$work/$m" ] || continue
        # As the Makefile above the modules does it: from kernel 7 on the
        # video module is left to the kernel's own driver.  And as vboxadd.sh
        # does it for a kernel of RHEL with the graphics stack of kernel 7.
        if [ "$m" = vboxvideo ] && [ "${kver%%.*}" -ge 7 ] 2> /dev/null; then
            echo "RESULT $kver $m left-out"
            continue
        fi
        if [ "$m" = vboxvideo ] && [ "${rdrm:-0}" -ge 7 ] 2> /dev/null; then
            echo "RESULT $kver $m left-out"
            continue
        fi
        # A module which uses another one of these gets the list of that
        # one's symbols.
        extra=
        base=
        case "$m" in
            vboxsf)                base=vboxguest ;;
            vboxnetflt|vboxnetadp) base=vboxdrv ;;
        esac
        if [ -n "$base" ] && [ -f "$work/$base/Module.symvers" ]; then
            cp "$work/$base/Module.symvers" "$work/$m/base.symvers"
            extra="KBUILD_EXTRA_SYMBOLS=$work/$m/base.symvers"
        fi
        log="/out/$kver-$m.log"
        if make -C "$work/$m" -j"$(nproc)" CC="$cc" KERN_VER="$kver" KERN_DIR="$kdir" $extra $mpw > "$log" 2>&1 && [ -f "$work/$m/$m.ko" ]; then
            echo "RESULT $kver $m ok"
            # What the module asks the kernel for of the RCU read lock, where
            # the kernel has that as functions.  A module which unlocks and
            # never locks is out of balance (report 940 of upstream: the pair
            # of __pte_map() and pte_unmap() in rtR0MemObjLinuxVirtToPage).
            rcu=$(nm -u "$work/$m/$m.ko" 2> /dev/null | awk '$2 ~ /^__rcu_read_(un)?lock$/ { printf "%s ", $2 }')
            [ -z "$rcu" ] || echo "FACT $kver $m.ko asks the kernel for: $rcu"
        else
            echo "RESULT $kver $m FAILED"
            grep -E 'error:|ERROR:|\*\*\*' "$log" | head -n 8 | while read -r line; do echo "WHY $kver $m: $line"; done
        fi
    done
    # The script of the Guest Additions for this kernel, see above.  The
    # function and the script look for the headers below /lib/modules.
    if [ -e /ga-script/vboxadd.sh ] && [ -d "$work/vboxguest" ]; then
        [ -e "/lib/modules/$kver/build" ] || { mkdir -p "/lib/modules/$kver" && ln -s "$kdir" "/lib/modules/$kver/build"; }
        want=build
        [ "${kver%%.*}" -ge 7 ] 2> /dev/null && want=leave-out
        [ "${rdrm:-0}" -ge 7 ] 2> /dev/null && want=leave-out
        if [ -s /tmp/ga-rule.sh ]; then
            if ( . /tmp/ga-rule.sh; kernel_has_vboxvideo_build "$kver" ); then says=build; else says=leave-out; fi
            if [ "$says" = "$want" ]; then
                echo "RESULT $kver vboxadd-rule ok"
            else
                echo "RESULT $kver vboxadd-rule FAILED"
                echo "WHY $kver vboxadd-rule: right for this kernel is $want, the function says $says"
            fi
        fi
        if [ "$kind" = vanilla ]; then
            echo "FACT $kver vboxadd.sh quicksetup: not tried for a kernel without a list of its symbols"
        else
            ga_trial "$kver" "$want"
        fi
    fi
done
[ "$n" != 0 ] || { echo "NO-KERNEL"; exit 4; }
exit 0
INNER

short() { awk '{ print substr($0, 1, 300) }'; }

bad=0
for t in $targets; do
    if ! target_def "$t"; then
        echo "==== $t: no such target"
        echo "$t - - NOT-TRIED" >> "$OUT/summary.txt"
        bad=1
        continue
    fi
    extra=
    for w in ${GA_KMOD_EXTRA:-}; do
        case "$w" in "$t="*) extra="$extra $(echo "${w#*=}" | tr ',' ' ')" ;; esac
    done
    mkdir -p "$OUT/$t"
    echo "==== $t: $IMAGE with $PKGS$extra"
    start=$(date +%s)
    timeout -k 10 900 docker run --rm --name "kmod-$t" -v "$SRC":/src:ro -v "$OUT/$t":/out -v "$OUT/inner.sh":/inner.sh:ro \
        $gamount "$IMAGE" sh /inner.sh "$KIND" $PKGS $extra > "$OUT/$t/run.log" 2>&1
    rc=$?
    echo "exit code $rc after $(( $(date +%s) - start )) seconds"
    # The time limit ends the client of docker, not what runs in the container.
    docker rm -f "kmod-$t" > /dev/null 2>&1
    grep -E '^(KERNEL|NOTE|FACT|RESULT|WHY|INSTALL-FAILED|NO-KERNEL)' "$OUT/$t/run.log" | short
    if grep -q '^RESULT ' "$OUT/$t/run.log"; then
        awk -v t="$t" '/^RESULT / { print t, $2, $3, $4 }' "$OUT/$t/run.log" >> "$OUT/summary.txt"
        # What ran in the container did not come to its end: the lines above
        # are not all there is.
        [ "$rc" = 0 ] || echo "$t - - NOT-TRIED" >> "$OUT/summary.txt"
    else
        echo "$t - - NOT-TRIED" >> "$OUT/summary.txt"
        tail -n 20 "$OUT/$t/run.log" | short
    fi
done
grep -q -E ' (FAILED|NOT-TRIED)$' "$OUT/summary.txt" && bad=1

echo "==== summary"
column -t "$OUT/summary.txt" 2> /dev/null || cat "$OUT/summary.txt"
if [ -n "${GITHUB_STEP_SUMMARY:-}" ]; then
    {
        echo "| guest system | kernel | module | result |"
        echo "|---|---|---|---|"
        awk '{ print "| " $1 " | " $2 " | " $3 " | " $4 " |" }' "$OUT/summary.txt"
    } >> "$GITHUB_STEP_SUMMARY"
fi
if [ "$bad" = 1 ] && [ "${GA_KMOD_STRICT:-no}" = yes ]; then
    echo "not every module was built"
    exit 1
fi
exit 0
