"""Poll Modbus data into SQLite; optionally forward pending samples to MQTT."""
import argparse
import json
import sqlite3
import subprocess
import sys
import time
from contextlib import ExitStack

from modbus import tcp_read, rtu_read


def open_store(path):
    db = sqlite3.connect(path)
    db.execute("""CREATE TABLE IF NOT EXISTS samples (
        id INTEGER PRIMARY KEY, unit INTEGER NOT NULL, raw INTEGER NOT NULL,
        observed INTEGER NOT NULL, sent INTEGER NOT NULL DEFAULT 0)""")
    return db


def sample_dict(row):
    seq, unit, raw, observed = row
    return dict(seq=seq, unit=unit, temp_x10=raw, temp_c=raw / 10, unix_time=observed)


def record(db, unit, raw):
    observed = int(time.time())
    with db:
        seq = db.execute("INSERT INTO samples(unit,raw,observed) VALUES(?,?,?)",
                         (unit, raw, observed)).lastrowid
    return sample_dict((seq, unit, raw, observed))


def publish_pending(db, broker, topic):
    while True:
        row = db.execute("SELECT id,unit,raw,observed FROM samples "
                         "WHERE sent=0 ORDER BY id LIMIT 1").fetchone()
        if row is None:
            return
        payload = json.dumps(sample_dict(row))
        subprocess.run(["mosquitto_pub", "-h", broker, "-q", "1", "-t", topic, "-s"],
                       input=payload, text=True, check=True, timeout=8)
        with db:
            db.execute("UPDATE samples SET sent=1 WHERE id=?", (row[0],))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--host", default="127.0.0.1")
    source.add_argument("--serial", help="RTU serial device, 9600 8N1 (requires pyserial)")
    parser.add_argument("--port", type=int, default=15020)
    parser.add_argument("--unit", type=int, default=1)
    parser.add_argument("--register", type=int, default=0)
    parser.add_argument("--count", type=int, default=3, help="poll attempts; 0 means continuous")
    parser.add_argument("--interval", type=float, default=1)
    parser.add_argument("--db", default="telemetry.sqlite3")
    parser.add_argument("--broker", help="local trusted MQTT lab broker hostname, port 1883")
    parser.add_argument("--topic", default="lab/gateway/temperature")
    parser.add_argument("--flush-only", action="store_true", help="send backlog, skip polling")
    args = parser.parse_args()
    if not (1 <= args.unit <= 247 and 0 <= args.register <= 65535 and 1 <= args.port <= 65535):
        parser.error("unit 1..247, register 0..65535, TCP port 1..65535")
    if args.count < 0 or not 0 <= args.interval <= 86400:
        parser.error("invalid count or interval")
    if args.flush_only and not args.broker:
        parser.error("--flush-only needs --broker")
    with ExitStack() as stack:
        db = open_store(args.db)
        stack.callback(db.close)
        if args.flush_only:
            publish_pending(db, args.broker, args.topic)
            return 0
        device = None
        if args.serial:
            try:
                import serial
            except ImportError:
                parser.error("serial mode requires pyserial: python -m pip install pyserial")
            device = stack.enter_context(serial.Serial(args.serial, 9600, timeout=2, write_timeout=2))
        attempt, failures = 0, 0
        while args.count == 0 or attempt < args.count:
            attempt += 1
            try:
                raw = (rtu_read(device, args.unit, args.register) if device else
                       tcp_read(args.host, args.port, args.unit, args.register))
                print(json.dumps(record(db, args.unit, raw)), flush=True)
            except (OSError, ValueError) as error:
                print(f"poll {attempt}: {error}", file=sys.stderr)
                failures += 1
            if args.broker:
                try:
                    publish_pending(db, args.broker, args.topic)
                except (OSError, subprocess.SubprocessError) as error:
                    failures += 1
                    print(f"delivery pending: {error}", file=sys.stderr)
            if args.count == 0 or attempt < args.count:
                time.sleep(args.interval)
        return int(failures > 0)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        pass
    except (OSError, sqlite3.Error, subprocess.SubprocessError) as error:
        sys.exit(str(error))
