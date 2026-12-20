# Security and privacy

Verify the [FM-1 package and City Designer](../docs/install.md#verify-the-download) before use. If a checksum differs, stop and download a fresh copy from the official release.

Back up the main set before changing firmware. Keep the original JSON, MIDI captures and device identifiers private. Grant SysEx access only to a trusted tool. Review the target city and save format before restoring. [Backup and rollback](../docs/backup.md)

Test wireless modes only on a trusted network. The [Wi-Fi audio receiver](../docs/advanced.md) accepts unauthenticated local UDP while listening. Keep network names, credentials, pairing records and raw flash dumps out of public reports. A failed forget operation may leave a network stored after restart.

## Report a security concern

Use **Security → Report a vulnerability** when available. If it is unavailable, [request a private contact](https://github.com/mdmarinato/MDMA/issues/new) using only a short request for a secure channel. Keep technical details, files and logs out of the public issue.

Share the MDMA version, platform, impact and minimum steps privately. Remove credentials, personal paths and identifiers. For ordinary bugs, see [Contributing](CONTRIBUTING.md).
