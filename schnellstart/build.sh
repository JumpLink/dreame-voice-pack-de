#!/usr/bin/env bash
# Render the German Valetudo quick start guide for the Z10 Pro:
#   karten.pdf       two cards, 208 x 138 mm, the size of the Dreame original
#   faltkarte-a4.pdf one A4 sheet, folded across the middle: page 1 is the
#                    outside (both cards, the back one upside down), page 2
#                    the inside. Print both sides with a long-edge flip.
set -euo pipefail
cd "$(dirname "$0")"
chrome=${CHROME:-google-chrome}
python3 -I compose.py src/schnellstart.html src/innen.html src/faltkarte.html
for name in schnellstart:karten faltkarte:faltkarte-a4; do
  "$chrome" --headless --disable-gpu --no-pdf-header-footer \
    --print-to-pdf="$PWD/${name#*:}.pdf" "file://$PWD/src/${name%%:*}.html" 2>/dev/null
done
ls -l karten.pdf faltkarte-a4.pdf
