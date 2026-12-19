# Kichersauger – ein lustiges deutsches Sprachpaket für Dreame-Saugroboter

Ein Sprachpaket für Dreame-Saugroboter mit [Valetudo](https://valetudo.cloud), gemacht für Kinder:
Der Roboter kichert, gähnt, schnarcht, ruft um Hilfe, wenn er feststeckt, und will sofort wieder
runter, wenn man ihn hochhebt. Die Hinweise bleiben dabei verständlich: Wenn eine Bürste klemmt, sagt
er auch, welche.

Die Stimmen sind eigene Comic-Stimmen, die ich in [ElevenLabs](https://elevenlabs.io) entworfen
habe; gesprochen hat sie das Modell v4 mit Audio-Tags wie `[giggles]` oder `[snores]`. Die Sprüche
in den beiden `sayings.txt` und die Skripte hat ein KI-Agent (Claude) nach meinen Vorgaben
geschrieben.

Es gibt zwei Stimmen mit eigenem Charakter:

| Paket | Charakter | Ordner | Language Code |
|---|---|---|---|
| **Kichersauger** | verfressener Tollpatsch: Hunger auf Krümel, Höhenangst, schnarcht und rülpst | Repo-Wurzel | `KICHER` |
| **Kichersaugerin** | tanzende Entdeckerin: der Boden ist ihre Tanzfläche, Flusen sind Schätze, hochgehoben fühlt sie sich wie eine Ballerina | [`kichersaugerin/`](kichersaugerin) | `KICHERIN` |

Für die häufigsten Anlässe (Start, fertig, hochgehoben, steckt fest, laden …) gibt es mehrere
verschiedene Sprüche, bis zu sechs, beim Hochheben sogar zehn. Damit sie abwechseln, braucht es ein kleines Skript auf dem Roboter, siehe
[Abwechslung](#abwechslung). Ohne das Skript spricht er immer den ersten Spruch.

Getestet mit dem **Dreame Z10 Pro**. Andere Dreame-Modelle nutzen dieselben Dateinummern
(L10 Pro, W10, D9 …) und sollten ebenso funktionieren; die Ansagen für Wischstationen sind
enthalten.

## Installation

1. In Valetudo **Robot Settings → Misc Settings → Voice packs** öffnen.
2. Eintragen:
   - **URL:** `https://github.com/JumpLink/dreame-voice-pack-de/raw/main/voice.tar.gz`
   - **Language Code:** `KICHER` (ein eigener Name, kein echter Sprachcode wie `DE`)
   - **Hash:** der Inhalt von [`HASH.txt`](HASH.txt)
   - **File size:** der Inhalt von [`SIZE.txt`](SIZE.txt) (Bytes)
3. **Set Voice Pack** klicken.

Für die **Kichersaugerin** dasselbe mit den Dateien aus `kichersaugerin/`:

- **URL:** `https://github.com/JumpLink/dreame-voice-pack-de/raw/main/kichersaugerin/voice.tar.gz`
- **Language Code:** `KICHERIN`
- **Hash:** [`kichersaugerin/HASH.txt`](kichersaugerin/HASH.txt), **File size:** [`kichersaugerin/SIZE.txt`](kichersaugerin/SIZE.txt)

Bleibt der Ordner `/data/personalized_voice/KICHER/` auf dem Roboter leer, die Dateien von Hand
kopieren:

```sh
scp ogg/*.ogg root@<roboter>:/data/personalized_voice/KICHER/
```

## Abwechslung

Die Firmware spielt immer `<nummer>.ogg`. Bei Anlässen mit mehreren Sprüchen liegen zusätzlich
`<nummer>-1.ogg`, `<nummer>-2.ogg` und `<nummer>-3.ogg` im Paket.
[`robot/kichersauger-shuffle.sh`](robot/kichersauger-shuffle.sh) lässt `<nummer>.ogg` auf eine
zufällige Variante zeigen: bei jedem Statuswechsel (Start, Pause, Heimfahrt, Andocken), damit die
nächste Ansage eine andere ist, und jede Minute, solange der Roboter unterwegs ist (Valetudo meldet
`cleaning`, `returning`, `moving` oder `manual_control`). In der Station bleibt alles, wie es ist. Das Skript tauscht nur einen Symlink und schreibt dabei so gut wie nichts auf den Flash.

Einrichten per SSH (Root-Zugang wie beim Rooten):

```sh
scp robot/kichersauger-shuffle.sh root@<roboter>:/data/
ssh root@<roboter>
chmod +x /data/kichersauger-shuffle.sh
# beim Booten starten (die Datei bringt die DustBuilder-Firmware mit):
echo '/data/kichersauger-shuffle.sh >/dev/null 2>&1 &' >> /data/_root_postboot.sh
# und gleich jetzt starten:
/data/kichersauger-shuffle.sh >/dev/null 2>&1 &
```

Kein SSH-Schlüssel mehr da, aber das Root-Passwort? Dann hilft `ssh-copy-id`, allerdings nur bis
zum nächsten Neustart: `$HOME` ist auf dem Roboter `/tmp`, und beim Booten kopiert
`/etc/rc.d/dropbear.sh` die Schlüssel aus `/mnt/misc/authorized_keys` nach `/tmp/.ssh/`. Damit der
Schlüssel bleibt, gehört er dorthin:

```sh
ssh-copy-id root@<roboter>
ssh root@<roboter> 'tail -n 1 /tmp/.ssh/authorized_keys >> /mnt/misc/authorized_keys'
```

Anderer Sprachcode oder anderer Takt: `kichersauger-shuffle.sh /data/personalized_voice/<CODE> <sekunden>`,
für die Kichersaugerin also `/data/kichersauger-shuffle.sh /data/personalized_voice/KICHERIN`.

## Was er sagt

Alle Texte stehen in [`sayings.txt`](sayings.txt): Dateinummer, wofür der Roboter sie abspielt, und
der deutsche Text samt Regieanweisungen. Ein paar Beispiele:

| Wann | Was er sagt |
|---|---|
| hochgehoben | *[panisch]* Hiiilfe, ich fliege! Lass mich runter, lass mich runter! Ich hab doch Höhenangst! |
| steckt fest | *[ruft]* Hilfe! Hilfe! Ich stecke fest! |
| fertig | *[jubelt]* Fertig! Alles blitzeblank! *[lacht]* Wer hat hier eigentlich so viel gekrümelt? |
| Staubbeutel voll | *[rülpst]* Uff, der Staubbeutel ist voll. Ich bin pappsatt! |
| ausschalten | *[gähnt]* Gute Nacht… schlaf schön… *[schnarcht]* |

## Selbst bauen, mit eigener Stimme

Voraussetzungen: `ffmpeg` (mit libvorbis), `curl`, `jq` und ein ElevenLabs-Konto. Stimmen aus der
Voice Library lassen sich über die API erst ab dem Starter-Tarif nutzen.

```sh
export ELEVENLABS_API_KEY=...      # nie ins Repo schreiben
export ELEVENLABS_VOICE_ID=...     # deine Stimme
scripts/generate.sh                # erzeugt jede fehlende Datei in audio/
scripts/generate.sh 41 7-3         # bestimmte Ansagen neu erzeugen
scripts/build.sh                   # ogg/, voice.tar.gz, HASH.txt, SIZE.txt
PACK=kichersaugerin scripts/build.sh   # dasselbe für die Kichersaugerin
```

Eine Zeile in `sayings.txt` mit schon vorhandener Nummer ist eine weitere Variante
(`audio/<id>-2.mp3`, `audio/<id>-3.mp3` …). Die 228 Texte des Kichersaugers sind zusammen rund 15.000 Zeichen.

## Roboter rooten und retten

Neben dem Sprachpaket liegen hier Notizen zum Dreame Z10 Pro (auf Englisch). Den ersten Roboter
habe ich von Hand gerootet. Beim zweiten haben KI-Agenten die Installation und die Rettung gemacht
(anfangs vor allem Kimi K3.1 Pro, danach Claude), die Notizen hat Claude geschrieben. Ich habe
beaufsichtigt und die Hardware bedient:

- [docs/rooting-z10-pro.md](docs/rooting-z10-pro.md): Erfahrungen beim Rooten über UART, Installation
  vom USB-Stick statt über das Roboter-WLAN, und die eine Prüfung, die den Roboter vor dem Brick
  bewahrt.
- [docs/recovery-fel-fes.md](docs/recovery-fel-fes.md): Wie ein Z10 Pro mit gelöschtem Flash unter
  Linux über FEL/FES wieder auf die Werksfirmware kam, mit den kleinen Werkzeugen in
  [tools/fes](tools/fes).

## Schnellstart-Anleitung für Valetudo

Der gedruckte Quick Start Guide von Dreame schickt einen in die Mi-Home-App. In
[schnellstart/](schnellstart) liegt eine deutsche Fassung für einen Z10 Pro mit Valetudo, mit den
Abbildungen des Originals:

- [karten.pdf](schnellstart/karten.pdf): zwei Karten im Format des Originals (Aufbauen, WLAN und
  Reinigung).
- [faltkarte-a4.pdf](schnellstart/faltkarte-a4.pdf): ein A4-Blatt zum Falten. Außen stehen die
  beiden Karten, innen kommen Valetudo im Alltag, Pflege und Hilfe bei Problemen dazu. Beidseitig
  drucken (an der langen Kante wenden), in Originalgröße, dann quer in der Mitte falten.

Die Texte stehen in `schnellstart/src/*.html`, `schnellstart/build.sh` macht daraus die PDFs (braucht
Google Chrome). Die Anleitung stellt die Kichersaugerin vor; für den Kichersauger den Kasten auf der
zweiten Karte anpassen.

## Lizenz

Skripte, Werkzeuge und Notizen: [MIT](LICENSE). Texte und Audiodateien: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.de),
Pascal Garber. Ausgenommen sind die Abbildungen in `schnellstart/src/*.png`: Sie stammen aus dem
Dreame Quick Start Guide und gehören Dreame.

Danke an [Findus23/voice_pack_dreame](https://github.com/Findus23/voice_pack_dreame) und
[ccoors/dreame_voice_packs](https://github.com/ccoors/dreame_voice_packs) für die Liste der
Dateinummern.

---

**English:** A funny, kid-friendly German voice pack for Dreame robot vacuums running Valetudo. The
voices were designed in ElevenLabs; the lines and scripts were written by an AI agent (Claude) to my
brief. Install
it under *Robot Settings → Misc Settings → Voice packs* with the URL, hash and size above.
`sayings.txt` maps each file id to its trigger and the German line; repeated ids are variants that
`robot/kichersauger-shuffle.sh` rotates while the robot is driving.
