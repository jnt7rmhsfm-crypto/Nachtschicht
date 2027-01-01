#pragma once
// The Tech House generator. It does not pick finished patterns: it writes a bar by making decisions in the
// order a player would (where is the accent, what leads into it, what stays empty, how does the phrase answer),
// notes every decision in Scene::why, judges 64 versions with the named criteria in judge() and takes one of the best.
//
// One seed gives the same scene on every machine: own random numbers, whole-number scoring.
// Raise generatorVersion whenever the result of a seed changes.
#include <cstdlib>
#include "Scene.h"
#include "Sounds.h"

namespace nb2
{
constexpr int generatorVersion = 1;

class Random
{
public:
    explicit Random (uint64_t s) : state (s) {}
    uint64_t next()
    {
        uint64_t z = (state += 0x9e3779b97f4a7c15ull);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull; z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
        return z ^ (z >> 31);
    }
    int below (int n) { return (int) (next() % (uint64_t) std::max (n, 1)); }
    int between (int lo, int hi) { return lo + below (hi - lo + 1); }
    bool chance (int percent) { return below (100) < percent; }
    /** Index, chosen by weight. */
    template <size_t n> int weighted (const std::array<int, n>& w)
    {
        int sum = 0; for (int x : w) sum += x;
        int p = below (sum); size_t i = 0;
        while (p >= w[i]) p -= w[i++];
        return (int) i;
    }
private:
    uint64_t state;
};

// --- comparing bars ---------------------------------------------------------
inline uint32_t onsets (const Pattern& p) { uint32_t m = 0; for (auto& n : p.notes) if (! n.ghost) m |= 1u << (n.start / stepTicks); return m; }
inline int bits (uint32_t m) { int c = 0; for (; m; m &= m - 1) ++c; return c; }
/** Shared note starts in percent, ghosts do not count. */
inline int sameRhythm (const Pattern& a, const Pattern& b)
{
    const auto x = onsets (a), y = onsets (b);
    return (x | y) == 0 ? 100 : 100 * bits (x & y) / bits (x | y);
}
/** The main bar counts as much as the three others together. */
inline int sameRhythm (const Scene& a, const Scene& b)
{
    int s = 3 * sameRhythm (a.roles[0], b.roles[0]);
    for (size_t i = 1; i < numRoles; ++i) s += sameRhythm (a.roles[i], b.roles[i]);
    return s / 6;
}

class Generator
{
public:
    static constexpr int numCandidates = 64, maxSame = 60, historySize = 12;

    /** Pure function of seed, family and generator version. family -1 = the seed decides. */
    static Scene make (uint64_t seed, int family = -1)
    {
        Random r (seed);
        const int drawn = r.below (numFamilies);
        const int fam = family >= 0 ? family : drawn;
        struct Scored { Scene s; int score; };
        std::vector<Scored> good;
        for (int i = 0; i < numCandidates * 8 && (int) good.size() < numCandidates; ++i)
        {
            Scene s = compose (r, fam);
            if (broken (s) == nullptr) good.push_back ({ s, judge (s) });
        }
        if (good.empty()) return make (seed + 1, fam);      // never needed in 40000 tested seeds
        std::stable_sort (good.begin(), good.end(), [] (auto& a, auto& b) { return a.score > b.score; });
        static constexpr std::array<int, 6> luck { 6, 5, 4, 3, 2, 1 };     // better ones are more likely, not always the same winner
        Scene s = good[(size_t) std::min (r.weighted (luck), (int) good.size() - 1)].s;
        s.seed = seed; s.library = generatorVersion;
        s.sound = soundFor (s, seed);
        s.why.push_back (std::string ("Klang: ") + sounds()[(size_t) s.sound].name + ", weil die Noten im Schnitt " + std::to_string (meanLength (s)) + " % einer Sechzehntel dauern");
        return s;
    }

    /** What the button does: new seeds until the rhythm is far enough from the last results. */
    static Scene next (uint64_t seed, const std::vector<Scene>& history, int family = -1)
    {
        Random r (seed);
        Scene best; int bestSame = 1000;
        for (int i = 0; i < 24; ++i)
        {
            Scene s = make (r.next(), family);
            int same = 0;
            for (size_t h = history.size() > historySize ? history.size() - historySize : 0; h < history.size(); ++h) same = std::max (same, sameRhythm (s, history[h]));
            if (same < bestSame) { bestSame = same; best = s; }
            if (same <= maxSame) break;
        }
        return best;
    }

