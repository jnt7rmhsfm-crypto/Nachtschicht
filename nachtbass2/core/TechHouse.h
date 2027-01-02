#pragma once
// Tech House grooves after the musical brief of 2 Jan 2027. Every bass line has four parts:
//   Foundation  the recognisable motif, one voice, root in the centre. It works alone.
//   Groove      off-beats, rests, note lengths, ghost notes, and timing that belongs to the family.
//   Accents     a second bass with its own voice (Note::layer 1). Each figure has one written function.
//   Phrase      A main, B response, C variation, D fill, two bars each. D leads back to A.
// The motifs are written by hand. The seed only chooses between written alternatives that fit together; it never
// draws single notes. Tones: root, fifth, octave, and the third of the key. No chromatic steps.
// Raise techHouseVersion whenever the result of a seed changes.
#include <string>
#include "Random.h"
#include "Scene.h"

namespace nb2
{
constexpr int techHouseVersion = 2, roleBars = 2;
constexpr const char* roleNames[] { "Main", "Response", "Variation", "Fill" };

struct Groove
{
    std::array<Pattern, numRoles> roles;     // two bars each, both layers in one list, sorted by start
    std::string form = "ABACABAD";           // one letter per two bars
    uint64_t seed = 0;
    int version = techHouseVersion, family = 0, third = 3;
    float swing = 0;
    std::vector<std::string> why;            // the musical decisions in order
    bool operator== (const Groove&) const = default;
};

/** Roles in a row. Each layer has one voice: a note ends where the next one of its layer starts. */
inline Pattern arrange (const Groove& g, const std::string& form)
{
    Pattern out; out.bars = (int) form.size() * roleBars;
    for (size_t b = 0; b < form.size(); ++b)
        for (auto n : g.roles[(size_t) std::clamp (form[b] - 'A', 0, 3)].notes) { n.start += (int) b * roleBars * barTicks; out.notes.push_back (n); }
    for (int layer = 0; layer < 2; ++layer)
    {
        std::vector<Note*> line; for (auto& n : out.notes) if (n.layer == layer) line.push_back (&n);
        for (size_t i = 0; i < line.size(); ++i)
        {
            const bool last = i + 1 == line.size();
            const int next = last ? out.bars * barTicks + line[0]->start : line[i + 1]->start;
            line[i]->length = std::min (line[i]->length, next - line[i]->start);
            if (line[i]->start + line[i]->length < next - stepTicks / 2) line[i]->glide = false;      // nothing there to slide into
        }
    }
    return out;
}
inline Pattern arrange (const Groove& g) { return arrange (g, g.form); }

class TechHouse
{
public:
    /** Pure function of seed, family (-1: the seed decides) and third (3 minor, 4 major). */
    static Groove make (uint64_t seed, int family = -1, int third = 3)
    {
        Random r (seed * 0x2545f4914f6cdd1dull + 77);
        Groove g; g.seed = seed; g.third = third;
        const int drawn = r.below (numFamilies);
        g.family = family >= 0 ? family : drawn;
        switch (g.family)
        {
            case OffbeatAnchor: anchor (g, r); break;
            case GhostRoller:   roller (g, r); break;
            case LatePush:      latePush (g, r); break;
            default:            oneGap (g, r); break;
        }
        static constexpr const char* forms[] { "ABACABAD", "AABCAABD", "ABABACAD" };
        g.form = forms[r.below (3)]; g.why.push_back ("Form: " + g.form + ", two bars per letter");
        return g;
    }

    /** The next seed whose main part is another one: a click on Generate is always heard. */
    static uint64_t next (uint64_t seed, int family, int third = 3)
    {
        const auto now = make (seed, family, third).roles[Main];
        for (int i = 0; i < 200; ++i) { seed = seed % 999999999 + 1; if (make (seed, family, third).roles[Main] != now) break; }
        return seed;
    }

