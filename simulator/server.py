#!/usr/bin/env python3
"""Local development simulator exposing the ESP32 REST contract (stdlib only)."""
from __future__ import annotations
import argparse, csv, json, math, os, random, threading, time
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "simulator" / "data"
CSV = DATA / "telemetry_simulation.csv"
CSV_REAL = DATA / "telemetry_real.csv"
SETTINGS = DATA / "settings.json"
WEB = ROOT / "web"
FIELDS = ["sequence", "timestamp", "monotonic_s", "source", "valid", "pv_voltage_v", "pv_current_a", "pv_power_w", "battery_voltage_v", "battery_current_a", "battery_power_w", "panel_temp_c", "ambient_temp_c", "generated_wh", "charged_wh", "discharged_wh"]
DEFAULT_SIM = {"irradiance_w_m2": 800.0, "ambient_c": 25.0, "load_w": 8.0, "battery_soc": .65, "shade": False, "sensor_fault": False, "seed": 12345}
STATE = {"mode": "simulation", "sim": DEFAULT_SIM.copy(), "calibration": {"voltage_gain": 1, "voltage_offset": 0, "current_gain": 1, "current_offset": 0, "shunt_ohms": .1, "filter_window": 5, "nominal_power_w": 20, "panel_area_m2": 0}, "sequence": 0, "phase": .72, "started": time.monotonic(), "last_mono": None, "last_gen": None, "last_batt": None, "generated": 0., "charged": 0., "discharged": 0., "latest": None, "samples": [], "events": [], "lock": threading.RLock()}
SCENARIOS = {"sunny": (1000, 25, 8, .65, False, False), "cloudy": (350, 22, 8, .65, False, False), "shade": (850, 27, 8, .65, True, False), "night": (0, 19, 8, .65, False, False), "low": (400, 26, 5, .05, False, False), "load": (700, 28, 80, .5, False, False), "hot": (1100, 60, 8, .65, False, False), "fault": (800, 25, 8, .65, False, True)}

def _settings_load():
    DATA.mkdir(parents=True, exist_ok=True)
    try:
        saved = json.loads(SETTINGS.read_text(encoding="utf-8"))
        STATE["mode"] = saved.get("mode", "simulation")
        STATE["sim"].update(saved.get("sim", {}))
        STATE["calibration"].update(saved.get("calibration", {}))
    except (OSError, ValueError):
        pass

def _settings_save():
    DATA.mkdir(parents=True, exist_ok=True)
    tmp = SETTINGS.with_suffix(".tmp")
    tmp.write_text(json.dumps({k: STATE[k] for k in ("mode", "sim", "calibration")}, indent=2), encoding="utf-8")
    tmp.replace(SETTINGS)