    /** The sound has its own random stream: it can be rolled or locked without touching the notes. */
    static int soundFor (const Scene& s, uint64_t soundSeed)
    {
        Random r (soundSeed ^ 0x5bd1e9955bd1e995ull);
        const int want = meanLength (s) < 110 ? 0 : meanLength (s) < 190 ? 1 : 2;      // short, medium, long notes
        std::vector<int> fit;
        for (size_t i = 0; i < sounds().size(); ++i)
        {
            const int off = std::abs (sounds()[i].ring - want);
            for (int k = 0; k < (off == 0 ? 3 : off == 1 ? 1 : 0); ++k) fit.push_back ((int) i);
        }
        return fit[(size_t) r.below ((int) fit.size())];
    }

    /** Mean note length without ghosts, in percent of a sixteenth. */
    static int meanLength (const Scene& s)
    {
        int sum = 0, n = 0;
        for (auto& x : s.roles[Main].notes) if (! x.ghost) { sum += x.length; ++n; }
        return n == 0 ? 0 : 100 * sum / (n * stepTicks);
    }

    /** Hard rules. Returns the broken rule, or nullptr. */
    static const char* broken (const Scene& s)
    {
        static constexpr int least[] { 4, 6, 3, 6 }, most[] { 8, 11, 8, 11 };
        for (size_t role = 0; role < numRoles; ++role)
        {
            const auto& n = s.roles[role].notes;
            if ((int) n.size() < least[s.family] - (role == Variation ? 1 : role == Fill ? 3 : 0)) return "too empty";
            if ((int) n.size() > most[s.family]) return "too full";
            int low = 0, high = 0, row = 1, onKick = 0;
            for (size_t i = 0; i < n.size(); ++i)
            {
                low = std::min (low, n[i].semi); high = std::max (high, n[i].semi);
                if (! n[i].ghost && stepOf (n[i]) % 4 == 0) ++onKick;
                if (i == 0) continue;
                if (std::abs (n[i].semi - n[i - 1].semi) > 8) return "leap";
                row = stepOf (n[i]) - stepOf (n[i - 1]) == 1 ? row + 1 : 1;
                if (row > (s.family == GhostRoller || s.family == OneGap ? 4 : 3)) return "machine gun";
            }
            if (high - low > 10) return "two registers";
            if (onKick > 2) return "fights the kick";
            if (longestRest (s.roles[role]) < 2) return "no air";
        }
        if (! hasSignature (s)) return "family not recognisable";
        for (size_t role : { (size_t) Response, (size_t) Variation }) if (keptAccents (s.roles[Main], s.roles[role]) < 60) return "lost the theme";
        for (size_t i = 0; i < numRoles; ++i) for (size_t j = 0; j < i; ++j) if (changes (s.roles[i], s.roles[j]) < 2) return "no real variation";
        const auto& end = s.roles[Fill].notes.back();
        if (stepOf (end) < 13) return "fill does not lead on";
        return nullptr;
    }

    /** What makes a bar belong to its family. */
    static bool hasSignature (const Scene& s)
    {
        const auto& a = s.roles[Main];
        int offbeat = 0, ghosts = 0, push = 0;
        for (auto& n : a.notes)
        {
            const int st = stepOf (n);
            if (n.accent && st % 4 == 2) ++offbeat;
            if (n.ghost) ++ghosts;
            if (n.accent && st % 4 == 3 && n.length > stepTicks) ++push;
        }
        switch (s.family)
        {
            case OffbeatAnchor: return offbeat >= 2 && ghosts <= 2;
            case GhostRoller:   return ghosts >= 2;
            case LatePush:      return push >= 1;
            default:            // the same hole in A, B and C, and no second one in A
                return longestRest (a) >= 4 && secondRest (a) <= 2 && longestRest (s.roles[Response]) >= 4 && longestRest (s.roles[Variation]) >= 4;
        }
    }

    static int keptAccents (const Pattern& a, const Pattern& b)
    {
        int all = 0, kept = 0;
        for (auto& n : a.notes) if (n.accent) { ++all; for (auto& m : b.notes) if (m.accent && m.start == n.start) { ++kept; break; } }
        return all == 0 ? 100 : 100 * kept / all;
    }
    /** Notes that are new, gone or have another pitch. */
    static int changes (const Pattern& a, const Pattern& b)
    {
        int same = 0;
        for (auto& x : a.notes) for (auto& y : b.notes) if (x.start == y.start && x.semi == y.semi && x.ghost == y.ghost) { ++same; break; }
        return (int) (a.notes.size() + b.notes.size()) - 2 * same;
    }
    static int stepOf (const Note& n) { return n.start / stepTicks; }
    static int longestRest (const Pattern& p) { return rests (p)[0]; }
    static int secondRest (const Pattern& p) { return rests (p)[1]; }

