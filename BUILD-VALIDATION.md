# v0.8.1 tester hotfix verification — 2026-11-28

The reported console log ends immediately after account switching completed;
it contains no fatal diagnostic, so the crash cause is not proven. Just before
the account-switch record, the MCP AUTO diagnostic reported 313 results after
using `MCP_TitleCount` to size its buffer. The v0.8.1 hotfix restores the
previous fixed, bounded 8192-entry buffer to avoid relying on that count for
the broader AUTO query.

The local Windows devkitPro cross-build and focused disc-listing tests passed.
This fix still needs console testing. Linux CI must pass on the exact release
commit before the tester prerelease is tagged.

## v0.8.0 tester release verification — 2026-11-28

The local Windows devkitPro cross-build succeeded with `launcher/Build.ps1`.
It emitted pre-existing `libgui` overloaded-virtual warnings but no build
errors. The release-packager suite passed 20 tests; three platform-limited
cases were skipped on Windows. Version wiring passed all three tests.

The full Windows host suite did not complete: Application Control blocked a
generated test executable after earlier tests had passed. Do not treat this as
a full host-suite pass. This v0.8.0 binary has not been tested on Wii U
hardware; the open disc, cache-invalidation and updater hardware checks remain
documented in `CHANGELOG.md`.

The release workflow now requires Linux host regression, source, history,
version and package validation before the Wii U build can publish. A
successful remote run is required before any tester prerelease is created.

## Historical source build verification — 2026-10-29

A fresh copy containing the modified dependencies, generated original icons, procedural background music and pinned OFL-licensed Noto Sans Regular font compiled with the installed devkitPro/wut toolchain. Nintendo UI effects and the previous fallback font were absent. No original upstream image files were included; only generated nx images were copied.

This confirms a clean source build succeeds, not byte-for-byte reproducibility across toolchains or build directories. No hardware validation of the fallback font or applet-return metadata optimization is claimed. The console font remains preferred. This 2026-10-29 validation record did not include or check in the generated RPX. At that time, GitHub Actions attached the RPX and checksum; the v0.8.0 workflow now packages the reviewed source, notices and install files as well.

Build with launcher/Build.ps1 on Windows with devkitPro installed, or build libgui, librpxloader and libwuhbutils followed by launcher with the Wii U toolchain. Optional effects can be supplied according to SOUNDS.md. Release packages are built and checked as described in the Release packaging section of HOST-VALIDATION.md.
