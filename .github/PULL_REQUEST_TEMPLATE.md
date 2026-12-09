## Summary
<!-- Describe what this PR changes and why. -->

Closes #

## Faithfulness & Defaults
- [ ] Does not change retail Halo 3: ODST default behavior (or any QoL change is an opt-in setting defaulting to original behavior).
- [ ] No copyrighted/retail files (`.iso`, `.xex`, `.map`, `.pe`, `.pack`, XDK headers, MCC assets) are included.
- [ ] Any PC-only edits in `src/` are guarded with `#if !defined(_XBOX) || defined(__clang__)`.
- [ ] Any host C/C++ functions called from `src/` are marked `PORT_MS_ABI`.

## Testing
<!-- Describe how you built and tested this change in-game. -->
- [ ] Built cleanly (specify Windows / Linux)
- [ ] Tested in-game (specify KBM / Controller, Single-player / Split-screen / Online)

## Screenshots / Clips
<!-- For UI or rendering changes, include screenshots (e.g., 1080p/4K, 21:9, HD Text on/off). -->
