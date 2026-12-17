# SPDX-License-Identifier: GPL-3.0-only
.PHONY: help resume quick bench check doctor build test verify emulator

help:
	@printf '%s\n' \
	  'make resume    Print the current checkpoint, versions and next tests' \
	  'make quick     Run offline smoke tests, optionally TESTS="studio project"' \
	  'make bench     Run the emulator suite on the verified package already in build/' \
	  'make check     Check documentation, emulator link and package checksums offline' \
	  'make doctor    Check the Linux build environment without downloading anything' \
	  'make build     Compile the FM-1 firmware into build/' \
	  'make test      Run the host tests without the JieLi compiler or SDK' \
	  'make verify    Compile, compare the release checksum and run host tests' \
	  'make emulator  Build and run the full suite with EMU_DIR=/path/to/web/dist'

check:
	@python3 .github/check-references.py
	@sha256sum -c downloads/v*/SHA256SUMS
	@if test -f firmware/candidate.sha256; then \
	    version=$$(sed -n 's/^.*  mdma-\(.*\)\.fwsc$$/\1/p' firmware/candidate.sha256); \
	    if test -d "downloads/v$$version"; then \
	        cd "downloads/v$$version" && sha256sum -c ../../firmware/candidate.sha256; \
	    fi; \
	fi

resume:
	@git log -1 --format='%h %s' 2>/dev/null || true
	@cat firmware/release.sha256
	@if test -f firmware/candidate.sha256; then cat firmware/candidate.sha256; fi
	@sed -n '/^## Resume$$/,/^## /p' docs/progress.md | sed '1d;/^## /d;/^$$/d'

quick bench:
	@python3 firmware/tests/run.py $@

verify emulator: check

doctor build test verify emulator:
	@python3 firmware/build.py $@
