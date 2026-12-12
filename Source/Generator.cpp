#include "Generator.h"
#include <map>

namespace ns
{
using juce::Random;
using Hit = Generator::Hit;

namespace
{
bool chance (Random& r, float p) { return r.nextFloat() < p; }
template <typename T> const T& pick (Random& r, const std::vector<T>& v) { return v[(size_t) r.nextInt ((int) v.size())]; }

int countNotes (const std::string& bar) { int c = 0; for (char ch : bar) if (ch != '.' && ch != '-') ++c; return c; }

/** Picks a template, using density to prefer sparse or busier ones. */
const std::string& pickByDensity (Random& r, const std::vector<std::string>& list, float density)
{
    std::vector<const std::string*> sorted;
    for (auto& s : list) sorted.push_back (&s);
    std::stable_sort (sorted.begin(), sorted.end(), [] (auto* a, auto* b) { return countNotes (*a) < countNotes (*b); });
    const int n = (int) sorted.size();
    int lo = 0, hi = n;
    if (density < 0.35f) hi = juce::jmax (1, (n + 1) / 2);
    else if (density > 0.65f) lo = n / 2;
    return *sorted[(size_t) (lo + r.nextInt (juce::jmax (1, hi - lo)))];
}

// ---------------------------------------------------------------- progressions
std::array<int, 4> chooseProgression (Random& r, Role role)
{
    // chord root per 2-bar section; this music mostly sits on one or two chords
    struct P { std::array<int, 4> p; int w; };
    static const std::vector<P> list {
        { { 0, 0, 0, 0 }, 4 }, { { 0, 0, 5, 5 }, 2 }, { { 0, 0, 3, 3 }, 2 },
        { { 0, 0, 6, 6 }, 1 }, { { 0, 3, 0, 3 }, 1 }, { { 0, 5, 0, 6 }, 1 } };
    int total = 0; for (auto& p : list) total += p.w;
    if (role == Role::Bass && chance (r, 0.3f)) return { 0, 0, 0, 0 };
    int x = r.nextInt (total);
    for (auto& p : list) { if (x < p.w) return p.p; x -= p.w; }
    return { 0, 0, 0, 0 };
}

// ---------------------------------------------------------------- bass
// R root, O octave, F fifth, T third, S seventh below; lowercase = slide into next note
struct BassTpl { std::string bar; char tag; };
const std::vector<BassTpl>& bassTemplates()
{
    static const std::vector<BassTpl> t {
        { "..R-..R-..R-..R-", 'o' }, { "..R-..R-..R-..O-", 'o' }, { "..R...R...R...R.", 'o' }, { "..R-..O-..R-..R.", 'o' },
        { ".RRR.RRR.RRR.RRR", 'r' }, { ".RR..RR..RR..RRO", 'r' }, { ".RRO.RRR.RRO.RRF", 'r' }, { ".R.R.R.R.R.R.ROR", 'r' },
        { "..R..R.R..R..R..", 's' }, { "...R..R...R..R.R", 's' }, { "..R.R...R.R...O.", 's' }, { "..R..R....R.R..O", 's' },
        { "..R-.R..R.R-..R.", 'h' }, { "...R-.R...R-.RO.", 'h' }, { "..R...R.R.R...R.", 'h' }, { "..R-..R..R..R-..", 'h' },
        { "RrOr.RFr.ROr.SRO", 'a' }, { "R.Or.R.RrR.O.RrO", 'a' }, { ".RrO.R.R.rRO.R.F", 'a' } };
    return t;
}
const std::vector<std::string>& bassFills() { static const std::vector<std::string> f { "..O.", ".RO.", "..RO", ".F.R", "OR.R", "..F-", ".R.O" }; return f; }

std::string grooveTags (int groove)
{
    switch (groove)
    {
        case 0: return "hsa";
        case 1: return "hso";
        case 2: return "sh";
        case 3: return "o";
        case 4: return "s";
        case 5: return "ra";
    }
    return "h";
}

int bassDegree (char c, int n)
{
    switch (std::toupper (c))
    {
        case 'O': return n;
        case 'F': return 4;
        case 'T': return 2;
        case 'S': return -1;
        default:  return 0;
    }
}

// ---------------------------------------------------------------- chords / stabs / hooks
const std::vector<std::string>& stabTemplates()
{
    static const std::vector<std::string> t {
        "..x..x..........", "...x..x.........", "..x...x...x.....", "......x...x..x..", "..x..x....x.....",
        "x..x..x.........", "...x.....x..x...", "..x-..x-........", "..x.......x.....", ".x..x..x........" };
    return t;
}
const std::vector<std::string>& chordTemplates()
{
    static const std::vector<std::string> t {
        "x-----..x-----..", "x-------........", "x--x--x---------", "..x-----..x-----", "x-----x-----x---", "x---------x-----" };
    return t;
}
const std::vector<std::string>& hookTemplates (Role role)
{
    static const std::vector<std::string> pluck {
        "x..x..x.........", "..x..x..x.......", "x..x..x...x.....", "...x..x..x..x...", "x.x...x..x......",
        "..x...x.x...x...", "x..x...x..x.....", ".x..x..x........", "x..x..x..x..x...", "x-.x-.x-........" };
    static const std::vector<std::string> lead {
        "x--x--x---......", "x---..x-..x-----", "x-.x-.x---......", "..x--x--x-------", "x--x--x--x--x---", "x-----x-..x-...." };
    return role == Role::Lead ? lead : pluck;
}
const std::vector<std::vector<int>>& hookPitches()
{
    static const std::vector<std::vector<int>> p {
        { 0, 0, 2, 0 }, { 4, 2, 0 }, { 0, 2, 4, 2 }, { 7, 4, 2, 0 }, { 0, -1, 0, 2 }, { 2, 0, 2, 4 }, { 0, 0, 4, 3 },
        { 4, 4, 2, 4 }, { 0, 3, 2, 0 }, { 0, 2, 0, -2 }, { 0, 0, 0, 7 }, { 2, 2, 0 }, { 4, 3, 2, 0 }, { 0, 4, 0, 2 } };
    return p;
}
const std::vector<std::vector<int>>& arpCells()
{
    static const std::vector<std::vector<int>> c { { 0, 2, 4, 7 }, { 0, 4, 7, 4 }, { 0, 7, 4, 2 }, { 0, 2, 4, 2 }, { 7, 4, 2, 0 }, { 0, 0, 7, 0 }, { 0, 4, 2, 4 } };
    return c;
}
const std::vector<std::string>& arpGates()
{
    static const std::vector<std::string> g { "x.x.x.x.x.x.x.x.", "xx.xx.xx.xx.xx.x", "x.xxx.xxx.xxx.xx", "xxx.xxx.xxx.xx.x", "xxxxxxxxxxxxxxxx", ".x.x.x.x.x.x.x.x" };
    return g;
}

/** Converts one bar string into hits; extend '-' marks. pitchOf(i, ch) gives degrees for the i-th note. */
template <typename F>
void addBar (std::vector<Hit>& hits, const std::string& bar, int barIndex, F pitchOf)
{
    int noteIdx = 0;
    for (int i = 0; i < 16; ++i)
    {
        const char c = bar[(size_t) i];
        if (c == '.') continue;
        if (c == '-') { if (! hits.empty() && hits.back().step + hits.back().length == barIndex * 16 + i) hits.back().length++; continue; }
        Hit h;
        h.step = barIndex * 16 + i;
        h.length = 1;
        h.degrees = pitchOf (noteIdx++, c);
        h.slide = std::islower ((unsigned char) c) && c != 'x';
        hits.push_back (h);
    }
}

std::vector<int> chordStack (int root, bool ninth, bool stab)
{
    if (stab) return ninth ? std::vector<int> { root, root + 2, root + 6, root + 8 } : std::vector<int> { root, root + 2, root + 4, root + 6 };
    return ninth ? std::vector<int> { root, root + 2, root + 4, root + 6, root + 8 } : std::vector<int> { root, root + 2, root + 4, root + 6 };
}
} // namespace

// =============================================================================
std::vector<Hit> Generator::build (const Options& o, Random& r)
{
    const int n = (int) scaleIntervals (o.scale).size();
    progression = chooseProgression (r, o.role);
    auto rootAt = [&] (int bar) { int c = progression[(size_t) juce::jlimit (0, 3, bar / 2)]; return c >= 4 ? c - n : c; };

    std::vector<Hit> hits;

    switch (o.role)
    {
        case Role::Bass:
        {
            const auto tags = grooveTags (o.groove);
            std::vector<std::string> pool;
            for (auto& t : bassTemplates()) if (tags.find (t.tag) != std::string::npos) pool.push_back (t.bar);
            const std::string a = pickByDensity (r, pool, o.density);
            const std::string fill1 = pick (r, bassFills()), fill2 = pick (r, bassFills());
            const bool varyEven = chance (r, 0.5f);
            for (int b = 0; b < 8; ++b)
            {
                std::string bar = a;
                if (b == 7) bar = a.substr (0, 12) + fill2;
                else if (b % 2 == 1 && varyEven) bar = a.substr (0, 12) + fill1;
                const int root = rootAt (b);
                addBar (hits, bar, b, [&] (int, char c) { return std::vector<int> { root + bassDegree (c, n) }; });
            }
            // accents on the acid lines
            for (auto& h : hits) h.accent = (h.slide || (h.step % 4 == 2)) && chance (r, 0.35f);
            break;
        }

        case Role::Stabs:
        case Role::Chords:
        {
            const bool stab = o.role == Role::Stabs;
            const auto& list = stab ? stabTemplates() : chordTemplates();
            const std::string a = pickByDensity (r, list, o.density);
            std::string b2 = pickByDensity (r, list, o.density);
            if (chance (r, 0.4f)) b2 = a;
            const bool ninth = chance (r, 0.5f);
            for (int b = 0; b < 8; ++b)
            {
                const std::string& bar = (b % 2 == 0) ? a : b2;
                const int root = rootAt (b);
                addBar (hits, bar, b, [&] (int, char) { return chordStack (root, ninth, stab); });
            }
            break;
        }

        case Role::Pluck:
        case Role::Lead:
        {
            const auto& list = hookTemplates (o.role);
            const std::string a = pickByDensity (r, list, o.density);
            const std::string a2 = chance (r, 0.6f) ? a : pickByDensity (r, list, o.density);
            const auto& pp = pick (r, hookPitches());
            const int octave = chance (r, 0.3f) ? -n : 0;   // sometimes the hook sits lower

            auto motifPitch = [&] (int i, int bar, int notesInBar)
            {
                int d = pp[(size_t) (i % (int) pp.size())];
                const bool last = i == notesInBar - 1;
                if (last && bar == 1) d = d == 0 ? 2 : d;       // bar 2 ends open (call)
                if (last && bar == 7) d = 0;                    // bar 8 resolves (response)
                if (i == notesInBar - 2 && bar == 7 && d == 0) d = 2;
                return d + octave;
            };

            for (int b = 0; b < 8; ++b)
            {
                const std::string& bar = (b % 2 == 0) ? a : a2;
                const int cnt = countNotes (bar);
                addBar (hits, bar, b, [&] (int i, char) { return std::vector<int> { motifPitch (i, b, cnt) }; });
            }
            if (o.role == Role::Lead)
                for (size_t i = 0; i + 1 < hits.size(); ++i)
                    if (hits[i + 1].step - hits[i].step <= 3 && chance (r, 0.25f)) hits[i].slide = true;
            break;
        }

        case Role::Arp:
        {
            const auto& cell = pick (r, arpCells());
            const std::string gate = pickByDensity (r, arpGates(), o.density);
            int k = 0;
            for (int b = 0; b < 8; ++b)
            {
                const int root = rootAt (b);
                addBar (hits, gate, b, [&] (int, char) { return std::vector<int> { root + cell[(size_t) (k++ % (int) cell.size())] }; });
            }
            break;
        }

        case Role::Pad:
            for (int sec = 0; sec < 4; ++sec)
            {
                const int root = rootAt (sec * 2);
                if (o.density > 0.65f) { hits.push_back ({ sec * 32, 14, { root, root + 4, root + 6, root + 9 } }); hits.push_back ({ sec * 32 + 16, 14, { root, root + 2, root + 6, root + 9 } }); }
                else hits.push_back ({ sec * 32, 30, { root, root + 4, root + 6, root + 9 } });
            }
            break;

        case Role::FX:
            hits.push_back ({ 0, 60, { 0 } });
            if (o.density > 0.4f) hits.push_back ({ 64, 60, { 0 } });
            break;
    }
    return hits;
}

Pattern Generator::generate (const Options& o, const Pattern* prev, Random& r)
{
    const bool havePrev = prev != nullptr && ! prev->notes.empty();
    if (havePrev && o.lockRhythm && o.lockNotes)
    {
        Pattern same = *prev;
        same.role = o.role;
        return same;
    }

    std::vector<Hit> hits = build (o, r);

    if (havePrev && (o.lockRhythm || o.lockNotes))
    {
        std::map<int, Hit> old;
        for (auto& nt : prev->notes)
        {
            auto& h = old[nt.step];
            h.step = nt.step; h.length = juce::jmax (h.length, nt.length); h.degrees.push_back (nt.degree);
            h.slide = nt.slide; h.accent = nt.accent;
        }
        std::vector<Hit> oldHits;
        for (auto& [s, h] : old) oldHits.push_back (h);

        if (o.lockRhythm)
        {   // old timing, new notes
            for (size_t i = 0; i < oldHits.size(); ++i) oldHits[i].degrees = hits[i % hits.size()].degrees;
            hits = oldHits;
        }
        else
        {   // new timing, old notes in order
            for (size_t i = 0; i < hits.size(); ++i) hits[i].degrees = oldHits[i % oldHits.size()].degrees;
        }
    }

    Pattern p;
    p.role = o.role;
    for (size_t i = 0; i < hits.size(); ++i)
    {
        const auto& h = hits[i];
        const bool offbeat = h.step % 4 == 2;
        const float vel = juce::jlimit (0.5f, 1.0f, (offbeat ? 0.95f : 0.85f) + (r.nextFloat() - 0.5f) * 0.08f);
        int len = h.length;
        if (h.slide && i + 1 < hits.size()) len = juce::jmax (len, hits[i + 1].step - h.step + 1);
        for (int d : h.degrees)
            p.notes.push_back ({ h.step, len, d, vel, h.accent, h.slide });
    }
    return p;
}

Pattern Generator::mutate (const Pattern& src, const Options& o, Random& r)
{
    // Subtle variation that keeps the hook recognisable:
    // either a new answer (bars 7-8) or one motif note changed in every repetition.
    if (src.notes.empty()) return generate (o, nullptr, r);
    Pattern p = src;
    const int n = (int) scaleIntervals (o.scale).size();

    if (! o.lockRhythm && chance (r, 0.5f))
    {
        Pattern fresh = generate (o, nullptr, r);
        p.notes.erase (std::remove_if (p.notes.begin(), p.notes.end(), [] (const Note& x) { return x.step >= 96; }), p.notes.end());
        // take the fresh pattern's last two bars, but in the old register
        int oldLow = 999, newLow = 999;
        for (auto& x : src.notes) oldLow = juce::jmin (oldLow, x.degree);
        for (auto& x : fresh.notes) newLow = juce::jmin (newLow, x.degree);
        for (auto x : fresh.notes) if (x.step >= 96) { x.degree += (oldLow - newLow) / n * n; p.notes.push_back (x); }
    }
    else if (! o.lockNotes)
    {
        // change the note at one position of the motif, everywhere it repeats
        std::vector<int> positions;
        for (auto& x : p.notes) positions.push_back (x.step % 32);
        const int pos = positions[(size_t) r.nextInt ((int) positions.size())];
        static const int moves[] { 1, -1, 2, -2 };
        const int mv = moves[r.nextInt (4)];
        const bool chordal = o.role == Role::Chords || o.role == Role::Stabs || o.role == Role::Pad;
        for (auto& x : p.notes)
            if (x.step % 32 == pos && x.step < 112)
                x.degree += chordal ? (mv > 0 ? 0 : 0) : mv;
        if (chordal)
        {   // chords: change the inversion of that stab instead
            for (auto& x : p.notes) if (x.step % 32 == pos) { if (x.degree < 2) x.degree += n; break; }
        }
    }
    std::sort (p.notes.begin(), p.notes.end(), [] (const Note& a, const Note& b) { return a.step < b.step; });
    return p;
}
} // namespace ns
