#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# TLSLite-ng fixture peer does not implement RFC6066 max_fragment_length.
# Use its independent TLS implementation to send actual authenticated
# large records, not patched ciphertext/handshake transcript.
import pathlib
import socket
import subprocess
import sys
import threading
import time
from tlslite.api import TLSConnection, X509, X509CertChain, parsePEMKey, HandshakeSettings

p=pathlib.Path(sys.argv[1]).resolve()
cert=X509().parse((p/"leaf.pem").read_text())
chain=X509CertChain([cert])
key=parsePEMKey((p/"leaf.key").read_text(),private=True)
settings=HandshakeSettings()
settings.minVersion=settings.maxVersion=(3,3)
settings.cipherNames=["aes128gcm"]
settings.keyExchangeNames=["ecdhe_ecdsa"]
settings.macNames=["aead"]
settings.eccCurves=settings.keyShares=["secp256r1"]
settings.record_size_limit=None

class ObservedSocket:
    def __init__(self, sock, records):
        self.sock=sock
        self.pending=bytearray()
        self.records=records
    def __getattr__(self,name):
        return getattr(self.sock,name)
    def observe(self,data):
        self.pending.extend(data)
        while len(self.pending)>=5:
            n=int.from_bytes(self.pending[3:5],"big")
            if len(self.pending)<n+5:break
            if self.pending[0]==23:self.records.append(n)
            del self.pending[:n+5]
    def send(self,data):
        n=self.sock.send(data)
        self.observe(data[:n])
        return n
    def sendall(self,data):
        self.sock.sendall(data)
        self.observe(data)

def run(name,cap,large,reason,abrupt=False,bad_http=False,host="radio.fixture"):
    s=socket.socket();s.bind(("127.0.0.1",0));s.listen(1);s.settimeout(5)
    port=s.getsockname()[1];errors=[];requests=[];records=[]
    def peer():
        try:
            raw,_=s.accept()
            with raw:
                raw.settimeout(5)
                c=TLSConnection(ObservedSocket(raw,records))
                c.handshakeServer(certChain=chain,privateKey=key,settings=settings)
                # No maximum fragment extension accepted by this peer.
                assert c.recordSize==16384,c.recordSize
                req=b""
                while not req.endswith(b"\r\n\r\n"):
                    block=c.read(min=1,max=512)
                    if not block:break
                    req+=block
                if not req:return
                requests.append(req)
                assert req==b"GET /fixture HTTP/1.1\r\nHost: radio.fixture\r\nConnection: close\r\n\r\n"
                body=bytes((i*29)&255 for i in range(16000))
                mime=b"audio/aac" if bad_http else b"audio/mpeg"
                header=b"HTTP/1.1 200 OK\r\nContent-Type: "+mime+b"\r\nContent-Length: 16000\r\n\r\n"
                c.recordSize=512
                c.write(header+body[:2048])
                if large:c.recordSize=16384
                c.write(body[2048:])
                if abrupt:raw.shutdown(socket.SHUT_RDWR)
                else:c.close()
        except Exception as exc:
            errors.append(repr(exc))
        finally:
            s.close()
    t=threading.Thread(target=peer);t.start()
    now=int(time.time())
    r=subprocess.run([str(p/"pump"),str(port),host,str(719528+now//86400),str(now%86400),
                      str(cap),str(reason)],capture_output=True,text=True,timeout=10)
    t.join(10)
    assert not t.is_alive()
    print(name,r.stdout.strip(),r.stderr.strip(),"max actual app record",max(records,default=0))
    assert r.returncode==0,(r.returncode,errors)
    if not reason:assert len(requests)==1 and not errors,errors
    if name=="ignoring-large":assert max(records)>4096 and len(requests)==1
    if name=="ignoring-small":assert max(records)<=536
    if name=="wrong-host":assert not requests

run("ignoring-small",4421,False,0)
run("ignoring-large",4421,True,2)
run("full-large",16709,True,0)
run("no-close-notify",16709,False,5,abrupt=True)
run("invalid-mime",16709,False,4,bad_http=True)
run("wrong-host",16709,False,3,host="wrong.fixture")
