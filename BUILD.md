# Building Temper for RG350 / RG350M

## Prerequisites

- Linux build machine.
- gcw0/OpenDingux toolchain (the directory containing
  `bin/mipsel-linux-gcc`), e.g. `/opt/gcw0-toolchain`.
- bzip2 headers and static library for MIPS (`bzlib.h`, `libbz2.a`)
  if your toolchain does not provide them: build bzip2 1.0.8 with the
  same cross compiler and point `BZ2_PREFIX` at the install prefix.
- `mksquashfs` for packaging the `.opk`.

## Compile

```sh
export TOOLCHAIN=/opt/gcw0-toolchain
export BZ2_PREFIX=/path/to/mips-bzip2-prefix   # if needed
export SOURCE_DATE_EPOCH=1798502400

cd SDL
make -f Makefile.gcw clean
make -f Makefile.gcw TOOLCHAIN="$TOOLCHAIN" BZ2_PREFIX="$BZ2_PREFIX"
```

This produces the MIPS ELF32 `temper` binary (IPU scaling build,
`-DIPU_SCALING`). Expected link dependencies: libc, SDL-1.2, asound,
z (bzip2 is linked statically).

## Package the OPK

An `.opk` is a SquashFS image containing the binary, a desktop file
and an icon at its root:

```sh
mkdir -p staging
cp SDL/temper staging/
cat > staging/default.gcw0.desktop <<'EOF'
[Desktop Entry]
Name=Temper IPU
Comment=PC-Engine emulator
Exec=temper %f
Icon=icon
Terminal=false
Type=Application
Categories=emulators;
X-OD-NeedsDownscaling=true
X-OD-Filter=.pce,.sgx,.cue,.zip,.bz2
EOF
# supply your own icon.png in staging/
chmod 0775 staging/temper staging/default.gcw0.desktop
chmod 0664 staging/icon.png
mksquashfs staging temper_rg350_1.25_zip_ipu.opk \
  -all-root -noappend -comp xz
```

Reference release build: `temper_rg350_1.25_zip_ipu.opk`,
184,320 bytes, MD5 `a729ce97a799ae2b6559b180ef1e2b4c`,
hardware-tested on RG350M. Bit-identical reproduction depends on
using the same toolchain and `SOURCE_DATE_EPOCH`.

## Notes

- `IPU mode` (Change Options): 0 = stretch, 1 = aspect fit
  (default), 2 = integer pixel-to-pixel. A changed mode takes
  effect after restarting Temper; while a mode is set, the firmware
  Power+A scaling shortcut is overridden.
- Config version 5 stores `ipu_mode`. Older (v4) configs load with
  aspect fit. Downgrading to an older build after saving a v5
  config makes that build reject the config and use its defaults.
- The legacy `scale_factor` config field is retained but disabled.
- No ROM, BIOS/System Card, save, personal config or log files
  belong in the repository; binaries go in Releases.
