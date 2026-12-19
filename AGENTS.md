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
- A repeated id in `sayings.txt` is a variant: first line `audio/<id>.mp3`, then `<id>-2.mp3`,
  `<id>-3.mp3`. `build.sh` also ships the first take as `<id>-1.ogg` so
  `robot/kichersauger-shuffle.sh` can rotate `<id>.ogg` among them (only while the robot drives).
- Generation goes through the ElevenLabs MCP (voice "Dreame Z10 Pro 2", model `eleven_v4`, one take
  per line) or `scripts/generate.sh`.
- Two packs: the male "Kichersauger" at the root, the female "Kichersaugerin" in `kichersaugerin/`
  (voice "Dreame Z10 Pro Female", language code `KICHERIN`), same layout, built with
  `PACK=kichersaugerin scripts/build.sh`. Both are funny and giggly but differ in character
  (clumsy glutton vs. dancing explorer); keep their lines distinct, not copies.
- `schnellstart/` is a German Valetudo quick start guide for the Z10 Pro: edit `src/*.html`, then
  run `schnellstart/build.sh` and commit the PDFs and `src/faltkarte.html` with it. The PNGs are
  Dreame's illustrations, not ours to relicense. Wi-Fi setup always points to `192.168.5.1`.
- `docs/` and `tools/fes/` hold the Z10 Pro rooting and FEL/FES recovery notes, in English. They are
  field reports: state what was measured and mark assumptions. Never add a serial number, MAC, key,
  Wi-Fi name, build-job ID, backup content or an unredacted UART log, and do not link or ship
  factory images.