def update_sample(now=None):
    """Advance one deterministic simulation step; return an independent sample."""
    now = time.monotonic() if now is None else now
    with STATE["lock"]:
        cfg = STATE["sim"]
        dt = .25 if STATE["last_mono"] is None else max(.01, min(2., now - STATE["last_mono"]))
        if STATE["mode"] == "real":
            STATE["last_gen"] = STATE["last_batt"] = None
            STATE["last_mono"] = now
            STATE["sequence"] += 1
            sample = {"source": "real", "valid": False, "time_valid": True,
                      "timestamp": datetime.now(timezone.utc).isoformat(timespec="milliseconds").replace("+00:00", "Z"),
                      "sequence": STATE["sequence"], "monotonic_us": int(now * 1e6), "uptime_s": now - STATE["started"],
                      "pv": {"voltage_v": None, "current_a": None, "power_w": None},
                      "battery": {"voltage_v": None, "current_a": None, "power_w": None},
                      "temperature": {"panel_c": None, "ambient_c": None},
                      "energy": {"generated_wh": STATE["generated"], "charged_wh": STATE["charged"], "discharged_wh": STATE["discharged"]},
                      "load": {"state": "unavailable", "power_w": None},
                      "sensors": {"ina219_panel": False, "ina219_battery": False, "ds18b20": False, "ds3231": False}}
            STATE["latest"] = sample
            STATE["samples"].append(sample)
            STATE["samples"] = STATE["samples"][-1000:]
            _append_csv(sample)
            return sample
        STATE["phase"] = (STATE["phase"] + dt / 180.) % (2 * math.pi)
        daylight = max(0., math.sin(STATE["phase"]))
        clouds = .82 + .18 * math.sin(STATE["phase"] * .23)
        irr = cfg["irradiance_w_m2"] * daylight * clouds * (.42 if cfg["shade"] else 1.)
        temp = cfg["ambient_c"] + 25. * irr / 1000.
        pv_v = 18. * max(0., .94 - .0015 * (temp - 25.)) if irr > 5 else 0.
        pv_w = irr * .012
        pv_i = pv_w / pv_v if pv_v > 0 else 0.
        batt_v = 11.2 + cfg["battery_soc"] * 1.4
        batt_w = pv_w - cfg["load_w"]
        batt_i = batt_w / batt_v
        if cfg["sensor_fault"]:
            valid = False
        else:
            valid = True
            if STATE["last_gen"] is not None and STATE["last_batt"] is not None:
                hours = (now - STATE["last_mono"]) / 3600.
                STATE["generated"] += (STATE["last_gen"] + pv_w) * .5 * hours
                STATE["charged"] += (max(0., STATE["last_batt"]) + max(0., batt_w)) * .5 * hours
                STATE["discharged"] += (max(0., -STATE["last_batt"]) + max(0., -batt_w)) * .5 * hours
            STATE["last_gen"], STATE["last_batt"] = pv_w, batt_w
            cfg["battery_soc"] = min(1., max(0., cfg["battery_soc"] + batt_w / batt_v * dt / 3600.))
        if not valid:
            STATE["last_gen"] = STATE["last_batt"] = None
        STATE["last_mono"] = now
        STATE["sequence"] += 1
        sample = {"source": STATE["mode"], "valid": valid, "time_valid": True,
                  "timestamp": datetime.now(timezone.utc).isoformat(timespec="milliseconds").replace("+00:00", "Z"),
                  "sequence": STATE["sequence"], "monotonic_us": int(now * 1e6), "uptime_s": now - STATE["started"],
                  "pv": {"voltage_v": pv_v, "current_a": pv_i, "power_w": pv_w},
                  "battery": {"voltage_v": batt_v, "current_a": batt_i, "power_w": batt_w},
                  "temperature": {"panel_c": temp, "ambient_c": cfg["ambient_c"]},
                  "energy": {"generated_wh": STATE["generated"], "charged_wh": STATE["charged"], "discharged_wh": STATE["discharged"]},
                  "load": {"state": "simulated", "power_w": cfg["load_w"]},
                  "sensors": {"ina219_panel": valid, "ina219_battery": valid, "ds18b20": valid, "ds3231": False}}
        STATE["latest"] = sample
        STATE["samples"].append(sample)
        STATE["samples"] = STATE["samples"][-1000:]
        _append_csv(sample)
        return sample

def _append_csv(s):
    DATA.mkdir(parents=True, exist_ok=True)
    path = CSV if s["source"] == "simulation" else CSV_REAL
    new = not path.exists()
    with path.open("a", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=FIELDS)
        if new: w.writeheader()
        w.writerow({"sequence": s["sequence"], "timestamp": s["timestamp"], "monotonic_s": f'{s["monotonic_us"] / 1e6:.6f}', "source": s["source"], "valid": str(s["valid"]).lower(), "pv_voltage_v": s["pv"]["voltage_v"], "pv_current_a": s["pv"]["current_a"], "pv_power_w": s["pv"]["power_w"], "battery_voltage_v": s["battery"]["voltage_v"], "battery_current_a": s["battery"]["current_a"], "battery_power_w": s["battery"]["power_w"], "panel_temp_c": s["temperature"]["panel_c"], "ambient_temp_c": s["temperature"]["ambient_c"], "generated_wh": s["energy"]["generated_wh"], "charged_wh": s["energy"]["charged_wh"], "discharged_wh": s["energy"]["discharged_wh"]})

