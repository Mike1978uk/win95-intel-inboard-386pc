"""Wired self-test for the BlueSCSI's USB Ethernet adapter (WiredTestIP in bluescsi.ini).

Sends numbered UDP datagrams to the adapter and, with --echo, checks the ones it sends back.
The BlueSCSI checks every datagram it receives and logs the counts to log.txt every 5 s.

  python wired_test.py 192.168.68.250 --kbps 300 --seconds 10 --echo
"""
import argparse, socket, struct, threading, time

PORT = 48515


def payload(seq, size, echo):
    body = bytes((seq + i) & 0xFF for i in range(12, size))
    return b"WT15" + struct.pack(">IB3x", seq, 1 if echo else 0) + body


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("ip")
    ap.add_argument("--size", type=int, default=1400, help="UDP payload bytes (12..1472)")
    ap.add_argument("--kbps", type=float, default=200, help="send rate in KB/s; 0 = flat out")
    ap.add_argument("--seconds", type=float, default=10)
    ap.add_argument("--echo", action="store_true")
    a = ap.parse_args()

    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("", 0))
    s.settimeout(0.5)
    got = {"n": 0, "bad": 0, "bytes": 0, "seen": set()}
    stop = threading.Event()

    def rx():
        while not stop.is_set():
            try:
                d, _ = s.recvfrom(2048)
            except socket.timeout:
                continue
            except OSError:
                return
            if len(d) < 12 or d[:4] != b"WT15":
                continue
            seq = struct.unpack(">I", d[4:8])[0]
            got["n"] += 1
            got["bytes"] += len(d)
            got["seen"].add(seq)
            if d[12:] != bytes((seq + i) & 0xFF for i in range(12, len(d))):
                got["bad"] += 1

    t = threading.Thread(target=rx, daemon=True)
    t.start()

    gap = a.size / (a.kbps * 1024) if a.kbps > 0 else 0
    t0 = time.perf_counter()
    seq = 0
    nxt = t0
    while time.perf_counter() - t0 < a.seconds:
        s.sendto(payload(seq, a.size, a.echo), (a.ip, PORT))
        seq += 1
        if gap:
            nxt += gap
            while time.perf_counter() < nxt:
                pass
    sent_s = time.perf_counter() - t0
    time.sleep(1.0)
    stop.set()

    print(f"sent {seq} datagrams of {a.size} B in {sent_s:.1f} s = {seq * a.size / 1024 / sent_s:.0f} KB/s")
    if a.echo:
        lost = seq - len(got["seen"])
        print(f"echoed {got['n']} ({got['bytes'] / 1024 / sent_s:.0f} KB/s back), "
              f"missing {lost} ({100 * lost / max(seq, 1):.1f}%), bad {got['bad']}")


if __name__ == "__main__":
    main()
