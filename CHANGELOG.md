# Changelog

## 3.1.0 - 2027-01-01

### Added

- Added an optional first-run prompt/drop down in "Options" for hard-linking eligible mod files to reduce activation time and disk usage. Linked files remain writable, and external changes can modify the original mod files. Warning is provided before enabling the capability. Defaults to off if FLMM has settings already established in Windows Registry. ([#9](https://github.com/BC46/FLModManager/issues/9))

### Changed

- Expanded `sectionmodify` support for repeated key names. Matching repeated keys are modified in source order; additional entries are inserted after the last matching entry and before trailing unrelated lines, while missing repeated keys are appended to the section.

### Fixed

- Fixed activation of mods that rename files before replacing them or rename over files copied earlier during the same activation. Crossfire version 1.9 was the test mod to confirm functionality.
- Fixed renamefile activation when the destination file already exists, preserving the existing file for rollback.

## 3.0.0 - 2026-12-29

_First Release. In over 12 years._

### Added

- Add Option ID collision compatibility for legacy mods that use this method to display plain text in the Mod Options window. ([#7](https://github.com/BC46/FLModManager/issues/7))
- Enabled "deletesection" method to align with an old typo from FLMM v1.2 based mods. For modern mods or updates, use "sectiondelete" as described in the HowTo. ([#7](https://github.com/BC46/FLModManager/issues/7))
- Added legacy "append" method that was removed after v1.3. Stick to the described use of the "append" method in the HowTo. ([#7](https://github.com/BC46/FLModManager/issues/7))

### Fixed

- Changed Windows Registry calls from HKLM to HKCU. This allows FLMM to run in user space, no administrative priveleges needed. Legacy support added to port exisiting HKLM to HKCU when run. ([#8](https://github.com/BC46/FLModManager/issues/8))
- Fixed drag and drop from File Explorer into the FLMM mod list via the registry call changes. ([#3](https://github.com/BC46/FLModManager/issues/3))
