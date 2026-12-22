# Agent workflow — MDMA

Read this file and the README before changing the repository. Identify whether the task concerns firmware, host tools, documentation, or release engineering.

## Non-negotiable rules
- Preserve the FM-1 target, existing hardware compatibility, audio behavior, and accessibility features (FM Reader and Big Screen).
- Do not claim hardware validation from emulator, host, or CI tests. State the exact device and test evidence.
- Never commit credentials, private keys, Wi-Fi passwords, tokens, user data, or local build artifacts.
- Do not change licensing, copyright holders, firmware update paths, partition layouts, boot behavior, or radio/Bluetooth behavior without inspecting the relevant source and documenting risks.
- Public documentation and commit/PR text must be in English.

## Git and review
- Start by checking the current branch, working tree, latest main, open PRs, and recent commits. Do not overwrite or discard user work.
- Use focused branches and commits with conventional, descriptive messages. Avoid unrelated formatting or generated-file churn.
- Before a PR, inspect the complete diff and run the repository's documented checks plus relevant firmware/build checks.
- Never bypass failing or required checks, force-push shared branches, or merge an unreviewed change.
- Keep release tags, published releases, assets, and version numbers unchanged unless the task explicitly requests a release.

## Documentation and releases
- Keep README concise and task-oriented; link to maintained docs instead of duplicating tutorials.
- Update changelog and version metadata consistently when a release is explicitly prepared.
- Follow existing release workflow and verify artifacts/checksums. Do not publish or delete releases without explicit authorization.
- Report exact commands, results, commit SHA, and unverified hardware limitations.
