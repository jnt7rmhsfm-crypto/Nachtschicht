# NACHTBASS

Bass-Synth für dunklen Tech House, Geschwister von NACHTSCHICHT. VST3 + AU für FL Studio (macOS).

- **Zwei Schichten:** sauberer Mono-Sinus-Sub (das Filter fasst ihn nie an) plus "Biss": Saw/Square, Drive, Ladder-Filter (Surge XT Modell) mit eigener Decay-Hüllkurve, unten abgeschnitten, damit er dem Sub nicht in die Quere kommt.
- **Cutoff gehört deiner Automation:** Rechtsklick auf CUTOFF in FL → "Create automation clip" und über den ganzen Song ziehen. Presets und Basslinien verändern den Cutoff nie; jedes Preset bringt seine eigene Filter-Basis mit, so klingt 50 % immer richtig.
- **Kein Klicken:** Phase-Reset aus der Stille, Hüllkurven starten immer vom aktuellen Pegel, kurze Rampen, Cutoff geglättet.
- **5 große Knöpfe:** Sub, Biss, Cutoff, Drive, Pump (tempo-synchroner Sidechain). Alles andere unter **EXPERTE**.
- **Modus PATTERN:** 14 handgeschriebene Basslinien (A A A B, Turnaround in Takt 7-8, Grundton, Halbton drüber, kleine Septime, gehaltene Noten). Start "Note halten": eine lange Note im Piano Roll startet die Linie, die Note bestimmt die Tonart (A = eingestellte Tonart). Kanal muten = still.
- **Modus MIDI SPIELEN:** spielt deine Noten 1:1, überlappende Noten gleiten.
- **MIDI / WAV ziehen:** die 8 Takte direkt in Piano Roll oder Playlist.

## Bauen

```bash
cd bass
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Nachtbass_VST3 Nachtbass_AU -j 4
```

`tools/render.cpp` rendert alle Presets offline (Hörproben, Lautstärke-Abgleich in `Source/BassTrims.h`).
Lizenz: GPL-3.0 (wegen der Surge-XT-Filter).

## v2: Groovy, Add-ons und MIDI-Paket

- **53 Basslinien** in drei Gruppen: Tech House, Groovy und **Add-ons**. Add-ons spielen nur ab und zu, zum Beispiel ein dreckiger Detroit-Bass auf der Eins, Fills, Pre-Kick-Stöße, Slides oder ein Breaker in Takt 8. Leg sie als zweite Nachtbass-Instanz über deinen Hauptbass.
- **38 Presets**, gruppiert nach Tech House, Groovy und Add-ons. Neu sind Bass-House-Sounds im Stil von Volacs „Like Ice“: der Bass rollt direkt nach der Kick, kurz vor der nächsten Kick kommt ein Stoß.
- **MIDI-Paket** in `midi/`: alle Linien als .mid in A-Moll, 8 Takte, zum Reinziehen in FL (`tools/midipack.py`).

## v3: Charakter (inspiriert von den klassischen Analog-Bass-Familien)

- **Charakter:** Moog (fett), Juno (Pulswelle + Chorus, Chicago-House), MS-20 (Ring-Modulation, dreckig), Sync (Sync-Sweep), FM (zwei Operatoren), Reese (drei verstimmte Saws) und Orgel (House-Orgelbass mit Zugriegeln, Farbe 0 = rund, 1 = M1-Stil).
- **Filter Typ:** Ladder, Cascade, Bite (Korg 35), SEM (OB), Bandpass und Acid (Diode).
- Neu sind außerdem Farbe, Pitch-Hüllkurve (Drops/Donks) und Chorus nur auf dem Biss (der Sub bleibt mono).
- Jedes Add-on hat jetzt einen eigenen Charakter.

## v4: Deine Loops

- Vier Referenz-Loops 1:1 nachgebaut, als Basslinie **und** als Preset (Gruppe „Deine Loops“): **Door Stop** (Dis-Moll), **JD Orgel** (C-Moll), **Sugar Orgel** (G-Moll, 4 Takte) und **Freedom** (H-Moll). Die Original-Presets stellen die Tonart des Originals ein und spielen trocken (Pump 0).
- Zu jedem Loop drei ähnliche Basslinien und zwei ähnliche Sounds (Dunkel/Knurr, Hell/Stoss, Rund/M1, Tief/Biss).
- Neue Intervalle in den Linien: `u` Quarte abwärts, `d` Quinte abwärts. Linien können tiefer liegen (Grundton C1..B1).
- MIDI in `midi/Deine_Loops/` in der Original-Tonart und im Original-Tempo.

## v5: weniger CPU, neue Bässe, neue Patterns

- **CPU:** rund 40 % weniger Rechenzeit pro Instanz (`tools/bench.cpp`), im Stillstand fast nichts. Der 2x-Dezimator ist polyphasig, langsame Werte (Tonhöhe, Filter, Hüllkurven-Koeffizienten) werden alle 8 Samples berechnet, das Lauflicht zeichnet nur noch die geänderte Stelle neu. Nebenbei behoben: ein leises Surren um 5,5 kHz bei Filterfahrten (Filter-Koeffizienten schossen übers Ziel).
- **28 neue Bässe** (20 Tech House, 8 Groovy) ersetzen die alten Tech-House- und Groovy-Sounds sowie Street Knurr und Street Rumpel. Die Splice-Bässe, Street Dreck, Street Lang, die Add-ons und „Deine Loops“ klingen wie vorher.
- **67 von 71 Patterns neu geschrieben.** Die vier Original-Loops (Door Stop, JD Orgel, Sugar Orgel, Freedom) bleiben 1:1. Anzahl und Reihenfolge der Liste sind gleich, damit Automationen auf „Basslinie“ am selben Platz bleiben.
- **Alte Songs bleiben, wie sie sind:** Projekte von vor v5 spielen die alten Patterns (`Source/BassLegacy.h`) in alter Lautstärke weiter, bis ein Preset geladen oder unten rechts auf „Neue laden“ geklickt wird.
- Lautstärke-Abgleich: `render <ordner> 128 --trim > levels.json`, dann `tools/update_trims.py levels.json Source/BassTrims.h`.
