# Changelog

## v1.1.0

### Added

- **Public C Interop API (`OStimHotSwap_PublicAPI.h`)** — Added `OHS*` DLL exports and `getAddableActors` for direct native integration by companion SKSE plugins.
- **Target-Scene Migration APIs** — Added `MigrateThreadToScene`, `AddActorToThreadEx`, and `AddActorsToThreadEx` across both C and Papyrus APIs, supporting OStim Thread API v2 (`MigrateThreadToScene`) with backward-compatible v1 fallback.

### Changed

- **SKSE Runtime & Compatibility** — Rebuilt `OStimHotSwap.dll` against MIT-licensed `FatelessAI/CommonLibVR` with Address Library v5 support (covering Skyrim SE `1.5.97`, AE `1.6.x` / `1.7.x`, and VR), and updated embedded version metadata to `1.1.0`.
- **Release Packaging** — Included OStim menu icons (`Interface/OStim/icons/OStimHotSwap/*.dds`) in the release archive.
