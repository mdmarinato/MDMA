#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Independent OpenSSL TLS server via Python MemoryBIO on loopback only.
import pathlib
import socket
import ssl
import subprocess
import sys
import threading
import time

p = pathlib.Path(sys.argv[1]).resolve()
narrow = len(sys.argv)>2 and sys.argv[2]=="p256"

def run(name, host, offset, cap, large, expected, cert="leaf.pem", key="leaf.key", corrupt=False):
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.minimum_version = context.maximum_version = ssl.TLSVersion.TLSv1_2
    context.set_ciphers("ECDHE-RSA-AES128-GCM-SHA256" if cert=="rsa-leaf.pem" else "ECDHE-ECDSA-AES128-GCM-SHA256")
    context.load_cert_chain(p / cert, p / key)
    server = socket.socket()
    server.bind(("127.0.0.1", 0))
    server.listen(1)
    server.settimeout(5)
    port = server.getsockname()[1]
    errors, requests, records = [], [], []
    def handle():
        try:
            conn, _ = server.accept()
            with conn:
                conn.settimeout(5)
                incoming, outgoing = ssl.MemoryBIO(), ssl.MemoryBIO()
                tls = context.wrap_bio(incoming, outgoing, server_side=True)
                pending = bytearray()
                def flush():
                    while outgoing.pending:
                        pending.extend(outgoing.read())
                        while len(pending) >= 5:
                            n = int.from_bytes(pending[3:5], "big")
                            if len(pending) < n + 5:
                                break
                            record = bytearray(pending[:n + 5])
                            del pending[:n + 5]
                            if record[0] == 23:
                                records.append(n)
                                if corrupt and len(records) == 1:
                                    # Invalid record length beyond local receive capacity;
                                    # client must reject, never treat it as valid plaintext.
                                    record[3:5] = (5000).to_bytes(2, "big")
                            conn.sendall(record)
                def step(fn):
                    while True:
                        try:
                            result = fn()
                            flush()
                            return result
                        except ssl.SSLWantReadError:
                            flush()
                            data = conn.recv(16384)
                            if not data:
                                raise EOFError("peer closed")
                            incoming.write(data)
                        except ssl.SSLWantWriteError:
                            flush()
                step(tls.do_handshake)
                request = b""
                while not request.endswith(b"\r\n\r\n"):
                    request += step(lambda: tls.read(512))
                requests.append(request)
                assert request == b"GET /fixture HTTP/1.1\r\nHost: radio.fixture\r\nConnection: close\r\n\r\n"
                body = bytes((i * 29) & 255 for i in range(12000))
                if large:
                    assert step(lambda: tls.write(body)) == len(body)
                else:
                    for at in range(0, len(body), 512):
                        block = body[at:at + 512]
                        assert step(lambda: tls.write(block)) == len(block)
                assert not pending
        except (ssl.SSLError, OSError, EOFError) as exc:
            errors.append(str(exc))
        except Exception as exc:
            errors.append(repr(exc))
        finally:
            server.close()
    thread = threading.Thread(target=handle)
    thread.start()
    now = int(time.time()) + offset
    result = subprocess.run(
        [str(p / "client"), str(port), host, str(719528 + now // 86400),
         str(now % 86400), str(cap)], capture_output=True, text=True, timeout=8)
    thread.join(8)
    assert not thread.is_alive()
    print(name, result.stdout.strip(), result.stderr.strip(),
          "max server application TLS record:", max(records, default=0))
    assert (result.returncode == 0) == expected, (name, result.returncode, errors)
    if expected:
        assert len(requests) == 1 and not errors, errors
    if name in ("wrong-host", "expired", "untrusted"):
        assert not requests
    if name == "trusted-full":
        assert max(records) > 4096
    if name == "large-write-with-negotiation":
        assert 4096 <= max(records) <= 4096 + 32
    if name == "corrupt-length":
        assert len(requests) == 1
        assert result.returncode == 1

run("trusted-full", "radio.fixture", 0, 16709, True, True)
run("trusted-small", "radio.fixture", 0, 4421, False, True)
run("large-write-with-negotiation", "radio.fixture", 0, 4421, True, True)
run("wrong-host", "wrong.fixture", 0, 16709, False, False)
run("expired", "radio.fixture", 86400 * 7, 16709, False, False)
run("untrusted", "radio.fixture", 0, 16709, False, False, cert="untrusted.pem")
run("corrupt-length", "radio.fixture", 0, 4421, True, False, corrupt=True)

run("rsa-chain", "radio.fixture", 0, 4421, True, not narrow, cert="rsa-leaf.pem", key="rsa-leaf.key")

run("ecdsa-sha384", "radio.fixture", 0, 4421, True, not narrow, cert="sha384.pem")
