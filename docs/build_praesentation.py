# Erzeugt Praesentation.pdf aus docs/praesentation.html (Edge/Chrome headless, 16:9).
# Aufruf: python docs/build_praesentation.py
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "docs" / "praesentation.html"
OUT = ROOT / "Praesentation.pdf"
BROWSERS = [
    pathlib.Path(r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"),
    pathlib.Path(r"C:\Program Files\Google\Chrome\Application\chrome.exe"),
]

browser = next((b for b in BROWSERS if b.exists()), None)
if browser is None:
    raise SystemExit("Edge oder Chrome nicht gefunden")
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run([str(browser), "--headless", "--disable-gpu", "--no-pdf-header-footer",
                    f"--user-data-dir={pathlib.Path(tmp) / 'profile'}", f"--print-to-pdf={OUT}", SRC.as_uri()],
                   check=True, timeout=120)
print(OUT)
