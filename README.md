# Temper for RG350 / RG350M

Unofficial Temper PC Engine emulator fork for RG350/RG350M (Adam
firmware), with ZIP loading, multi-bin CUE fixes, IPU scaling mode
selection and hardware-tested improvements.

## Human–AI development declaration

This fork was developed with AI assistance, human-led. AI assisted
with analysis, code, builds and documentation; the maintainer defined
the problems, made the design decisions, questioned the logic and
edge cases, and validated or rejected builds on real RG350/RG350M
hardware. No generated code was published untested.

## Credits

- Temper was originally written by Exophase.
- GCW0/RG350 fork by gameblabla:
  https://github.com/gameblabla/temper
- This fork is maintained by wallacefung-RGB.

Upstream has no root LICENSE file; no licence is claimed here beyond
the upstream project's own terms. This is an unofficial fork and is
not affiliated with the upstream authors.

## Changes in this fork

- ZIP HuCard loading (`.pce`/`.sgx` entry inside `.zip`), shown in
  the built-in file browser.
- Multi-bin CUE pregap handling fix; only the current track file is
  kept open (lazy-open) for many-track images.
- Exit-hang fix (audio teardown) with a bounded watchdog.
- 352-wide VCE mode outputs the full 352 framebuffer for the JZ4770
  IPU instead of cropping to 320.
- Load-state with no saved state shows "No saved state" instead of
  freezing.
- Configure-pad X/Y labels match RG350 physical buttons.
- `IPU mode` menu option replaces the ineffective `Scale screen`
  row: 0 = stretch, 1 = aspect fit (default), 2 = integer
  pixel-to-pixel. The mode is applied through
  `SDL_VIDEO_KMSDRM_SCALING_MODE`; changing it takes effect after
  restarting Temper, and while a mode is set the firmware Power+A
  scaling shortcut is overridden. Config version 5; older configs
  load with aspect fit as the default. The legacy `scale_factor`
  setting is retained in the config format but disabled.

## Install

Put the `.opk` in `/media/data/apps`. Config, BRAM, save states and
System Card images live under `$HOME/.temper/` (`config/`, `bram/`,
`save_states/`, `syscards/`). For CD games, place your own System
Card image as `syscard3.pce` in `$HOME/.temper/syscards/`. No ROM,
BIOS/System Card, save or config files are included in this
repository; binaries are distributed through Releases, not committed
to the source tree.

## Build

See [BUILD.md](BUILD.md).
