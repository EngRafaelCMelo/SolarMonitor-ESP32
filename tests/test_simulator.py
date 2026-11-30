import importlib.util
import json
import threading
from http.server import ThreadingHTTPServer
from pathlib import Path
from urllib.request import Request, urlopen

import pytest

MODULE = Path(__file__).resolve().parents[1] / "simulator" / "server.py"
spec = importlib.util.spec_from_file_location("solar_simulator", MODULE)
sim = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sim)


@pytest.fixture(autouse=True)
def clean_state(tmp_path, monkeypatch):
    with sim.STATE["lock"]:
        sim.STATE.update(mode="simulation", sim=sim.DEFAULT_SIM.copy(), calibration={"voltage_gain": 1, "voltage_offset": 0, "current_gain": 1, "current_offset": 0, "shunt_ohms": .1, "filter_window": 5, "nominal_power_w": 20, "panel_area_m2": 0}, sequence=0, phase=.72, started=0., last_mono=None, last_gen=None, last_batt=None, generated=0., charged=0., discharged=0., latest=None, samples=[], events=[])
    monkeypatch.setattr(sim, "DATA", tmp_path)
    monkeypatch.setattr(sim, "CSV", tmp_path / "telemetry.csv")
    monkeypatch.setattr(sim, "CSV_REAL", tmp_path / "telemetry_real.csv")
    monkeypatch.setattr(sim, "SETTINGS", tmp_path / "settings.json")


def test_simulation_has_coherent_nonnegative_generation_and_identity():
    sample = sim.update_sample(now=100.)
    assert sample["source"] == "simulation"
    assert sample["valid"] is True
    assert sample["pv"]["voltage_v"] >= 0
    assert sample["pv"]["current_a"] >= 0
    assert sample["pv"]["power_w"] == pytest.approx(sample["pv"]["voltage_v"] * sample["pv"]["current_a"])
    assert sample["load"]["state"] == "simulated"


def test_real_mode_never_returns_synthetic_measurements():
    sim.STATE["mode"] = "real"
    sample = sim.update_sample(now=50.)
    assert sample["source"] == "real"
    assert sample["valid"] is False
    assert sample["pv"]["power_w"] is None
    assert sample["sensors"]["ina219_panel"] is False
    assert not sim.CSV.exists()
    assert sim.CSV_REAL.exists()


def test_invalid_sensor_sample_does_not_integrate_gap():
    sim.STATE["sim"].update(irradiance_w_m2=1000, load_w=0)
    first = sim.update_sample(now=10.)
    sim.STATE["sim"]["sensor_fault"] = True
    sim.update_sample(now=20.)
    after_fault = sim.STATE["generated"]
    sim.STATE["sim"]["sensor_fault"] = False
    sim.update_sample(now=30.)
    assert sim.STATE["generated"] == pytest.approx(after_fault)
    sim.update_sample(now=30.25)
    assert sim.STATE["generated"] >= after_fault
    assert first["source"] == "simulation"


def test_simulation_csv_marks_source_and_invalidity():
    sim.update_sample(now=1.)
    sim.STATE["sim"]["sensor_fault"] = True
    sim.update_sample(now=1.25)
    lines = sim.CSV.read_text().splitlines()
    assert lines[0].startswith("sequence,timestamp,monotonic_s,source,valid,")
    assert ",simulation,true," in lines[1]
    assert ",simulation,false," in lines[2]


def test_http_api_status_telemetry_config_export_and_validation():
    server = ThreadingHTTPServer(("127.0.0.1", 0), sim.Handler)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    base = f"http://127.0.0.1:{server.server_address[1]}"
    try:
        sim.update_sample(now=5.)
        with urlopen(base + "/api/v1/status") as r:
            assert json.load(r)["firmware"] == "dev-simulator"
        with urlopen(base + "/api/v1/telemetry") as r:
            assert json.load(r)["source"] == "simulation"
        req = Request(base + "/api/v1/simulation", data=json.dumps({"irradiance_w_m2": 1200}).encode(), method="PUT", headers={"Content-Type": "application/json"})
        with urlopen(req) as r:
            assert json.load(r)["saved"] is True
        bad = Request(base + "/api/v1/simulation", data=b'{"irradiance_w_m2":9999}', method="PUT", headers={"Content-Type": "application/json"})
        with pytest.raises(Exception):
            urlopen(bad)
        with urlopen(base + "/api/v1/export") as r:
            assert b"simulation" in r.read()
        assert sim.SETTINGS.exists()
    finally:
        server.shutdown()
        server.server_close()
        thread.join(timeout=2)


def test_offline_dashboard_assets_are_local_and_available():
    for name in ("index.html", "app.js", "style.css"):
        assert (sim.WEB / name).is_file()
    html = (sim.WEB / "index.html").read_text(encoding="utf-8")
    assert "https://" not in html
    assert "/app.js" in html and "/style.css" in html
