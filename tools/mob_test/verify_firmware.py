"""Checks two behaviours of the watch firmware that the EssentialSail tests reported (docs/MOB_FIRMWARE_CHANGES_VERIFICATION_2026-11-17.md).

  persistence   clears the stored pairing, pairs with a code in the SAME USB session, reopens the USB port (the watch restarts)
                and compares what is stored. Needs tools/mob_test/fake_pair_tablet.py running with that code.
  latency       raises an alarm for about 40 s with the test key and id W7K2 pointed at --host; prints the main-loop timings
                (PERF lines). Start tools/mob_test/fake_tablet.py first: it prints the delay between each $MOI and its $MOK.
                --poll also requests /api/status of the watch every second (like a status poller would).

Both restore the MOB settings of the watch (MOB off, no id, no key, no address) at the end.
The watch restarts when the USB port is opened: the script waits 12 s for the Wi-Fi. Close the watch simulator first.
"""
import argparse
import json
import threading
import time
import urllib.error
import urllib.request

import serial

KEY = bytes(range(32)).hex()   # the key of the test vectors of the protocol document


def open_port(port, wait=12.0):
    s = serial.Serial(port, 115200, timeout=0.3)
    s.dtr = False
    s.rts = False
    time.sleep(wait)
    return s


def send(ser, cmd, listen=1.5, perf=None):
    ser.reset_input_buffer()
    ser.write((cmd + "\n").encode())
    out, t0 = [], time.time()
    while time.time() - t0 < listen:
        line = ser.readline().decode("utf-8", "replace").strip()
        if line.startswith("PERF") and perf is not None:
            perf.append(line)
        elif line and not line.startswith(("PERF", "WiFi=", "Wind:", "NMEA:")):
            out.append(line)
    return out


def cfg_of(lines):
    for line in lines:
        if line.startswith("CFG "):
            d = json.loads(line[4:])
            return {k: d.get(k) for k in ("fw", "mobon", "mobid", "mobhost", "mobport", "mobkey_set", "pair")}
    return None


def restore(ser):
    send(ser, "CSET " + json.dumps({"mobon": False, "mobhost": "", "mobid": "", "mobkey": "", "mobowner": "", "mobport": 10120}))


def persistence(a):
    ser = open_port(a.port)
    send(ser, "CSET " + json.dumps({"mobhost": "", "mobid": "", "mobkey": ""}))
    send(ser, "CPAIR " + a.code, listen=7.5)
    print("same session, after pairing:", cfg_of(send(ser, "CGET")))
    ser.close()
    ser = open_port(a.port)   # reopening the port restarts the watch
    now = cfg_of(send(ser, "CGET"))
    print("after the restart:          ", now)
    print("RESULT:", "stored" if now and now["mobid"] and now["mobkey_set"] else "LOST")
    restore(ser)
    ser.close()


def latency(a):
    ser = open_port(a.port)
    perf, stop, times = [], [False], []

    def poll():
        while not stop[0]:
            t0 = time.time()
            try:
                urllib.request.urlopen(f"http://{a.watch_ip}/api/status", timeout=6)
            except urllib.error.HTTPError:
                pass   # 401 without the password: the server work is the same for this test
            except Exception as e:
                times.append("ERR " + type(e).__name__)
                time.sleep(1)
                continue
            times.append(round(time.time() - t0, 2))
            time.sleep(1)

    send(ser, "CSET " + json.dumps({"mobon": True, "mobhost": a.host, "mobport": 10120, "mobid": "W7K2", "mobkey": KEY, "mobowner": "Test"}), perf=perf)
    time.sleep(6)
    if a.poll:
        threading.Thread(target=poll, daemon=True).start()
    send(ser, "CMOBRAISE", 1.0, perf)
    t_end = time.time() + 38
    while time.time() < t_end:
        line = ser.readline().decode("utf-8", "replace").strip()
        if line.startswith("PERF"):
            perf.append(line)
    send(ser, "CMOBCANCEL", 1.0, perf)
    stop[0] = True
    time.sleep(6)
    restore(ser)
    ser.close()
    for p in perf:
        print(p)
    if times:
        ok = [t for t in times if isinstance(t, float)]
        print("status polls:", len(ok), "answers,", len(times) - len(ok), "errors, slowest", max(ok) if ok else None, "s")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["persistence", "latency"])
    ap.add_argument("--port", default="COM5")
    ap.add_argument("--code", help="persistence: the pairing code the fake tablet expects")
    ap.add_argument("--host", help="latency: address of the PC running fake_tablet.py")
    ap.add_argument("--watch-ip", help="latency with --poll: address of the watch")
    ap.add_argument("--poll", action="store_true")
    a = ap.parse_args()
    if a.what == "persistence":
        if not a.code:
            ap.error("--code is required")
        persistence(a)
    else:
        if not a.host or (a.poll and not a.watch_ip):
            ap.error("--host is required (and --watch-ip with --poll)")
        latency(a)


if __name__ == "__main__":
    main()
