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
        zypper -n -q install make gcc libelf-devel "$@" > /out/install.log 2>&1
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
        else
            echo "RESULT $kver $m FAILED"
            grep -E 'error:|ERROR:|\*\*\*' "$log" | head -n 8 | while read -r line; do echo "WHY $kver $m: $line"; done
        fi
    done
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
        "$IMAGE" sh /inner.sh "$KIND" $PKGS $extra > "$OUT/$t/run.log" 2>&1
    rc=$?
    echo "exit code $rc after $(( $(date +%s) - start )) seconds"
    # The time limit ends the client of docker, not what runs in the container.
    docker rm -f "kmod-$t" > /dev/null 2>&1
    grep -E '^(KERNEL|FACT|RESULT|WHY|INSTALL-FAILED|NO-KERNEL)' "$OUT/$t/run.log" | short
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
