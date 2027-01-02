# Nachtbass Studio

Neues Plugin neben Nachtbass v4 und v5. Eigener Name, eigene ID (`Ncht`/`Nbs2`, `ch.nachtschicht.nachtbass-studio`).
Das Plugin enthält seit 0.2 die Tech-House-Grooves aus `core/TechHouse.h` mit zwei Stimmen und drei Sounds.
Nicht für echte Songs verwenden: Die Reglerliste kann sich bis zur ersten richtigen Version noch ändern.

    cd nachtbass2
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j 4
    ctest --test-dir build --output-on-failure

Der Build kopiert nichts in die Plugin-Ordner. `-DNB2_PLUGIN=OFF` baut nur Kern und Tests (ohne JUCE).

- `core/`: Klang, Sequencer, Notenformat, ohne JUCE. `Filter.h` ist die einzige Stelle mit dem Fremdfilter.
- `plugin/`: JUCE-Hülle. `tests/`: Kern- und Plugin-Tests.
- `docs/PHASE0.md`: Ausgangszustand und Prüfkriterien. `docs/LIZENZEN.md`: Lizenzlage.
- `tools/`: `render.cpp` (Offline-Renderer), `trims.py` (gleiche Lautstärke der Klänge), `hoertest.py` (Blindtest).
- `testbench/`: Referenztest mit eigenen und fremden Sounds, siehe `docs/TESTBENCH.md`. `docs/PROTOTYPE.md`: Prototyp 1 und Plugin 0.2.
- `docs/PHASE1.md`: Entscheidungen des Generators und Regeln des Hörtests.
