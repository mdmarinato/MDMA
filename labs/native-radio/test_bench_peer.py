#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import hashlib,http.client,json,pathlib,socket,ssl,subprocess,sys,tempfile
here=pathlib.Path(__file__).resolve().parent
script=here/"bench_peer.py"
for profile in ("rsa","p256"):
    with tempfile.TemporaryDirectory() as temp:
        d=pathlib.Path(temp)/"isolated"
        subprocess.run([sys.executable,str(script),"prepare",str(d),"--profile",profile],check=True)
        meta=json.loads((d/"fixture.json").read_text())
        root_der=subprocess.check_output(["openssl","x509","-in",str(d/"root.pem"),"-outform","DER"])
        assert json.loads((d/"trust.json").read_text())==[{"file":"root.pem","sha256":hashlib.sha256(root_der).hexdigest()}]
        if len(sys.argv)==2:
            subprocess.run([sys.executable,str(here/"gen_trust_bundle.py"),"--profile","broad" if profile=="rsa" else "narrow",str(d/"trust.json"),sys.argv[1],str(d/"anchors.h")],check=True)
        before=(d/"fixture.json").read_bytes()
        assert subprocess.run([sys.executable,str(script),"prepare",str(d)],capture_output=True).returncode!=0
        assert before==(d/"fixture.json").read_bytes() and not (d/"root.key").exists()
        for bad in ("0.0.0.0","8.8.8.8","169.254.2.3"):
            assert subprocess.run([sys.executable,str(script),"serve",str(d),"--bind",bad],capture_output=True).returncode!=0
        p=subprocess.Popen([sys.executable,str(script),"serve",str(d),"--bind","127.0.0.1","--port","0","--loopback-test"],stdout=subprocess.PIPE,text=True)
        try:
            port=int(p.stdout.readline().split()[1]);ctx=ssl.create_default_context(cafile=str(d/"root.pem"))
            def get(path,host):
                with socket.create_connection(("127.0.0.1",port),timeout=5) as raw:
                    with ctx.wrap_socket(raw,server_hostname=meta["hostname"]) as stream:
                        assert stream.version()=="TLSv1.2"
                        stream.sendall(f"GET {path} HTTP/1.1\r\nHost: {host}\r\nConnection: close\r\n\r\n".encode())
                        r=http.client.HTTPResponse(stream);r.begin();return r.status,r.getheader("Content-Type"),r.read()
            status,kind,body=get(meta["path"],meta["hostname"])
            assert status==200 and kind=="audio/mpeg" and len(body)==meta["bytes"] and hashlib.sha256(body).hexdigest()==meta["sha256"]
            assert get("/bad",meta["hostname"])[0]==404 and get(meta["path"],"wrong.test")[0]==421
            try:
                with socket.create_connection(("127.0.0.1",port),timeout=5) as raw:
                    ctx.wrap_socket(raw,server_hostname="wrong.test")
                raise AssertionError("wrong TLS hostname accepted")
            except ssl.SSLCertVerificationError:pass
            print(profile,"isolated loopback peer exact synthetic body",len(body),"B, wrong host/path blocked")
        finally:
            p.terminate();p.wait(timeout=5)
