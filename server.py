from flask import Flask, request, jsonify
import sqlite3
from datetime import datetime

app = Flask(__name__)
DB = "coffee.db"

def get_db():
    conn = sqlite3.connect(DB)
    conn.row_factory = sqlite3.Row
    return conn

def init_db():
    conn = get_db()
    conn.execute("""
        CREATE TABLE IF NOT EXISTS brews (
            id               INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp        TEXT    NOT NULL,
            room_label       TEXT    NOT NULL,
            temperature_c    REAL    NOT NULL,
            humidity_pct     REAL    NOT NULL,
            tds_pct          REAL,
            output_weight_g  REAL,
            coffee_dose_g    REAL,
            extraction_yield REAL,
            notes            TEXT
        )
    """)
    conn.commit()
    conn.close()

@app.route("/log", methods=["POST"])
def log_brew():
    data = request.get_json(force=True)
    if not data:
        return jsonify({"error": "no data"}), 400
    conn = get_db()
    cur = conn.execute(
        "INSERT INTO brews (timestamp, room_label, temperature_c, humidity_pct) VALUES (?,?,?,?)",
        (datetime.now().isoformat(), data["room_label"], data["temperature"], data["humidity"])
    )
    brew_id = cur.lastrowid
    conn.commit()
    conn.close()
    print(f"[BREW #{brew_id}] {data['room_label']} | {data['temperature']}C | {data['humidity']}%")
    return jsonify({"status": "ok", "brew_id": brew_id}), 201

@app.route("/update/<int:brew_id>", methods=["POST"])
def update_brew(brew_id):
    data = request.get_json(force=True)
    tds    = float(data["tds_pct"])
    output = float(data["output_weight_g"])
    dose   = float(data.get("coffee_dose_g", 10.0))
    notes  = data.get("notes", "")
    yield_ = round((tds * output / dose), 3) if dose > 0 else None
    conn = get_db()
    conn.execute(
        "UPDATE brews SET tds_pct=?, output_weight_g=?, coffee_dose_g=?, extraction_yield=?, notes=? WHERE id=?",
        (tds, output, dose, yield_, notes, brew_id)
    )
    conn.commit()
    conn.close()
    print(f"[UPDATE #{brew_id}] TDS={tds}% | Output={output}g | Yield={yield_}%")
    return jsonify({"brew_id": brew_id, "extraction_yield": yield_}), 200

@app.route("/", methods=["GET"])
def dashboard():
    conn = get_db()
    rows = conn.execute("SELECT * FROM brews ORDER BY id DESC").fetchall()
    conn.close()
    rows_html = "".join([
        f"<tr><td>#{r['id']}</td><td>{r['timestamp'][11:19]}</td>"
        f"<td>{r['room_label']}</td><td>{r['temperature_c']}C</td>"
        f"<td>{r['humidity_pct']}%</td><td>{r['tds_pct'] or '-'}</td>"
        f"<td>{r['output_weight_g'] or '-'}</td>"
        f"<td>{round(r['extraction_yield'],2) if r['extraction_yield'] else '-'}%</td></tr>"
        for r in rows
    ]) or "<tr><td colspan='8'>No brews yet.</td></tr>"
    return f"""<html><head><title>ASTAR Coffee</title>
<style>
body{{font-family:monospace;background:#111;color:#0f0;padding:20px}}
table{{border-collapse:collapse;width:100%}}
td,th{{border:1px solid #333;padding:6px 10px}}
th{{background:#1a1a1a}}
h2{{color:#fff}}
</style></head><body>
<h2>ASTAR Coffee Experiment</h2>
<p style="color:#555">Auto-refresh: <a href="/" style="color:#0f0">reload</a></p>
<table>
<tr><th>ID</th><th>Time</th><th>Room</th><th>Temp</th>
<th>Humidity</th><th>TDS%</th><th>Output</th><th>Yield%</th></tr>
{rows_html}
</table>
</body></html>"""

if __name__ == "__main__":
    init_db()
    print("")
    print("=== ASTAR Flask Server ===")
    print("Dashboard: http://localhost:5000")
    print("Waiting for ESP32...")
    print("")
    app.run(host="0.0.0.0", port=5000, debug=False)