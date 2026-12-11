"""Run on Windows with Python 3. Uses an isolated install and a loopback release."""
import hashlib
import http.server
import json
import os
from pathlib import Path
import subprocess
import tempfile
import threading
import zipfile

updater = Path(__file__).resolve().parents[1] / "update-windows.ps1"
tag = "v1.2.3-beta.4"
package = "Halo3ODST-Windows-Portable.zip"


def run(root, api, expected):
    env = dict(os.environ, ODST_UPDATE_API_URL=api, RECOMPLAUNCHER="0", ODST_UPDATE_WEB_URL="")
    result = subprocess.run(
        ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(updater),
         "-InstallDir", str(root), "-CurrentVersion", tag, "-Report", "-Repair", "-Channel", "beta"],
        env=env, timeout=30, capture_output=True, text=True)
    assert result.returncode == expected, (result.returncode, result.stdout, result.stderr)


def test_repair():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp) / "test install"
        (root / "bin").mkdir(parents=True)
        files = {name: name.encode() for name in (
            "Halo3ODST.exe", "SHADER_ABI", "bin/halo3-odst.exe", "bin/update.ps1", "bin/xiso.exe",
            "bin/xex2pe.exe", "bin/shaderpack.exe", "bin/odst_shaders_performance.pack",
            "bin/pipeline_keys.bin", "BUILD_MANIFEST.txt", "recomplauncher.json")}
        files["VERSION"] = tag.encode()
        files["bin/files.sha256"] = ("".join(
            f"{hashlib.sha256(data).hexdigest()}  {name}\n" for name, data in files.items()) + "END\n").encode()
        for name, data in files.items():
            (root / name).write_bytes(data)
        (root / "userdata").mkdir()
        prefs = root / "userdata/halo3_odst.ini"
        prefs.write_bytes(b"keep")
        (root / "Uninstall.exe").write_bytes(b"installed")
        with zipfile.ZipFile(Path(tmp) / package, "w") as archive:
            for name, data in files.items():
                archive.writestr(name, data)
            archive.writestr("userdata/halo3_odst.ini", b"never publish this")
            archive.writestr("portable.txt", b"portable")
        blob = (Path(tmp) / package).read_bytes()
        digest = hashlib.sha256(blob).hexdigest().encode()
        assets = {package: blob, package + ".sha256": b"0" * 64}
        requests = []
        offered = tag

        class Release(http.server.BaseHTTPRequestHandler):
            def do_GET(self):
                requests.append(self.path)
                if self.path == "/release":
                    body = json.dumps({"tag_name": offered, "assets": [
                        {"name": name, "browser_download_url": f"{url}/{name}"} for name in assets
                    ]}).encode()
                else:
                    body = assets[self.path[1:]]
                self.send_response(200)
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

        with http.server.HTTPServer(("127.0.0.1", 0), Release) as server:
            url = f"http://127.0.0.1:{server.server_port}"
            api = url + "/release"
            threading.Thread(target=server.serve_forever, daemon=True).start()
            try:
                run(root, api, 21)
                assert not requests
                game = root / "bin/halo3-odst.exe"
                game.write_bytes(b"bad/halo3-odst.exe")
                (root / "VERSION").unlink()
                offered = "v1.2.3-beta.5"
                run(root, api, 11)
                assert requests == ["/release"]
                offered = tag
                run(root, api, 12)
                assert game.read_bytes() == b"bad/halo3-odst.exe"
                assets[package + ".sha256"] = digest
                run(root, api, 10)
                run(root, api, 21)
                assert game.read_bytes() == files["bin/halo3-odst.exe"]
                assert prefs.read_bytes() == b"keep"
                assert not (root / "portable.txt").exists()
                assert (root / "Uninstall.exe").read_bytes() == b"installed"

                # A portable install must stay portable, including its profiles.
                (root / "Uninstall.exe").unlink()
                (root / "portable.txt").write_bytes(b"keep portable")
                profile = root / "userdata/profiles/catalog.txt"
                profile.parent.mkdir()
                profile.write_bytes(b"Player 1")
                (root / "bin/update.ps1").unlink()
                run(root, api, 10)
                assert (root / "bin/update.ps1").read_bytes() == files["bin/update.ps1"]
                assert (root / "portable.txt").read_bytes() == b"keep portable"
                assert profile.read_bytes() == b"Player 1" and prefs.read_bytes() == b"keep"
            finally:
                server.shutdown()


if __name__ == "__main__":
    test_repair()
    print("Windows package repair checks passed.")
