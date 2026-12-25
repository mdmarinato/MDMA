"""Print a physical test sheet tied to the verified active firmware."""
import csv
import hashlib
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[2]
manifest = next(root / f"firmware/{kind}.sha256"
                for kind in ("development", "preview", "candidate", "release")
                if (root / f"firmware/{kind}.sha256").is_file())
digest, name = manifest.read_text().split()
if hashlib.sha256((root / "build" / name).read_bytes()).hexdigest() != digest:
    sys.exit("Firmware mismatch. Rebuild before testing.")

sheet = csv.writer(sys.stdout)
sheet.writerow(["sha256", "case", "setup", "gesture", "expected", "device", "clock",
                "source and cable", "observed", "recording", "result"])


def case(code, setup, gesture, expected):
    sheet.writerow([digest, code, setup, gesture, expected, "", "", "", "", "", "UNTESTED"])


# Release-relevant physical regressions; no test executes or writes the device.
for view in ("LIST", "MAP", "MIXER"):
    for layer in ("Drums", "Bass", "Amb", "Pluck", "Lead", "Sparks"):
        case(f"OP11-{view}-{layer.upper()}",
             f"{view}, six synth layers ON, nonzero volumes, MASTER low, no external clock",
             f"OP11 OFF; press {layer} key; tap OP11 twice",
             "Only the selected synth starts; Vocal/Sample stay muted. Next OP11 mutes; following OP11 recalls the selected synth mix and restores the session gate.")
case("CITY-CAP", "Disposable cities or verified backup, MASTER low, six synth layers ON",
     "Generate until eight cities; attempt a ninth; enable mix, OP11 OFF then Lead",
     "New city selected; generation stops playback; cap enforced. Only Lead restarts on its key.")
case("CITY-SAVE", "Eight disposable cities, distinct settings and verified backup",
     "Stop; SAVE > MAIN SAVE > ALL CITIES; OCT+ twice; wait SAVED AND VERIFIED; reboot",
     "All eight cities and saved settings remain. Do not power off during flash writing.")

for stage in ("WAITING", "RECORDING start", "RECORDING middle"):
    for action in ("OCT-", "stop sender until drained"):
        case("T09", "Disposable LOOP A, inserts active, replacing with B at " + stage, action,
             "A returns intact, no partial B or revision change. Check groove and SOLO.")
case("T09", "Replacement reports LOOP READY", "Stop sender", "B plays alone through two seams.")
for source in ("Wi-Fi", "Bluetooth"):
    for pause in ("short refill", "complete drain"):
        case("RF", source + " at safe level, groove on, " + pause,
             "Resume with digital silence then an attack",
             "Record stereo onset, latency and dropouts. No stale tone after drain.")
for skin in ("Classic", "Prisma", "Fractal"):
    for view in ("LIST", "MAP", "MIXER"):
        for button in ("SEL", "REC"):
            case("T10", f"{skin} {view}, empty SAMPLE, Reader on", "W then " + button,
                 "Verify speech and Help match destination. Record focus and return.")
for source in ("BLUETOOTH", "USB"):
    for kind in ("CHOP", "LOOP"):
        case("INPUT", f"K1 {source}, {kind}, synth running, K2 OFF",
             "Record a known tone, disconnect after completion and replay",
             "Only the selected mono sum plays. No synth or monitor level change printed.")
        case("RECOVERY", f"K1 {source}, disposable {kind} already recorded",
             "Replace with a different tone, disconnect halfway and reconnect",
             "Old take survives, no partial replacement or automatic rearm.")
case("USB", "Independent power, monitor at zero, K1 USB", "Start host playback then record",
     "Capture works without monitoring. Check for USB feedback at safe volume.")
case("DECK", "Low volume, distinct local and Bluetooth tones", "Sweep K2 from OFF to A, center, B and back",
     "A local only, B Bluetooth only, center balanced, OFF restores normal mix. Check for clicks.")
case("USB", "Disposable old take, USB playback", "Drop one packet during replacement",
     "Old take survives. Resume only after explicit rearm.")
case("BT", "Disposable old take, Bluetooth playback", "Interrupt source, reconnect, cancel and rearm",
     "Only the newly armed complete take replaces the old one.")
case("SOUND", "Empty SAMPLE, Reader on", "Open SOUND, change controls and check Help before recording",
     "Each parameter responds and matches the announced bank.")
for view in ("LIST", "MAP", "MIXER"):
    case("T10", view + ", Reader on, empty SAMPLE", "Check waiting and recording, return via EDIT",
         "State matches capture. EDIT returns without restarting the take.")
    case("DECK", view + ", no Bluetooth source, low level", "Select BT 100 then LIST SAMPLE REC K2 OFF",
         "Display and speech identify DECK. Local sound returns.")

for layer in ("VOCAL", "SAMPLE"):
    case("MOD", layer + " playing in LIST, low volume, Reader on",
         "Raise ENV attack, retrigger, sweep LFO depth, switch cities and return",
         "Only this strip changes. Reader matches LCD. Settings return with the city.")
for target in ("FM Sampler", "MDJ"):
    case("LINK", target + " via dedicated host MIDI output, monitoring off",
         "Arm K3 in USB Audio, turn K1 both ways, disarm, then disconnect",
         "Correct direction on target. No feedback or continued movement. Local control returns.")
