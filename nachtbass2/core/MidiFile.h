#pragma once
// Standard MIDI file, format 0, 960 ticks per beat. Same timing functions as the sequencer.
#include <cmath>
#include <initializer_list>
#include <string>
#include "Pattern.h"

namespace nb2
{
inline std::vector<uint8_t> midiFile (const Pattern& p, int key, double bpm, float swing = 0)
{
    struct Ev { int t; bool on; int note, vel; };
    std::vector<Ev> ev;
    const int root = rootFor (lowestSemi (p), key), end = p.bars * barTicks;
    for (size_t i = 0; i < p.notes.size(); ++i)
    {
        const auto& n = p.notes[i];
        int off = std::min (offTick (n, swing), end);
        if (i + 1 < p.notes.size() && p.notes[i + 1].semi == n.semi) off = std::min (off, onTick (p.notes[i + 1], swing));
        ev.push_back ({ onTick (n, swing), true, root + n.semi, std::clamp ((int) std::lround (n.velocity * 127), 1, 127) });
        ev.push_back ({ off, false, root + n.semi, 0 });
    }
    std::stable_sort (ev.begin(), ev.end(), [] (auto& a, auto& b) { return a.t != b.t ? a.t < b.t : ! a.on && b.on; });
    std::vector<uint8_t> trk;
    const auto var = [&] (int v) { uint8_t b[4]; int c = 0; do { b[c++] = (uint8_t) (v & 127); v >>= 7; } while (v); while (c--) trk.push_back ((uint8_t) (b[c] | (c ? 128 : 0))); };
    const int us = (int) std::lround (60.0e6 / bpm);
    for (int b : { 0, 255, 81, 3, us >> 16 & 255, us >> 8 & 255, us & 255, 0, 255, 88, 4, 4, 2, 24, 8 }) trk.push_back ((uint8_t) b);
    int t = 0;
    for (auto& e : ev) { var (e.t - t); t = e.t; trk.push_back (e.on ? 0x90 : 0x80); trk.push_back ((uint8_t) e.note); trk.push_back ((uint8_t) e.vel); }
    var (end - t);
    for (int b : { 255, 47, 0 }) trk.push_back ((uint8_t) b);
    std::vector<uint8_t> out { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, ppqn >> 8, ppqn & 255, 'M', 'T', 'r', 'k' };
    for (int s = 24; s >= 0; s -= 8) out.push_back ((uint8_t) (trk.size() >> s & 255));
    out.insert (out.end(), trk.begin(), trk.end());
    return out;
}

/** Both layers, format 1: tempo track, Foundation on channel 1, Accents on channel 2. Same times, root and velocities as the engine. */
inline std::vector<uint8_t> midiFileLayers (const Pattern& p, int key, double bpm, float swing = 0)
{
    std::vector<uint8_t> out { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 3, ppqn >> 8, ppqn & 255 };
    const int root = rootFor (lowestSemi (p), key), end = p.bars * barTicks, us = (int) std::lround (60.0e6 / bpm);
    for (int track = 0; track < 3; ++track)
    {
        std::vector<uint8_t> trk; int t = 0;
        const auto var = [&] (int v) { uint8_t b[4]; int c = 0; do { b[c++] = (uint8_t) (v & 127); v >>= 7; } while (v); while (c--) trk.push_back ((uint8_t) (b[c] | (c ? 128 : 0))); };
        const auto put = [&] (std::initializer_list<int> v) { for (int b : v) trk.push_back ((uint8_t) b); };
        if (track == 0) put ({ 0, 255, 81, 3, us >> 16 & 255, us >> 8 & 255, us & 255, 0, 255, 88, 4, 4, 2, 24, 8 });
        else
        {
            const std::string name = track == 1 ? "Foundation" : "Accents";
            put ({ 0, 255, 3, (int) name.size() }); for (char c : name) trk.push_back ((uint8_t) c);
            std::vector<Note> line; for (auto& n : p.notes) if (n.layer == track - 1) line.push_back (n);
            struct Ev { int t; bool on; int note, vel; }; std::vector<Ev> ev;
            for (size_t i = 0; i < line.size(); ++i)
            {
                int off = std::min (offTick (line[i], swing), end);
                if (i + 1 < line.size() && line[i + 1].semi == line[i].semi) off = std::min (off, onTick (line[i + 1], swing));
                ev.push_back ({ onTick (line[i], swing), true, root + line[i].semi, std::clamp ((int) std::lround (line[i].velocity * 127), 1, 127) });
                ev.push_back ({ off, false, root + line[i].semi, 0 });
            }
            std::stable_sort (ev.begin(), ev.end(), [] (auto& a, auto& b) { return a.t != b.t ? a.t < b.t : ! a.on && b.on; });
            for (auto& e : ev) { var (e.t - t); t = e.t; put ({ (e.on ? 0x90 : 0x80) | (track - 1), e.note, e.vel }); }
        }
        var (end - t); put ({ 255, 47, 0 });
        for (char c : { 'M', 'T', 'r', 'k' }) out.push_back ((uint8_t) c);
        for (int s = 24; s >= 0; s -= 8) out.push_back ((uint8_t) (trk.size() >> s & 255));
        out.insert (out.end(), trk.begin(), trk.end());
    }
    return out;
}
} // namespace nb2