    /** Hard rules. Returns the broken one or nullptr. */
    static const char* broken (const Groove& g)
    {
        for (size_t i = 0; i < numRoles; ++i)
        {
            int foundation = 0, root = 0, accents = 0, lastEnd[2] { 0, 0 };
            for (auto& n : g.roles[i].notes)
            {
                if (n.start < 0 || n.start >= roleBars * barTicks || n.length < 60) return "note outside";
                if (n.start < lastEnd[n.layer]) return "two notes in one voice";
                lastEnd[n.layer] = n.start + 1;
                const int pc = ((n.semi % 12) + 12) % 12;
                if (pc != 0 && pc != 7 && pc != g.third) return "tone outside root, third, fifth";
                if (n.layer == 1) { ++accents; if (n.semi < 7) return "accent in the foundation register"; }
                else { ++foundation; root += n.semi == 0; if (n.semi > 7) return "foundation too high"; }
            }
            if (foundation < 4) return "foundation too thin";
            if (i != Fill && 100 * root < 70 * foundation) return "root not in the centre";
            if (accents > foundation) return "more accents than foundation";
        }
        if (rhythm (g.roles[Main], g.roles[Response]) < 60) return "response lost the motif";
        if (rhythm (g.roles[Main], g.roles[Variation]) < 50) return "variation lost the motif";
        for (size_t a = 0; a < numRoles; ++a) for (size_t b = 0; b < a; ++b) if (g.roles[a] == g.roles[b]) return "two roles are the same";
        if (g.family == OneGap) for (size_t i : { (size_t) Main, (size_t) Response, (size_t) Variation }) if (longestRest (g.roles[i]) < 9 * stepTicks / 4) return "the gap is closed";
        return nullptr;
    }

    /** Shared starts of the foundation without ghosts, in percent. */
    static int rhythm (const Pattern& a, const Pattern& b)
    {
        const auto mask = [] (const Pattern& p) { uint32_t m = 0; for (auto& n : p.notes) if (n.layer == 0 && ! n.ghost) m |= 1u << (n.start / stepTicks); return m; };
        const auto count = [] (uint32_t m) { int c = 0; for (; m; m &= m - 1) ++c; return c; };
        const auto x = mask (a), y = mask (b);
        return (x | y) == 0 ? 100 : 100 * count (x & y) / count (x | y);
    }
    /** Longest time in ticks in which neither voice sounds. */
    static int longestRest (const Pattern& p)
    {
        int end = 0, best = 0;
        for (auto& n : p.notes) { best = std::max (best, n.start - end); end = std::max (end, n.start + n.length); }
        return best;
    }

private:
    using Line = std::vector<Note>;
    enum Weight { Strong, Light, Ghost };
    static constexpr int len (int tenth) { return tenth * stepTicks / 10; }

    /** Foundation note: step 0 to 31, length in tenths of a sixteenth. */
    static Note f (int step, int tenth, int semi = 0, Weight w = Strong)
    {
        Note n; n.start = step * stepTicks; n.length = len (tenth); n.semi = semi;
        n.velocity = w == Strong ? 0.96f : w == Light ? 0.74f : 0.36f; n.accent = w == Strong; n.ghost = w == Ghost;
        return n;
    }
    static Note a (int step, int tenth, int semi = 12, Weight w = Strong) { Note n = f (step, tenth, semi, w); n.layer = 1; return n; }

    static Pattern join (Line foundation, const Line& accents)
    {
        const auto byStart = [] (auto& x, auto& y) { return x.start != y.start ? x.start < y.start : x.layer < y.layer; };
        std::stable_sort (foundation.begin(), foundation.end(), byStart);
        for (size_t i = 0; i + 1 < foundation.size(); ++i) foundation[i].length = std::min (foundation[i].length, foundation[i + 1].start - foundation[i].start);
        Pattern p; p.bars = roleBars; p.notes = std::move (foundation);
        p.notes.insert (p.notes.end(), accents.begin(), accents.end());
        std::stable_sort (p.notes.begin(), p.notes.end(), byStart);
        return p;
    }
    static Note* at (Line& l, int step) { for (auto& n : l) if (n.start == step * stepTicks) return &n; return nullptr; }
    static void drop (Line& l, int from, int to = -1) { if (to < 0) to = from + 1; std::erase_if (l, [&] (auto& n) { return n.start >= from * stepTicks && n.start < to * stepTicks; }); }

