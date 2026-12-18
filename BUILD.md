
# Building Temper for RG350 / RG350M

This document builds the RG350/RG350M `.opk` from a clean clone of this fork. It does not require ROMs, CD images, or a System Card image to compile.

## Tested result

- Upstream base: `gameblabla/temper` commit `a6c9ef2c5d1a086c22eb51980e07f3c38d0b42ae`
- Release file: `temper_rg350_1.25_zip.opk`
- Size: 184,320 bytes
- MD5: `f0b614f716166a75e20cbc9ddbd0f650`
- SHA-256: `69a6d6d6fa2d5a511f86aefe6b850a65c4c82b5642d9b92c1dce1ed51cbc083a`
- Install path on device: `/media/data/apps/temper_rg350_1.25_zip.opk`

The exact hash can differ with a different toolchain, build date embedded in the version string, squashfs version, or packaging timestamps. A different hash does not by itself prove a different source tree; compare the source commit and test on hardware.

## Prerequisites

- Linux build machine
- Git
- gcw0/OpenDingux cross toolchain containing:
  - `bin/mipsel-linux-gcc`
  - `bin/mipsel-linux-as`
  - `bin/mipsel-linux-ar`
  - `bin/mipsel-linux-strip`
  - `bin/hugeedit` (used by `SDL/Makefile.gcw` when `HUGE_PAGES=1`, the default)
  - target SDL 1.2, ALSA, zlib, libhugetlbfs, uClibc and related sysroot libraries
- `squashfs-tools` (`mksquashfs`, `unsquashfs`)
- `curl` and `tar` only if you need to build static bzip2
- bzip2 headers/library for the target. If the toolchain sysroot does not provide them, build bzip2 1.0.8 statically as shown below.

Set `TOOLCHAIN` to the toolchain root, meaning the directory that contains `bin/mipsel-linux-gcc`:

```sh
export TOOLCHAIN=/opt/gcw0-toolchain
"$TOOLCHAIN/bin/mipsel-linux-gcc" --version
```

## Clean-clone build

Clone this fork (replace the URL with your private or public repository URL):

```sh
git clone <temper-repository-url> temper-rg350
cd temper-rg350
git status --short
```

### 1. Prepare static bzip2 if needed

Skip this section only if your target sysroot already contains `bzlib.h` and a MIPS `libbz2.a`/`libbz2.so`. In that case set `BZ2_PREFIX` to that sysroot prefix.

Otherwise, from the repository root:

```sh
mkdir -p ../temper-build-deps
cd ../temper-build-deps
curl -LO https://sourceware.org/pub/bzip2/bzip2-1.0.8.tar.gz
tar xzf bzip2-1.0.8.tar.gz
cd bzip2-1.0.8
"$TOOLCHAIN/bin/mipsel-linux-gcc" -O2 -mips32r2 -fno-PIC -c \
  blocksort.c huffman.c crctable.c randtable.c compress.c decompress.c bzlib.c
mkdir -p ../deps/include ../deps/lib
"$TOOLCHAIN/bin/mipsel-linux-ar" rcs ../deps/lib/libbz2.a *.o
cp bzlib.h ../deps/include/
cd ../../temper-rg350
export BZ2_PREFIX="$PWD/../temper-build-deps/deps"
```

### 2. Compile Temper

Always start from a clean object directory after changing headers or source layout:

```sh
cd SDL
make -f Makefile.gcw clean TOOLCHAIN="$TOOLCHAIN" BZ2_PREFIX="$BZ2_PREFIX"
make -f Makefile.gcw TOOLCHAIN="$TOOLCHAIN" BZ2_PREFIX="$BZ2_PREFIX"
cd ..
```

`SDL/Makefile.gcw` variables used here:

- `TOOLCHAIN`: gcw0/OpenDingux toolchain root; default `/opt/gcw0-toolchain`
- `BZ2_PREFIX`: prefix containing `include/bzlib.h` and `lib/libbz2.a`; default `/usr`
- `BIN`: output binary name; default `temper`

Expected compiler output:

```text
SDL/temper
```

The tested binary was about 628,052 bytes before `.opk` packaging. The `-Ofast -flto` link can be slow.

### 3. Package the `.opk`

The desktop template is version-controlled at `packaging/rg350/default.gcw0.desktop`. The icon is upstream `SDL/icon.png` (491 bytes in the tested tree); this fork does not claim separate icon artwork.

From the repository root:

```sh
rm -rf ../temper-opk-staging
mkdir -p ../temper-opk-staging
cp SDL/temper ../temper-opk-staging/temper
cp SDL/icon.png ../temper-opk-staging/icon.png
cp packaging/rg350/default.gcw0.desktop ../temper-opk-staging/default.gcw0.desktop
chmod 0775 ../temper-opk-staging ../temper-opk-staging/temper
chmod 0664 ../temper-opk-staging/icon.png ../temper-opk-staging/default.gcw0.desktop
mksquashfs ../temper-opk-staging temper_rg350_1.25_zip.opk \
  -all-root -noappend -no-exports -no-xattrs
unsquashfs -ll temper_rg350_1.25_zip.opk
md5sum temper_rg350_1.25_zip.opk
sha256sum temper_rg350_1.25_zip.opk
```

Verify in `unsquashfs -ll` output that:

- `temper` is executable and world-readable (`0775` in the tested package)
- `icon.png` and `default.gcw0.desktop` are world-readable (`0664`)
- the desktop file contains `Exec=temper %f`
- `X-OD-Filter=.pce,.sgx,.cue,.zip,.bz2`

Do not commit the generated `.opk`, object files, ROMs, CD images, System Card images, saves, or personal `temper.cfg` to Git. Put release binaries in GitHub Releases.

## Install and runtime files

Copy the `.opk` to:

```text
/media/data/apps/
```

Temper creates/uses runtime data under:

```text
~/.temper/
~/.temper/syscards/
~/.temper/bram/
~/.temper/save_states/
~/.temper/temper.cfg
```

For CD games, provide your own legally obtained System Card image, normally named `syscard3.pce`, in `~/.temper/syscards/`, and launch the `.cue` file rather than an individual `.bin` track.

## Common pitfalls

- **Wrong toolchain path:** `TOOLCHAIN` must be the root containing `bin/mipsel-linux-gcc`, not the `bin` directory itself.
- **Host bzip2 used by mistake:** `BZ2_PREFIX=/usr` can pick host x86 headers/libraries. Point it at the target sysroot or the static bzip2 prefix built above.
- **Missing `hugeedit`:** the default `HUGE_PAGES=1` build calls `$TOOLCHAIN/bin/hugeedit`. Use a complete gcw0/OpenDingux toolchain rather than only a generic MIPS GCC.
- **Stale objects:** run `make -f Makefile.gcw clean` before rebuilding after header/layout changes.
- **Unreadable package files:** if the frontend cannot read the executable/desktop/icon, check `0775`/`0664` permissions in the squashfs listing.
- **ZIP not visible:** check both the desktop `X-OD-Filter` and Temper's own Load new game browser; this fork adds `.zip` to both paths.
- **CD Load Error:** check the CUE sheet, exact track filenames/case, pregap entries, and that the System Card image is present. Launch the `.cue`, not a `.bin`.
- **Chinese filenames:** files can load through UTF-8 paths, but Temper's internal ASCII menu may display Chinese names incorrectly.

## Credits and licence status

Temper was originally created by Exophase; this fork is based on gameblabla's GCW0 Temper. No root licence file was present upstream at the base commit, so this fork does not invent one. Existing third-party notices in the tree are retained.