    /** Named criteria, whole numbers. Higher is better. */
    static int judge (const Scene& s)
    {
        int total = 1000;
        const auto& a = s.roles[Main];
        for (auto& p : s.roles)
        {
            int root = 0, loud = 0, clash = 0, off = 0;
            for (auto& n : p.notes)
            {
                const int st = stepOf (n);
                if (st % 4 != 0) ++off;
                if (n.ghost) continue;
                ++loud; if (n.semi == 0) ++root;
                if (st % 4 == 0) ++clash;
                if (! n.accent) continue;
                for (int k = 4; k < 20; k += 4) if (n.start < k * stepTicks && n.start + n.length > (k + 1) * stepTicks) clash += 1;   // rings through the kick
            }
            const int home = 100 * root / std::max (1, loud);
            total -= std::max (0, 55 - home) + std::max (0, home - 90) / 2;          // root is home, but not alone
            total -= 15 * clash;                                                     // leave room for the kick
            total -= std::max (0, 75 - 100 * off / (int) p.notes.size());            // syncopation
        }
        // accents at unequal distances swing more than an even grid
        std::vector<int> acc; for (auto& n : a.notes) if (n.accent) acc.push_back (stepOf (n));
        int kinds = 0; uint32_t seen = 0;
        for (size_t i = 0; i < acc.size(); ++i) { const int d = (acc[(i + 1) % acc.size()] - acc[i] + 16) % 16; if (! (seen >> d & 1)) { seen |= 1u << d; ++kinds; } }
        total += 20 * std::min (kinds, 3);
        // relation of the roles: answer close, variation further, fill furthest
        const auto near = [&] (Role x, int want) { return std::abs (sameRhythm (a, s.roles[x]) - want); };
        total -= near (Response, 75) + near (Variation, 65) + near (Fill, 50);
        // question and answer do not end the same way
        if (a.notes.back().semi == s.roles[Response].notes.back().semi) total -= 30;
        return total;
    }

private:
    enum Kind { None = 0, Ghost, Normal, Accent };
    struct Hit { Kind kind = None; int semi = 0; int hold = 0; bool glide = false; };      // hold: wanted length in steps, 0 = by articulation
    using Bar = std::array<Hit, 16>;
    struct Plan { int colour = 0, second = 0, touch = 100, ghost = 30, normal = 70, accent = 95, swing = 0, gapFrom = -1, gapLen = 0; };

    static std::array<int, 2> rests (const Pattern& p)
    {
        // silent steps between notes, around the bar line, by note starts and real lengths
        std::array<int, 2> top { 0, 0 };
        uint32_t used = 0;
        for (auto& n : p.notes) for (int t = stepOf (n); t * stepTicks < n.start + n.length; ++t) used |= 1u << (t & 15);
        if (used == 0) return { 16, 16 };
        int first = 0; while (! (used >> first & 1)) ++first;
        for (int i = 1, run = 0; i <= 16; ++i)
        {
            if (! (used >> ((first + i) & 15) & 1)) { ++run; continue; }
            if (run > top[0]) { top[1] = top[0]; top[0] = run; } else top[1] = std::max (top[1], run);
            run = 0;
        }
        return top;
    }

    static std::string at (int step) { return "Schlag " + std::to_string (step / 4 + 1) + (step % 4 == 0 ? "" : step % 4 == 1 ? "e" : step % 4 == 2 ? "und" : "a"); }
    static const char* toneName (int semi)
    {
        switch (semi) { case -5: return "tiefe Quinte"; case -2: return "kleine Septime"; case 1: return "Halbton darüber"; case 3: return "Mollterz"; case 5: return "Quarte"; case 7: return "Quinte"; default: return "Grundton"; }
    }