class Handler(BaseHTTPRequestHandler):
    server_version = "SolarMonitorDev/0.1"
    def log_message(self, fmt, *args): print("[%s] %s" % (self.log_date_time_string(), fmt % args))
    def _send(self, status, body, ctype="application/json", headers=None):
        raw = body.encode() if isinstance(body, str) else body
        self.send_response(status); self.send_header("Content-Type", ctype); self.send_header("Content-Length", str(len(raw))); self.send_header("Cache-Control", "no-store")
        for k,v in (headers or {}).items(): self.send_header(k,v)
        self.end_headers(); self.wfile.write(raw)
    def _json(self, obj, status=200): self._send(status, json.dumps(obj, separators=(",", ":")))
    def _body(self):
        n = int(self.headers.get("Content-Length", "0"))
        if n <= 0 or n > 8192: raise ValueError("body length must be 1..8192")
        return json.loads(self.rfile.read(n))
    def do_GET(self):
        path = urlparse(self.path).path
        if path == "/" or path == "/index.html": return self._send(200, (WEB/"index.html").read_text(encoding="utf-8"), "text/html; charset=utf-8")
        if path == "/app.js": return self._send(200, (WEB/"app.js").read_text(encoding="utf-8"), "text/javascript; charset=utf-8")
        if path == "/style.css": return self._send(200, (WEB/"style.css").read_text(encoding="utf-8"), "text/css; charset=utf-8")
        if path == "/api/v1/telemetry":
            with STATE["lock"]: s = STATE["latest"]
            return self._json(s or update_sample())
        if path == "/api/v1/status": return self._json({"firmware":"dev-simulator","platform":"computador","mode":STATE["mode"],"wifi":"not-applicable","mqtt":"not-configured","fs":"CSV local","uptime_s":time.monotonic()-STATE["started"],"sample_count":STATE["sequence"]})
        if path == "/api/v1/config" or path == "/api/v1/calibration": return self._json(STATE["calibration"])
        if path == "/api/v1/simulation": return self._json(STATE["sim"])
        if path in ("/api/v1/history", "/api/v1/events", "/api/v1/diagnostics"):
            with STATE["lock"]: rows=list(STATE["samples"])
            return self._json({"items":rows[-100:],"next":None})
        if path == "/api/v1/export":
            selected = CSV if STATE["mode"] == "simulation" else CSV_REAL
            if selected.exists(): return self._send(200,selected.read_bytes(),"text/csv; charset=utf-8",{"Content-Disposition":"attachment; filename="+selected.name})
            return self._send(200, ",".join(FIELDS)+"\n", "text/csv; charset=utf-8")
        return self._json({"error":"not_found","message":"endpoint não encontrado"},404)
    def do_PUT(self):
        path=urlparse(self.path).path
        try: data=self._body()
        except (ValueError,json.JSONDecodeError) as e:return self._json({"error":"invalid_request","message":str(e)},400)
        if path in ("/api/v1/simulation", "/api/v1/config"):
            with STATE["lock"]: candidate=STATE["sim"].copy();candidate.update({k:v for k,v in data.items() if k in DEFAULT_SIM})
            if not (0<=float(candidate["irradiance_w_m2"])<=1400 and -30<=float(candidate["ambient_c"])<=80 and 0<=float(candidate["load_w"])<=1000 and 0<=float(candidate["battery_soc"])<=1):return self._json({"error":"out_of_range"},400)
            with STATE["lock"]:STATE["sim"]=candidate;_settings_save()
            return self._json({"saved":True})
        if path=="/api/v1/mode":
            if data.get("mode") not in ("real","simulation"):return self._json({"error":"invalid_mode"},400)
            with STATE["lock"]:STATE["mode"]=data["mode"];_settings_save()
            return self._json({"mode":STATE["mode"],"restart_required":False})
        if path=="/api/v1/calibration":
            try:
                limits={"voltage_gain":(0,10),"voltage_offset":(-100,100),"current_gain":(0,10),"current_offset":(-100,100),"shunt_ohms":(.001,10),"filter_window":(1,32),"nominal_power_w":(0,10000),"panel_area_m2":(0,100)}
                for k,(lo,hi) in limits.items():
                    if k in data and not lo<=float(data[k])<=hi:raise ValueError(k)
            except (TypeError,ValueError) as e:return self._json({"error":"out_of_range","field":str(e)},400)
            with STATE["lock"]:STATE["calibration"].update(data);_settings_save()
            return self._json({"saved":True,"calibration":STATE["calibration"]})
        return self._json({"error":"not_found"},404)
    def do_POST(self):
        path=urlparse(self.path).path
        try:data=self._body()
        except (ValueError,json.JSONDecodeError) as e:return self._json({"error":"invalid_request","message":str(e)},400)
        if path=="/api/v1/simulation/scenario":
            x=SCENARIOS.get(data.get("scenario"))
            if not x:return self._json({"error":"unknown_scenario"},400)
            irr,amb,load,soc,shade,fault=x
            with STATE["lock"]:STATE["sim"].update(irradiance_w_m2=irr,ambient_c=amb,load_w=load,battery_soc=soc,shade=shade,sensor_fault=fault);_settings_save()
            return self._json({"applied":data["scenario"],"simulation":STATE["sim"]})
        return self._json({"error":"not_found"},404)

def main():
    parser=argparse.ArgumentParser(description="SolarMonitor REST simulator and dashboard")
    parser.add_argument("--host",default="127.0.0.1");parser.add_argument("--port",type=int,default=8000);args=parser.parse_args()
    _settings_load();update_sample()
    def ticker():
        while True:time.sleep(.25);update_sample()
    threading.Thread(target=ticker,daemon=True,name="solar-simulation").start()
    server=ThreadingHTTPServer((args.host,args.port),Handler)
    print(f"SolarMonitor simulator: http://{args.host}:{args.port}/ (Ctrl+C para sair)")
    try:server.serve_forever(poll_interval=.25)
    except KeyboardInterrupt:print("\nEncerrando simulador.")
    finally:server.server_close()
if __name__=="__main__":main()
