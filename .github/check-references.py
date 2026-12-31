"""Check Markdown links, the Firmware Hub cover and the pinned emulator image."""

from pathlib import Path
import hashlib
import json
import re
import runpy
import subprocess
from urllib.parse import parse_qs, unquote, urlsplit


root = Path(__file__).resolve().parents[1]
errors = []


def headings(path):
    for title in re.findall(r"^#{1,6} +(.+)$", path.read_text(), re.M):
        yield re.sub(r"[^\w -]", "", title.lower()).replace(" ", "-")


def check_link(source, link):
    target = urlsplit(link)
    if target.scheme or target.netloc:
        return
    path = unquote(target.path)
    destination = source
    if path:
        destination = root / path.lstrip("/") if path.startswith("/") else source.parent / path
    destination = destination.resolve()
    if not destination.is_relative_to(root) or not destination.exists():
        errors.append(f"{source.relative_to(root)}: {link}")
    elif target.fragment and destination.suffix == ".md":
        if unquote(target.fragment) not in headings(destination):
            errors.append(f"{source.relative_to(root)}: missing heading in {link}")


def check_pin(revision, path, expected=None):
    # Shallow checkouts and source archives may lack the pinned commit.
    if not checkout:
        return
    commit = subprocess.run(["git", "cat-file", "-e", revision], cwd=root, capture_output=True)
    if commit.returncode == 0:
        package = subprocess.run(["git", "show", f"{revision}:{path}"], cwd=root, capture_output=True)
        if expected is None:
            expected = hashlib.sha256((root / path).read_bytes()).hexdigest()
        if package.returncode or hashlib.sha256(package.stdout).hexdigest() != expected:
            errors.append(f"{path}: pinned download differs from its expected digest")


# A downloaded source archive has no Git metadata.
checkout = (root / ".git").exists()
if checkout:
    tracked = subprocess.check_output(["git", "ls-files", "-z", "*.md"], cwd=root)
    files = [root / name for name in tracked.decode().split("\0") if name]
else:
    files = root.rglob("*.md")

for source in sorted(files):
    prose = re.sub(r"(?ms)^ *```[^\n]*\n.*?^ *```[^\n]*", "", source.read_text())
    for link in re.findall(r"\]\(<?([^\s)>]+)", prose):
        check_link(source, link)

manifest = json.loads((root / "fmhub.json").read_text())
cover = (root / manifest["image"]).resolve()
if not cover.is_relative_to(root) or not cover.is_file():
    errors.append(f"fmhub.json: {manifest['image']}")

# Require a single immutable launch URL. Compare bytes when the commit is
# available locally. Shallow CI clones still check the URL and package name.
manifest = (root / "firmware/release.sha256").read_text().strip()
release = re.fullmatch(r"([a-f0-9]{64})  mdma-(\d+\.\d+\.\d+)\.fwsc", manifest)
if not release:
    raise SystemExit("Invalid firmware/release.sha256")
