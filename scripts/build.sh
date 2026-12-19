#!/usr/bin/env bash
# Turn the generated speech in audio/ into the voice pack Valetudo installs:
# mono Ogg Vorbis files named <id>.ogg, packed flat into voice.tar.gz.
# The archive is reproducible (sorted, fixed mtime and owner, gzip -n), so an
# unchanged audio/ gives the same MD5 and the README stays correct.
set -euo pipefail

cd "$(dirname "$0")/.."
# PACK=kichersaugerin builds the female pack in its own folder.
cd "${PACK:-.}"

rate=22050
rm -rf ogg
mkdir -p ogg

shopt -s nullglob
inputs=(audio/*.mp3 audio/*.wav)
if [ ${#inputs[@]} -eq 0 ]; then
  echo "no audio in audio/ -- run scripts/generate.sh first" >&2
  exit 1
fi

for src in "${inputs[@]}"; do
  name=$(basename "${src%.*}")
  # A short lead-in keeps the robot's amplifier from clipping the first syllable.
  ffmpeg -hide_banner -loglevel error -y -i "$src" \
    -af "adelay=150:all=1,loudnorm=I=-14:TP=-1.5:LRA=11" \
    -ac 1 -ar "$rate" -c:a libvorbis -q:a 5 "ogg/$name.ogg"
done

# An id with variants also ships its first take as <id>-1.ogg, so the shuffle
# script on the robot can point <id>.ogg at any variant without losing one.
for v in ogg/*-2.ogg; do
  id=$(basename "$v" -2.ogg)
  cp "ogg/$id.ogg" "ogg/$id-1.ogg"
done

(cd ogg && tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner -cf - *.ogg) \
  | gzip -n -9 > voice.tar.gz

md5sum voice.tar.gz | cut -d' ' -f1 > HASH.txt
stat -c %s voice.tar.gz > SIZE.txt

echo "files: $(ls ogg | wc -l)"
echo "hash:  $(cat HASH.txt)"
echo "size:  $(cat SIZE.txt) bytes"
