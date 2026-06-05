from flask import Flask, send_from_directory
from flask_sock import Sock
from flask_cors import CORS
import json

app = Flask(__name__, static_folder='data', static_url_path='')
CORS(app)
sock = Sock(app)

# Data sensor terakhir
sensor_data = {
    "gyro": {"gyroX": "0", "gyroY": "0", "gyroZ": "0"},
    "acc":  {"accX": "0", "accY": "0", "accZ": "0"},
    "temp": "0"
}

# Daftar browser yang sedang terhubung
browser_clients = set()

# Flag reset
reset_flags = {"resetX": False, "resetY": False, "resetZ": False}

# ── Halaman utama ──────────────────────────────────────────
@app.route('/')
def index():
    return send_from_directory('data', 'index.html')

# ── WebSocket: ESP32 → Flask ───────────────────────────────
@sock.route('/ws-esp32')
def ws_esp32(ws):
    print("ESP32 terhubung via WebSocket!")
    while True:
        try:
            # Terima data dari ESP32
            raw = ws.receive()
            if raw is None:
                break

            data = json.loads(raw)

            # Simpan data sensor
            if 'gyroX' in data:
                sensor_data['gyro'] = {
                    "gyroX": data.get('gyroX', '0'),
                    "gyroY": data.get('gyroY', '0'),
                    "gyroZ": data.get('gyroZ', '0')
                }
            if 'accX' in data:
                sensor_data['acc'] = {
                    "accX": data.get('accX', '0'),
                    "accY": data.get('accY', '0'),
                    "accZ": data.get('accZ', '0')
                }
            if 'temperature' in data:
                sensor_data['temp'] = data.get('temperature', '0')

            # Kirim flag reset ke ESP32
            response = {
                "resetX": reset_flags["resetX"],
                "resetY": reset_flags["resetY"],
                "resetZ": reset_flags["resetZ"]
            }
            reset_flags["resetX"] = False
            reset_flags["resetY"] = False
            reset_flags["resetZ"] = False
            ws.send(json.dumps(response))

            # Broadcast ke semua browser yang terhubung
            dead = set()
            for client in browser_clients:
                try:
                    client.send(json.dumps(sensor_data))
                except:
                    dead.add(client)
            browser_clients.difference_update(dead)

        except Exception as e:
            print(f"ESP32 terputus: {e}")
            break

    print("ESP32 disconnected.")

# ── WebSocket: Flask → Browser ─────────────────────────────
@sock.route('/ws-browser')
def ws_browser(ws):
    print("Browser terhubung via WebSocket!")
    browser_clients.add(ws)
    try:
        while True:
            # Tetap hidup, tunggu pesan dari browser (misal reset)
            msg = ws.receive()
            if msg is None:
                break
    except:
        pass
    finally:
        browser_clients.discard(ws)
        print("Browser disconnected.")

# ── Reset dari browser (tetap pakai HTTP GET) ─────────────
@app.route('/reset')
def reset_all():
    reset_flags["resetX"] = True
    reset_flags["resetY"] = True
    reset_flags["resetZ"] = True
    return "OK", 200

@app.route('/resetX')
def reset_x():
    reset_flags["resetX"] = True
    return "OK", 200

@app.route('/resetY')
def reset_y():
    reset_flags["resetY"] = True
    return "OK", 200

@app.route('/resetZ')
def reset_z():
    reset_flags["resetZ"] = True
    return "OK", 200

# ── Jalankan ───────────────────────────────────────────────
if __name__ == '__main__':
    print("Flask WebSocket server berjalan di http://0.0.0.0:5000")
    app.run(host='0.0.0.0', port=5000, debug=False)