    /** The answer comes in the other bar and comes home: its last tone is the octave. */
    static Line answered (Line accents)
    {
        for (auto& n : accents) n.start = (n.start + barTicks) % (roleBars * barTicks);
        std::stable_sort (accents.begin(), accents.end(), [] (auto& x, auto& y) { return x.start < y.start; });
        if (! accents.empty()) accents.back().semi = accents.back().semi == 12 ? 19 : 12;
        return accents;
    }

    // ------------------------------------------------------------------ 1. Offbeat Anchor
    static void anchor (Groove& g, Random& r)
    {
        g.swing = 0.08f;
        const int touch = std::array<int, 3> { 13, 16, 19 }[(size_t) r.below (3)], hook = r.below (3), figure = r.below (3);
        g.why.push_back (std::string ("Foundation: root on all four off-beats, ") + (touch == 13 ? "short" : touch == 16 ? "medium" : "long"));
        Line m; for (int s : { 2, 6, 10, 14, 18, 22, 26, 30 }) m.push_back (f (s, touch, 0, s % 8 == 2 ? Strong : s == 30 ? Strong : Light));
        if (hook == 0) { m.push_back (f (29, 7, 0, Light)); g.why.push_back ("Hook: a short pick-up into the last off-beat of bar 2"); }
        if (hook == 1) { at (m, 26)->length = len (8); m.push_back (f (27, 7, 0, Light)); g.why.push_back ("Hook: the third off-beat of bar 2 is doubled"); }
        if (hook == 2) { for (int s : { 6, 22 }) { at (m, s)->length = len (8); m.push_back (f (s + 1, 7, 0, Light)); } g.why.push_back ("Hook: the second off-beat of each bar is doubled"); }
        static const Line figures[] {
            { a (11, 8), a (24, 8, 12, Light), a (28, 13, 19) },              // one call, answered over the bar end by the fifth
            { a (20, 8, 12, Light), a (24, 8), a (28, 13, 15) },              // rests for a bar, then three steps up to the third
            { a (4, 8), a (8, 8, 12, Light), a (20, 8), a (24, 8, 19) } };    // two octave stabs per bar between the off-beats
        static constexpr const char* text[] { "Accents: one call in bar 1, the fifth answers at the end of bar 2", "Accents: bar 1 stays free, bar 2 climbs to the third", "Accents: two octave stabs per bar between the off-beats, last one the fifth" };
        Line acc = figures[figure]; for (auto& n : acc) if (n.semi == 15) n.semi = 12 + g.third;
        g.why.push_back (text[figure]);
        g.roles[Main] = join (m, acc);

        Line b = m; at (b, 30)->semi = -5; if (hook == 0) at (b, 29)->semi = -5;
        g.roles[Response] = join (b, answered (acc)); g.why.push_back ("B: same motif, the last off-beat drops to the low fifth, the accents answer in the other bar");

        Line c = m, cAcc = acc;
        if (r.below (2) == 0) { for (auto& n : c) n.length = touch >= 16 ? len (8) : len (19); cAcc.clear(); cAcc.push_back (a (28, 13)); g.why.push_back (std::string ("C: same places, notes turn ") + (touch >= 16 ? "short" : "long") + ", accents rest until the last beat"); }
        else { drop (c, 14); drop (c, 10); g.why.push_back ("C: the second half of bar 1 stays empty, bar 2 brings the motif back"); }
        g.roles[Variation] = join (c, cAcc);

        Line d = m; drop (d, 24, 32);
        if (r.below (2) == 0) { d.push_back (f (26, 9, 7)); d.push_back (f (28, 9, g.third)); d.push_back (f (30, 9, -5, Light)); g.why.push_back ("D: the off-beats break open at the end of bar 2: fifth, third, low fifth, then root on A"); }
        else { d.push_back (f (26, 8, 0, Light)); d.push_back (f (27, 8, 0)); d.push_back (f (29, 8, -5, Light)); d.push_back (f (30, 9, -5)); g.why.push_back ("D: two pairs, root then low fifth, lead into A"); }
        g.roles[Fill] = join (d, { a (11, 8) });
    }

