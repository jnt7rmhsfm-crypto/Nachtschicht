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
