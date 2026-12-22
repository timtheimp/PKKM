# PKKM v0.1.13

Windows x64 release. Application version **0.1.13**; persisted kingdom schema **11**.

## Changes

- Expanded captured magic-item references and guarded informational previews, preserving source attribution and explicit unresolved outcomes.
- Strengthened document replacement, checklist, settlement identity and pending-stock workflow guards.
- Corrected CLI selected-source asset loading and Unicode executable-directory handling.
- Improved native Wondrous navigation, minimum width, long-result readability and rejection feedback without discarding manual inputs.
- Corrected Minor/Medium/Major popup positioning near display work-area boundaries.
- Preserved byte-exact provenance and deterministic generated references across Windows Git checkouts; reference CLI JSON is portable across Windows code pages.

## Installation

Download and extract either `PKKM-0.1.13-Windows.zip` (CPack) or `PKKM-current-schema11.zip` (deterministic portable package) into its own directory. Keep both executables and all five bundled runtime assets together, then launch `pkkm_desktop.exe`. The archives contain the same seven payload files.

Separately downloadable executables require those adjacent runtime assets; they are not self-contained installers. Back up existing kingdom saves before editing them with a new version. `SHA256SUMS.txt` supplies checksums for both archives and the separately downloadable executables.

## Verification and scope

The candidate passed direct local GPT-6.1-Sol risk-focused review, local all-target Release build and 51/51 registered CTest entries. Python discovery ran 309 tests with no failures/errors and two platform-specific skips. Hosted Windows-2022 / Visual Studio 17 CI also passed 51/51, frozen-armor divergence, importer/CLI and package validation checks.

Foreground native acceptance covered Wondrous navigation/readability, captured versus unresolved feedback, invalid-price rejection with inputs preserved, corrected manual Stage, in-place Apply, File/Save, exact JSON read-back and fresh-process reload. Category-popup captures verified all three rows at normal and display-bottom placements.

Review was same-context and bounded; these results are not exhaustive acceptance of every workflow, independent-context certification, or authoritative source-book parity. Release revision, package hashes and publication verification are recorded with the GitHub release.

## Known limitations

- Greater-minor weapon category selection remains caller-chosen/manual; authoritative melee/ranged/ammunition routing is not inferred.
- Slotless Greater-minor roll 79 remains `pending_source_gap` because captured rows overlap. No result is silently selected. The separate Least Minor nested instruction is not automated.
- Full Ultimate Equipment book parity and complete automatic magic-item resolution are not claimed.
- Some historical behavioral-equivalence questions remain unresolved where original assertions or exact native-path coverage are unavailable. Current passing tests do not establish retrospective equivalence.
- Broader foreground and cross-window acceptance remains limited to the recorded scenarios. Experimental transaction controllers remain unwired.
- Route topology/cost inference, city legality/stat effects, nonnumeric event consequences, commissioned-item identity/pricing and custom-improvement effects retain their documented manual boundaries.

These limitations are explicit release boundaries, not claims of completed automation. Previous releases and their assets are retained unchanged.
