import json
from pathlib import Path

ui = Path(__file__).resolve().parents[1] / "Application" / "ui"


def http_response(body, content_type):
    headers = (
        "HTTP/1.0 200 OK\r\n"
        f"Content-Type: {content_type}\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n"
        f"Content-Length: {len(body)}\r\n\r\n"
    ).encode("ascii")
    return headers + body


def resource(name, response):
    rows = [
        "  " + ", ".join(f"0x{byte:02x}" for byte in response[i:i + 16]) + ","
        for i in range(0, len(response), 16)
    ]
    return f"static const unsigned char {name}[] = {{\n" + "\n".join(rows) + "\n};\n"


def html(file):
    return (ui / file).read_bytes().replace(b"\r\n", b"\n")


def encode(payload):
    return json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")


text_type = "text/html; charset=utf-8"
json_type = "application/json"
report = json.loads((ui / "report_demo.json").read_text(encoding="utf-8"))
assert report["simulated"] is True and report["status"] == "completed"
catalog = {key:report[key] for key in ("session_id", "lot_id", "status", "simulated")}
index = resource("bench_index_http", http_response(html("index.html"), text_type))
analyzer = resource("bench_analyzer_http", http_response(html("analyzer.html"), text_type))
analyzer += resource("bench_reports_http", http_response(encode({"reports":[catalog]}), json_type))
analyzer += resource("bench_report_demo_http", http_response(encode(report), json_type))
analyzer += f'#define BENCH_REPORT_DEMO_PATH "/api/reports/{report["session_id"]}"\n'
(ui / "index_html.h").write_text(index, encoding="ascii", newline="\n")
(ui / "analyzer_http.h").write_text(analyzer, encoding="ascii", newline="\n")