    static Scene compose (Random& r, int family)
    {
        Scene s; s.family = family;
        auto& why = s.why;
        Plan p;
        // --- 1. tonal colour: one main colour tone, a second one that moves the other way
        static constexpr std::array<int, 6> tones { -2, 3, -5, 5, 7, 1 };
        static constexpr int weights[numFamilies][6] { { 5, 4, 3, 2, 1, 1 }, { 5, 3, 3, 1, 1, 1 }, { 4, 4, 2, 3, 2, 1 }, { 5, 4, 2, 2, 1, 1 } };
        std::array<int, 6> w; for (size_t i = 0; i < 6; ++i) w[i] = weights[family][i];
        p.colour = tones[(size_t) r.weighted (w)];
        static constexpr int partner[][3] { { 3, -5, 5 }, { -2, 5, -2 }, { -2, 3, -2 }, { 3, -2, 3 }, { 5, 3, 3 }, { -2, -2, 3 } };
        for (size_t i = 0; i < 6; ++i) if (tones[i] == p.colour) p.second = partner[i][r.below (3)];
        why.push_back (std::string ("Farbe: ") + toneName (p.colour) + ", Gegenfarbe " + toneName (p.second));

        // --- 2. touch and feel
        static constexpr int touches[numFamilies][4] { { 70, 140, 190, 190 }, { 65, 65, 85, 100 }, { 100, 150, 200, 200 }, { 65, 80, 100, 100 } };
        p.touch = touches[family][r.below (4)];
        p.accent = r.between (92, 100); p.normal = r.between (66, 76); p.ghost = r.between (26, 38);
        p.swing = r.weighted (std::array<int, 3> { 4, 4, 2 }) * 11;                   // 0, 5 or 11 ms at 128 BPM
        why.push_back (std::string ("Spielweise: ") + (p.touch < 90 ? "kurz" : p.touch < 150 ? "mittel" : "lang") + (p.swing == 0 ? ", gerade" : p.swing < 15 ? ", leicht geschwungen" : ", deutlich geschwungen"));

        // --- 3. the main bar
        Bar a {};
        switch (family)
        {
            case OffbeatAnchor: anchor (a, r, why); break;
            case GhostRoller:   roller (a, r, why); break;
            case LatePush:      push (a, r, why); break;
            default:            oneGap (a, r, p, why); break;
        }
        melody (a, r, p, why);
        // --- 4. the three other roles grow out of it
        const Bar b = response (a, r, p, family, why), c = variation (a, r, p, family, why), d = fill (a, r, p, why);
        s.roles[Main] = play (a, p); s.roles[Response] = play (b, p); s.roles[Variation] = play (c, p); s.roles[Fill] = play (d, p);
        static constexpr const char* forms[] { "ABACABAD", "AABAACAD", "ABADABCD" };
        s.form = forms[r.weighted (std::array<int, 3> { 5, 3, 2 })];
        why.push_back ("Form: " + s.form);
        return s;
    }

    // --- the four families -----------------------------------------------------
    /** Offbeat Anchor: the offbeat eighths carry. Interest comes from one or two deliberate breaks of that grid. */
    static void anchor (Bar& a, Random& r, std::vector<std::string>& why)
    {
        for (int s : { 2, 6, 10, 14 }) a[(size_t) s].kind = Accent;
        const int spot = std::array<int, 4> { 6, 10, 14, 2 }[(size_t) r.weighted (std::array<int, 4> { 4, 4, 4, 1 })];
        switch (r.below (3))
        {
            case 0: a[(size_t) spot] = {}; why.push_back ("Bruch: " + at (spot) + " bleibt leer und wird erwartet"); break;
            case 1: { const int to = spot + (r.chance (65) || spot == 2 ? 1 : -1); a[(size_t) spot] = {}; a[(size_t) to].kind = Accent; why.push_back ("Bruch: " + at (spot) + (to > spot ? " kommt eine Sechzehntel später" : " kommt eine Sechzehntel früher")); break; }
            default: a[(size_t) spot + 1].kind = Normal; a[(size_t) spot].hold = 1; why.push_back ("Bruch: " + at (spot) + " schlägt doppelt"); break;
        }
        if (r.chance (60))
        {
            // one lighter offbeat makes the others heavier
            const int soft = std::array<int, 3> { 6, 10, 14 }[(size_t) r.below (3)];
            if (a[(size_t) soft].kind == Accent) { a[(size_t) soft].kind = Normal; why.push_back ("Gewicht: " + at (soft) + " zurückgenommen"); }
        }
        const int leads = r.between (0, 2);
        for (int i = 0; i < leads; ++i) lead (a, r, r.chance (60) ? Ghost : Normal, why);
    }