digest, version = release.groups()
has_updaters = version == "1.3.0"
if has_updaters:
    update = root / "tools/update-1.3.0"
    updater = runpy.run_path(str(update / "mdma-1.3.0.py"))
    original = root / "downloads/v1.2.9/mdma-1.2.9.fwsc"
    output = updater["update"](original.read_bytes())
    if hashlib.sha256(output).hexdigest() != digest:
        errors.append("Generated 1.3.0 image differs from firmware/release.sha256")
    hashes = (root / "downloads/v1.3.0/SHA256SUMS-RELEASE.txt").read_text().splitlines()
    expected = {name: value for value, name in (line.split() for line in hashes)}
    inputs = {"mdma-1.3.0.html": update / "mdma-1.3.0.html",
              "mdma-1.3.0.py": update / "mdma-1.3.0.py",
              "LICENSE.txt": root / "LICENSE", "UPDATE.md": update / "README.md"}
    archive = "MDMA-Performance-1.3.0.zip"
    if len(hashes) != 5 or set(expected) != set(inputs) | {archive}:
        errors.append("Expected the five approved incremental asset digests")
    for name, src in inputs.items():
        if expected.get(name) != hashlib.sha256(src.read_bytes()).hexdigest():
            errors.append(f"Incremental source mismatch for {name}")
    stock = root / "downloads/v1.3.0/SHA256SUMS-STOCK.txt"
    if hashlib.sha256(stock.read_bytes()).hexdigest() != "e724a1fe49f7bc43528cea9fd15abfd366c845b8077f95e2dce9214e249d7932":
        errors.append("Stock manifest differs from the published v1.3.0 release")
    assets = dict(expected)
    for name, path in {
        "SHA256SUMS": "downloads/v1.3.0/SHA256SUMS-RELEASE.txt",
        "Apache-2.0.txt": "firmware/notices/Apache-2.0.txt",
        "MDMA-1.3.0-NOTICES.md": "tools/stock-1.3.0/NOTICES.md",
    }.items():
        assets[name] = hashlib.sha256((root / path).read_bytes()).hexdigest()
    assets["mdma-1.3.0.fwsc"] = digest
    assets["MDMA-1.3.0-source.zip"] = "e04b74edf002c125cf82822681cfb1ad3d80297a222db3b2630ef1f307c57a33"
    if stock.read_text() != "".join(f"{value}  {name}\n" for name, value in sorted(assets.items())):
        errors.append("Stock manifest does not cover the ten approved assets")
    base_url = "https://github.com/mdmarinato/MDMA/releases/download/v1.3.0/"
    for page in ("README.md", "docs/install.md"):
        text = (root / page).read_text()
        for name in ("mdma-1.3.0.html", "mdma-1.3.0.py", archive, "SHA256SUMS",
                     "mdma-1.3.0.fwsc", "SHA256SUMS-STOCK.txt"):
            if f"({base_url}{name})" not in text:
                errors.append(f"{page}: missing {name}")
        if page == "docs/install.md" and digest not in text:
            errors.append("Installer guide missing exact generated SHA-256")
    # The emulator shortcut loads the immutable full base. Validate it too.
    digest, version = updater["BASE"], "1.2.9"
filename = f"mdma-{version}.fwsc"
image = f"downloads/v{version}/{filename}"
if hashlib.sha256((root / image).read_bytes()).hexdigest() != digest:
    errors.append(f"{image}: release digest mismatch")

readme = (root / "README.md").read_text()
download = f"https://github.com/mdmarinato/MDMA/releases/download/v{version}/{filename}"
if f"({download})" not in readme:
    errors.append(f"README.md: missing official {version} download")
build_guide = (root / "docs/build.md").read_text()
urls = re.findall(r"\((https://joakimeriksson.github.io/fm1-emu/\?[^)]+)\)", build_guide)
query = parse_qs(urlsplit(urls[0]).query) if len(urls) == 1 else {}
if query.get("name") != [f"MDMA {version}"]:
    errors.append(f"docs/build.md: expected MDMA {version} in the emulator")
pin = re.fullmatch(r"https://raw\.githubusercontent\.com/mdmarinato/MDMA/([a-f0-9]{40})/"
                   + re.escape(image), query.get("package", [""])[0])
if not pin or query.get("mhz") != ["100"]:
    errors.append("docs/build.md: expected one pinned FM-1 Emu link to the firmware at 100 MHz")
else:
    check_pin(pin[1], image)

# The editor is a separate release asset. A newer development copy may
# have diverged, so compare with the release tag whenever it is available.
install = (root / "docs/install.md").read_text()
editor_name = f"MDMA-City-Designer-{version}.html"
editor_digest = re.search(r"^([a-f0-9]{64})  " + re.escape(editor_name) + r"$", install, re.M)
editor_url = f"https://github.com/mdmarinato/MDMA/releases/download/v{version}/{editor_name}"
if has_updaters:
    baseline = root / "downloads/v1.2.9/SHA256SUMS-ALL.txt"
    editor_digest = re.search(r"^([a-f0-9]{64})  (?:.*/)?" + re.escape(editor_name) + r"$",
                              baseline.read_text(), re.M)
    if not editor_digest:
        errors.append("Missing base editor checksum")
    elif checkout:
        check_pin("refs/tags/v1.2.9", "docs/backup.html", editor_digest[1])
