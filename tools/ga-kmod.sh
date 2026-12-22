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
# writes.  A target is a name from target_def below; without targets those of
# DEFAULT are taken.  GA_KMOD_EXTRA has packages to install in addition, as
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

target_def()
{
    case "$1" in
        debian13)      IMAGE=debian:trixie;   KIND=apt; PKGS="linux-headers-amd64" ;;
        debian12)      IMAGE=debian:bookworm; KIND=apt; PKGS="linux-headers-amd64" ;;
        ubuntu2404)    IMAGE=ubuntu:24.04;    KIND=apt; PKGS="linux-headers-generic" ;;
        ubuntu2404hwe) IMAGE=ubuntu:24.04;    KIND=apt; PKGS="linux-headers-generic-hwe-24.04" ;;
        ubuntu2204)    IMAGE=ubuntu:22.04;    KIND=apt; PKGS="linux-headers-generic" ;;
        # The kernel of this one is built with gcc-12, which its headers ask for by name.
        ubuntu2204hwe) IMAGE=ubuntu:22.04;    KIND=apt; PKGS="linux-headers-generic-hwe-22.04 gcc-12" ;;
        centos10)      IMAGE=quay.io/centos/centos:stream10; KIND=dnf; PKGS="kernel-devel" ;;
        alma10)        IMAGE=almalinux:10;    KIND=dnf; PKGS="kernel-devel" ;;
        alma9)         IMAGE=almalinux:9;     KIND=dnf; PKGS="kernel-devel" ;;
        alma8)         IMAGE=almalinux:8;     KIND=dnf; PKGS="kernel-devel" ;;
        fedora)        IMAGE=fedora:latest;   KIND=dnf; PKGS="kernel-devel" ;;
        *) return 1 ;;
    esac
}

SRC=$1; OUT=$2
if [ ! -d "$SRC/vboxguest" ] || [ -z "$OUT" ]; then
    echo "usage: $0 <folder with the exported module sources> <output folder> [target ...]" >&2
    exit 2
fi
shift 2
targets="$*"
[ -n "$targets" ] || targets=$DEFAULT
mkdir -p "$OUT"
: > "$OUT/summary.txt"

# What runs in each container.  /src has the sources (read only), /out takes
# the logs.  Arguments: the kind of the package manager, then the packages.
cat > "$OUT/inner.sh" << 'INNER'
#!/bin/sh
kind=$1; shift
case "$kind" in
    apt)
        export DEBIAN_FRONTEND=noninteractive
        { apt-get update -q && apt-get install -y -q --no-install-recommends make gcc libc6-dev "$@"; } > /out/install.log 2>&1
        ;;
    dnf)
        dnf -y -q install make gcc elfutils-libelf-devel "$@" > /out/install.log 2>&1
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
for kdir in /lib/modules/*/build /usr/src/kernels/*; do
    [ -e "$kdir/Makefile" ] || continue
    case "$kdir" in
        */build) kver=${kdir%/build}; kver=${kver##*/} ;;
        *)       kver=${kdir##*/} ;;
    esac
    # The same kernel by both of its paths is built once.
    case " $seen " in *" $kver "*) continue ;; esac
    seen="$seen $kver"
    n=$((n + 1))
    echo "KERNEL $kver at $kdir, $(gcc --version | head -n 1)"
    # What the version tests of the sources go by.
    for f in "$kdir/include/generated/uapi/linux/version.h" "$kdir/include/generated/utsrelease.h"; do
        [ -e "$f" ] && grep -E 'define +(LINUX_VERSION_CODE|RHEL_MAJOR|RHEL_MINOR|RHEL_RELEASE|UTS_UBUNTU_RELEASE_ABI|UTS_RELEASE) ' "$f" | while read -r line; do echo "FACT $kver $line"; done
    done
    grep -E '^CONFIG_SUSE_(VERSION|PATCHLEVEL)=' "$kdir/.config" 2> /dev/null | while read -r line; do echo "FACT $kver $line"; done
    # Two functions of the kernel which stable and distribution kernels have
    # changed under an old version number.
    for inc in "$kdir/include" "$kdir/source/include" "/lib/modules/$kver/source/include"; do
        f="$inc/drm/drm_fb_helper.h"
        [ -e "$f" ] || continue
        echo "FACT $kver drm_fb_helper.h names drm_fb_helper_alloc_info: $(grep -c 'drm_fb_helper_alloc_info' "$f")"
        echo "FACT $kver $(grep -A 1 'int drm_fb_helper_restore_fbdev_mode_unlocked' "$f" | head -n 2 | tr -s ' \t\n' ' ')"
        break
    done
    work=/work$n
    cp -r /src "$work"
    for m in vboxguest vboxsf vboxvideo; do
        [ -d "$work/$m" ] || continue
        extra=
        if [ "$m" = vboxsf ] && [ -f "$work/vboxguest/Module.symvers" ]; then
            cp "$work/vboxguest/Module.symvers" "$work/vboxsf/"
            extra="KBUILD_EXTRA_SYMBOLS=$work/vboxsf/Module.symvers"
        fi
        log="/out/$kver-$m.log"
        if make -C "$work/$m" -j"$(nproc)" KERN_VER="$kver" KERN_DIR="$kdir" $extra > "$log" 2>&1 && [ -f "$work/$m/$m.ko" ]; then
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
    timeout -k 10 900 docker run --rm -v "$SRC":/src:ro -v "$OUT/$t":/out -v "$OUT/inner.sh":/inner.sh:ro \
        "$IMAGE" sh /inner.sh "$KIND" $PKGS $extra > "$OUT/$t/run.log" 2>&1
    rc=$?
    echo "exit code $rc after $(( $(date +%s) - start )) seconds"
    grep -E '^(KERNEL|FACT|RESULT|WHY|INSTALL-FAILED|NO-KERNEL)' "$OUT/$t/run.log" | short
    if grep -q '^RESULT ' "$OUT/$t/run.log"; then
        awk -v t="$t" '/^RESULT / { print t, $2, $3, $4 }' "$OUT/$t/run.log" >> "$OUT/summary.txt"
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
