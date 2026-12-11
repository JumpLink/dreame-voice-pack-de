# AGENTS.md

Public voice pack for Dreame robot vacuums under Valetudo. Everything here is public: no robot
addresses, no API keys, nothing about the household.

- `sayings.txt` is the source of truth: `id|situation|German text`. Ids are fixed by the Dreame
  firmware (list: Findus23/voice_pack_dreame `sound_list.csv`); never renumber.
- Audio tags in the text stay English (`[giggles]`, `[snores]`): ElevenLabs v3 reads them as
  directions. Every error line must still say what is wrong and what to do.
- `audio/` holds the raw ElevenLabs takes, `ogg/` + `voice.tar.gz` + `HASH.txt` + `SIZE.txt` are
  built by `scripts/build.sh`. Rebuild and commit all of them together, or the hash in Valetudo
  stops matching.
- Generation goes through the ElevenLabs MCP (voice "Dreame Z10 Pro 2") or `scripts/generate.sh`;
  save each take as `audio/<id>.mp3`.
