# RDR 2 Volume Boost

**Is Red Dead Redemption 2 too quiet?** This small mod makes the game twice as strong in audio signal (250%), without touching the volume of your other apps.

- Boosts only RDR 2
- Softens loud peaks to reduce harsh distortion
- Lightweight, with no menus or settings

## Install
1. Download `VolumeBoost.asi` from the [latest release](../../releases/latest).
2. Copy it into your RDR 2 folder, next to `RDR2.exe`.
3. Start Story Mode.

You need an ASI loader. If Script Hook RDR2 or Rampage Trainer already works for you, you have one.

## Uninstall
Delete `VolumeBoost.asi`.

## Important
- **Story Mode only.** Remove the mod before playing Red Dead Online, or you risk a ban.
- **Protect your ears.** Turn your volume down the first time you use it.
- This is an unofficial fan mod, not affiliated with Rockstar Games. Use it at your own risk.

## Something wrong?
Open an [issue](../../issues) and say what happened and which audio device you use.

## For tinkerers
To change the strength, edit `GAIN` in `rdr2_volume_boost.cpp` (`2.5f` = 250%). GitHub Actions builds the new file for you.
