# NACHTBASS Prototyp 1: musikalischer Neuaufbau (2. Januar 2027)

Auftrag: hörbarer Tech-House-Prototyp in zwei Stunden. Ausgangsstand: Commit `559d4ac` auf `claude/project-thread-8j6t1t`. Entwicklung nur auf `claude/nachtbass-prototype-1`, nur im Ordner `nachtbass2/`. v4 und v5 (`bass/`) sind unverändert.
Ob etwas gut klingt, ist hier nicht bewertet. Das entscheidet das Ohr des Auftraggebers.

## Hören in fünf Minuten

1. `Gleicher_Sound_S1_Grooves_1_2_3_4.wav`: Erkennst du vier verschiedene Grooves?
2. `Gleiche_Noten_G1_Sounds_1_2_3.wav`: Sind es drei verschiedene Sounds bei gleichen Noten?
3. Danach die zwölf Kombinationen in `1_Mit_Testkick`. Zuerst den Grundbass allein prüfen (Hörseite: Akzente aus), dann die Akzente dazu.
4. `3_A_B_C_D`: Hängen Main, Response, Variation und Fill zusammen?

Name `G2_S3` heisst Groove 2 mit Sound 3, `_A` bis `_D` ist der Teil. Die Nummern sagen nichts über die Qualität. Alles in A-Moll, 126 BPM.

## Sounds

Jeder Sound hat zwei eigene Stimmen: Grundbass und Akzent. Er weiss nichts von Noten (`core/Patches.h`, Tabelle in `tools/patches.py`).

| Nr. | Name | Synthese | Gedacht als |
|---|---|---|---|
| S1 | Tight Punch | FM in beiden Stimmen, Sinus-Sub | kurz, präziser Anschlag, sauberer Bassbereich |
| S2 | Dirty Groove | Grundbass: Ringmodulation, Korg-Filter, Verzerrung; Akzent: Hard Sync | rau, Obertöne in den Mitten |
| S3 | Organ / Pluck | Zugriegel-Orgel, rund unten, heller Zupfklang oben | Anschlag klar, kontrolliertes Ausklingen |

## Groove-Familien

Von Hand geschriebene Motive (`core/TechHouse.h`). Der Seed wählt nur zwischen geschriebenen Möglichkeiten, die zusammenpassen, und würfelt keine einzelnen Töne. Töne: Grundton, Quinte, Oktave, Terz der Tonart. Keine chromatischen Schritte.

| Nr. | Familie | Idee | A, B, C, D |
|---|---|---|---|
| G1 | Offbeat Anchor | Grundton auf allen vier Offbeats, kleiner Haken | B: letzter Offbeat auf die tiefe Quinte. C: halber Takt frei oder andere Längen. D: Offbeats brechen auf, zurück zu A |
| G2 | Ghost Roller | vier Hauptnoten je Takt, leise Ghosts davor und danach, Swing | B: Ende auf der tiefen Quinte. C: nur das Gerüst oder lange Töne. D: Roll wird lauter |
| G3 | Late Push | späte Sechzehntel über die Kick gehalten, nur diese 12 ms spät | B: Auftakt von der tiefen Quinte. C: Pushes länger oder kurz und trocken. D: Akzente fallen, tiefe Quinte gleitet zurück |
| G4 | One Gap | gleiche Figur in beiden Takten, feste Pause, Antwort erst danach | B: Antwort öffnet zur Terz. C: kürzer oder ausgedünnt. D: Pause wird einmal gefüllt |

Teile sind zwei Takte lang und werden zu 16 Takten gereiht (zum Beispiel ABACABAD). Seed 1 ist vor dem Rendern festgelegt worden, Seed 2 und 3 liegen vollständig daneben. Welche Entscheidungen ein Seed getroffen hat, steht in `grooves.json`.

## Plugin 0.2.0 "Nachtbass Studio"

Gleiche Identität wie 0.1.1 (Nbs2), also neben v4. Neu: Generate, Seed, Back, Groove, Sound, Teil, Moll/Dur, Pattern-Ansicht, Regler Cutoff, Accents, Extra swing, Pump, Volume, Preview ohne laufenden Song, MIDI ziehen oder speichern, WAV speichern. Die alten Parameter sind alle noch da, neue stehen am Ende. Projekte aus 0.1.1 laden mit ausgeschaltetem Generator und klingen wie vorher.

## Tests

`nb2_core_tests` und `nb2_plugin_tests`, kein Fehler. Neu geprüft:

- 1000 Seeds x 4 Familien x Moll und Dur halten alle Regeln; gleicher Seed, gleicher Groove; Fingerabdruck eingefroren
- Zwei Familien teilen höchstens 57 % ihrer Anschläge
- MIDI gegen Audio: 1974 Einsätze gemessen, grösste Abweichung 1,06 ms; 2465 Tonhöhen stimmen; Stille, wo das MIDI keine Note hat
- 12 Kombinationen: Spitze höchstens -6,1 dBFS, zwei unabhängige Stimmen, unabhängig von der Blockgrösse
- Cutoff 0, 85, 100 % bei voller Resonanz bleibt endlich (der Filterfehler aus v5 tritt hier nicht auf)
- 120 Soundwechsel und ein Groovewechsel im Lauf: kein Speicherzugriff im Audio-Thread, nichts kaputt
- Echtes Projekt aus 0.1.1 in 0.2.0: alle Parameter gleich, Audio gleich bis 0,0000004

Lautheit der 91 Dateien mit Kick: -17,0 bis -16,7 LUFS, höchste Spitze -0,8 dBFS. Nur Bass: -20,0 bis -19,6 LUFS.

## Grenzen

- Klang und Musik sind nur gemessen, nicht gehört.
- Vorrat an verschiedenen Main-Teilen: Offbeat Anchor 27, Ghost Roller 27, Late Push 6, One Gap 6. Erst nach dem Urteil sinnvoll zu erweitern.
- Das exportierte MIDI hat zwei Kanäle (1 Grundbass, 2 Akzente). Im MIDI-Modus spielt das Plugin nur die Grundbass-Stimme.
- Der Kick ist im Plugin nicht enthalten. Der Pump folgt dem Takt des Hosts, er hört den Kick nicht.
- Groove-Parameter per Automation wirken ab dem nächsten Takt und sind beim schnellen Offline-Rendern nicht taktgenau garantiert.
- Filter aus `sst-filters` (GPL-3.0), austauschbar über `NB2_OWN_FILTER`. Vor einem Verkauf zu entscheiden.
- Die Oberfläche ist ein Arbeitsstand, nicht das fertige Analog-Studio-Design.

## Neu erzeugen

```
prototype <Ordner> 126 9 1 2 3          # tools/prototype.cpp, A-Moll, Seeds 1 bis 3
python3 tools/prototype_mix.py <Ordner> <Ausgabe> 1 2 3
python3 tools/prototype_page.py <Ordner> <Seitenordner> 1
```
