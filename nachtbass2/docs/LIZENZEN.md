# Lizenzen: Stand im Repository

Geprüft an den Dateien im Repo und in JUCE 8.0.4, nicht aus dem Gedächtnis. Keine Rechtsberatung.

| Teil | Version im Repo | Lizenzdatei | Lizenz | Wird in Nachtbass Studio benutzt |
|---|---|---|---|---|
| sst-filters (Surge Synth Team) | `67fcbae` | `libs/sst-filters/LICENSE.md` | GPL-3.0 | ja, über `core/Filter.h` |
| sst-basic-blocks | `50cedab` | `libs/sst-basic-blocks/LICENSE.md` | GPL-3.0 | ja, indirekt (5 Dateien) |
| SIMDe | 0.8.2 | `libs/simde/COPYING` | MIT | ja, indirekt |
| Teile von `VintageLadders.h` | in sst-filters | Hinweis im Dateikopf, M. Puckette 2015 | BSD-artig, Hinweis muss erhalten bleiben | ja, Filter „Ladder“ |
| JUCE | 8.0.4 (Git-Tag, beim Bauen geladen) | `LICENSE.md` von JUCE | AGPLv3 oder kommerzielle JUCE-Lizenz | ja |
| VST3 SDK | in JUCE 8.0.4 | `VST3_SDK/LICENSE.txt` | GPLv3 oder Steinberg-Lizenz | ja |
| AudioUnit SDK | in JUCE 8.0.4 | `AudioUnitSDK/LICENSE.txt` | Apache 2.0 | ja, nur Mac |
| Eigener Code | dieses Repo | **fehlt** | nicht festgelegt, `bass/README.md` nennt GPL-3.0 | ja |

## Was das bedeutet

- Mit dem jetzigen Filter darf das Plugin nur unter GPL-3.0 (mit JUCE unter AGPLv3) und mit Quellcode weitergegeben werden. Verkaufen ist erlaubt, geschlossen halten nicht.
- Für ein geschlossenes Produkt braucht es: anderen Filter, JUCE-Lizenz, Steinberg-Lizenz. Der Filter sitzt dafür an einer einzigen Stelle (`core/Filter.h`).
- `NB2_OWN_FILTER=ON` baut ohne sst-filters, sst-basic-blocks und SIMDe. Dieser eigene Filter beweist die Austauschbarkeit. Klanglich ersetzt er die sechs Modelle noch nicht.
- `core/Synth.h` entstand aus unserem eigenen `BassCore.h`. Darin ist kein kopierter Fremdcode vermerkt.
- Im Repo fehlt eine Lizenzdatei für den eigenen Code. Das gehört zur Entscheidung vor der Veröffentlichung.
- Nicht übernommen: Presets und Linien, die Referenz-Loops oder Splice-Sounds nachbilden. Die Tests lesen die v5-Presets als Messreferenz, ausgeliefert werden sie nicht.

Die endgültige Entscheidung über die kommerzielle Lizenzierung fällt vor der Veröffentlichung.
