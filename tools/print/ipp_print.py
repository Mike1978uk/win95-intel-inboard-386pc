#!/usr/bin/env python3
"""Send one file to an IPP printer as a Print-Job (IPP/1.1, stdlib only).

Usage: ipp_print.py FILE [--host 192.168.68.55] [--format image/pwg-raster]
                    [--no-chunked]
The printer's certificate is self-signed, so verification is switched off.
"""
import argparse
import http.client
import os
import ssl
import struct
import sys


def attr(tag, name, value):
    n, v = name.encode(), value.encode()
    return bytes([tag]) + struct.pack(">H", len(n)) + n + struct.pack(">H", len(v)) + v


def build_request(uri, user, job, fmt):
    r = struct.pack(">BBHI", 1, 1, 0x0002, 1)   # version 1.1, Print-Job, request id 1
    r += b"\x01"                                 # operation-attributes-tag
    r += attr(0x47, "attributes-charset", "utf-8")
    r += attr(0x48, "attributes-natural-language", "en")
    r += attr(0x45, "printer-uri", uri)
    r += attr(0x42, "requesting-user-name", user)
    r += attr(0x42, "job-name", job)
    r += attr(0x49, "document-format", fmt)
    return r + b"\x03"                           # end-of-attributes-tag


def parse_response(b):
    status = struct.unpack(">H", b[2:4])[0]
    job_id = None
    p = 8
    name = b""
    while p < len(b):
        t = b[p]
        p += 1
        if t == 0x03:
            break
        if t < 0x10:
            continue
        nl = struct.unpack(">H", b[p:p + 2])[0]
        p += 2
        if nl:
            name = b[p:p + nl]
        p += nl
        vl = struct.unpack(">H", b[p:p + 2])[0]
        p += 2
        if name == b"job-id" and vl == 4:
            job_id = struct.unpack(">I", b[p:p + 4])[0]
        p += vl
    return status, job_id


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("file")
    ap.add_argument("--host", default="192.168.68.55")
    ap.add_argument("--format", default="image/pwg-raster")
    ap.add_argument("--no-chunked", action="store_true")
    a = ap.parse_args()
    body = build_request("ipps://%s/ipp/print" % a.host, "5160", os.path.basename(a.file), a.format)
    doc = open(a.file, "rb").read()
    ctx = ssl.create_default_context()
    ctx.check_hostname = False
    ctx.verify_mode = ssl.CERT_NONE
    c = http.client.HTTPSConnection(a.host, 631, context=ctx, timeout=120)
    hdr = {"Content-Type": "application/ipp"}
    if a.no_chunked:
        c.request("POST", "/ipp/print", body=body + doc, headers=hdr)
    else:
        def gen():
            yield body
            for i in range(0, len(doc), 65536):
                yield doc[i:i + 65536]
        c.request("POST", "/ipp/print", body=gen(), headers=hdr, encode_chunked=True)
    r = c.getresponse()
    data = r.read()
    print("HTTP", r.status, r.reason)
    if data[:2] == b"\x01\x01":
        st, jid = parse_response(data)
        print("IPP status 0x%04x job-id %s" % (st, jid))
    else:
        print(data[:200])
    return 0


if __name__ == "__main__":
    sys.exit(main())