    /** Ghost Roller: two or three accents, quiet sixteenths roll towards them and get louder on the way. */
    static void roller (Bar& a, Random& r, std::vector<std::string>& why)
    {
        int pos = r.between (2, 3); std::string where;
        std::vector<int> acc { pos };
        pos += r.between (5, 8); acc.push_back (std::min (pos, 11));
        if (r.chance (45) && acc.back() <= 11) acc.push_back (std::min (acc.back() + r.between (3, 4), 15));
        for (int s : acc) { a[(size_t) s].kind = Accent; where += (where.empty() ? "" : ", ") + at (s); }
        why.push_back ("Akzente: " + where);
        const int rolls = (int) acc.size() == 2 ? 2 : r.between (1, 2);
        for (int i = 0; i < rolls; ++i)
        {
            const int target = acc[(acc.size() - 1 - (size_t) i) % acc.size()], n = r.between (2, 3);
            const bool before = r.chance (65);
            int done = 0;
            for (int k = 1; k <= n; ++k)
            {
                const int s = before ? target - k : target + k;
                if (s < 1 || s > 15 || a[(size_t) s].kind != None) break;
                if (s % 4 == 0 && r.chance (60)) continue;                      // step over the kick
                a[(size_t) s].kind = Ghost; ++done;
            }
            if (done > 0) why.push_back (std::string ("Roller: ") + std::to_string (done) + " leise Noten " + (before ? "vor " : "nach ") + at (target));
        }
        // a few answers in between keep the roll from being only a pick-up
        const int extra = r.between (1, 3);
        for (int i = 0; i < extra; ++i)
        {
            const int s = std::array<int, 7> { 6, 7, 10, 13, 14, 15, 5 }[(size_t) r.below (7)];
            if (a[(size_t) s].kind == None) { a[(size_t) s].kind = Normal; why.push_back ("Gegenstimme: " + at (s)); }
        }
    }

    /** Late Push: the main note comes one sixteenth before the kick and is held across it. */
    static void push (Bar& a, Random& r, std::vector<std::string>& why)
    {
        static constexpr int first[] { 3, 7, 11, 7, 15 };
        const int main = first[r.below (5)];
        const int hold = r.between (2, 4);
        a[(size_t) main] = { Accent, 0, hold, false };
        why.push_back ("Push: " + at (main) + ", " + std::to_string (hold) + " Sechzehntel über die Kick gehalten");
        if (r.chance (55))
        {
            const int second = (main + (r.chance (70) ? 8 : 4)) % 16;
            a[(size_t) second] = { Accent, 0, r.between (2, 3), false };
            why.push_back ("Zweiter Push: " + at (second));
        }
        else
        {
            const int far = (main + 7 + 4 * r.below (2)) % 16;                    // an offbeat on the other side of the bar
            a[(size_t) far].kind = Accent;
            why.push_back ("Gegengewicht: Akzent auf " + at (far));
        }
        // the push needs something to push away from
        const int from = main - std::array<int, 3> { 1, 2, 3 }[(size_t) r.weighted (std::array<int, 3> { 2, 2, 3 })];
        if (from >= 0 && a[(size_t) from].kind == None) { a[(size_t) from].kind = from == main - 1 && r.chance (50) ? Ghost : Normal; why.push_back ("Anlauf: " + at (from)); }
        const int extra = r.between (0, 2);
        for (int i = 0; i < extra; ++i)
        {
            const int s = std::array<int, 6> { 2, 6, 10, 14, 5, 13 }[(size_t) r.below (6)];
            if (a[(size_t) s].kind == None) { a[(size_t) s].kind = r.chance (70) ? Normal : Ghost; why.push_back ("Füllung: " + at (s)); }
        }
    }

    /** One Gap: a busy figure with exactly one hole. The note after the hole is the event of the bar. */
    static void oneGap (Bar& a, Random& r, Plan& p, std::vector<std::string>& why)
    {
        const int len = r.between (4, 6);
        const int back = std::array<int, 7> { 2, 3, 6, 7, 10, 11, 14 }[(size_t) r.below (7)];       // re-entry, never on a kick
        const int from = (back - len + 16) % 16;
        p.gapFrom = from; p.gapLen = len;
        why.push_back ("Lücke: " + std::to_string (len) + " Sechzehntel frei ab " + at (from) + ", Wiedereinstieg auf " + at (back));
        const auto inGap = [&] (int s) { return (s - from + 16) % 16 < len; };
        // the figure: a cell of two or three sixteenths that runs against the four of the kick
        const int cell = r.weighted (std::array<int, 3> { 4, 3, 3 });
        static constexpr const char* names[] { "Dreierkette (x.x gegen vier)", "Paare auf und/a", "Achtel mit Zwischenschlag" };
        why.push_back (std::string ("Figur: ") + names[cell]);
        for (int k = 0; k < 16 - len; ++k)
        {
            const int s = (back + k) % 16;
            bool on = cell == 0 ? k % 3 != 1 : cell == 1 ? s % 4 >= 2 : (s % 2 == 0 || r.chance (25));
            if (s % 4 == 0 && r.chance (70)) on = false;
            if (on && ! inGap (s)) a[(size_t) s].kind = Normal;
        }
        a[(size_t) back] = { Accent, 0, r.between (1, 2), false };
        const int last = (from + 15) % 16;
        a[(size_t) last] = { last % 4 == 0 ? Normal : Accent, 0, 1, false };
        int mid = (back + (16 - len) / 2) % 16;                                         // one more accent between the two edges
        for (int k = 0; k < 3; ++k, mid = (mid + 1) % 16) if (a[(size_t) mid].kind == Normal && mid % 4 != 0) { a[(size_t) mid].kind = Accent; break; }
        for (auto& h : a) if (h.kind == Normal && r.chance (35)) h.kind = Ghost;
    }

