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
/* Tufte-Stil (Serifenschrift, Buchsatz-Tabellen, Abbildungen mit Unterschrift), aber ohne Randspalte: volle Satzbreite */
@page { size: A4; margin: 20mm 18mm 20mm 18mm;
  @top-left { content: "Modul EPP, HS 2026"; width: 50%; vertical-align: bottom; padding-bottom: 3pt; border-bottom: 0.5pt solid #999; font: italic 8.5pt "Palatino Linotype", Palatino, Georgia, serif; color: #555; }
  @top-right { content: "Felix Kaufmann, Jan Vogel, Tom Walker"; text-align: right; width: 50%; vertical-align: bottom; padding-bottom: 3pt; border-bottom: 0.5pt solid #999; font: italic 8.5pt "Palatino Linotype", Palatino, Georgia, serif; color: #555; }
  @bottom-left { content: "Stand 09.12.2026"; width: 50%; vertical-align: top; padding-top: 3pt; border-top: 0.5pt solid #999; font: 8.5pt "Palatino Linotype", Palatino, Georgia, serif; color: #555; }
  @bottom-right { content: "Seite " counter(page) " von " counter(pages); text-align: right; width: 50%; vertical-align: top; padding-top: 3pt; border-top: 0.5pt solid #999; font: 8.5pt "Palatino Linotype", Palatino, Georgia, serif; color: #555; } }
body { font-family: "Palatino Linotype", "Book Antiqua", Palatino, Georgia, serif; font-size: 10pt; line-height: 1.45;
       color: #111; font-variant-numeric: oldstyle-nums; hyphens: auto; }
h1 { font-weight: 400; font-size: 22pt; line-height: 1.15; margin: 0 0 4pt; }
h2 { font-weight: 400; font-style: italic; font-size: 14pt; margin: 18pt 0 4pt; break-after: avoid; }
h3 { font-weight: 400; font-style: italic; font-size: 11.5pt; margin: 12pt 0 3pt; break-after: avoid; }
p, li { margin: 4pt 0; }
ol, ul { padding-left: 16pt; }
strong { font-weight: 600; }
table { border-collapse: collapse; width: 100%; margin: 8pt 0 10pt; font-size: 8.5pt; line-height: 1.3;
        font-variant-numeric: lining-nums tabular-nums; border-top: 1.2px solid #111; border-bottom: 1.2px solid #111; }
thead th { border-bottom: 0.6px solid #111; font-weight: 600; }
th, td { padding: 1.8pt 6pt 1.8pt 0; vertical-align: top; text-align: left; }
tr { break-inside: avoid; }
code { font-family: Consolas, "Courier New", monospace; font-size: 0.85em; }
pre { font-size: 8pt; white-space: pre-wrap; break-inside: avoid; margin-left: 12pt; }
figure { margin: 10pt 0 12pt; break-inside: avoid; }
figure img { width: 100%; display: block; }
figure.pair { display: flex; flex-wrap: wrap; gap: 8pt; justify-content: center; }
table.check td:first-child { width: 24%; }
table.tried td:first-child { width: 36%; }
figure.pair img { width: 55mm; height: 55mm; }
figcaption { flex-basis: 100%; text-align: center; font-size: 8.5pt; line-height: 1.3; color: #555; margin-top: 4pt; }
@page wide { size: A4 landscape; margin: 12mm; }
table.wide { page: wide; font-size: 7pt; }
table.wide td:nth-child(1), table.wide td:nth-child(2), table.wide td:nth-child(4), table.wide td:nth-child(8), table.wide td:nth-child(10), table.wide td:nth-child(11) { white-space: nowrap; }
hr { display: none; }
"""


def main() -> None:
    body = markdown.markdown(SRC.read_text(encoding="utf-8"),
                             extensions=["tables", "fenced_code", "sane_lists"])
    # Tabellen mit vielen Spalten (Abschnitt 4) auf eigene Querformat-Seiten
    def mark_wide(m):
        head = m.group(0).split("</thead>")[0]
        return m.group(0).replace("<table>", '<table class="wide">', 1) if head.count("<th") >= 10 else m.group(0)
    body = re.sub(r"<table>.*?</table>", mark_wide, body, flags=re.S)
    # Tabelle "Gleiche Funktion": breitere erste Spalte
    body = re.sub(r"<table>(\s*<thead>\s*<tr>\s*<th>Prüfpunkt)", r'<table class="check">\1', body)
    # Tabelle "Geprueft und verworfen": ebenfalls breitere erste Spalte
    body = re.sub(r"<table>(\s*<thead>\s*<tr>\s*<th>Versuch)", r'<table class="tried">\1', body)
    # Bild allein im Absatz -> Abbildung mit Unterschrift (Alt-Text)
    body = re.sub(r'<p><img alt="([^"]*)" src="([^"]*)" ?/?></p>',
                  r'<figure><img src="\2" alt="\1"><figcaption>\1</figcaption></figure>', body)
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
