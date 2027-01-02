# Tech-House-Referenztest (2. Januar 2027)

Ziel: dieselben Patterns mit eigenen und fremden Sounds unter gleichen Bedingungen hören, messen und bewerten. Es wurden keine neuen Basslines geschrieben. Die Testpatterns sind die vier Familien aus Prototyp 1 (Groove-Version 2, Seed 1).

## 1. Bestandsaufnahme

„Getestet“ heisst: an diesem Stand selbst ausgeführt.

| Baustein | v5 (`bass/`, Commit f1099eb) | Prototyp 1 (`nachtbass2/`, Plugin 0.2.1) |
|---|---|---|
| Patterns | 71 fest geschriebene Linien in `BassLines.h`, kein Generator, kein Seed. Nicht mehr Qualitätsreferenz | `core/TechHouse.h`: vier Familien, A bis D, Seed. Getestet: 1000 Seeds je Familie halten die Regeln |
| Stimmen | eine | zwei: Grundbass und Akzente |
| MIDI-Export | `exportMidi()`, eine Spur. Code gelesen, nicht erneut getestet | zwei Spuren. Getestet: 1974 Einsätze und 2465 Tonhöhen stimmen mit dem Audio überein |
| WAV | `renderWav()` im Plugin, Code gelesen. Offline-Renderer `bass/tools/render.cpp` getestet: alle 63 Presets | Offline getestet. Der Knopf „Save WAV“ im Plugin ist nicht in FL getestet |
| Sound-Engine | `BassCore.h`, 63 Presets. Bekannter Fehler: Filter wird bei hohem Cutoff instabil (früher gemessen) | eigene Kopie ohne diesen Fehler. Getestet bei Cutoff 0, 85 und 100 % |
| Kompatibilität Sound/Pattern | keine | neu in diesem Schritt |
| Fremde Sounds vergleichen | nein | neu in diesem Schritt |
| Hörurteil | 71 Linien verworfen | noch keines |

v4, v5, alle Branches und Commits sind unverändert. Vital wurde auf dem Mac nicht gefunden (Plugin-Ordner und Programme, 2. Januar 2027, 15:32 UTC).

## 2. Testbench

Feste Werte in `testbench/config.json`: 126 BPM, A-Moll, Grundton A1 (MIDI 33), Seed 1, 48 kHz, eigener Testkick, gleiche Absenkung zum Kick für jeden Bass, gleiche Lautheit. Die eigenen Sounds spielen dafür ohne ihren Pump.

| Ordner | Inhalt |
|---|---|
| Reference Audio | Testkick; `Vital/` für die Aufnahmen aus FL Studio |
| Reference MIDI | `TEST_Grundbass.mid`, `TEST_Akzente.mid`, Anleitung |
| Rendered Audio | jede Familie mit jedem Sound, mit Kick, gleich laut |
| Pattern Results | Bewertung und Messwerte der 16 Patterns |
| Sound Results | Bewertung, Messwerte, Kompatibilität |
| Test Reports | Testbericht, Testkonfiguration, Hörfeedback |

Die MIDI-Datei beginnt mit acht Takten Testtönen (lang, kurz, vier Lautstärken, Tonlagen, schnelle Noten). Danach kommen die vier Familien mit A, B, C, D und eine Schlussnote, an der das Tempo geprüft wird.

Vital ist nur Referenzinstrument. Nichts in `core/` oder `plugin/` hängt davon ab. Die EULA (vital.audio/eula, 2. Januar 2027) erlaubt kommerzielle Musik und verbietet die Weitergabe unveränderter Presets, Wavetables und Samples sowie Reverse Engineering. Ins Repository kommen deshalb weder Presets noch Aufnahmen davon.

## 3. Was gemessen wird und was nicht

Messwerte beschreiben einen Sound, sie bewerten ihn nicht. Jede Hörbewertung steht auf „offen“, bis jemand gehört und bewertet hat. Nur die Spalte „Technische Korrektheit“ füllt das Programm aus: genug Hauptnoten, keine Töne ausserhalb von Grundton, Terz und Quinte, keine Oktavsprünge im Grundbass, kein Teil unterscheidet sich nur durch Velocity.

