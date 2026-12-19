#!/usr/bin/env bash
# Generate audio for every line of sayings.txt with the ElevenLabs API.
# Use this to rebuild the pack with your own voice:
#
#   ELEVENLABS_API_KEY=... ELEVENLABS_VOICE_ID=... [PACK=kichersaugerin] scripts/generate.sh [name ...]
#
# The first line of an id becomes audio/<id>.mp3, every repeated line a variant
# audio/<id>-<n>.mp3 (n = 2, 3, ...). Without names it generates every file that
# is missing; with names (e.g. 41 7-3) it regenerates exactly those. Existing
# files are kept, so a bad take is fixed by deleting it or naming it.
set -euo pipefail

cd "$(dirname "$0")/.."
# PACK=kichersaugerin builds the female pack in its own folder.
cd "${PACK:-.}"

: "${ELEVENLABS_API_KEY:?set ELEVENLABS_API_KEY}"
: "${ELEVENLABS_VOICE_ID:?set ELEVENLABS_VOICE_ID}"
model="${ELEVENLABS_MODEL:-eleven_v4}"

mkdir -p audio

wanted=" $* "
declare -A seen
grep -v '^#' sayings.txt | while IFS='|' read -r id _situation text; do
  [ -n "$id" ] || continue
  n=$(( ${seen[$id]:-0} + 1 ))
  seen[$id]=$n
  name=$id
  [ "$n" -eq 1 ] || name="$id-$n"
  if [ $# -gt 0 ]; then
    [[ "$wanted" == *" $name "* ]] || continue
  elif [ -f "audio/$name.mp3" ]; then
    continue
  fi
  echo "$name: $text"
  jq -n --arg text "$text" --arg model "$model" \
    '{text: $text, model_id: $model, language_code: "de"}' \
    | curl -sSf -X POST \
        "https://api.elevenlabs.io/v1/text-to-speech/${ELEVENLABS_VOICE_ID}?output_format=mp3_44100_128" \
        -H "xi-api-key: ${ELEVENLABS_API_KEY}" \
        -H "Content-Type: application/json" \
        --data-binary @- \
        -o "audio/$name.mp3"
done
