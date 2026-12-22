# Security and privacy

## Protect your project

Verify the [FM-1 package and City Designer](../docs/install.md#verify-the-download) before use. If a checksum differs, stop and download a fresh copy from the official release.

Back up the main set before changing firmware. Keep the original JSON, MIDI captures and device identifiers private. Grant SysEx access only to a trusted tool. Review the target city and save format before restoring. [Backup and rollback](../docs/backup.md)

Test wireless modes only on a trusted network. The [Wi-Fi audio receiver](../docs/advanced.md) accepts unauthenticated local UDP while listening. Keep network names, credentials, pairing records and raw flash dumps out of public reports. A failed forget operation may leave a network stored after restart.

The local Hub uses HTTP on a trusted LAN. Keep it off the public internet and end the session with ENV. Do not share login codes or network names. Favorites may remain in browser storage. A City Designer backup excludes wireless credentials and temporary session layers.

[Live Visual](../docs/live.md) needs MIDI SysEx and optionally audio input. Review recordings, timestamps, MIDI logs, markers and spoken labels before sharing them. Use only the intended FM-1 port and revoke access when done.

## Automated source analysis

[CodeQL C/C++ source analysis](workflows/codeql.yml) scans the repository using GitHub Actions on the default branch, pull requests, a weekly schedule and manual dispatch. It uses GitHub's no-build mode: the specialized JieLi compiler and SDK are not invoked. Inferred includes and macros can limit coverage, especially for generated tables and target-specific code. A successful scan is not a firmware build, a complete vulnerability audit or proof of correct device behavior. Keep the ordinary build, host, emulator and physical-device checks separate.

Review CodeQL results in the repository's Security tab. Treat each finding as a candidate for investigation; reproduce its relevance to the actual target before changing firmware or publishing details.

## Report a security concern

**[Report a vulnerability privately](https://github.com/mdmarinato/MDMA/security/advisories/new)** through GitHub. Include the firmware version, affected operation and whether you used an FM-1 or an emulator. Describe the impact and the shortest safe reproduction. Remove secrets, personal paths and identifying data.

If you cannot access the form, [request a private channel](https://github.com/mdmarinato/MDMA/issues/new?title=Private%20contact%20request) with the title alone. Public issues must contain no vulnerability details, logs or attachments.

[Latest release](https://github.com/mdmarinato/MDMA/releases/latest) · [Report an ordinary bug](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) · [Contributing](CONTRIBUTING.md)