    /** A note that leads into an accent: directly before it or two steps before. */
    static void lead (Bar& a, Random& r, Kind kind, std::vector<std::string>& why)
    {
        std::vector<int> spots;
        for (int s = 1; s < 16; ++s) if (a[(size_t) s].kind == Accent) for (int d : { 1, 3 }) if (s - d > 0 && a[(size_t) (s - d)].kind == None) spots.push_back (s - d);
        if (spots.empty()) return;
        const int s = spots[(size_t) r.below ((int) spots.size())];
        a[(size_t) s].kind = kind;
        why.push_back (std::string (kind == Ghost ? "Ghost Note" : "Auftakt") + " auf " + at (s));
    }

    // --- pitch -----------------------------------------------------------------
    static std::vector<int> loud (const Bar& a, int from = 0) { std::vector<int> v; for (int s = from; s < 16; ++s) if (a[(size_t) s].kind >= Normal) v.push_back (s); return v; }

    static void melody (Bar& a, Random& r, const Plan& p, std::vector<std::string>& why)
    {
        const auto v = loud (a);
        if (v.size() < 2) return;
        const int n = (int) v.size();
        switch (r.weighted (std::array<int, 5> { 3, 3, 3, 2, 2 }))
        {
            case 0: a[(size_t) v.back()].semi = p.colour; why.push_back (std::string ("Linie: Grundton, letzte Note öffnet, Ton: ") + toneName (p.colour)); break;
            case 1:
            {
                const int k = r.between (1, std::max (1, n - 2)); a[(size_t) v[(size_t) k]].semi = p.colour;
                why.push_back (std::string ("Linie: ") + toneName (p.colour) + " in der Mitte auf " + at (v[(size_t) k]) + ", dann zurück"); break;
            }
            case 2:
                if (n >= 4) { a[(size_t) v[(size_t) n - 2]].semi = p.colour; a[(size_t) v.back()].semi = p.second; why.push_back (std::string ("Linie: Frage am Ende über ") + toneName (p.colour) + " und " + toneName (p.second)); }
                else { a[(size_t) v.back()].semi = p.second; why.push_back (std::string ("Linie: letzte Note ") + toneName (p.second)); }
                break;
            case 3:
            {
                // the weak notes speak in the colour, the accents stay home
                int k = 0; for (int s : v) if (a[(size_t) s].kind == Normal && k++ < 2) a[(size_t) s].semi = p.colour;
                if (k == 0) a[(size_t) v.back()].semi = p.colour;
                why.push_back (std::string ("Linie: Akzente auf dem Grundton, Nebennoten: ") + toneName (p.colour)); break;
            }
            default:
            {
                // start away from home and arrive
                a[(size_t) v[0]].semi = p.colour; why.push_back (std::string ("Linie: beginnt entfernt, Ton: ") + toneName (p.colour) + ", und löst sich in den Grundton"); break;
            }
        }
        // a neighbour that follows directly may slide
        if (r.chance (25))
            for (int s = 0; s < 15; ++s)
                if (a[(size_t) s].kind >= Normal && a[(size_t) s + 1].kind >= Normal && a[(size_t) s].semi != a[(size_t) s + 1].semi) { a[(size_t) s].glide = true; why.push_back ("Slide: " + at (s) + " zieht in die naechste Note"); break; }
    }

    // --- roles -----------------------------------------------------------------
    static bool gapStep (const Plan& p, int s) { return p.gapLen > 0 && (s - p.gapFrom + 16) % 16 < p.gapLen; }

