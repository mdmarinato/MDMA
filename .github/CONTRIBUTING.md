# Contributing to MDMA

[Developer setup](../docs/build.md#short-edit-cycle) · [CI checks](workflows/ci.yml) · [Security reports](SECURITY.md) · [License](../LICENSE)

For documentation changes, stage new files and run `make check` and `git diff --cached --check` from the repository root.

## Start a development branch

Use a clean checkout. Keep any work in progress on its own branch. Replace `feature/my-change` with a short name for the change.

```sh
git status --short
git fetch origin main
git switch --no-track -c feature/my-change origin/main
```

Follow the developer setup linked above. Use the repository's `.editorconfig` and keep formatting changes limited to the files you edit. Before opening a pull request, run the relevant tests and check the staged changes with `git diff --cached --check`.

## Report a problem or suggest a feature

Use [Discussions](https://github.com/mdmarinato/MDMA/discussions) for questions about installation, controls and live performance. For unexpected behavior, [open a firmware bug report](https://github.com/mdmarinato/MDMA/issues/new?template=bug_report.md) with your firmware version, starting view and the shortest steps to reproduce the issue.

For a [feature request](https://github.com/mdmarinato/MDMA/issues/new?template=feature_request.md), describe what you want to hear, see or control on the FM-1.

## Submit a change

1. Branch from `main` and keep the pull request focused on one change.
2. Run `make check` for links and package checksums. Use the [controls guide](../docs/controls.md) to check current behavior and update it if a control or workflow changes.
3. For firmware changes, run `make test` and follow the [build guide](../docs/build.md) for package and emulator checks. For changes to the panel, repeat the same gestures on Prisma and Classic. In the pull request, list the commands or controls you used and identify the test environment for each result.
4. When contributing work from another project, identify the source, license and any required notices.

See the [MDMA license](../LICENSE) and the [project credits](../README.md#attribution-and-use).
