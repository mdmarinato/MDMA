# SPDX-License-Identifier: GPL-3.0-only
.PHONY: help doctor build test verify emulator

help:
	@printf '%s\n' \
	  'make doctor    Check the Linux build environment without downloading anything' \
	  'make build     Compile the FM-1 firmware into build/' \
	  'make test      Run the host tests without the JieLi compiler or SDK' \
	  'make verify    Compile, compare the candidate checksum and run host tests' \
	  'make emulator  Build and run the full suite with EMU_DIR=/path/to/web/dist'

doctor build test verify emulator:
	@python3 firmware/build.py $@
