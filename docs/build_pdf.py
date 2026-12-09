# Erzeugt Laborjournal.pdf aus Laborjournal.md (Markdown -> HTML -> PDF ueber Edge/Chrome headless).
# Aufruf: python docs/build_pdf.py   (braucht: pip install markdown)
import pathlib
import subprocess
import tempfile
import re
import markdown

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "Laborjournal.md"
OUT = ROOT / "Laborjournal.pdf"
BROWSERS = [
    pathlib.Path(r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"),
    pathlib.Path(r"C:\Program Files\Google\Chrome\Application\chrome.exe"),
]

CSS = """
@page { size: A4; margin: 14mm 12mm 16mm 12mm; }
body { font-family: "Segoe UI", Arial, sans-serif; font-size: 9.5pt; line-height: 1.4; color: #1f1f1f; }
h1 { font-size: 18pt; margin: 0 0 6pt; }
h2 { font-size: 13.5pt; margin: 16pt 0 6pt; border-bottom: 1px solid #ccc; padding-bottom: 2pt; break-after: avoid; }
h3 { font-size: 11pt; margin: 12pt 0 4pt; break-after: avoid; }
p, li { margin: 3pt 0; }
table { border-collapse: collapse; width: 100%; margin: 6pt 0 8pt; font-size: 7.5pt; break-inside: auto; }
th, td { border: 1px solid #c8c8c8; padding: 2pt 3pt; vertical-align: top; text-align: left; overflow-wrap: anywhere; }
th { background: #f0f0f0; }
tr { break-inside: avoid; }
code { font-family: Consolas, monospace; font-size: 8pt; background: #f4f4f4; padding: 0 2px; overflow-wrap: anywhere; }
pre { background: #f4f4f4; padding: 5pt; font-size: 8pt; white-space: pre-wrap; break-inside: avoid; }
pre code { background: none; padding: 0; }
img { max-width: 100%; break-inside: avoid; }
@page wide { size: A4 landscape; margin: 10mm; }
table.wide { page: wide; font-size: 7pt; }
table.wide td:nth-child(1), table.wide td:nth-child(2), table.wide td:nth-child(4), table.wide td:nth-child(8), table.wide td:nth-child(10), table.wide td:nth-child(11) { white-space: nowrap; overflow-wrap: normal; }
hr { border: none; border-top: 1px solid #ddd; margin: 10pt 0; }
"""


def main() -> None:
    body = markdown.markdown(SRC.read_text(encoding="utf-8"),
                             extensions=["tables", "fenced_code", "sane_lists"])
    # Tabellen mit vielen Spalten (Abschnitt 4) auf eigene Querformat-Seiten
    def mark_wide(m):
        head = m.group(0).split("</thead>")[0]
        return m.group(0).replace("<table>", '<table class="wide">', 1) if head.count("<th") >= 10 else m.group(0)
    body = re.sub(r"<table>.*?</table>", mark_wide, body, flags=re.S)
    html = (f'<!DOCTYPE html><html lang="de"><head><meta charset="utf-8">'
            f'<base href="{ROOT.as_uri()}/"><title>Laborjournal EPP Power</title>'
            f"<style>{CSS}</style></head><body>{body}</body></html>")
    browser = next((b for b in BROWSERS if b.exists()), None)
    if browser is None:
        raise SystemExit("Edge oder Chrome nicht gefunden")
    with tempfile.TemporaryDirectory() as tmp:
        page = pathlib.Path(tmp) / "Laborjournal.html"
        page.write_text(html, encoding="utf-8")
        subprocess.run([str(browser), "--headless", "--disable-gpu", "--no-pdf-header-footer",
                        f"--user-data-dir={tmp}\\profile",
                        f"--print-to-pdf={OUT}", page.as_uri()], check=True, timeout=120)
    print(OUT)


if __name__ == "__main__":
    main()
