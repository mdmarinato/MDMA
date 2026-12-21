"""Print a physical test sheet tied to the verified development binary."""
import csv
import hashlib
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[2]
digest, name = (root / "firmware/development.sha256").read_text().split()
if hashlib.sha256((root / "build" / name).read_bytes()).hexdigest() != digest:
    sys.exit("Development image mismatch. Rebuild before testing.")

sheet = csv.writer(sys.stdout)
sheet.writerow(["sha256", "case", "setup", "gesture", "expected", "device", "clock",
                "source and cable", "observed", "recording", "result"])


def case(code, setup, gesture, expected):
    sheet.writerow([digest, code, setup, gesture, expected, "", "", "", "", "", "UNTESTED"])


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
