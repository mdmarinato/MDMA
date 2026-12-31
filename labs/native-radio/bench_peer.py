#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Isolated LAN qualification peer, not an Internet radio proxy.
Creates only ephemeral lab keys + deterministic nonmusical test tones.
Never downloads or forwards audio; bind requires explicit private IPv4.
Run only on authorized test network, not against real stations."""
import argparse
import hashlib
import ipaddress
import json
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import ssl
import subprocess

HOST = "radio.fixture.test"
PATH = "/fixture.mp3"
PRIVATE = [ipaddress.ip_network(s) for s in ("10.0.0.0/8","172.16.0.0/12","192.168.0.0/16")]
CAP = 8_000_000


def run(args):
    subprocess.run(args, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def prepare(args):
    d = Path(args.directory)
    d.mkdir(mode=0o700, exist_ok=False)
    flags = ["-newkey","rsa:2048"] if args.profile=="rsa" else ["-newkey","ec","-pkeyopt","ec_paramgen_curve:P-256"]
    root=d/"root.pem";key=d/"root.key";leaf=d/"leaf.pem";leafkey=d/"leaf.key";csr=d/"leaf.csr"
    run(["openssl","req","-x509",*flags,"-nodes","-keyout",str(key),"-out",str(root),"-days","2",
         "-subj","/CN=MDMA isolated test CA","-addext","basicConstraints=critical,CA:TRUE",
         "-addext","keyUsage=critical,keyCertSign,cRLSign"])
    run(["openssl","req","-new",*flags,"-nodes","-keyout",str(leafkey),"-out",str(csr),"-subj","/CN="+HOST])
    ext=d/"leaf.ext"
    ext.write_text("basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:"+HOST+"\n")
    run(["openssl","x509","-req","-in",str(csr),"-CA",str(root),"-CAkey",str(key),"-CAcreateserial",
         "-out",str(leaf),"-days","1","-extfile",str(ext)])
    # Only leaf key needed by the peer; eliminate temporary root signing
    # key and CSR from this freshly-created, dedicated folder.
    key.unlink();csr.unlink();ext.unlink()
    for p in d.glob("*.srl"):p.unlink()
    audio=d/"fixture.mp3"
    if args.audio=="stereo320":
        src=f"aevalsrc=0.12*sin(2*PI*997*t)|0.10*sin(2*PI*2113*t):s=32000:d={args.seconds}"
        bitrate,channels="320k","2"
    else:
        src=f"sine=frequency=997:sample_rate=48000:duration={args.seconds}"
        bitrate,channels="64k","1"
    run(["ffmpeg","-nostdin","-v","error","-f","lavfi","-i",src,"-ac",channels,"-c:a","libmp3lame",
         "-b:a",bitrate,"-write_xing","0","-id3v2_version","0",str(audio)])
    der=subprocess.check_output(["openssl","x509","-in",str(root),"-outform","DER"])
    body=audio.read_bytes()
    assert 0<len(body)<=CAP
    (d/"trust.json").write_text(json.dumps([{"file":"root.pem","sha256":digest(der)}],indent=2)+"\n")
    (d/"fixture.json").write_text(json.dumps({"hostname":HOST,"path":PATH,"profile":args.profile,
        "audio":args.audio,"seconds":args.seconds,"bytes":len(body),"sha256":digest(body)},indent=2)+"\n")
    print(f"Prepared synthetic {args.audio} test fixture; only isolated lab trust: https://{HOST}{PATH}")


def serve(args):
    ip=ipaddress.IPv4Address(args.bind)
    if args.loopback_test:
        if ip!=ipaddress.IPv4Address("127.0.0.1"):raise ValueError("loopback test requires 127.0.0.1")
    elif not any(ip in n for n in PRIVATE) or args.port!=443:
        raise ValueError("physical test requires explicit RFC1918 address and port 443")
    d=Path(args.directory)
    meta=json.loads((d/"fixture.json").read_text())
    if meta["hostname"]!=HOST or meta["path"]!=PATH or meta["profile"] not in ("rsa","p256"):
        raise ValueError("not the local test fixture")
    body=(d/"fixture.mp3").read_bytes()
    if len(body)!=meta["bytes"] or len(body)>CAP or digest(body)!=meta["sha256"]:
        raise ValueError("fixture content mismatch")
    class Handler(BaseHTTPRequestHandler):
        protocol_version="HTTP/1.1"
        def do_GET(self):
            if self.headers.get("Host") not in (HOST,HOST+":443"):
                self.send_error(421);return
            if self.path!=PATH:
                self.send_error(404);return
            self.send_response(200)
            self.send_header("Content-Type","audio/mpeg")
            self.send_header("Content-Length",str(len(body)))
            self.send_header("Connection","close")
            self.end_headers()
            for i in range(0,len(body),16384):self.wfile.write(body[i:i+16384])
            self.close_connection=True
        def log_message(self,*_):pass # no client addresses or paths logged
    server=HTTPServer((str(ip),args.port),Handler)
    ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version=ctx.maximum_version=ssl.TLSVersion.TLSv1_2
    ctx.set_ciphers("ECDHE-RSA-AES128-GCM-SHA256" if meta["profile"]=="rsa" else "ECDHE-ECDSA-AES128-GCM-SHA256")
    ctx.set_ecdh_curve("prime256v1")
    ctx.load_cert_chain(str(d/"leaf.pem"),str(d/"leaf.key"))
    server.socket=ctx.wrap_socket(server.socket,server_side=True)
    print(f"READY {server.server_port}",flush=True)
    try:server.serve_forever()
    except KeyboardInterrupt:pass
    finally:server.server_close()


def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(required=True)
    a=sub.add_parser("prepare")
    a.add_argument("directory");a.add_argument("--profile",choices=("rsa","p256"),default="rsa")
    a.add_argument("--audio",choices=("mono64","stereo320"),default="stereo320")
    a.add_argument("--seconds",type=int,choices=(4,30,120),default=4);a.set_defaults(func=prepare)
    b=sub.add_parser("serve")
    b.add_argument("directory");b.add_argument("--bind",required=True)
    b.add_argument("--port",type=int,default=443);b.add_argument("--loopback-test",action="store_true")
    b.set_defaults(func=serve)
    args=p.parse_args();args.func(args)


if __name__=="__main__":main()
