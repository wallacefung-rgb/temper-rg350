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

This produces the MIPS ELF32 `temper` binary (IPU scaling / Sharp Stretch build,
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
Name=Temper Sharp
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
mksquashfs staging temper_rg350_1.25_zip_sharp.opk \
  -all-root -noappend -comp xz
```

Reference release build: `temper_rg350_1.25_zip_sharp.opk`,
188,416 bytes, MD5 `6fa380e032b5ae7ab9964ea67be82c09`,
hardware-tested on RG350M. Bit-identical reproduction depends on
using the same toolchain and `SOURCE_DATE_EPOCH`.

## Notes

- `IPU mode` (Change Options): 0 = stretch, 1 = aspect fit
  (default), 2 = integer pixel-to-pixel, 3 = sharp stretch.
  Changing the mode takes effect immediately; while a mode is set,
  the firmware Power+A scaling shortcut is overridden.
- Prescaling only happens on a detected 640x480 panel
  (`SDL_ListModes` contains 640x480, or
  `/sys/class/graphics/fb0/virtual_size` is `640,480`, read once
  before the first `SDL_SetVideoMode` and cached; the model name
  is not used). On 640x480, aspect mode line-doubles every
  512-wide height into a padded 640-wide surface (content centred
  at x=64), and Sharp Stretch integer-prescales 256xY to 512x2Y,
  352xY to 704x2Y and 512xY to 512x2Y before the IPU stretches to
  fill 640x480. A 320x240 panel keeps native surfaces in every
  mode. Hardware-tested on RG350M; a real 320x240 unit is not yet
  verified.
- Config version 6 stores `ipu_mode`. Older configs load with
  aspect fit. Downgrading to an older build after saving a v6
  config makes that build reject the config and use its defaults;
  a saved `ipu_mode=3` clamps back to aspect on builds that only
  know modes 0-2.
- The legacy `scale_factor` config field is retained but disabled.
- No ROM, BIOS/System Card, save, personal config or log files
  belong in the repository; binaries go in Releases.
