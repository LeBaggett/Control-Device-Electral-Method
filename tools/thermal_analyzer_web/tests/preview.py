from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import json

ROOT = Path(__file__).resolve().parents[1]
HTML = (ROOT / "public" / "index.html").read_bytes()
DEMO = (ROOT / "tests" / "fixtures" / "REPORT_DEMO.json").read_bytes()

class Preview(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/":
            body, media = HTML, "text/html; charset=utf-8"
        elif self.path == "/api/report":
            body, media = DEMO, "application/json"
        else:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Type", media)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

if __name__ == "__main__":
    json.loads(DEMO)
    with ThreadingHTTPServer(("127.0.0.1", 8090), Preview) as server:
        print("Prévia do Thermal Analyzer: http://127.0.0.1:8090/", flush=True)
        server.serve_forever()
