# RDR 2 Volume Boost

ASI plugin that raises Red Dead Redemption 2 audio to 200%, with a soft limiter. **Untested.**

## Build
GitHub Actions builds it on every push. Open **Actions**, pick the latest run and download the **VolumeBoost** artifact.

## Install
Unzip and copy `VolumeBoost.asi` next to `RDR2.exe`. Requires an ASI loader (the one used by Script Hook RDR2 works).

**Story Mode only.** Remove it before playing Red Dead Online.

## Change the boost
Edit `GAIN` in `rdr2_volume_boost.cpp` (2.0 = 200%) and commit.