    /** B: same question, other ending. */
    static Bar response (const Bar& a, Random& r, const Plan& p, int family, std::vector<std::string>& why)
    {
        Bar b = a;
        const auto v = loud (a);
        if (v.empty()) return b;
        const bool open = a[(size_t) v.back()].semi != 0;
        auto& end = b[(size_t) v.back()];
        end.semi = open ? 0 : (r.chance (70) ? p.colour : p.second); end.glide = false;
        std::string text = open ? "Antwort B: kehrt am Ende zum Grundton zurück" : std::string ("Antwort B: endet offen, Ton: ") + toneName (end.semi);
        // and one rhythmic reply in the last half
        for (int tries = 0; tries < 8; ++tries)
        {
            const int s = r.between (family == OneGap ? 1 : 8, 15);
            if (gapStep (p, s) || s % 4 == 0) continue;
            auto& h = b[(size_t) s];
            if (h.kind == None) { h = { r.chance (60) ? Normal : Ghost, end.semi == 0 && r.chance (50) ? p.second : 0, 1, false }; text += ", neue Note auf " + at (s); break; }
            if (h.kind == Normal || h.kind == Ghost) { h = {}; text += ", dafuer Pause auf " + at (s); break; }
        }
        why.push_back (text);
        return b;
    }

    /** C: one clear change of the whole phrase. */
    static Bar variation (const Bar& a, Random& r, const Plan& p, int family, std::vector<std::string>& why)
    {
        Bar c = a;
        switch (r.below (family == GhostRoller || family == OneGap ? 2 : 3))
        {
            case 0:
            {
                int gone = 0;
                for (int s = 0; s < 16; ++s) if (c[(size_t) s].kind == Ghost || (c[(size_t) s].kind == Normal && gone < 2 && r.chance (60)))
                { if (family == GhostRoller && c[(size_t) s].kind == Ghost && r.chance (50)) continue; c[(size_t) s] = {}; if (++gone == 3) break; }
                const auto v = loud (c);
                if (gone < 2 && ! v.empty()) c[(size_t) v[v.size() / 2]].semi = p.second;
                why.push_back ("Variation C: ausgedünnt, mehr Luft (" + std::to_string (gone) + " Noten weniger)");
                break;
            }
            case 1:
            {
                // a longer stretch moves as one; its own colour notes come home
                const int from = r.chance (60) ? 8 : 0, to = from + 8, lift = std::abs (p.colour) <= 5 ? p.colour : p.second;
                for (int s = from; s < to; ++s) if (c[(size_t) s].kind != None) { auto& h = c[(size_t) s]; h.semi = h.semi == 0 ? lift : 0; h.glide = false; }
                why.push_back (std::string ("Variation C: ") + (from == 8 ? "zweite" : "erste") + " Takthälfte wandert geschlossen, Ton: " + toneName (lift));
                break;
            }
            default:
            {
                // call and response inside the bar: accents keep their place, the light notes are mirrored from the first half
                for (int s = 8; s < 16; ++s) if (c[(size_t) s].kind != Accent) c[(size_t) s] = {};
                for (int s = 1; s < 8; ++s) if (a[(size_t) s].kind != None && a[(size_t) s].kind != Accent && c[(size_t) s + 8].kind == None) c[(size_t) s + 8] = a[(size_t) s];
                const auto v = loud (c); if (! v.empty()) c[(size_t) v.back()].semi = p.second;
                why.push_back ("Variation C: zweite Takthälfte übernimmt die Nebennoten der ersten");
                break;
            }
        }
        return c;
    }

