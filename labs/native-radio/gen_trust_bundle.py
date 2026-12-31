#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate a restricted native-radio CA table from an explicitly reviewed
local manifest. Never downloads a CA, trusts the OS store, treats a leaf
as a root or automatically accepts a proxy certificate. Fingerprint matching is a handoff
guard, NOT independent verification of trust provenance."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile

LIMIT = 8


def command(args, data=None):
    return subprocess.run(args, input=data, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, check=True).stdout


def prepare(manifest, bear, profile):
    with tempfile.TemporaryDirectory() as temp:
        return prepare_snapshot(manifest, bear, Path(temp), profile)


def prepare_snapshot(manifest, bear, temp, profile):
    entries = json.loads(manifest.read_text())
    if not isinstance(entries, list) or not 1 <= len(entries) <= LIMIT:
        raise ValueError(f"require 1-{LIMIT} explicitly reviewed root entries")
    base = manifest.resolve().parent
    seen = set()
    roots = []
    for entry in entries:
        if set(entry) != {"file", "sha256"} or not re.fullmatch(r"[0-9a-f]{64}", entry["sha256"]):
            raise ValueError("root identity must be explicit lowercase SHA-256 DER fingerprint")
        p = (base / entry["file"]).resolve()
        if not p.is_relative_to(base) or not p.is_file() or p.stat().st_size > 16384:
            raise ValueError("root must be a bounded local file inside manifest directory")
        inp = p.read_bytes()
        if not re.fullmatch(rb"\s*-----BEGIN CERTIFICATE-----[\r\n]+[A-Za-z0-9+/=\r\n]+-----END CERTIFICATE-----\s*", inp):
            raise ValueError("require one PEM certificate per root file")
        der = command(["openssl", "x509", "-outform", "DER"], inp)
        digest = hashlib.sha256(der).hexdigest()
        if digest != entry["sha256"] or digest in seen:
            raise ValueError("root fingerprint mismatch or duplicate")
        seen.add(digest)
        desc = command(["openssl", "x509", "-noout", "-text"], inp).decode()
        if not re.search(r"X509v3 Basic Constraints:[^\n]*\n\s*CA:TRUE", desc):
            raise ValueError("root must be a CA")
        if not re.search(r"X509v3 Key Usage:[^\n]*\n[^\n]*Certificate Sign", desc):
            raise ValueError("root must explicitly permit certificate signing")
        public = command(["openssl", "x509", "-pubkey", "-noout"], inp)
        key = command(["openssl", "pkey", "-pubin", "-text", "-noout"], public).decode()
        if profile=="narrow":
            if "ASN1 OID: prime256v1" not in key:
                raise ValueError("narrow profile requires P-256 EC trust key")
        else:
            curves=("ASN1 OID: prime256v1","ASN1 OID: secp384r1","ASN1 OID: secp521r1")
            rsa=re.search(r"Public-Key: \((\d+) bit\)",key)
            exponent=re.search(r"Exponent: (\d+)",key)
            rsa_ok=rsa and exponent and 2048<=int(rsa[1])<=4096 and 3<=int(exponent[1])<=0xffffffff and int(exponent[1])&1
            if not any(curve in key for curve in curves) and not rsa_ok:
                raise ValueError("broad profile requires P256/P384/P521 or RSA 2048–4096 CA key")
        subject = command(["openssl", "x509", "-noout", "-subject", "-nameopt", "RFC2253"], inp)
        issuer = command(["openssl", "x509", "-noout", "-issuer", "-nameopt", "RFC2253"], inp)
        if subject.split(b"=",1)[1] != issuer.split(b"=",1)[1]:
            raise ValueError("require self-issued root, no leaf/intermediate pinning")
        # Only this exact root is a verification source. Verify signature
        # and current host-side validity, but device still needs trusted UTC.
        snapshot=temp/(digest+".pem")
        snapshot.write_bytes(command(["openssl","x509","-inform","DER","-outform","PEM"],der))
        command(["openssl","verify","-no-CAfile","-no-CApath","-no-CAstore",
                 "-trusted",str(snapshot),"-check_ss_sig",str(snapshot)])
        roots.append(str(snapshot))
    return command([str(bear), "ta", "-q", *roots])


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--profile", choices=("narrow","broad"), default="narrow")
    p.add_argument("manifest", type=Path)
    p.add_argument("brssl", type=Path)
    p.add_argument("output", type=Path)
    a = p.parse_args()
    data = prepare(a.manifest, a.brssl.resolve(), a.profile)
    with a.output.open("xb") as f:
        f.write(f"/* Explicit {a.profile}-profile CA manifest; no automatic proxy/OS trust. */\n".encode())
        f.write(data)
    print(f"Generated {a.output.name}; confirm provenance independently before use")


if __name__ == "__main__":
    main()
