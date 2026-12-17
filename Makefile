# SPDX-License-Identifier: GPL-3.0-only
.PHONY: help check doctor build test verify emulator

help:
	@printf '%s\n' \
	  'make check     Check documentation, emulator link and package checksums offline' \
	  'make doctor    Check the Linux build environment without downloading anything' \
	  'make build     Compile the FM-1 firmware into build/' \
	  'make test      Run the host tests without the JieLi compiler or SDK' \
	  'make verify    Compile, compare the release checksum and run host tests' \
	  'make emulator  Build and run the full suite with EMU_DIR=/path/to/web/dist'

check:
	@python3 .github/check-references.py
	@sha256sum -c downloads/v*/SHA256SUMS
	@cd downloads/v0.8.0 && sha256sum -c ../../firmware/release.sha256
	@if test -f firmware/candidate.sha256; then \
	    version=$$(sed -n 's/^.*  mdma-\(.*\)\.fwsc$$/\1/p' firmware/candidate.sha256); \
	    if test -d "downloads/v$$version"; then \
	        cd "downloads/v$$version" && sha256sum -c ../../firmware/candidate.sha256; \
	    fi; \
	fi

verify: check

doctor build test verify emulator:
	@python3 firmware/build.py $@
