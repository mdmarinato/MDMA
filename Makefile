# SPDX-License-Identifier: GPL-3.0-only
.PHONY: help resume quick bench report check doctor build test verify emulator panel

help:
	@printf '%s\n' \
	  'make resume    Print the current checkpoint, versions and next tests' \
	  'make quick     Run offline smoke tests, optionally TESTS="studio project"' \
	  'make bench     Run the emulator suite on the verified package already in build/' \
	  'make panel     Verify menus and gestures with EMU_DIR=/path/to/web/dist' \
	  'make report    Print a verified Markdown timing table for the current firmware' \
	  'make device-kit  Verify and bundle the development image and hardware checklist' \
	  'make check     Check documentation, emulator link and package checksums offline' \
	  'make doctor    Check the Linux build environment without downloading anything' \
	  'make build     Compile the FM-1 firmware into build/' \
	  'make test      Run the host tests without the JieLi compiler or SDK' \
	  'make verify    Compile, compare the release checksum and run host tests' \
	  'make emulator  Build and run the full suite with EMU_DIR=/path/to/web/dist'

check:
	@python3 .github/check-references.py
	@sha256sum -c downloads/v*/SHA256SUMS firmware/tests/fixtures/SHA256SUMS

resume:
	@git log -1 --format='%h %s' 2>/dev/null || true
	@cat firmware/release.sha256
	@if test -f firmware/candidate.sha256; then cat firmware/candidate.sha256; fi
	@if test -f firmware/preview.sha256; then cat firmware/preview.sha256; fi
	@if test -f firmware/development.sha256; then cat firmware/development.sha256; fi
	@sed -n '/^## Resume$$/,/^## /p' docs/progress.md | sed '1d;/^## /d;/^$$/d'

quick bench:
	@python3 firmware/tests/run.py $@

report:
	@python3 -B firmware/tests/bench-report.py

verify emulator: check

doctor build test verify emulator:
	@python3 firmware/build.py $@

panel:
	@sh firmware/tests/panel-review.sh

.PHONY: device-kit
device-kit: verify
	@python3 firmware/tests/device-sheet.py > build/device-template.csv
	@cd build && sha256sum -c ../firmware/development.sha256 && \
	  python3 -m zipfile -c mdma-device-kit.zip "$$(awk '{print $$2}' ../firmware/development.sha256)" SHA256SUMS memory.json device-template.csv
	@echo "Development only · build/mdma-device-kit.zip"
