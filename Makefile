# SPDX-License-Identifier: GPL-3.0-only
.PHONY: help resume quick bench report check doctor build test verify emulator panel

help:
	@printf '%s\n' \
	  'make resume    Print the current checkpoint, versions and next tests' \
	  'make quick     Run offline smoke tests, optionally TESTS="studio project"' \
	  'make rc-host   Test Labs and Remote DSP without opening devices' \
	  'make visual-host  Verify cockpit and signal fixtures without devices or browser' \
	  'make radio-ab-loopback  Test two decoders against local HTTP fixtures (FFmpeg)' \
	  'make bench     Run the emulator suite on the verified package already in build/' \
	  'make panel     Verify menus and gestures with EMU_DIR=/path/to/web/dist' \
	  'make report    Print a verified Markdown timing table for the current firmware' \
	  'make device-kit  Verify and bundle the active image and hardware checklist' \
	  'make check     Check documentation, work queue and package checksums offline' \
	  'make doctor    Check the Linux build environment without downloading anything' \
	  'make build     Compile the FM-1 firmware into build/' \
	  'make test      Run the host tests without the JieLi compiler or SDK' \
	  'make verify    Compile, compare the release checksum and run host tests' \
	  'make emulator  Build and run the full suite with EMU_DIR=/path/to/web/dist'

check:
	@python3 -B tools/retomar.py
	@python3 -B firmware/tests/test-linked-memory.py
	@python3 -B firmware/tests/test-build-evidence.py
	@python3 .github/check-references.py
	@python3 tools/check-radio-links.py
	@python3 tools/update-1.3.0/test.py
	@sha256sum -c downloads/v*/SHA256SUMS firmware/tests/fixtures/SHA256SUMS

resume:
	@python3 tools/retomar.py $(if $(filter 1,$(REMOTE)),--remote)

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
	@cd build && sha256sum -c SHA256SUMS && \
	  python3 -m zipfile -c mdma-device-kit.zip "$$(awk '{print $$2}' SHA256SUMS)" SHA256SUMS memory.json device-template.csv
	@echo "Device kit · build/mdma-device-kit.zip"

.PHONY: rc-host
rc-host:
	@set -eu; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	  $(CC) -std=c11 -Wall -Wextra -Werror -pedantic -Ilabs/remote-dsp/core/include \
	    labs/remote-dsp/core/src/remote_dsp.c labs/remote-dsp/tests/test_core.c -o "$$tmp/remote"; \
	  "$$tmp/remote"; \
	  $(CC) -std=c11 -Wall -Wextra -Werror -pedantic -shared -fPIC -Ilabs/remote-dsp/core/include \
	    labs/remote-dsp/core/src/remote_dsp.c labs/remote-dsp/adapter/adapter_core.c -o "$$tmp/bridge.so"; \
	  python3 labs/remote-dsp/adapter/bridge.py --library "$$tmp/bridge.so" offline; \
	  python3 tools/e4_retro_host.py --self-test; \
	  python3 tools/e5_midi_host.py --out "$$tmp/deck"; \
	  python3 -B tools/test_e5_deck_midi.py; \
	  python3 -B tools/test_usb_midi_bridge.py; \
	  python3 tools/e6_studio_host.py --self-test; \
	  python3 tools/e7_set_host.py self-test; \
	  python3 tools/t08.py --self-test; \
	  python3 -B labs/radio-ab/test_radio_ab.py; \
	  python3 -B tools/e4_local_resample_host.py --self-test; \
	  python3 -B tools/e5_link_session_host.py --self-test; \
	  python3 -B tools/e5_link_stdio_host.py --self-test; \
	  python3 -B tools/e5_deck_bridge_test.py --self-test; \
	  python3 -B tools/e6_studio_session_host.py --self-test; \
	  python3 -B tools/e6_studio_cli.py --self-test; \
	  python3 -B tools/e7_follow_host.py --self-test

.PHONY: radio-ab-loopback
radio-ab-loopback:
	@python3 -B labs/radio-ab/test_radio_ab.py --ffmpeg-loopback

.PHONY: visual-host
visual-host:
	@set -eu; for suite in visual-signals visual-mask visual-vs visual-vs-ui performance-cockpit cockpit-projection cockpit-lifecycle; do \
	  node firmware/tests/test-$$suite.cjs; \
	done