    /** D: keeps the first half, then walks back to the one. Distances get shorter, the line goes one way. */
    static Bar fill (const Bar& a, Random& r, const Plan& p, std::vector<std::string>& why)
    {
        Bar d = a;
        const int start = p.gapLen > 0 && p.gapFrom >= 6 && p.gapFrom <= 11 ? 10 : r.between (9, 11);
        for (int s = start; s < 16; ++s) d[(size_t) s] = {};
        const int type = r.weighted (std::array<int, 4> { 6, 2, 2, 2 });
        if (type == 1)
        {
            // the bass stops early; the silence is the fill
            for (int s = 8; s < 16; ++s) d[(size_t) s] = {};
            const int s = r.between (14, 15);
            d[(size_t) s] = { Accent, r.chance (60) ? p.colour : 0, 1, false };
            why.push_back ("Fill D: Bass setzt ab der Taktmitte aus, nur ein Auftakt auf " + at (s));
            return d;
        }
        if (type == 2)
        {
            // a short roll on one tone, last note jumps into the one
            const int from = r.between (12, 13);
            for (int s = from; s < 16; ++s) d[(size_t) s] = { s == from && from == 12 ? Ghost : s == 15 ? Accent : Normal, s == 15 ? p.colour : 0, 0, false };
            if (start <= 10) d[10] = { Accent, 0, 0, false };
            why.push_back ("Fill D: kurzer Wirbel auf dem Grundton ab " + at (from) + ", letzte Note " + toneName (p.colour));
            return d;
        }
        if (type == 3)
        {
            // the theme keeps running, only its end turns: two notes, far apart in pitch
            d = a;
            for (int s = 12; s < 16; ++s) d[(size_t) s] = {};
            const int s = r.between (12, 13);
            d[(size_t) s] = { Normal, p.second, 0, false }; d[15] = { Accent, p.colour, 0, false };
            why.push_back (std::string ("Fill D: Thema läuft weiter, Wendung am Ende über ") + toneName (p.second) + " und " + toneName (p.colour));
            return d;
        }
        static constexpr int walks[][4] { { 0, -5, -5, -2 }, { 0, 5, 3, -2 }, { 0, 3, 0, -2 }, { -2, 0, 3, 5 }, { 0, 0, 3, 1 }, { 0, -2, -5, -2 }, { 7, 5, 3, 0 }, { 0, -5, -2, -1 } };
        static constexpr const char* names[] { "von unten über Quinte und Septime", "von oben über Quarte und Mollterz zur Septime", "über die Mollterz zurück zur Septime", "steigend bis zur Quarte", "mit Halbton von oben", "über die tiefe Quinte", "fallend von der Quinte zum Grundton", "von unten mit Leitton" };
        const int walk = r.weighted (std::array<int, 8> { 4, 4, 3, 2, 1, 3, 2, 1 });
        static constexpr int tails[][4] { { 10, 13, 14, 15 }, { 10, 12, 14, 15 }, { 10, 11, 13, 15 }, { 11, 13, 14, 15 }, { 10, 13, 15, -1 }, { 11, 14, 15, -1 } };
        const auto& t = tails[r.below (6)];
        const int n = t[3] < 0 ? 3 : 4;
        for (int i = 0; i < n; ++i)
        {
            const int s = std::max (t[i], start);
            d[(size_t) s] = { i == 0 || i == n - 1 ? Accent : Normal, walks[walk][4 - n + i], 0, false };
        }
        if (r.chance (30)) for (int s = start; s < 15; ++s) if (d[(size_t) s].kind != None && d[(size_t) s + 1].kind != None && d[(size_t) s].semi != d[(size_t) s + 1].semi) { d[(size_t) s].glide = true; break; }
        why.push_back (std::string ("Fill D: ") + std::to_string (n) + " Noten, Abstände werden enger, zurück zur Eins " + names[walk]);
        return d;
    }

    // --- from steps to notes -----------------------------------------------------
    static Pattern play (const Bar& b, const Plan& p)
    {
        Pattern out;
        for (int s = 0; s < 16; ++s)
        {
            const auto& h = b[(size_t) s];
            if (h.kind == None) continue;
            int room = 1; while (room < 16 && b[(size_t) ((s + room) % 16)].kind == None) ++room;
            Note n;
            n.start = s * stepTicks; n.semi = h.semi; n.accent = h.kind == Accent; n.ghost = h.kind == Ghost;
            // ghosts borrow the pitch of the note they lead into, so they never sound like wrong notes
            if (n.ghost) for (int k = 1; k < 4; ++k) { const auto& t = b[(size_t) ((s + k) % 16)]; if (t.kind >= Normal) { n.semi = s + k < 16 ? t.semi : 0; break; } }
            // length: written hold, else the touch; only a push may ring across a kick
            int len = h.hold > 0 ? h.hold * stepTicks * (p.touch < 90 && h.hold == 1 ? p.touch : 100) / 100 : stepTicks * p.touch / 100;
            if (h.hold < 2) len = std::min (len, (4 - s % 4) * stepTicks);
            if (n.ghost) len = stepTicks * 55 / 100;
            n.length = std::min (len, room * stepTicks);
            if (h.glide && room == 1) { n.length = stepTicks; n.glide = true; }
            // velocity: accents lead, offbeats a little stronger than e and a, ghosts grow towards the next accent
            int v = n.accent ? p.accent : n.ghost ? p.ghost : p.normal;
            if (! n.accent) v += s % 4 == 2 ? 3 : s % 4 == 1 ? -3 : 0;
            if (n.ghost && b[(size_t) ((s + 1) % 16)].kind == Accent) v += 7;
            n.velocity = (float) std::clamp (v, 20, 100) / 100.0f;
            // timing: swing on the off sixteenths, pushes stay on the front edge, ghosts sit back
            n.micro = h.hold >= 2 && s % 4 == 3 ? -6 : (s & 1 ? p.swing : 0) + (n.ghost ? 6 : 0);
            out.notes.push_back (n);
        }
        return out;
    }
};
} // namespace nb2
