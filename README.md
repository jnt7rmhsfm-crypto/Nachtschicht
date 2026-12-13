# NACHTSCHICHT

Melodie-Synth für dunklen, groovy House und Tech House. Läuft als VST3 und AU in FL Studio (macOS).

- **Melodie-Generator:** erzeugt catchy 8-Takt-Patterns passend zur Rolle des Sounds (Bass, Chords, Stabs, Pluck, Lead, Pad, Arp, FX), synchron zum Tempo von FL Studio. Würfeln, Mutieren, Undo, Sperren für Sound, Tonart, Rhythmus und Töne.
- **385 Presets** in 11 Kategorien, alle auf gleiche Lautstärke abgestimmt, inklusive "Help-Vibe".
- **Export:** 8 Takte per Drag & Drop als MIDI (Piano Roll) oder WAV (Playlist).
- **Klang:** 2 Oszillatoren + Sub + Noise, Unison, Formant/Vokal-Filter, Filter mit Cutoff (automatisierbar), Hüllkurven, Glide, Akzent/Slide, LFO, 4 Makros (Dark, Grit, Space, Movement), Sättigung, Bitcrush, Chorus, Delay, Hall, Sidechain-Pumpen.

## Bauen auf dem Mac

Voraussetzungen: Xcode Command Line Tools (`xcode-select --install`) und CMake.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Nachtschicht_VST3 Nachtschicht_AU -j 4
```

Nach dem Build liegen die Plugins automatisch in
`~/Library/Audio/Plug-Ins/VST3/Nachtschicht.vst3` und `~/Library/Audio/Plug-Ins/Components/Nachtschicht.component`.

## In FL Studio öffnen

1. FL Studio starten, **Options → Manage plugins → Find installed plugins**.
2. Im Channel Rack auf **+** klicken und **Nachtschicht** wählen.
3. Play drücken: die Melodie läuft mit. Mit **WÜRFELN** eine neue erzeugen.

## Bedienung kurz

| Element | Funktion |
|---|---|
| WÜRFELN | neue Melodie; ungesperrter Sound/Tonart darf sich musikalisch passend mit ändern |
| Mutieren | kleine Variation der aktuellen Melodie |
| Undo | zurück zum vorherigen Wurf |
| AUTO | Generator an/aus. Aus = normales Spielen per MIDI/Piano Roll |
| MIDI-Taste (bei laufendem Generator) | transponiert die Melodie live |
| ▶ PLAY | spielt die Melodie zum Anhören, auch wenn FL Studio gestoppt ist |
| 8 Takte | laufen immer komplett durch, auch wenn FL ein kürzeres Pattern loopt |
| MIDI/WAV ziehen | die 8 Takte direkt in FL Studio ziehen |

Gebaut mit [JUCE](https://juce.com) (AGPLv3 / kommerziell).

## Neu in v2

- **Start: Note (Mute)** (Standard): Nachtschicht spielt nur, solange im Piano Roll eine Note liegt. Lege eine lange Note (z. B. A3 über das ganze Pattern). Mutest du den Kanal in FL, ist es still. Die Note transponiert: A = Originaltonart. Mit **Start: Transport** spielt es wie in v1 immer, sobald FL läuft.
- **Form**: Auto, 2, 4 oder 8 Takte. Bei 8 Takten wiederholt sich die Melodie erst nach 8 Takten.
- **Zweite Stimme**: Terz, Quinte oder Oktave in der zweiten Hälfte.
- **Spannung**: Takt 1-4 luftiger, das Filter öffnet sich zum Ende hin.
- **Ear Candy**: Lückenfüller (Ghost Notes, Vorschläge, kleine Echos), Delay-Throws, Ratchets, Pitch-Drops und Oktavsprünge am Phrasenende.
- **Dichte** geht von simpel bis komplex.
- Neue Klänge: Supersaw, FM, Sync, Wavefolder, Ladder-, Acid- und Vintage-Filter, Pitch-Hüllkurve, Analog Drift, LFO 2, Mod-Matrix, Gate, Vintage-Chorus, Tape-Delay (Seite **MODULATION & FX**).
- 749 Presets, darunter Percussion mit eigenem Groove sowie Rhodes, Hammond Rotor, Clav, Funk-Gitarren, Disco Strings, Sax- und Trompeten-Stabs, Juno-Chords, Donk, Talkbox, Vocoder und Pfeife, jeweils mit eigenen, passenden Patterns.

## v3: einfach und kuratiert

- Startseite "Einfach": Preset wählen, PLAY, WÜRFELN, Tonart, Akkorde und fünf Regler (Filter, Dichte, Druck, Raum, Lautstärke). Alle Parameter gibt es über den Knopf "EXPERTE".
- 38 kuratierte Tech-House-Sounds (Bass, Hooks, Stabs & Keys, Leads & Vocals, Flächen & FX), gebaut nach den Referenz-Tracks. Sie haben einen dunklen Cutoff, sind fast mono und haben Sidechain.
- Jeder kuratierte Sound würfelt nur aus den Riff-Familien, die zu ihm passen:
  - rollend mit Halbton
  - fallend
  - wandernd
  - Sub mit Oktav-Lauf
  - kriechend
  - Frage/Antwort
  - 16tel-Rolle
  - Offbeat mit Leitton
  - 8tel-Stabs
- Chromatische Töne in Riffs: `h` ist der Halbton über dem Grundton, `k` der Leitton darunter.
- Die mechanischen Varianten sind entfernt. Die übrigen Grundsounds liegen unter "Extras".

## v3.1: analoge Filter aus Surge XT

- Die Filter stammen jetzt aus den Open-Source-Modellen von Surge XT (`libs/sst-filters`, `libs/sst-basic-blocks`, `libs/simde`): Driven LP12/LP24, Vintage Ladder, Diode (303-artig) und OB-Xd 4-Pol.
- Die Stimmen laufen mit 2-fachem Oversampling (weniger Aliasing, weicher Klang).
- Kuratierte Bässe nutzen den Ladder-Filter, Hooks, Akkorde und Flächen den OB-Filter.
- Lizenz: Die sst-Bibliotheken stehen unter GPL-3.0, damit ist Nachtschicht als Ganzes GPL-3.0. Für den privaten Gebrauch ändert das nichts.
