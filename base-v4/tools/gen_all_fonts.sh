#!/bin/sh
# Regenerates every embedded font. Needs: python3, freetype-py, Noto fonts (fonts-noto-core).
set -e
N=${NOTO_DIR:-/usr/share/fonts/truetype/noto}
cd "$(dirname "$0")/.."
for px in 16 20 24 32; do
  case $px in 16) G=0.75; M=1.6;; 20) G=0.85; M=1.4;; *) G=1.0; M=1.15;; esac
  python3 tools/gen_font.py --ttf $N/NotoSansArabic-Regular.ttf --px $px --set arabic --gamma $G --mark-boost $M \
     --name gae_font_ar_$px --license "OFL-1.1 Noto Sans Arabic (c) Google" --out fonts/gae_font_ar_$px.c
  python3 tools/gen_font.py --ttf $N/NotoSans-Regular.ttf --px $px --set latin --gamma $G \
     --name gae_font_lat_$px --license "OFL-1.1 Noto Sans (c) Google" --out fonts/gae_font_lat_$px.c
done
