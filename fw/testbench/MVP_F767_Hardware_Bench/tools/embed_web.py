from pathlib import Path

ui = Path(__file__).resolve().parents[1] / "Application" / "ui"
body = (ui / "index.html").read_bytes().replace(b"\r\n", b"\n")
headers = (
    "HTTP/1.0 200 OK\r\n"
    "Content-Type: text/html; charset=utf-8\r\n"
    "Cache-Control: no-store\r\n"
    "Connection: close\r\n"
    f"Content-Length: {len(body)}\r\n\r\n"
).encode("ascii")
response = headers + body
rows = [
    "  " + ", ".join(f"0x{byte:02x}" for byte in response[i:i + 16]) + ","
    for i in range(0, len(response), 16)
]
header = "static const unsigned char bench_index_http[] = {\n" + "\n".join(rows) + "\n};\n"
(ui / "index_html.h").write_text(header, encoding="ascii", newline="\n")
