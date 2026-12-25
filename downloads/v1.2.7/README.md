# MDMA 1.2.7 · Stage layer reactivation and city selection

- Fix OP11 OFF followed by an individual stage layer key in LIST, MAP and MIXER. The selected nonzero-volume synth restarts alone. Vocal and Sample stay muted until explicit OP11 recall.
- Fix selection of a generated city during a pending background autosave. The eight-city cap, explicit SAVE lock and storage format are unchanged.

[Install and back up](https://github.com/mdmarinato/MDMA/blob/v1.2.7/docs/install.md) · [Software qualification and limits](https://github.com/mdmarinato/MDMA/blob/v1.2.7/docs/qualification.md) · [FM-1 checklist](https://github.com/mdmarinato/MDMA/blob/v1.2.7/docs/hardware.md) · [1.2.6 rollback package](https://github.com/mdmarinato/MDMA/releases/tag/v1.2.6)

Two independent numbered builds matched byte-for-byte. The package is 612,252 bytes. The timed-LCD emulator bench passed 24/24, zero late blocks in 63,423; full panel review and the independent OP11 reactivation test passed (including eight cities).

```text
96d9b2450fca61cb03d1029b070aad6d214cce01b04ac84362307dea00d70411  mdma-1.2.7.fwsc
```

No physical validation of this exact image is claimed. Back up CITY data and record any Sample or Vocal material you need to preserve. Start with MASTER low. Save All Cities explicitly and wait for verification before restarting.
