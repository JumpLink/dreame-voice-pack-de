import re, sys
src, inner, out = sys.argv[1:4]
html = open(src, encoding="utf-8").read()
style = re.search(r"<style>(.*?)</style>", html, re.S).group(1)
cards = re.findall(r"<section class=\"page\">.*?</section>", html, re.S)
inside = re.findall(r"<section class=\"page\">.*?</section>", open(inner, encoding="utf-8").read(), re.S)
style = style.replace("@page { size: 208mm 138mm; margin: 0; }", "@page { size: A4; margin: 0; }")
style = style.replace("page-break-after: always; ", "").replace(".page:last-child { page-break-after: auto; }", "")
style += """
.sheet { width: 210mm; height: 297mm; display: flex; flex-direction: column; page-break-after: always; }
.sheet:last-child { page-break-after: auto; }
.panel { width: 210mm; height: 148.5mm; display: flex; align-items: center; justify-content: center; }
.rot { transform: rotate(180deg); }
table.care { width: 100%; border-collapse: collapse; font-size: 6.8pt; }
table.care th { text-align: left; color: var(--blue); font-weight: 600; border-bottom: 0.3mm solid var(--blue); padding: 0.6mm 1mm; }
table.care td { border-bottom: 0.2mm solid #ccc; padding: 0.8mm 1mm; vertical-align: top; }
table.care td:first-child { font-weight: 600; white-space: nowrap; }
table.care td:last-child { white-space: nowrap; }
dl.help { padding-left: 7.6mm; }
.hint { margin-top: 1.5mm; font-size: 6.6pt; }
dl.help dt { font-weight: 700; margin-top: 1.6mm; }
dl.help dd { margin: 0.3mm 0 0; }
.lines .line { border-bottom: 0.25mm solid #999; height: 8mm; display: flex; align-items: flex-end; gap: 1.5mm; padding-bottom: 0.6mm; }
.lines .line span { color: #555; }
"""
out_html = f"""<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8"><title>Dreame Z10 Pro – Faltkarte</title>
<style>{style}</style></head><body>
<div class="sheet">
  <div class="panel rot">{cards[1]}</div>
  <div class="panel">{cards[0]}</div>
</div>
<div class="sheet">
  <div class="panel">{inside[0]}</div>
  <div class="panel">{inside[1]}</div>
</div>
</body></html>
"""
open(out, "w", encoding="utf-8").write(out_html)
