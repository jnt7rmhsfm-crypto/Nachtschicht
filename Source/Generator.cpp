#include "Generator.h"
#include <map>

namespace ns
{
using juce::Random;

static bool chance (Random& r, float p) { return r.nextFloat() < p; }
template <typename T> static T pick (Random& r, const std::vector<T>& v) { return v[(size_t) r.nextInt ((int) v.size())]; }

std::array<int, 4> Generator::chooseProgression (Random& r, Role role)
{
    // Degree of the chord root for each 2-bar section. Dark minor-house classics.
    static const std::vector<std::array<int, 4>> progs {
        { 0, 0, 5, 6 }, { 0, 5, 2, 6 }, { 0, 3, 0, 4 }, { 0, 6, 5, 6 }, { 0, 0, 3, 3 },
        { 0, 5, 3, 4 }, { 0, 3, 5, 4 }, { 0, 0, 0, 0 }, { 0, 0, 6, 6 }, { 0, 2, 5, 6 },
        { 0, 0, 5, 5 }, { 0, 3, 6, 4 } };
    if (role == Role::Bass && chance (r, 0.35f))
        return { 0, 0, 0, 0 };   // many rolling basslines stay on one root
    return pick (r, progs);
}

std::vector<Generator::Hit> Generator::makeRhythm (const Options& o, Random& r)
{
    std::array<float, 16> w {};
    auto set = [&] (std::initializer_list<float> l) { int i = 0; for (auto x : l) w[(size_t) i++] = x; };

    switch (o.role)
    {
        case Role::Bass:
            if (o.groove == 3)      set ({ 0.02f, 0.05f, 1.0f, 0.1f, 0.02f, 0.05f, 1.0f, 0.1f, 0.02f, 0.05f, 1.0f, 0.1f, 0.02f, 0.05f, 1.0f, 0.2f });
            else if (o.groove == 5) set ({ 0.05f, 0.95f, 0.95f, 0.95f, 0.05f, 0.95f, 0.95f, 0.95f, 0.05f, 0.95f, 0.95f, 0.95f, 0.05f, 0.95f, 0.95f, 0.95f });
            else                    set ({ 0.3f, 0.1f, 0.95f, 0.45f, 0.15f, 0.35f, 0.9f, 0.5f, 0.25f, 0.1f, 0.95f, 0.45f, 0.15f, 0.55f, 0.85f, 0.6f });
            break;
        case Role::Stabs:  set ({ 0.25f, 0.05f, 0.85f, 0.45f, 0.05f, 0.3f, 0.75f, 0.15f, 0.2f, 0.15f, 0.8f, 0.55f, 0.05f, 0.5f, 0.6f, 0.15f }); break;
        case Role::Chords: set ({ 0.95f, 0.0f, 0.25f, 0.45f, 0.15f, 0.0f, 0.5f, 0.3f, 0.55f, 0.0f, 0.3f, 0.5f, 0.1f, 0.2f, 0.45f, 0.15f }); break;
        case Role::Pluck:  set ({ 0.8f, 0.2f, 0.65f, 0.5f, 0.3f, 0.35f, 0.7f, 0.4f, 0.6f, 0.2f, 0.65f, 0.5f, 0.3f, 0.5f, 0.7f, 0.35f }); break;
        case Role::Lead:   set ({ 0.75f, 0.1f, 0.5f, 0.4f, 0.2f, 0.25f, 0.6f, 0.25f, 0.5f, 0.1f, 0.5f, 0.4f, 0.2f, 0.4f, 0.55f, 0.25f }); break;
        case Role::Arp:    for (auto& x : w) x = 0.9f; break;
        case Role::Pad:
        case Role::FX:     break;
    }

    // Groove flavours for the non-bass roles
    if (o.role != Role::Bass)
    {
        if (o.groove == 3) for (int i : { 2, 6, 10, 14 }) w[(size_t) i] += 0.35f;
        if (o.groove == 4) for (int i : { 3, 7, 11, 13 }) w[(size_t) i] += 0.35f;
        if (o.groove == 5) for (int i = 0; i < 16; ++i) if (i % 4 != 0) w[(size_t) i] += 0.2f;
    }

    std::vector<Hit> hits;

    if (o.role == Role::Pad)
    {
        // whole 2-bar chords, sometimes split in 1-bar + 1-bar for movement
        for (int sec = 0; sec < 4; ++sec)
        {
            if (o.density > 0.6f && chance (r, 0.5f)) { hits.push_back ({ sec * 32, 16 }); hits.push_back ({ sec * 32 + 16, 16 }); }
            else hits.push_back ({ sec * 32, 32 });
        }
        return hits;
    }
    if (o.role == Role::FX)
    {
        hits.push_back ({ 0, 64 });
        if (o.density > 0.4f) hits.push_back ({ 64, 64 });
        return hits;
    }

    const float scale = 0.3f + o.density * 1.15f;

    auto makeBar = [&] (std::array<bool, 16>& bar)
    {
        int count = 0;
        for (int i = 0; i < 16; ++i) { bar[(size_t) i] = chance (r, juce::jlimit (0.0f, 1.0f, w[(size_t) i] * scale)); count += bar[(size_t) i]; }
        const int minNotes = o.role == Role::Chords ? 2 : 3;
        while (count < minNotes)
        {   // add the most important missing steps
            int best = -1; float bw = -1;
            for (int i = 0; i < 16; ++i) if (! bar[(size_t) i] && w[(size_t) i] + r.nextFloat() * 0.2f > bw) { bw = w[(size_t) i] + r.nextFloat() * 0.2f; best = i; }
            if (best < 0) break;
            bar[(size_t) best] = true; ++count;
        }
    };

    // Bar 1 = call, bar 2 = mostly the same (repetition is what makes it catchy)
    std::array<bool, 16> bar1 {}, bar2 {};
    makeBar (bar1);
    bar2 = bar1;
    for (int i = 0; i < 16; ++i)
        if (chance (r, 0.22f)) bar2[(size_t) i] = chance (r, juce::jlimit (0.0f, 1.0f, w[(size_t) i] * scale));

    // Answer bar for the end of the 8 bars
    std::array<bool, 16> answer {};
    makeBar (answer);

    auto addBar = [&] (const std::array<bool, 16>& bar, int barIndex)
    {
        for (int i = 0; i < 16; ++i) if (bar[(size_t) i]) hits.push_back ({ barIndex * 16 + i, 1 });
    };
    for (int b = 0; b < 8; ++b)
        addBar (b == 7 ? answer : (b % 2 == 0 ? bar1 : bar2), b);

    // lengths
    for (size_t i = 0; i < hits.size(); ++i)
    {
        const int next = i + 1 < hits.size() ? hits[i + 1].step : patternSteps;
        const int gap = next - hits[i].step;
        int len = 1;
        switch (o.role)
        {
            case Role::Bass:   len = o.groove == 5 ? 1 : juce::jmin (gap, chance (r, 0.6f) ? 2 : 1); break;
            case Role::Stabs:  len = 1; break;
            case Role::Chords: len = juce::jlimit (1, 6, gap); break;
            case Role::Pluck:  len = juce::jmin (gap, chance (r, 0.5f) ? 2 : 1); break;
            case Role::Lead:   len = juce::jlimit (1, 4, gap); break;
            case Role::Arp:    len = 1; break;
            default: break;
        }
        hits[i].length = juce::jmax (1, len);
    }

    // Arp: density thins out the rolling 16ths deterministically
    if (o.role == Role::Arp)
    {
        std::vector<Hit> thin;
        for (auto& h : hits) if (h.step % 4 == 0 || chance (r, 0.35f + o.density * 0.65f)) thin.push_back (h);
        hits = thin;
    }
    return hits;
}

static int nearestChordTone (int d)
{
    static const int tones[] { -3, 0, 2, 4, 7, 9, 11 };
    int best = 0, bd = 1000;
    for (int t : tones) if (std::abs (t - d) < bd) { bd = std::abs (t - d); best = t; }
    return best;
}

std::vector<Generator::Group> Generator::makePitches (const std::vector<Hit>& hits, const Options& o, Random& r)
{
    const int n = (int) scaleIntervals (o.scale).size();
    std::vector<Group> out;
    out.reserve (hits.size());

    // relative pitch per position inside the 2-bar motif, so the motif follows the chords
    std::map<int, int> motifRel;
    int walk = pick (r, std::vector<int> { 0, 2, 4 });
    std::vector<int> arpShape;
    {
        std::vector<int> tones { 0, 2, 4, 7 };
        if (o.scale != 4) tones.push_back (6);
        switch (r.nextInt (3))
        {
            case 0: arpShape = tones; break;                                         // up
            case 1: arpShape = tones; for (int i = (int) tones.size() - 2; i > 0; --i) arpShape.push_back (tones[(size_t) i]); break; // up-down
            default: arpShape = tones; for (int i = 0; i < 8; ++i) std::swap (arpShape[(size_t) r.nextInt ((int) arpShape.size())], arpShape[(size_t) r.nextInt ((int) arpShape.size())]); break;
        }
    }

    auto chordRootAt = [&] (int step)
    {
        int c = progression[(size_t) juce::jlimit (0, 3, step / 32)];
        if (c >= 4) c -= n;   // keep chords centred around the root (simple voice leading)
        return c;
    };

    auto stack = [&] (int root, std::initializer_list<int> rel)
    {
        Group g;
        for (int x : rel) g.push_back (root + x);
        return g;
    };

    int arpIndex = 0;
    for (size_t i = 0; i < hits.size(); ++i)
    {
        const int step = hits[i].step;
        const int pos = step % 32;
        const bool strong = step % 4 == 0;
        const bool lastBar = step >= 112;
        const int root = chordRootAt (step);

        switch (o.role)
        {
            case Role::Bass:
            {
                int rel;
                if (! lastBar && motifRel.count (pos)) rel = motifRel[pos];
                else
                {
                    const float x = r.nextFloat();
                    if (strong || motifRel.empty() || x < 0.55f) rel = 0;
                    else if (x < 0.75f) rel = n;          // octave up
                    else if (x < 0.87f) rel = 4;          // fifth
                    else if (x < 0.94f) rel = 2;          // third
                    else rel = -1;                        // seventh below
                    if (! lastBar) motifRel[pos] = rel;
                }
                if (lastBar && i + 1 == hits.size()) rel = 0;
                out.push_back ({ root + rel });
                break;
            }
            case Role::Chords:
                out.push_back (ninths ? stack (root, { 0, 2, 4, 6, 8 }) : stack (root, { 0, 2, 4, 6 }));
                break;
            case Role::Stabs:
                out.push_back (ninths ? stack (root, { 0, 2, 6, 8 }) : stack (root, { 0, 2, 4, 6 }));
                break;
            case Role::Pad:
                out.push_back (stack (root, { 0, 4, 6, 9 }));
                break;
            case Role::FX:
                out.push_back ({ 0 });
                break;
            case Role::Arp:
                out.push_back ({ root + arpShape[(size_t) (arpIndex++ % (int) arpShape.size())] });
                break;
            case Role::Pluck:
            case Role::Lead:
            {
                int rel;
                if (! lastBar && motifRel.count (pos)) rel = motifRel[pos];
                else
                {
                    const float x = r.nextFloat();
                    if (x < 0.3f)       walk += r.nextBool() ? 1 : -1;
                    else if (x < 0.55f) walk += 0;                          // repeated notes = catchy
                    else if (x < 0.75f) walk += r.nextBool() ? 2 : -2;
                    else                walk = pick (r, std::vector<int> { 0, 2, 4, 7 });
                    walk = juce::jlimit (-2, 8, walk);
                    rel = strong ? nearestChordTone (walk) : walk;
                    if (! lastBar) motifRel[pos] = rel;
                }
                if (lastBar && i + 1 == hits.size()) rel = chance (r, 0.6f) ? 0 : 4;   // resolve
                out.push_back ({ root + rel });
                break;
            }
        }
    }
    return out;
}

Pattern Generator::generate (const Options& o, const Pattern* prev, Random& r)
{
    if (prev != nullptr && o.lockRhythm && o.lockNotes && ! prev->notes.empty())
    {
        Pattern same = *prev;
        same.role = o.role;
        return same;
    }

    progression = chooseProgression (r, o.role);
    ninths = chance (r, 0.5f);

    // Rhythm (new or locked from the previous pattern)
    std::vector<Hit> hits;
    if (prev != nullptr && o.lockRhythm && ! prev->notes.empty())
    {
        std::map<int, int> byStep;
        for (auto& nt : prev->notes) byStep[nt.step] = juce::jmax (byStep[nt.step], nt.length);
        for (auto& [s, l] : byStep) hits.push_back ({ s, l });
    }
    else
        hits = makeRhythm (o, r);

    // Pitches (new or locked from the previous pattern)
    std::vector<Group> groups;
    if (prev != nullptr && o.lockNotes && ! prev->notes.empty())
    {
        std::map<int, Group> byStep;
        for (auto& nt : prev->notes) byStep[nt.step].push_back (nt.degree);
        std::vector<Group> seq;
        for (auto& [s, g] : byStep) seq.push_back (g);
        for (size_t i = 0; i < hits.size(); ++i) groups.push_back (seq[i % seq.size()]);
    }
    else
        groups = makePitches (hits, o, r);

    Pattern p;
    p.role = o.role;
    const bool mono = o.role == Role::Bass || o.role == Role::Lead;

    for (size_t i = 0; i < hits.size(); ++i)
    {
        const auto& h = hits[i];
        const bool strong = h.step % 4 == 0;
        float vel = (strong ? 0.95f : 0.8f) + (r.nextFloat() - 0.5f) * 0.12f;
        bool accent = mono ? chance (r, strong ? 0.35f : 0.18f) : false;
        bool slide = false;
        int len = h.length;
        if (mono && i + 1 < hits.size() && hits[i + 1].step - h.step <= 2 && chance (r, 0.22f))
        {
            slide = true;
            len = hits[i + 1].step - h.step + 1;   // overlap so the synth glides
        }
        for (int d : groups[i])
            p.notes.push_back ({ h.step, len, d, juce::jlimit (0.3f, 1.0f, vel), accent, slide });
    }
    return p;
}

Pattern Generator::mutate (const Pattern& src, const Options& o, Random& r)
{
    Pattern p = src;
    if (p.notes.empty()) return generate (o, nullptr, r);

    std::map<int, std::vector<size_t>> byStep;
    for (size_t i = 0; i < p.notes.size(); ++i) byStep[p.notes[i].step].push_back (i);

    const bool chordal = o.role == Role::Chords || o.role == Role::Stabs || o.role == Role::Pad;
    std::vector<int> toErase;

    for (auto& [step, idx] : byStep)
    {
        if (! chance (r, 0.18f)) continue;
        const float x = r.nextFloat();
        if (x < 0.5f && ! o.lockNotes)
        {   // move pitch a little
            if (chordal)
            {   // new inversion: move the lowest chord tone up an octave (or the highest down)
                const int n = (int) scaleIntervals (o.scale).size();
                size_t lo = idx[0], hi = idx[0];
                for (auto i : idx) { if (p.notes[i].degree < p.notes[lo].degree) lo = i; if (p.notes[i].degree > p.notes[hi].degree) hi = i; }
                if (r.nextBool()) p.notes[lo].degree += n; else p.notes[hi].degree -= n;
            }
            else
            {
                const int delta = r.nextBool() ? 1 : -1;
                for (auto i : idx) p.notes[i].degree = juce::jlimit (-3, 10, p.notes[i].degree + delta);
            }
        }
        else if (x < 0.8f && ! o.lockRhythm)
        {   // nudge timing by a 16th if that spot is free
            const int dir = r.nextBool() ? 1 : -1;
            const int ns2 = step + dir;
            if (ns2 >= 0 && ns2 < patternSteps && byStep.count (ns2) == 0)
                for (auto i : idx) p.notes[i].step = ns2;
        }
        else if (! o.lockRhythm && byStep.size() > 6)
        {
            for (auto i : idx) toErase.push_back ((int) i);
        }
        else
        {
            for (auto i : idx) p.notes[i].accent = ! p.notes[i].accent;
        }
    }

    std::sort (toErase.begin(), toErase.end(), std::greater<int>());
    for (int i : toErase) p.notes.erase (p.notes.begin() + i);

    // occasionally add a ghost note in a free spot (not for pads)
    if (! o.lockRhythm && o.role != Role::Pad && o.role != Role::FX && chance (r, 0.6f))
    {
        const int s = r.nextInt (patternSteps);
        bool free = true;
        for (auto& nt : p.notes) if (nt.step == s) free = false;
        if (free)
        {
            // copy the pitch of the nearest earlier note so it stays in context
            const Note* ref = nullptr;
            for (auto& nt : p.notes) if (nt.step < s && (ref == nullptr || nt.step > ref->step)) ref = &nt;
            Note add;
            add.step = s; add.length = 1; add.degree = ref ? ref->degree : 0; add.velocity = 0.7f;
            p.notes.push_back (add);
        }
    }

    std::sort (p.notes.begin(), p.notes.end(), [] (const Note& a, const Note& b) { return a.step < b.step; });
    return p;
}
} // namespace ns
