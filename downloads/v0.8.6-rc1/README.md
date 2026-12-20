# MDMA 0.8.6-rc1 · FM-1 test build

[Download the test firmware](https://raw.githubusercontent.com/mdmarinato/MDMA/da372f4451f1e553d934e78250d12660f542e406/downloads/v0.8.6-rc1/mdma-0.8.6-rc1.fwsc) · [SHA-256](SHA256SUMS) · [Matching City Designer](https://raw.githubusercontent.com/mdmarinato/MDMA/da372f4451f1e553d934e78250d12660f542e406/docs/backup.html) · [Source at the package commit](https://github.com/mdmarinato/MDMA/tree/da372f4451f1e553d934e78250d12660f542e406) · [License notices](../../firmware/notices/README.md)

**For testing on a backed-up M-VAVE FM-1.** The stable download remains [0.8.5](../v0.8.5/README.md). This candidate has no physical sign-off. Save the HTML editor locally. [Back up the main set](../../docs/backup.md) before updating and keep the original JSON. This backup does not cover every flash sector, router presets or network credentials.

1. Compare SHA-256 with `fbca4866dcd9b34dfd4728d3b436a724521d2b1dd1616b86cc69ebb91e2c6234`. Use the [normal FM-1 installation procedure](../../docs/install.md) with the RC file. Keep the 0.8.5 package available. Start with MASTER low.
2. Check Tuning, Mutes and Scope with OCT- and OCT+. Try GLO → RECORD MONITOR off while keeping a take, then play it back. Hold GLO for help.
3. Stop all layers and release the keys. Save ALL CITIES and wait for verification. GLO → ADVANCED → SEL opens the destination list. SELECT moves the cursor, SEL reviews, OCT- cancels and OCT+ restarts.
4. Test the [router and Wi-Fi](../../docs/advanced.md) independently. In either mode hold HOME + GLO for a second and release both to return. Expect USB to reconnect. Verify the same saved song after a cold start.
5. Use the [release checklist](../../docs/release-review.md). If the unit resets unexpectedly or a saved project is missing, stop writing and follow [recovery](../../docs/install.md#recovery). Keep credentials and flash contents private.

The additional modes reuse SRAM after a restart. The normal instrument starts by default. Router FX apply to incoming audio. Wi-Fi receives local PCM from a sender. Wireless and USB interoperability need a real FM-1.
