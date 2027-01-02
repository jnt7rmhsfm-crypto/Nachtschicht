# NACHTBASS Phase 1: Generator und Hörtest

## Wie der Generator entscheidet

Er wählt keine fertigen Patterns aus. Er schreibt einen Takt in dieser Reihenfolge und notiert jede Entscheidung in `Scene::why`:

1. **Farbe:** ein Farbton (z. B. kleine Septime) und ein zweiter, der in die andere Richtung geht.
2. **Spielweise:** Notenlänge, Anschlag, Swing.
3. **Haupttakt A:** nach der Idee der Familie.
   - *Offbeat Anchor:* Offbeats tragen, ein bewusster Bruch (leer, verschoben oder doppelt).
   - *Ghost Roller:* zwei bis drei Akzente, leise Sechzehntel rollen darauf zu.
   - *Late Push:* Hauptnote eine Sechzehntel vor der Kick, darüber gehalten, mit Anlauf und Gegengewicht.
   - *One Gap:* dichte Figur mit genau einer Lücke, der Wiedereinstieg ist das Ereignis.
4. **Linie:** wo der Farbton steht und wie er sich auflöst.
5. **Antwort B, Variation C, Fill D:** wachsen aus A, mit je einer klaren Veränderung.

Pro Klick entstehen 64 gültige Fassungen. Harte Regeln (`broken`) sortieren aus, benannte Kriterien (`judge`) bewerten,
eine der sechs besten wird genommen. Der Klang richtet sich nach der Länge der Noten. Gleicher Seed, gleiche Noten.

## Regeln des Hörtests, festgelegt vor der Auslosung

- **Umfang:** 20 Hörproben, 5 je Familie, je 8 Takte, 128 BPM.
- **Auswahl:** Niemand wählt aus. Der Seed-Text ist `NACHTBASS Hörtest 1 | ` + Schlusskurs der Minutenkerze BTC
  (Hyperliquid, Feld `c`, Zeichenkette wie geliefert) mit Beginn **1. Januar 2027, 22:00 UTC**. Diese Minute liegt nach dem Commit dieser Regeln.
  SHA-256 davon, erste 16 Hex-Stellen, ist der Seed für Noten, Klänge, Tonarten und Reihenfolge.
  (Zuerst war der Kurs von Binance um 21:56 UTC vorgesehen. Binance verweigerte den Abruf, es wurde nichts ausgelost. Generator unverändert.)
- **Kein Austausch:** Es gibt eine einzige Auslosung. Ein Beispiel wird nur bei einem technischen Defekt ersetzt, und das steht dann im Bericht.
- **Lautheit:** Bass überall gleich laut, gleiche Drums, jede Mischung auf -15 LUFS. (Vorgesehen waren -14. Eine Probe wäre damit leicht übersteuert, darum sind alle 20 um 1 dB leiser.)
- **Anonym:** Dateien heissen 01 bis 20. Familie, Klang und Seed stehen nur in der Auflösung. Ihre SHA-256 wird vor dem Test genannt.
- **Bewertung:** behalten, vielleicht, verwerfen.
- **Ziel gesamt:** mindestens 12 behalten, höchstens 3 verwerfen.
- **Ziel je Familie:** mindestens 3 von 5 behalten, höchstens 1 verwerfen. Eine Familie, die das verfehlt, wird überarbeitet.

Nachrechnen: `python3 tools/hoertest.py <nb2_render> "<Seed-Text>" <Ordner>`

## Auslosung

Kerze 22:00 UTC, Schlusskurs `47799.0`. Ausgelost wurde einmal, ersetzt wurde nichts.
SHA-256 der Auflösung: `dda6007836ad05e8c12bb17b92819beb3ad966a7e30fb005b364ee694e38380a`

## Ergebnis Hörtest 1: nicht bestanden (1. Januar 2027)

Abgebrochen nach 13 von 20 Proben. 10 bewertet: 3 behalten, 3 vielleicht, 4 verwerfen (Grenze war 3). Gesamturteil: Sounds sehr schlecht, alle sehr ähnlich, nicht passend zum Genre.

| Familie | behalten | vielleicht | verwerfen | nur Notiz oder offen |
|---|---|---|---|---|
| Ghost Roller | 2 | 1 | 0 | 2 |
| One Gap | 1 | 1 | 0 | 3 |
| Late Push | 0 | 1 | 3 | 1 |
| Offbeat Anchor | 0 | 0 | 1 | 4 |

Gemessen (Korrelation des Lautstärkeverlaufs pro Sechzehntel, Abstand der Terzband-Spektren):

