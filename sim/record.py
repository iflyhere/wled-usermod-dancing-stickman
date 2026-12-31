#!/usr/bin/env python3
"""Records what AudioReactive hears, so that the beat tracker can be tried with your own music.

    record.py <seconds> <out.csv>

Switch on "Sync > Send" of the AudioReactive usermod first; the packets go to everybody in the network.
Every line of the file is one spectrum: time in ms, volume, 16 bands. Look at it with sim/listen.
"""
import socket
import struct
import sys
import time

PORT, GROUP = 11988, "239.0.0.1"
FRAME = 22.7  # ms between two spectra


def receive(seconds):
    """[(arrival in ms, frame counter, volume, bands)]"""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("", PORT))
    s.settimeout(1.0)
    s.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, socket.inet_aton(GROUP) + socket.inet_aton("0.0.0.0"))
    packets, begin = [], time.perf_counter()
    while time.perf_counter() - begin < seconds:
        try:
            data = s.recv(256)
        except socket.timeout:
            continue
        if len(data) >= 44 and data[:5] == b"00002":
            _, volume, _, counter = struct.unpack_from("<ffBB", data, 8)
            packets.append(((time.perf_counter() - begin) * 1000.0, counter, volume, data[18:34]))
    return packets


def straighten(packets):
    """Access points collect broadcasts and hand them out in bunches with their next beacon, about ten times
    per second. A beat tracker would find the rhythm of the beacons. So spread every bunch evenly over the
    time since the one before."""
    times, start, before = [], 0, None
    for i in range(1, len(packets) + 1):
        if i < len(packets) and packets[i][0] - packets[i - 1][0] <= 12.0:
            continue
        bunch, end = packets[start:i], packets[i - 1][0]
        behind = [(bunch[-1][1] - p[1]) & 255 for p in bunch]
        step = FRAME
        if before is not None:
            missing = max(0, ((bunch[0][1] - packets[start - 1][1]) & 255) - 1)
            step = (end - before) / (behind[0] + 1 + missing)
            if step > 40.0:  # silence is not sent
                step = FRAME
        times += [end - n * step for n in behind]
        start, before = i, end
    return times


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    packets = receive(float(sys.argv[1]))
    if not packets:
        sys.exit("Nothing heard. Is AudioReactive set to send?")
    times = straighten(packets)
    with open(sys.argv[2], "w") as f:
        for t, (_, _, volume, bands) in zip(times, packets):
            f.write("%.1f,%.1f,%s\n" % (t - times[0], volume, ",".join(map(str, bands))))
    print(len(packets), "spectra")


if __name__ == "__main__":
    main()