    // ------------------------------------------------------------------ 2. Ghost Roller
    static void roller (Groove& g, Random& r)
    {
        g.swing = 0.18f;
        static constexpr int skeletons[3][4] { { 2, 7, 10, 13 }, { 3, 6, 11, 14 }, { 2, 5, 10, 13 } };
        const auto& sk = skeletons[r.below (3)]; const int density = r.below (3), figure = r.below (3);
        const auto step = [] (int s) { return "beat " + std::to_string (s / 4 + 1) + (s % 4 == 0 ? "" : s % 4 == 1 ? "e" : s % 4 == 2 ? "&" : "a"); };
        g.why.push_back ("Foundation: main notes on " + step (sk[0]) + ", " + step (sk[1]) + ", " + step (sk[2]) + ", " + step (sk[3]));
        const auto isMain = [&] (int s) { for (int x : sk) if (x == s % 16) return true; return false; };
        Line m;
        for (int bar = 0; bar < 2; ++bar) for (int i = 0; i < 4; ++i) m.push_back (f (bar * 16 + sk[i], i == 3 && bar == 1 ? 15 : 10, 0, i == 1 ? Light : Strong));
        const auto ghosts = [&] (Line& l, int from, int to)
        {
            for (int s = from; s < to; ++s)
            {
                if (isMain (s) || s % 4 == 0) continue;
                const bool before = isMain (s + 1), after = s % 16 > 0 && isMain (s + 15);
                if ((density == 0 && ! before) || (density == 1 && ! after) || (density == 2 && ! before && ! after)) continue;
                Note n = f (s, 6, 0, Ghost); if (before) n.velocity = 0.44f; l.push_back (n);      // gets louder towards a main note
            }
        };
        ghosts (m, 0, 32);
        g.why.push_back (density == 0 ? "Ghosts: one before each main note" : density == 1 ? "Ghosts: an echo after each main note" : "Ghosts: before and after the main notes, louder towards them");
        static const Line figures[] { { a (12, 8), a (28, 13, 19) }, { a (8, 8), a (24, 8), a (28, 8, 12, Light) }, { a (20, 8, 12, Light), a (24, 13, 19) } };
        static constexpr const char* text[] { "Accents: octave closes bar 1, fifth closes bar 2", "Accents: octave on beat 3 of each bar, a light echo at the end", "Accents: bar 1 rolls alone, octave and fifth lift bar 2" };
        const Line acc = figures[figure]; g.why.push_back (text[figure]);
        g.roles[Main] = join (m, acc);

        Line b = m; for (int i : { 2, 3 }) at (b, 16 + sk[i])->semi = -5;
        g.roles[Response] = join (b, answered (acc)); g.why.push_back ("B: same roll, the last two main notes go to the low fifth, the accents answer in the other bar");

        Line c = m;
        if (r.below (2) == 0) { std::erase_if (c, [] (auto& n) { return n.ghost && n.start < barTicks; }); g.why.push_back ("C: bar 1 drops the ghosts and shows the skeleton, the roll comes back in bar 2"); g.roles[Variation] = join (c, acc); }
        else { for (auto& n : c) if (! n.ghost) n.length = len (19); std::erase_if (c, [] (auto& n) { return n.ghost && n.start % (2 * stepTicks) == 0; }); g.why.push_back ("C: main notes ring longer, fewer ghosts, accents rest"); g.roles[Variation] = join (c, { a (28, 13) }); }

        Line d = m; drop (d, 24, 32);
        for (int s = 25; s < 32; ++s) { if (s == 28) continue; Note n = f (s, 8, s >= 30 ? -5 : 0, s >= 29 ? Strong : Light); n.velocity = 0.34f + 0.1f * (float) (s - 25); n.accent = s >= 29; d.push_back (n); }
        g.roles[Fill] = join (d, { a (12, 8) }); g.why.push_back ("D: the roll grows louder through the last half bar, ends on the low fifth, then root on A");
    }