- Familien kaum unterscheidbar: Korrelation innerhalb einer Familie 0.30, zwischen Familien 0.24.
- Drums machen die Proben ähnlicher: nur Bass 0.25, mit Drums 0.59. Tempo war immer 128, die Tonart wechselte (6 Tonarten).
- Der Klang war nicht gleich: Abstand 6.9 dB, bei den 4 Referenzloops 5.0 dB.
- Keine der 20 Proben hat eine Note auf der Eins, alle 4 Referenzloops haben eine.
- Die Noten füllen im Schnitt 31 % der Zeit, in den Referenzloops 41 bis 85 %.
- Energie von 250 bis 1000 Hz: im Schnitt 18 %, bei den Referenzen 4 bis 12 %. Die Notizen "unsauber" und "Klang schlecht" betreffen Metal Dirt und Grit Roller.

Vermutung: Die Regeln "Platz für die Kick" und die kurzen Notenlängen drücken alle Familien in dasselbe Muster. Nicht bewiesen, denn auch die behaltenen Proben haben kurze Noten.

## Entwürfe 1: sechs Beispiele nach Referenzen (1. Januar 2027)

`tools/preview.cpp` und `tools/preview.py`. Von Hand geschrieben, kein Blindtest und nicht aus dem Generator. Zweck: Sound und Groove abstimmen, bevor der Generator geändert wird. Aus den fünf Referenzsounds und vier Referenzloops kommen nur Bereiche (Obertonverlauf, Notenlänge, Dichte), keine Noten, Samples oder angepassten Kopien. C-Moll, 126 bis 129 BPM.

Rückmeldung: richtige Richtung, es fehlen Chops und langgezogene Töne. Runde 2 (`preview round2`): vier Entwürfe, je Familie einer, mit Gruppen kurzer Noten (halbe Sechzehntel) gegen Töne von 4 bis 8 Sechzehnteln, teils mit Slide.

Runde 3 (`preview round3`): drei Entwürfe nach der Messung von sechs Referenzsongs. Gemeinsam ist den meisten: die Tonhöhe fällt von oben in die Note, wenige saubere Teiltöne, Noten zwischen den Kicks. Übernommen ist nur diese Machart, keine Notenfolge.

Probe 4 (`tools/song_draft.py`): 16 Takte aus allen Vorlagen, Chops, fallende und langgezogene Noten, Orgel-Antwort, Fill. Version A spielt die gleichen Noten mit den Original-One-Shots, nur als Hörvergleich und nie fürs Produkt. Version B ist der eigene Synth. Zweck: trennen, ob Sound oder Groove noch nicht stimmt.

Rückmeldung zu Probe 4: In B klingt alles gleich. Ursache (`tools/compare_layers.py`): alle Lagen trugen denselben Sub-Sinus, drei von sechs waren fast reine Sinustöne, die Orgel lag nicht höher wie im Original. Neue Lagen 8 bis 13 in `preview.cpp`: kleinster Klangabstand 3.2 dB (vorher 2.4, Originale 1.6), Mittel 6.8 dB (vorher 6.5, Originale 6.9). Die Noten sind unverändert.

## Soundbewertung 1 (2. Januar 2027)

Nur der Klang wird bewertet: Gefällt mir, Verbessern, Weg. `tools/candidates.cpp` erzeugt 28 Klangarten mit je 60 Varianten, `tools/pick_sounds.py` verwirft unsaubere und dünne und wählt die 18 verschiedensten (kleinster Abstand 3.8, Mittel 5.8; die fünf Vorlagen untereinander 4.2 und 6.4). Ob ein Klang gut ist, misst das nicht. Auswahl (Klangart:Variante, `tools/sound_test.py` mischt die Reihenfolge fest):
1:43 4:15 5:44 6:14 7:7 8:45 11:29 12:58 13:26 14:1 15:40 16:40 17:18 18:42 21:17 23:48 26:29 27:34

## Sounds, second round (2 Jan 2027)

Page "NACHTBASS Sounds 2": 16 basses, each with its own sound and its own two bar groove. Built from the researched rules with `tools/layers.cpp` and `tools/layered.py`: clean sub, mid layer with its own filter movement (only this one is saturated), short knock. The kick ducks the sub by 85 % and the mids by 25 %. Bass and percussion swing together. At most three pitches per groove, quiet notes are darker.

Measured like round one: mean distance 5.3, smallest 2.0 (reference one-shots: 6.4 and 4.2). Juno-Puls and Sync-Biss were dropped as too similar. Not judged by ear by Claude.

