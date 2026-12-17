from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import re
import sqlite3

ROOT = Path(__file__).resolve().parents[1]
HTML = (ROOT / "public" / "index.html").read_bytes()
DEMO = json.loads((ROOT / "tests" / "fixtures" / "REPORT_DEMO.json").read_text())
CATALOG = """
    SELECT session_id, lot_id, completed_at, simulated
    FROM reports WHERE status = 'completed'
    ORDER BY completed_at DESC, session_id DESC
"""
DETAIL = "SELECT payload FROM reports WHERE status = 'completed' AND session_id = ?"


def seed(path):
    with sqlite3.connect(path) as db:
        db.execute("""CREATE TABLE reports (
            session_id INTEGER PRIMARY KEY, lot_id INTEGER, completed_at TEXT,
            status TEXT NOT NULL, simulated INTEGER NOT NULL, payload TEXT NOT NULL
        )""")
        for session, lot, date, status in [
            (23, 10, "2026-12-17 10:00", "completed"),
            (24, 11, "2026-12-17 10:15", "completed"),
            (25, 12, None, "running"),
            (26, 12, None, "failed"),
            (27, 13, None, "cancelled"),
        ]:
            payload = dict(DEMO, session_id=session, lot_id=lot,
                           completed_at=date, status=status)
            db.execute("INSERT INTO reports VALUES (?, ?, ?, ?, ?, ?)",
                       (session, lot, date, status, 1, json.dumps(payload)))


class Preview(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/":
            self.reply(HTML, "text/html; charset=utf-8")
        elif self.path == "/api/reports":
            with sqlite3.connect(self.server.database) as db:
                rows = [{
                    "session_id": session, "lot_id": lot, "completed_at": date,
                    "simulated": bool(simulated), "status": "completed"
                } for session, lot, date, simulated in db.execute(CATALOG)]
            self.reply(json.dumps({"reports": rows}).encode(), "application/json")
        elif match := re.fullmatch(r"/api/reports/([1-9][0-9]{0,9})", self.path):
            with sqlite3.connect(self.server.database) as db:
                row = db.execute(DETAIL, (int(match[1]),)).fetchone()
            if row is None:
                self.send_error(404)
            else:
                self.reply(row[0].encode(), "application/json")
        else:
            self.send_error(404)

    def reply(self, body, media):
        self.send_response(200)
        self.send_header("Content-Type", media)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)


if __name__ == "__main__":
    with TemporaryDirectory() as tmp:
        database = Path(tmp) / "reports.sqlite"
        seed(database)
        with ThreadingHTTPServer(("127.0.0.1", 8090), Preview) as server:
            server.database = database
            print("Prévia do Thermal Analyzer: http://127.0.0.1:8090/", flush=True)
            server.serve_forever()
