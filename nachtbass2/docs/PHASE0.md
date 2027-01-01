# NACHTBASS Phase 0: Ausgangszustand, Änderungen, Prüfkriterien

Festgelegt am 1. Januar 2027, vor dem ersten Commit von Phase 0.

## Ausgangszustand

| Was | Stand |
|---|---|
| v4 | Commit `a98e495`, `bass/` = Tree `305a1b1b` |
| v5 | Commit `f1099eb`, `bass/` = Tree `db0eb606` |
| `main` | Commit `d2bf9eb` (enthält nur NACHTSCHICHT) |
| Arbeitsbranch | `claude/project-thread-8j6t1t`, beginnt bei v5 (`f1099eb`) |
| Kennung von v4 und v5 | Hersteller `Ncht`, Plugin `Nbs1`, Bundle `ch.nachtschicht.bass` |

Backups ausserhalb des Repos: `nachtbass-backup-phase0/` im Projektordner (ganzes Repo als Git-Bundle,
v4 und v5 als Archiv, SHA-256-Summen). Die installierten Plugins auf dem Mac werden separat gesichert.

**Ehrliche Reihenfolge:** Zwischen der ersten Freigabe (Phase 0 und 1) und der Präzisierung (nur Phase 0) entstanden
bereits Entwürfe von Klangkern, Sequencer und Generator. Nichts davon war committet oder installiert.
Der Generator liegt ausserhalb des Repos und ist nicht Teil von Phase 0.

## Änderungen in Phase 0

Alles liegt in `nachtbass2/`. `bass/`, `Source/` und `libs/` bleiben unverändert.

1. Klangkern als eigene Kopie von v5, Filterausfall behoben.
2. Filter hinter einer kleinen Schnittstelle, mit einem zweiten, eigenen Filter als Beweis der Austauschbarkeit.
3. Sequencer folgt der Songposition (Sprünge, Loops, Tempowechsel), wahlweise frei laufend.
4. Anschlagstärke wirkt hörbar, damit Ghost Notes möglich sind.
5. Notenformat mit Ticks, ganze Phrasen statt einzelner Noten wechseln die Oktave.
6. Neues Plugin „Nachtbass Studio“ mit eigener Kennung und technischer Oberfläche.
7. Automatische Tests.

Nicht in Phase 0: Generator, Groove-Familien, Klangbibliothek, Analog-Studio-Oberfläche.

## Prüfkriterien

| Nr. | Kriterium | Bestanden, wenn |
|---|---|---|
| 1 | Filterausfall | 63 v5-Presets, 44,1 / 48 / 96 kHz, Cutoff 0 bis 100 % und Fahrt: 0 ungültige Werte |
| 2 | Robustheit | 2000 zufällige Reglerstellungen während des Spiels, wechselnde Blockgrössen: 0 ungültige Werte, Ton lebt am Ende |
| 3 | Klang erhalten | bei vollem Anschlag und Cutoff 50 % höchstens 1 dB Pegelabweichung zu v5 je Preset |
| 4 | Songposition | nach jedem Sprung in jedem Block höchstens 2 Ticks Abweichung |
| 5 | Dynamik | Ghost Note (33 %) liegt 8 bis 20 dB unter einem Akzent |
| 6 | Reproduzierbar | zwei Durchläufe bitgleich, Blockgrösse ohne hörbaren Einfluss (< 0,001) |
| 7 | Echtzeit | 0 Speicheranforderungen im Audio-Thread |
| 8 | CPU | nicht mehr als 10 % über v5 |
| 9 | Zustand | Speichern und Laden ohne Abweichung, fremde Zustände (v4, v5) werden abgewiesen |
| 10 | Parallelbetrieb | andere Plugin-ID, anderer Bundle-Name, Prüfsummen von v4 und v5 unverändert |
| 11 | Mac | baut auf dem Mac, `auval` bestanden |
| 12 | FL Studio | lädt und spielt in FL Studio (Abnahme durch Moreno) |