elif f"({editor_url})" not in readme or f"({editor_url})" not in install or not editor_digest:
    errors.append("docs/install.md: missing editor link or SHA-256 in the release guides")
elif checkout:
    editor = subprocess.run(["git", "show", f"refs/tags/v{version}:docs/backup.html"], cwd=root, capture_output=True)
    if editor.returncode == 0 and hashlib.sha256(editor.stdout).hexdigest() != editor_digest[1]:
        errors.append("docs/install.md: City Designer digest differs from the tagged editor")

version = release[2]
candidate = root / "firmware/candidate.sha256"
if candidate.exists():
    match = re.fullmatch(r"([a-f0-9]{64})  mdma-(\d+\.\d+\.\d+(?:-rc[1-9]\d*)?)\.fwsc",
                         candidate.read_text().strip())
    if not match:
        raise SystemExit("Invalid firmware/candidate.sha256")
    sha, rc = match.groups()
    if rc == version:
        errors.append("Candidate must be distinct from the published version")
    folder = f"downloads/v{rc}"
    image = f"{folder}/mdma-{rc}.fwsc"
    sums = root / folder / "SHA256SUMS"
    if not sums.is_file() or sums.read_text().strip() != f"{sha}  {image}":
        errors.append(f"{folder}: missing or inconsistent candidate checksum")
    if not (root / image).is_file() or hashlib.sha256((root / image).read_bytes()).hexdigest() != sha:
        errors.append(f"{image}: missing or inconsistent candidate firmware")
    else:
        base = "https://raw.githubusercontent.com/mdmarinato/MDMA/"
        pin = re.search(r"\(" + re.escape(base) + r"([a-f0-9]{40})/" + re.escape(image) + r"\)", readme)
        if not pin:
            errors.append(f"README.md: missing pinned firmware for {rc}")
        else:
            guide = (root / folder / "README.md").read_text()
            for path in (image, "docs/backup.html"):
                if f"({base}{pin[1]}/{path})" not in guide:
                    errors.append(f"{folder}/README.md: expected matching pin for {path}")
                if path == "docs/backup.html":
                    # The public editor stays pinned while the preview evolves.
                    archived = re.search(r"^([0-9a-f]{64})  backup\.html$", install, re.M)
                    if not archived:
                        errors.append("docs/install.md: missing public test editor checksum")
                    else:
                        check_pin(pin[1], path, archived[1])
                else:
                    check_pin(pin[1], path)
    preview = root / "firmware/preview.sha256"
    if preview.exists():
        entry = re.fullmatch(r"([0-9a-f]{64})  mdma-(\d+\.\d+\.\d+(?:-rc\d+)?)\.fwsc", preview.read_text().strip())
        if not entry or entry[2] in (version, rc):
            raise SystemExit("Invalid or duplicate firmware/preview.sha256")
        sha, rc = entry.groups()
        hub = (root / "firmware/hub/index.html").read_text()
        for tool in ("City-Designer", "Live-Visual"):
            if f"/releases/download/v{rc}/MDMA-{tool}-{rc}.html" not in hub:
                errors.append(f"Hub: expected {tool} for {rc}")
    for name in ("README.md", "CHANGELOG.md", "docs/hardware.md", "docs/backup.md",
                 "docs/production.md", "docs/build.md", "docs/roadmap.md",
                 "docs/backup.html", "docs/qualification.md"):
        pattern = r"\b\d+\.\d+\.\d+-rc\d+\b" if "-rc" in rc else r"\b\d+\.\d+\.\d+(?:-rc\d+)?\b"
        first = re.search(pattern, (root / name).read_text())
        if not first or first[0] != rc:
            errors.append(f"{name}: missing current candidate {rc} in the introduction")
    if sha not in (root / "docs/qualification.md").read_text():
        errors.append("docs/qualification.md: candidate SHA-256 is out of date")

if errors:
    raise SystemExit("Invalid references:\n" + "\n".join(errors))
print("Markdown links, Firmware Hub cover and pinned downloads verified.")