The layers are mixed offline in Python. The plugin has one voice and cannot play these sounds yet; the liked ones need a second mid layer, a knock and a split pump in the engine. The generator is unchanged (version 1).

Result: all 16 discarded, no notes. Draft 4 A (same notes as B, but the user's own one-shots) is liked. So that groove works and the invented sounds do not.

## Yardstick: rebuilding five one-shots (2 Jan 2027)

`tools/fit.cpp` searches engine settings for a reference note (differential evolution, 27 bands by about 30 points in time). `tools/ab_clones.py` writes original and rebuilt note back to back and plays the draft 4 groove with both.

| One-shot | Engine voices | Distance |
|---|---|---|
| Sub | 1 | 1.8 dB |
| Blue | 1 | 1.7 dB |
| Darker | 1 | 2.3 dB |
| Organ | 2 (1 voice: 3.8) | 2.9 dB |
| Being Low | 2 (1 voice: 4.1) | 3.3 dB |

Different originals are 8 to 43 dB apart on the same scale. Weak spots: the first 50 ms of Organ (up to 12 dB too much between 146 and 585 Hz) and of Being Low (its octave drop is not hit), and quiet tails and noise after the note. Numbers only, not judged by ear. The plugin has one voice, so Organ and Being Low need a second one there.

These sounds are a test. They must not go into the product: the rights are open, and the Splice terms (2.3.1.4 e) forbid to "re-record or re-produce" their sounds.

Moreno's answer to the rebuilt sounds: "starrrk". Then: "du must andere charakter machen nicht genau diese".

## Sounds, third round (2 Jan 2027)

Page "NACHTBASS Sounds 3": six drafts of eight bars. Ten own sounds with their own characters (`tools/recipes.py`: hollow wood, "wow", opening upwards, hollow growl, small bell; muted string, beating, octave drop, sub with knock, drawbars). `fit.cpp` found one-voice engine settings for each (0.9 to 4.2 dB from the recipe, sub with knock 6.4). Distance of the rendered sounds to the nearest of the five one-shots: 7.2 to 15.1 dB, the rebuilt ones were at 1.7 to 3.3. `tools/six.py` plays them as one-shots, like draft 4 A: 01 and 02 with that groove, 03 to 06 with four related grooves. Not judged by ear by Claude.

Result of round three: not liked ("viel zu kompliziert", wants easygoing basses). Next: three plain drafts (`tools/easy.py`), one round one-voice sound each, few notes, light swing.

Moreno picked number 1 ("Rund"): first favourite, base for what follows. Engine settings (one voice):

```
distance 1.69 dB
voice model 3 filter 0 sub 0.181 biss 0.322 drive 1 reso 0.306 fBase 48.2 fEnv 0.229 fDecay 0.0141 aDecay 0.742 aSustain 0.34 aRelease 0.0386 wave 0.665 detune 0.178 punch 0 subWarm 0.355 farbe 0.63 pitchEnv 5.24 pitchDecay 0.013 bissHp 105 length 0.616 octave 1.08 subOct -0.03 voice 1.22
```

Then three more around it (`easy.py` round 2): deeper, shorter, more open, each with its own groove.

## Base bass plus accents (2 Jan 2027)

Reference for the type: Kyle Watson remix of "Can I Ride", 130 BPM (measured 0 to 52 s and 96 to 111 s). Base from 22 s: one mono bass, root F#1, overtones 10 to 16 dB down that close within about 200 ms, no bend, notes of 2 to 3 steps between the kicks, moves to B1 and C2. From about 37 s short accents around 370 Hz on steps 4, 7 and 10 of each bar, a high stab once every four bars, a small fill at the bar end.

Moreno: a base bass runs almost all the time, other bass sounds are the accents above it. `tools/accents.py`: four bars of our own base alone, then eight bars with accents (own notes, own sounds, nothing copied). Accents carry nothing below about 115 Hz. Base overtones are raised 5 dB offline, which equals a higher Biss level. The plugin has one voice and cannot play base and accents together yet.

## Two layers (2 Jan 2027)

Moreno on the accents: "nicht schlecht", but the accents are basses of their own and a separate layer, not part of the normal bass. `tools/two_layers.py`: a second full bass an octave up with its own sound and its own two bar pattern over the unchanged base. Files: 4 bars base, 4 bars second bass, 8 bars both.

For the plugin this means a second voice in `core/Engine.h`, a second pattern in the generator with its own sound, level, mute and lock, and MIDI export per layer. CPU for the voice part roughly doubles (estimate, not measured). This goes beyond the generator approved as phase 1, so it needs Moreno's go-ahead first. Nothing of it is in the plugin.