## 4. Kompatibilität

Die schlechteste Regel entscheidet. Grenzwerte sind gesetzte Startwerte und nach dem ersten Hören anzupassen.

| Kriterium | Gilt für | Native | Adapted | Musikalischer Grund |
|---|---|---|---|---|
| Attack gegen kürzeste Hauptnote | alle | bis 25 % | bis 50 % | sonst kommt die Note nach dem Groove |
| Ausklang gegen typische Pause | alle | bis 75 % | bis 150 % | Pausen gehören zum Groove |
| Tiefster Teilton gegen geschriebene Note | alle | bis 30 Cent | bis 60 Cent | Stimmung |
| Oktavlage | alle | gleich | eine Oktave daneben | Rolle als Grundbass |
| Sub-Anteil unter 90 Hz | alle | ab -4 dB | ab -12 dB | Fundament |
| Ghosts leiser als Hauptnoten | Ghost Roller | 6 bis 18 dB | 3 bis 24 dB | hörbar, ohne zu konkurrieren |
| Pegel nach 250 ms | Late Push | ab -10 dB | ab -18 dB | gehaltene Note trägt über die Kick |
| Stille in der Pause | One Gap | unter -24 dB | unter -14 dB | die Pause ist die Idee |

Schlechter als Adapted ist Experimental. Ergebnis für die eigenen Grundbass-Sounds: alles Native, ausser Dirty Groove mit Ghost Roller (Adapted: Ghosts nur 4,7 dB leiser). Organ / Pluck liegt dort mit 6,0 dB genau auf der Grenze. Für das Plugin liegt die Tabelle in `core/Compatibility.h`, angezeigt wird sie noch nicht.

## 5. Offene Probleme

1. **Kein Hörurteil.** Weder Patterns noch Sounds sind musikalisch freigegeben.
2. **Tight Punch hat kaum Obertöne.** Auf der langen Note liegt der Bereich von 700 Hz bis 8 kHz bei -68 dB. Vermutlich auf kleinen Lautsprechern fast unhörbar.
3. **One Gap und Offbeat Anchor sind sich am ähnlichsten:** 57 % gleiche Anschläge im Main. Die anderen Paare liegen bei 21 bis 36 %.
4. **Wenig Noten auf der Kick:** Im Main hat nur One Gap welche. Ob das mit deinem Kick zusammenarbeitet, entscheidet das Hören.
5. **Akzente sind oft Oktaven:** 18 von 39 Akzentnoten. Zu prüfen, ob sie als Funktion oder als Sprung wirken.
6. **Nur Testtöne, noch kein echter Vital-Klang geprüft.** Das Messprogramm ist mit eigenen und absichtlich verfälschten Aufnahmen getestet.
7. Die MIDI-Dateien lösen feiner auf als die Voreinstellung in FL Studio. Kleine Verschiebungen wie die 12 ms bei Late Push können dort gerundet werden.
8. GPL-Filter: vor einem Verkauf zu klären.

## 6. Bauen und wiederholen

Voraussetzung: CMake, C++20-Compiler, Python 3 mit numpy, ffmpeg.

```
git clone https://github.com/jnt7rmhsfm-crypto/Nachtschicht.git && cd Nachtschicht
git checkout claude/nachtbass-prototype-1
cd nachtbass2
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release          # -DNB2_PLUGIN=OFF baut ohne JUCE
cmake --build build -j 4 && ctest --test-dir build --output-on-failure
python3 testbench/bench.py build    <Ordner> build/nb2_bench
python3 testbench/bench.py selftest <Ordner>
python3 testbench/bench.py analyse  <Ordner>            # nachdem Aufnahmen in Reference Audio/Vital liegen
```

Der Plugin-Code ist seit 0.2.1 (Commit d6a5c11) unverändert. Auf dem Mac ist nichts neu zu installieren.