    // ------------------------------------------------------------------ 3. Late Push
    static void latePush (Groove& g, Random& r)
    {
        g.swing = 0.0f;
        constexpr int late = 24;       // 12 ms at 126 BPM. Only the pushes are late, always by the same amount
        const int type = r.below (3), figure = r.below (2);
        const auto p = [&] (int s, int tenth, int semi = 0) { Note n = f (s, tenth, semi, Strong); n.micro = late; return n; };
        Line m;
        if (type == 0) { m = { f (0, 12, 0, Light), p (3, 27), f (10, 8, 0, Light), p (11, 25), f (16, 12, 0, Light), p (19, 27), f (26, 8, 0, Light), p (31, 10) }; g.why.push_back ("Foundation: short root on the one, pushes on 1a and 3a held across the kick, bar 2 pushes early into the next one"); }
        if (type == 1) { m = { f (2, 8, 0, Light), p (3, 26), p (7, 16), f (14, 8, 0, Light), f (18, 8, 0, Light), p (19, 26), p (23, 16), f (29, 7, 0, Light), p (31, 10) }; g.why.push_back ("Foundation: a light step leads into the push on 1a, second push on 2a, then space"); }
        if (type == 2) { m = { f (0, 14, 0, Light), p (7, 27), p (11, 17), f (16, 14, 0, Light), p (23, 27), f (29, 8, 0, Light), p (31, 10) }; g.why.push_back ("Foundation: root on the one, space, then pushes on 2a and 3a"); }
        g.why.push_back ("Timing: pushes sit 12 ms late at 126 BPM, everything else is on the grid");
        static const Line figures[3][2] {
            { { a (7, 8), a (23, 8), a (28, 12, 19) }, { a (14, 8), a (23, 8, 12, Light), a (24, 8, 12) } },
            { { a (10, 8), a (26, 8), a (27, 12, 19) }, { a (12, 8), a (27, 12, 15) } },
            { { a (4, 8), a (20, 8), a (27, 12, 19) }, { a (3, 8, 12, Light), a (4, 8), a (20, 12, 15) } } };
        Line acc = figures[type][figure]; for (auto& n : acc) if (n.semi == 15) n.semi = 12 + g.third;
        g.why.push_back ("Accents: short octaves in the space after the pushes, the last one opens to the " + std::string (acc.back().semi == 19 ? "fifth" : acc.back().semi == 12 ? "octave" : "third"));
        g.roles[Main] = join (m, acc);

        Line b = m; b.back().semi = -5; b[b.size() - 2].semi = -5;
        g.roles[Response] = join (b, answered (acc)); g.why.push_back ("B: same pushes, the pick-up at the end comes from the low fifth, the accents answer in the other bar");

        Line c = m;
        if (r.below (2) == 0) { std::erase_if (c, [] (auto& n) { return ! n.accent && n.start > 2 * stepTicks && n.start < barTicks; }); for (auto& n : c) if (n.accent && n.start < barTicks) n.length = len (36); g.why.push_back ("C: bar 1 keeps only the pushes and holds them longer"); g.roles[Variation] = join (c, { acc.back() }); }
        else { for (auto& n : c) if (n.accent) n.length = std::min (n.length, len (11)); g.why.push_back ("C: the pushes turn short and dry"); g.roles[Variation] = join (c, acc); }

        Line d = m; drop (d, 24, 32); Note last = p (31, 10, -5); last.glide = true; d.push_back (f (29, 8, -5, Light)); d.push_back (last);
        g.roles[Fill] = join (d, { a (26, 8, 19), a (27, 8, 12 + g.third), a (28, 8, 12) });
        g.why.push_back ("D: the foundation stops, the accents fall fifth, third, octave, a late low fifth slides into A");
    }

