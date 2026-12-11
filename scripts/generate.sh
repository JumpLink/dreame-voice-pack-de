#!/usr/bin/env bash
# Generate audio/<id>.mp3 for every line of sayings.txt with the ElevenLabs API.
# Use this to rebuild the pack with your own voice:
#
#   ELEVENLABS_API_KEY=... ELEVENLABS_VOICE_ID=... scripts/generate.sh [id ...]
#
# Without ids it generates every line that has no audio yet; with ids it
# regenerates exactly those. Existing files are kept, so a bad take is fixed by
# deleting it (or naming its id) and running again.
set -euo pipefail

cd "$(dirname "$0")/.."

: "${ELEVENLABS_API_KEY:?set ELEVENLABS_API_KEY}"
: "${ELEVENLABS_VOICE_ID:?set ELEVENLABS_VOICE_ID}"
model="${ELEVENLABS_MODEL:-eleven_v3}"

mkdir -p audio

wanted=" $* "
grep -v '^#' sayings.txt | while IFS='|' read -r id _situation text; do
  [ -n "$id" ] || continue
  if [ $# -gt 0 ]; then
    [[ "$wanted" == *" $id "* ]] || continue
  elif [ -f "audio/$id.mp3" ]; then
    continue
  fi
  echo "$id: $text"
  jq -n --arg text "$text" --arg model "$model" \
    '{text: $text, model_id: $model, language_code: "de"}' \
    | curl -sSf -X POST \
        "https://api.elevenlabs.io/v1/text-to-speech/${ELEVENLABS_VOICE_ID}?output_format=mp3_44100_128" \
        -H "xi-api-key: ${ELEVENLABS_API_KEY}" \
        -H "Content-Type: application/json" \
        --data-binary @- \
        -o "audio/$id.mp3"
done
