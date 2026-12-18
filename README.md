# Temper for RG350 / RG350M (unofficial fork)

An unofficial RG350/RG350M build of Temper, a PC Engine / TurboGrafx-16 and SuperGrafx emulator.

## Credits and upstream

- Temper was originally created by **Exophase**.
- This fork is based on **gameblabla's Temper for GCW0**: <https://github.com/gameblabla/temper>
- Base commit: `a6c9ef2c5d1a086c22eb51980e07f3c38d0b42ae`
- Bundled third-party components retain their own notices; see the source tree (for example `tremor/COPYING`).

This is not an official Temper release. No additional licence is claimed for upstream code. The upstream repository does not currently provide a root licence file, so please refer to the upstream project for licensing clarification.

## Changes in this fork

- Updated the RG350 build to the Temper 1.25 source line.
- Added ZIP HuCard loading, including `.zip` visibility in Temper's own **Load new game** browser.
- Fixed multi-bin CUE pregap handling so games such as Ys III load correctly.
- Fixed an audio deadlock that could leave a black screen when exiting.
- Changed multi-bin CUE handling to keep only the current track file open.
- Fixed 352-pixel-wide IPU scaling so wide SuperGrafx games are not cropped.
- Fixed Load State freezing when the selected slot has no saved state; it now shows **No saved state**.
- Corrected the RG350 Configure pad X/Y labels.
- Removed debug log creation from the finished build.

## Tested hardware

- RG350M running Adam firmware.
- HuCard `.pce`, `.sgx`, `.zip`, and CD `.cue` loading were tested on real hardware.
- Empty Load State slots were tested and no longer freeze the emulator.

Testing on other OpenDingux devices is welcome, but they are not guaranteed.

## Install

1. Download `temper_rg350_1.25_zip.opk` from Releases.
2. Copy it to `/media/data/apps/` on the device.
3. For CD games, provide your own legally obtained System Card image as `syscard3.pce` in `~/.temper/syscards/`.
4. Select the `.cue` file for CD games, not an individual `.bin` track.

No ROMs, CD images, System Card images, saves, or personal configuration files are included.

## Known limitations

- Temper's internal file browser uses an ASCII font, so Chinese filenames may display incorrectly there even when the file itself loads.
- CD image compatibility depends on a correct CUE sheet and matching track filenames/case.
- This fork does not add new core emulation features beyond the fixes listed above.

## Build

See [`BUILD.md`](BUILD.md) for complete clean-clone compile and `.opk` packaging steps: gcw0/OpenDingux toolchain, static bzip2, `Makefile.gcw` variables, desktop/icon packaging, permissions, expected output, hashes, install path, and common pitfalls.

## How this fork was developed

This fork was developed through an iterative human–AI process. Fung identified the problems on real hardware, decided what behaviour was wanted, questioned the proposed logic, supplied logs and test results, and accepted or rejected each build after testing it on an RG350M. AI assistance was used for source-code analysis, implementation, build preparation, and documentation.

In other words, the AI helped write and analyse the code, but the problem definition, design decisions, cross-checking, and real-hardware validation were done by a human. Builds were revised repeatedly from observed device behaviour rather than published directly from generated code.

## Bug reports

Please include:

- Device model and firmware
- Release filename and MD5/SHA-256
- Game format (HuCard, ZIP, or CD/CUE) without uploading copyrighted game files
- Exact reproduction steps
- Expected and actual behaviour

Maintenance is best-effort and this is an unofficial fork.


## Packaging files

The RG350 `.opk` packaging template is in [`packaging/rg350/`](packaging/rg350/). It contains `default.gcw0.desktop`; the icon used by the tested build is the upstream `SDL/icon.png` already present in this repository. No separate icon artwork is claimed by this fork.

## Licence status

No root licence file was present in the upstream tree at the base commit. This staging fork therefore does not add or invent a project licence. Third-party notices that already exist in the tree, such as `tremor/COPYING`, are retained. Clarify licensing with the upstream author before public binary distribution.