    // ------------------------------------------------------------------ 4. One Gap
    static void oneGap (Groove& g, Random& r)
    {
        g.swing = 0.10f;
        const int type = r.below (3);
        // the same figure in both bars; the silence sits at the same place every time
        struct Shape { Line bar; Line reply; int gapFrom, gapTo; const char* text; };
        const Shape shapes[] {
            { { f (0, 9), f (2, 8, 0, Light), f (3, 15), f (6, 15, 0, Light), f (14, 17) }, { a (11, 8), a (12, 12, 19) }, 8, 11, "Foundation: a tight figure on beats 1 and 2, silence over beat 3, back on 4&" },
            { { f (0, 14), f (6, 8), f (7, 8, 0, Light), f (10, 15), f (13, 8, 0, Light), f (14, 16) }, { a (5, 8), a (12, 8, 19) }, 2, 5, "Foundation: one hit on the one, silence over beat 2, then the figure drives to the end" },
            { { f (0, 9), f (3, 15), f (6, 8, 0, Light), f (7, 15), f (10, 9) }, { a (14, 8), a (15, 8, 19) }, 11, 14, "Foundation: the figure runs to beat 3, then the bass stops" } };
        const auto& x = shapes[type];
        const auto twice = [] (const Line& l) { Line o = l; for (auto n : l) { n.start += barTicks; o.push_back (n); } return o; };
        g.why.push_back (x.text); g.why.push_back ("Accents: the reply comes after the silence, never inside it");
        const bool sparse = r.below (2) == 0;                     // reply in both bars or only in bar 2
        Line m = twice (x.bar), acc = twice (x.reply);
        if (sparse) { std::erase_if (acc, [] (auto& n) { return n.start < barTicks && n.semi != 12; }); g.why.push_back ("Accents: bar 1 gives half of the reply, bar 2 all of it"); }
        g.roles[Main] = join (m, acc);

        Line b = m; b.back().semi = -5; if (type != 0) b[b.size() - 2].semi = -5;
        Line bAcc = acc; if (! bAcc.empty()) { bAcc.back().semi = 12 + g.third; }
        g.roles[Response] = join (b, bAcc); g.why.push_back ("B: same gap, the figure ends on the low fifth, the reply opens to the third");

        Line c = m, cAcc = acc;
        if (r.below (2) == 0) { for (auto& n : c) n.length = std::min (n.length, len (7)); g.why.push_back ("C: all notes short, the silence grows"); }
        else { std::erase_if (c, [] (auto& n) { return ! n.accent && n.start < barTicks; }); cAcc.erase (std::remove_if (cAcc.begin(), cAcc.end(), [] (auto& n) { return n.start < barTicks; }), cAcc.end()); g.why.push_back ("C: bar 1 loses the light notes and the reply, bar 2 answers as before"); }
        g.roles[Variation] = join (c, cAcc);

        Line d = m; drop (d, 16 + x.gapFrom, 32); Line run;
        // for the first time the gap is filled
        const int from = 16 + x.gapFrom; const int tones[] { 19, 12 + g.third, 12 };
        for (int i = 0; i < 3; ++i) run.push_back (a (from + i + (type == 1 ? 0 : 0), 8, tones[i], i == 1 ? Light : Strong));
        for (int s = from + 4; s < 30; s += 3) d.push_back (f (s, 9, 0, Light));
        d.push_back (f (30, 8, -5)); d.push_back (f (31, 9, -5, Light));
        g.roles[Fill] = join (d, run); g.why.push_back ("D: the accents fill the gap once, fifth, third, octave, then two low fifths lead into A");
    }
};
} // namespace nb2
