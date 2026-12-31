#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Independent authenticated loopback peer, generated test signal only.
import pathlib,socket,subprocess,threading,time,sys
from tlslite.api import TLSConnection, X509, X509CertChain, parsePEMKey, HandshakeSettings
p=pathlib.Path(sys.argv[1]).resolve()
chain=X509CertChain([X509().parse((p/'leaf.pem').read_text())])
key=parsePEMKey((p/'leaf.key').read_text(),private=True)
settings=HandshakeSettings()
settings.minVersion=settings.maxVersion=(3,3)
settings.cipherNames=['aes128gcm'];settings.keyExchangeNames=['ecdhe_ecdsa'];settings.macNames=['aead']
settings.eccCurves=settings.keyShares=['secp256r1'];settings.record_size_limit=None
body=(p/'audio.mp3').read_bytes()
def run(name,cap,large,reason):
 s=socket.socket();s.bind(('127.0.0.1',0));s.listen(1);s.settimeout(5)
 port=s.getsockname()[1];err=[]
 def peer():
  try:
   raw,_=s.accept()
   with raw:
    raw.settimeout(8);c=TLSConnection(raw)
    c.handshakeServer(certChain=chain,privateKey=key,settings=settings)
    assert c.recordSize==16384
    req=b''
    while not req.endswith(b'\r\n\r\n'):req+=c.read(min=1,max=512)
    assert req==b'GET /fixture HTTP/1.1\r\nHost: radio.fixture\r\nConnection: close\r\n\r\n'
    header=f'HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\nContent-Length: {len(body)}\r\n\r\n'.encode()
    c.recordSize=512;c.write(header+body[:6000])
    if large:c.recordSize=16384
    c.write(body[6000:]);c.close()
  except Exception as e:err.append(repr(e))
  finally:s.close()
 t=threading.Thread(target=peer);t.start();now=int(time.time())
 r=subprocess.run([str(p/'audio'),str(port),str(719528+now//86400),str(now%86400),str(cap),str(reason),str(p/'ref.pcm')],capture_output=True,text=True,timeout=15)
 t.join(10);assert not t.is_alive()
 print(name,r.stdout.strip(),r.stderr.strip())
 assert r.returncode==0,(r.returncode,err)
 if not reason:assert not err,err
run('trusted-small',4421,False,0)
run('incompatible-large',4421,True,1)
run('full-large',16709,True,0)
