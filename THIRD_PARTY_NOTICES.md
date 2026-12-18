# Third-party notices and provenance

## Temper

- Original Temper author: Exophase.
- Immediate upstream: gameblabla/temper, <https://github.com/gameblabla/temper>
- Base commit: `a6c9ef2c5d1a086c22eb51980e07f3c38d0b42ae`
- No root `LICENSE`/`COPYING` file was present in that upstream tree. This fork does not invent or assign a licence to upstream code.

## Bundled components

Existing notices in the source tree are retained, including `tremor/COPYING`. Other platform-specific directories and assets inherited from upstream retain whatever rights and notices they already had; inclusion in this staging repository is not a claim that they are newly licensed by this fork.

## Packaging icon

The tested `.opk` icon is upstream `SDL/icon.png`. No separate icon artwork or icon licence is claimed by this fork.

## Audit warning inherited from upstream history

The upstream history already contains `linux/syscards/syscard3.bin`, `linux/bram/bram.sav`, and save-state files under `linux/save_states/`. They were not added by this fork and are not used by the RG350 release package, but they remain in the inherited Git history. Review this before making the repository public; removing them only from the latest tree would not remove them from history.
