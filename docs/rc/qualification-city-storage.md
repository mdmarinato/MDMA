# CITY, encoder and storage regression qualification

Run the offline suite against a disposable checkout prepared by the pinned Dinghy build:

```sh
./firmware/prepare-dinghy.sh /tmp/mdma-dinghy-stage4
python3 -B firmware/tests/stage4-regressions.py --dinghy /tmp/mdma-dinghy-stage4
make quick TESTS="storage project cities panel advanced input input-bt input-usb"
```

The test checks the HAL source bytes against the pinned revision and rejects a changed target header or a later patch that alters those headers. A Linux host with the documented C compiler, Python and Node is sufficient. No device is opened.

- 336 matrix-frame cases cover direction, encoder, pause and quadrature phase. In 56/56 long halfway pauses (at least 900 frames), the existing re-anchor policy delays one count. This is characterization, not evidence of a physical defect; no detector or sensitivity changes.
- Queued CITY changes preserve held local and MIDI ownership, independent note releases, downbeat and destination swing, Sample take availability and separate Vocal/session controls, without flash erase. Sample/Vocal mocks test state contracts rather than DAC output.
- Native read-only preflight accepts supported MGR6/MGR7 records, rejects truncated/invalid signature or corrupted city metadata and does not mutate project state or mock flash. Existing flash-sector/CRC checks are exercised as separate tests.
- Physical FM-1 pending: compare each encoder at slow detents, long interruptions, reversal and rapid rotation with recorded input and display/parameter response. Back up unique user data before any storage test; test restore only with a disposable fixture and confirm CITY, modulation, layer, tempo and takes, respecting the documented lifetime of volatile captures. Never turn a host fixture into a claimed physical result.

The existing renderer, input HAL, save format and flash layout are unchanged.
