"""Display replay output offline, or export its valid fixes as GPX 1.1."""
import argparse
import csv
import io
import math
import os
from pathlib import Path
import subprocess
import xml.etree.ElementTree as ET

BASE = Path(__file__).resolve().parent


def read_rows(replay):
    executable = BASE / "build" / ("meter.exe" if os.name == "nt" else "meter")
    if not executable.is_file():
        raise SystemExit("Build the replay program with python build.py host first.")
    output = subprocess.run([executable, replay], text=True, capture_output=True)
    if output.returncode:
        raise SystemExit(output.stderr.strip())
    rows = list(csv.DictReader(io.StringIO(output.stdout)))
    if not rows:
        raise SystemExit("Replay has no observations.")
    return rows


def segments(rows):
    result = []
    active = None
    for row in rows:
        if row["fix"] == "0":
            active = None
            continue
        if active is None:
            active = []
            result.append(active)
        point = int(row["latitude_e6"]) / 1e6, int(row["longitude_e6"]) / 1e6
        if not active or point != active[-1]:
            active.append(point)
    return result


def write_gpx(tracks, output):
    root = ET.Element("gpx", version="1.1", creator="bike-meter",
                      xmlns="http://www.topografix.com/GPX/1/1")
    track = ET.SubElement(root, "trk")
    for points in tracks:
        segment = ET.SubElement(track, "trkseg")
        for lat, lon in points:
            ET.SubElement(segment, "trkpt", lat=f"{lat:.6f}", lon=f"{lon:.6f}")
    ET.ElementTree(root).write(output, encoding="utf-8", xml_declaration=True)


def display(rows):
    import tkinter as tk
    from tkinter import ttk

    root = tk.Tk()
    root.title("GPS 码表")
    status = tk.StringVar()
    ttk.Label(root, textvariable=status, font=("", 14)).pack(pady=8)
    canvas = tk.Canvas(root, width=600, height=380, background="white")
    canvas.pack(fill="both", expand=True)
    zoom, offset = 1.0, [0.0, 0.0]
    points = [p for s in segments(rows) for p in s]
    if points:
        lats, lons = zip(*points)
        mid_lat = (min(lats) + max(lats)) / 2
        mid_lon = (min(lons) + max(lons)) / 2
        cosine = max(math.cos(math.radians(mid_lat)), 0.00001)
        span_x = (max(lons) - min(lons)) * cosine
        span_y = max(lats) - min(lats)
    else:
        mid_lat = mid_lon = span_x = span_y = 0
        cosine = 1
    index = tk.IntVar(value=len(rows) - 1)

    def redraw(*_):
        i = min(max(0, index.get()), len(rows) - 1)
        row = rows[i]
        speed = f"{int(row['speed_x10']) / 10:.1f} km/h" if row["speed_x10"] else "—"
        fix = "有定位" if row["fix"] == "1" else "无定位"
        status.set(f"{row['ms']} ms    {fix}    速度 {speed}    里程 {row['trip_m']} m")
        w, h = max(60, canvas.winfo_width()), max(60, canvas.winfo_height())
        scale = min((w - 40) / max(span_x, 0.00001), (h - 40) / max(span_y, 0.00001)) * zoom
        canvas.delete("all")
        for path in segments(rows[:i + 1]):
            xy = [(w / 2 + offset[0] + (lon - mid_lon) * cosine * scale,
                   h / 2 + offset[1] - (lat - mid_lat) * scale) for lat, lon in path]
            if len(xy) > 1:
                canvas.create_line(*[v for p in xy for v in p], fill="#137487", width=3)
            x, y = xy[-1]
            canvas.create_oval(x-3, y-3, x+3, y+3, fill="#192d3c")

    def resize(factor):
        nonlocal zoom
        zoom = min(256, max(0.125, zoom * factor))
        redraw()

    pointer = [0, 0]

    def down(event):
        pointer[:] = event.x, event.y

    def pan(event):
        offset[0] += event.x - pointer[0]
        offset[1] += event.y - pointer[1]
        down(event)
        redraw()

    canvas.bind("<ButtonPress-1>", down)
    canvas.bind("<B1-Motion>", pan)
    canvas.bind("<Configure>", redraw)
    box = ttk.Frame(root)
    box.pack(fill="x")
    ttk.Button(box, text="−", command=lambda: resize(0.5)).pack(side="left")
    ttk.Button(box, text="+", command=lambda: resize(2)).pack(side="left")
    tk.Scale(box, label="记录", from_=0, to=len(rows)-1, orient="horizontal",
             variable=index, command=redraw).pack(side="left", fill="x", expand=True)
    root.mainloop()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("replay", type=Path)
    parser.add_argument("--gpx", type=Path, help="write the GPX track without opening a window")
    args = parser.parse_args()
    samples = read_rows(args.replay)
    if args.gpx:
        write_gpx(segments(samples), args.gpx)
    else:
        display(samples)
