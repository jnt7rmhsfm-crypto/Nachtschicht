#include "Generator.h"
#include "Riffs.h"
#include <map>
#include <set>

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
std::string pickByDensity (Random& r, const std::vector<std::string>& list, float density, const std::string& avoid = {})
{
    std::vector<const std::string*> sorted;
    for (auto& s : list) sorted.push_back (&s);
    std::stable_sort (sorted.begin(), sorted.end(), [] (auto* a, auto* b) { return countNotes (*a) < countNotes (*b); });
    const int n = (int) sorted.size();
    int lo = 0, hi = n;
    if (density < 0.35f) hi = juce::jmax (1, (n + 1) / 2);
    else if (density > 0.65f) lo = n / 2;
    for (int tries = 0; tries < 6; ++tries)
    {
        const auto& s = *sorted[(size_t) (lo + r.nextInt (juce::jmax (1, hi - lo)))];
        if (s != avoid) return s;
    }
    return *sorted[(size_t) lo];
}

/** Small rhythmic variation of a bar: one note moved or dropped, so a bar is related but not identical. */
std::string varyBar (Random& r, std::string bar)
{
    std::vector<int> notes;
    for (int i = 0; i < 16; ++i) if (bar[(size_t) i] != '.' && bar[(size_t) i] != '-') notes.push_back (i);
    if (notes.size() < 2) return bar;
    const int i = notes[(size_t) (1 + r.nextInt ((int) notes.size() - 1))];
    const int dir = r.nextBool() ? 1 : -1;
    const int j = i + dir;
    if (chance (r, 0.35f) && notes.size() > 3) { bar[(size_t) i] = '.'; if (i + 1 < 16 && bar[(size_t) i + 1] == '-') bar[(size_t) i + 1] = '.'; }
    else if (j >= 0 && j < 16 && bar[(size_t) j] == '.') { std::swap (bar[(size_t) i], bar[(size_t) j]); }
    else { for (int k = 0; k < 16; ++k) if (bar[(size_t) k] == '.' && (k % 2 == 0) && chance (r, 0.3f)) { bar[(size_t) k] = bar[(size_t) i]; break; } }
    return bar;
}

// ---------------------------------------------------------------- progressions
// ---------------------------------------------------------------- bass
// R root, O octave, F fifth, T third, S seventh below; lowercase = slide into next note
struct BassTpl { std::string bar; char tag; };
const std::vector<BassTpl>& bassTemplates()
{
    static const std::vector<BassTpl> t {
        { "..R-..R-..R-..R-", 'o' }, { "..R-..R-..R-..O-", 'o' }, { "..R...R...R...R.", 'o' }, { "..R-..O-..R-..R.", 'o' },
        { "..R-..R-..F-..R-", 'o' }, { "..R...R.O.R...R.", 'o' },
        { ".RRR.RRR.RRR.RRR", 'r' }, { ".RR..RR..RR..RRO", 'r' }, { ".RRO.RRR.RRO.RRF", 'r' }, { ".R.R.R.R.R.R.ROR", 'r' },
        { ".RR.RR.RR.RR.RRO", 'r' }, { ".ROR.RRR.ROR.RRS", 'r' },
        { "..R..R.R..R..R..", 's' }, { "...R..R...R..R.R", 's' }, { "..R.R...R.R...O.", 's' }, { "..R..R....R.R..O", 's' },
        { ".R...R.R...R.R..", 's' }, { "...R.R...R.R..R.", 's' },
        { "..R-.R..R.R-..R.", 'h' }, { "...R-.R...R-.RO.", 'h' }, { "..R...R.R.R...R.", 'h' }, { "..R-..R..R..R-..", 'h' },
        { "R..R..R...R.R.O.", 'h' }, { "..R-R...R-..R.F.", 'h' },
        { "R-----..R---..R-", 'l' }, { "R-------..R-R---", 'l' }, { "..R---..R---..R-", 'l' }, { "R---..R-..R---..", 'l' },
        { "R-----R-----O---", 'l' }, { "..R-----..R-F-R-", 'l' },
        { "RrOr.RFr.ROr.SRO", 'a' }, { "R.Or.R.RrR.O.RrO", 'a' }, { ".RrO.R.R.rRO.R.F", 'a' }, { "R.R.rO.RR.Fr.R.O", 'a' } };
    return t;
}
const std::vector<std::string>& bassFills() { static const std::vector<std::string> f { "..O.", ".RO.", "..RO", ".F.R", "OR.R", "..F-", ".R.O", "RRRR", ".OFR" }; return f; }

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

int letterDegree (char c, int n)
{
    switch (std::toupper (c))
    {
        case 'O': return n;
        case 'F': return 4;
        case 'T': return 2;
        case 'S': return -1;
        case 'L': return 0;    // perc low
        case 'M': return 4;    // perc mid
        case 'H': return n;    // perc high
        default:  return 0;
    }
}

// ---------------------------------------------------------------- chords / stabs / hooks / perc
const std::vector<std::string>& stabTemplates()
{
    static const std::vector<std::string> t {
        "..x..x..........", "...x..x.........", "..x...x...x.....", "......x...x..x..", "..x..x....x.....",
        "x..x..x.........", "...x.....x..x...", "..x-..x-........", "..x.......x.....", ".x..x..x........",
        "...x..x...x..x..", "..x..x..x.......", "x.....x...x.....", "...x...x..x.....", "..x...x..x..x..." };
    return t;
}
const std::vector<std::string>& chordTemplates()
{
    static const std::vector<std::string> t {
        "x-----..x-----..", "x-------........", "x--x--x---------", "..x-----..x-----", "x-----x-----x---", "x---------x-----",
        "x.xx.x.xx.x.x.xx", "x.x.xx.x.x.xx.x.", "xx.x.xx.xx.x.xx." };   // the last three are gated chords
    return t;
}
const std::vector<std::string>& hookTemplates (Role role)
{
    static const std::vector<std::string> pluck {
        "x..x..x.........", "..x..x..x.......", "x..x..x...x.....", "...x..x..x..x...", "x.x...x..x......",
        "..x...x.x...x...", "x..x...x..x.....", ".x..x..x........", "x..x..x..x..x...", "x-.x-.x-........",
        "x..x..x.x.......", "..x..x...x..x...", "x...x.x...x.....", "...x.x...x.x....", "x..x....x..x.x..",
        "..xx..x...x.....", "x.x..x..x.......", ".x.x..x...x.x...", "x..x..x..x......", "......x..x..x.x.",
        "x..x..xx........", "..x..x..x..x..x.", "x...x..x..x.x...", "...x..x.x.x.....", "x.xx..x.........",
        "..x.x..x..x.....", "x..x.x...x......", ".x...x.x..x..x..", "x....x..x..x....", "...x...x.x..x..." };
    static const std::vector<std::string> lead {
        "x--x--x---......", "x---..x-..x-----", "x-.x-.x---......", "..x--x--x-------", "x--x--x--x--x---", "x-----x-..x-....",
        "x--x--x-x-------", "..x-x-..x-------", "x---x---x--x--..", "x-..x-..x-x-----", "...x--x--x------", "x--.x--.x-x-x---",
        "x-x--x--x---....", "x-------x--x--x-" };
    return role == Role::Lead ? lead : pluck;
}
/** Pitch cells: degrees relative to the cell's first note. */
const std::vector<std::vector<int>>& hookCells()
{
    static const std::vector<std::vector<int>> p {
        { 0, 0, 2, 0 }, { 0, -2, -4 }, { 0, 2, 4, 2 }, { 0, -3, -5, -7 }, { 0, -1, 0, 2 }, { 0, -2, 0, 2 }, { 0, 0, 4, 3 },
        { 0, 0, -2, 0 }, { 0, 3, 2, 0 }, { 0, 2, 0, -2 }, { 0, 0, 0, 7 }, { 0, 0, -2 }, { 0, -1, -2, -4 }, { 0, 4, 0, 2 },
        { 0, 7, 0, 5 }, { 0, 0, 1, 0, -1 }, { 0, 2, 1, 0 }, { 0, -1, -3, -1 }, { 0, 4, 2, 4, 0 }, { 0, 0, 3, 0, 2 },
        { 0, 7, 4, 2 }, { 0, 1, 0, -2 }, { 0, 2, 4, 5, 4 }, { 0, -2, 0, 3 }, { 0, 0, 0, -1 }, { 0, 5, 4, 2 },
        { 0, 2, 0, 4, 0, 5 }, { 0, 0, 2, 2, 4 } };
    return p;
}
/** 8-bar melodic skeletons: the start note of each bar. Strong, singable arcs. */
const std::vector<std::array<int, 8>>& contours()
{
    static const std::vector<std::array<int, 8>> c {
        { 4, 2, 4, 0, 4, 2, 3, 0 }, { 0, 2, 4, 2, 0, 2, 1, 0 }, { 7, 6, 4, 2, 7, 6, 4, 0 }, { 2, 0, 2, 4, 5, 4, 2, 0 },
        { 4, 4, 2, 2, 4, 4, 6, 0 }, { 0, 0, 2, 4, 3, 2, 1, 0 }, { 4, 3, 2, 0, 4, 3, 5, 0 }, { 2, 4, 2, 0, 2, 4, 6, 0 },
        { 7, 4, 5, 2, 4, 2, 3, 0 }, { 0, 4, 2, 0, 0, 4, 5, 0 }, { 4, 2, 0, -1, 4, 2, 3, 0 }, { 2, 2, 4, 4, 2, 2, 1, 0 } };
    return c;
}
const std::vector<std::vector<int>>& arpCells()
{
    static const std::vector<std::vector<int>> c { { 0, 2, 4, 7 }, { 0, 4, 7, 4 }, { 0, 7, 4, 2 }, { 0, 2, 4, 2 }, { 7, 4, 2, 0 }, { 0, 0, 7, 0 }, { 0, 4, 2, 4 },
                                                   { 0, 2, 4, 6, 7, 6, 4, 2 }, { 0, 7, 9, 7 }, { 0, 4, 0, 7 } };
    return c;
}
const std::vector<std::string>& arpGates()
{
    static const std::vector<std::string> g { "x.x.x.x.x.x.x.x.", "xx.xx.xx.xx.xx.x", "x.xxx.xxx.xxx.xx", "xxx.xxx.xxx.xx.x", "xxxxxxxxxxxxxxxx", ".x.x.x.x.x.x.x.x", "x.xx.xx.x.xx.xx." };
    return g;
}
const std::vector<std::string>& percTemplates()
{
    // L low, M mid, H high voice of the same percussion sound
    static const std::vector<std::string> t {
        "..M...H.M..L..H.", "L..M..H...M.H...", ".HM..H.ML.H..M..", "..H.M..H..M.L.H.", "M..H..M.H..L..M.",
        ".M.H.M.HL..M.H.M", "..L..M.H..L..M.H", "H.MH..M.H.MH..L.", "..M..M.L..M..H..", ".H..M..H.H..M..L",
        "L.M.H.M.L.M.H.MH", "...H..M...H..ML." };
    return t;
}

// ---------------------------------------------------------------- instrument styles
// Each family has its own idiomatic rhythms, ordered from simple to busy (Dichte picks along this).
const std::vector<std::string>* styleTemplates (int style)
{
    static const std::vector<std::string> guitar {   // muted funk / house guitar chops
        "..x...x...x...x.", "..x...x...x..xx.", "..x..x....x..x..", "..x.x...x.x...x.", ".x.x..x..x.x..x.",
        "..xx.x..x.xx.x..", ".xx..x.x.xx..x.x", "x.xx.x.xx.xx.x.x" };
    static const std::vector<std::string> clav {
        "x..x..x...x..x..", "x...x.x...x.x.x.", ".x.x..x..x.x..x.", "x..x.x..x.x.x..x", "x.xx..x.x.x..x..", "..x.xx..x..x.x.." };
    static const std::vector<std::string> horns {     // horn section stabs and short phrases
        "..x-......x-....", "x-....x-..x.....", "...x-..x-.......", "..x...x-x-......", ".x..x...x-..x-..", "x-.x-...x-.x-x..", "..x-.x-...x.x-.." };
    static const std::vector<std::string> disco {     // disco string stabs and pushes
        "x-..x-..x-..x-..", "..x-..x-..x-..x-", "x--.x--.x-......", "x...x...x...x-x-", "..x-x-..x-x-..x-", "x-x-..x-x-..x-x-" };
    static const std::vector<std::string> organ {     // 90s house organ
        "x..x..x.........", "..x..x..x..x....", "..x...x...x...x.", "x..x..x..x..x...", ".x..x..x..x..x..", "x.x..x..x.x..x.." };
    static const std::vector<std::string> rhodes {    // laid back comping
        "x-----..x-----..", "x--x--..x-------", "..x--x----x-----", "x-..x-....x-x-..", "..x-..x-..x-..x-", "x--.x--.x-.x-.x." };
    static const std::vector<std::string> juno {      // wide held chords, then pushes
        "x-------x-------", "x---------x-x---", "x-----x-----x---", "..x-----..x-----", "x--x--x---x--x--", "x-.x-.x-.x-.x-x-" };
    static const std::vector<std::string> donk {      // offbeat bounce bass (letters like the bass templates)
        "..O...O...O...O.", "..R...O...R...O.", "..O..RO...O..RO.", "..O.R.O...O.R.OF", ".RO..RO..RO..RO.", ".rO.R.O.RrO.R.O." };
    static const std::vector<std::string> whistle {   // long singable whistle hooks
        "x-------..x-x---", "x---x---x-------", "..x---x-x-------", "x-..x-..x-------", "x-x-x---..x-----", "x--x--x-x-x-----" };
    static const std::vector<std::string> cowbell {
        "..H...H...H...H.", "..H.M.H...H.M.H.", "H..H..H...H.H...", "..H..H.M..H..H.M", ".HM.H.M.H.MH.M.H", "H.MH.M.HH.MH.M.H" };
    static const std::vector<std::string> talk {      // talkbox / vocoder phrases: short syllables + a held word
        "x-.x-.x---------", "..x-x-x-----....", "x-x-..x-x-x-----", "x.x.x-..x-x-----", "...x-x-x--x-----", "x-.x.x-.x-x-x---" };
    switch (style)
    {
        case StyleGuitar:  return &guitar;
        case StyleClav:    return &clav;
        case StyleHorns:   return &horns;
        case StyleDisco:   return &disco;
        case StyleOrgan:   return &organ;
        case StyleRhodes:  return &rhodes;
        case StyleJuno:    return &juno;
        case StyleDonk:    return &donk;
        case StyleWhistle: return &whistle;
        case StyleCowbell: return &cowbell;
        case StyleTalk:    return &talk;
        default:           return nullptr;
    }
}

/** Voicing per instrument family. */
std::vector<int> styleVoicing (int style, int root, bool ninth, bool stab)
{
    switch (style)
    {
        case StyleGuitar: return { root + 2, root + 4, root + 7 };              // small, high triad
        case StyleClav:   return { root, root + 4, root + 7 };                  // root, fifth, octave
        case StyleHorns:  return ninth ? std::vector<int> { root, root + 2, root + 4 } : std::vector<int> { root, root + 7 };
        case StyleDisco:  return { root, root + 2, root + 4, root + 7 };
        case StyleJuno:   return { root, root + 4, root + 6, root + 9 };        // hollow: no third at the bottom
        default: break;
    }
    if (stab) return ninth ? std::vector<int> { root, root + 2, root + 6, root + 8 } : std::vector<int> { root, root + 2, root + 4, root + 6 };
    return ninth ? std::vector<int> { root, root + 2, root + 4, root + 6, root + 8 } : std::vector<int> { root, root + 2, root + 4, root + 6 };
}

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

int resolveForm (Random& r, int form, Role role)
{
    if (form > 0) return form;
    const float x = r.nextFloat();
    if (role == Role::Bass) return x < 0.35f ? 1 : (x < 0.75f ? 2 : 3);   // basses may loop tighter
    return x < 0.15f ? 1 : (x < 0.5f ? 2 : 3);                            // melodies mostly 8 bars long
}

/** bar index -> which rhythm slot to use, per form */
int slotFor (int form, int bar)
{
    static const int f2[8] { 0, 1, 0, 1, 0, 1, 0, 2 };
    static const int f4[8] { 0, 1, 0, 2, 0, 1, 0, 3 };
    static const int f8[8] { 0, 1, 2, 3, 0, 4, 5, 6 };
    return form == 1 ? f2[bar] : (form == 2 ? f4[bar] : f8[bar]);
}
} // namespace


// =============================================================================
bool Generator::buildFromRiff (const Options& o, Random& r, std::vector<Hit>& hits, float density, bool shortSound, bool longSound)
{
    char kind = 0;
    switch (o.role)
    {
        case Role::Bass:   if (o.style == StyleDonk) return false; kind = 'B'; break;
        case Role::Pluck:  if (o.style == StyleWhistle || o.style == StyleTalk) return false; kind = 'P'; break;
        case Role::Lead:   if (o.style == StyleWhistle || o.style == StyleTalk) return false; kind = 'L'; break;
        case Role::Stabs:  if (o.style != StyleDefault && o.style != StyleOrgan) return false; kind = 'S'; break;
        case Role::Chords: if (o.style != StyleDefault && o.style != StyleRhodes && o.style != StyleJuno) return false; kind = 'C'; break;
        default: return false;
    }
    const auto& lib = riffLibrary();
    const int n = (int) scaleIntervals (o.scale).size();

    // candidates that fit the sound: the feel of the riff must match what the sound does
    struct Cand { int index; int notes; float weight; };
    std::vector<Cand> cands;
    for (int i = 0; i < (int) lib.size(); ++i)
    {
        const auto& rf = lib[(size_t) i];
        if (o.families.isNotEmpty() && ! o.families.containsChar (riffFamily (rf))) continue;
        const bool sameKind = rf.kind == kind;
        const bool borrow = (kind == 'P' && rf.kind == 'L' && longSound) || (kind == 'L' && rf.kind == 'P' && ! longSound);
        if (! sameKind && ! borrow) continue;
        float w = sameKind ? 1.0f : 0.5f;
        if (kind == 'B')
        {
            if (o.acid) w *= rf.feel == 'a' ? 4.0f : (rf.feel == 's' ? 1.0f : 0.3f);
            else if (longSound && o.glide) w *= rf.feel == 'l' ? 4.0f : (rf.feel == 'n' ? 0.8f : 0.2f);
            else if (shortSound) w *= rf.feel == 'l' ? 0.2f : 1.5f;
        }
        else
        {
            if (longSound)  w *= rf.feel == 'l' ? 3.0f : (rf.feel == 's' ? 0.25f : 1.0f);
            if (shortSound) w *= rf.feel == 's' ? 3.0f : (rf.feel == 'l' ? 0.25f : 1.0f);
            if (rf.feel == 'r') w *= longSound ? 0.6f : 1.8f;          // the reference style: rhythm over melody
        }
        const auto m = riffSteps (rf.motif);
        int cnt = 0;
        for (char ch : m) if (ch != '.' && ch != '-') ++cnt;
        if (m.size() == 16) cnt *= 2;                                   // notes per two bars
        if (std::find (recentRiffs.begin(), recentRiffs.end(), i) != recentRiffs.end()) w *= 0.05f;   // no repeats
        cands.push_back ({ i, cnt, w });
    }
    if (cands.empty() && o.families.isNotEmpty())
    {   // the preset asked for families this role has none of: fall back to the whole library
        Options any = o; any.families = {};
        return buildFromRiff (any, r, hits, density, shortSound, longSound);
    }
    if (cands.empty()) return false;

    // curated sounds: no lottery, the dice walks through the hand-picked ideas one after another
    if (o.families.isNotEmpty())
    {
        std::sort (cands.begin(), cands.end(), [] (const Cand& a, const Cand& b) { return a.index < b.index; });
        const Cand& c = cands[(size_t) (curatedTurn++ % (int) cands.size())];
        cands = { c };
    }

    // Dichte: prefer sparse or busy riffs
    std::sort (cands.begin(), cands.end(), [] (const Cand& a, const Cand& b) { return a.notes < b.notes; });
    for (size_t k = 0; k < cands.size(); ++k)
    {
        const float pos = cands.size() > 1 ? (float) k / (float) (cands.size() - 1) : 0.5f;
        cands[k].weight *= 0.35f + 1.3f * (1.0f - std::abs (pos - density));
    }
    float total = 0; for (auto& c : cands) total += c.weight;
    float x = r.nextFloat() * total;
    const Cand* pick = &cands.back();
    for (auto& c : cands) { if (x < c.weight) { pick = &c; break; } x -= c.weight; }

    recentRiffs.push_back (pick->index);
    if (recentRiffs.size() > 6) recentRiffs.erase (recentRiffs.begin());

    const auto& rf = lib[(size_t) pick->index];
    lively = rf.family == 't';
    const bool ninth = chance (r, 0.5f);
    const std::string M = riffSteps (rf.motif), V = riffSteps (rf.variant), A = riffSteps (rf.answer);
    // A A A B: 1-bar motifs M M M V | M M M A, 2-bar motifs M M V A
    std::string line;
    if (M.size() == 16) line = M + M + M + V + M + M + M + A;
    else                line = M + M + V + A;
    if (line.size() != 128) return false;
    const bool absolute = kind == 'P' || kind == 'L';      // pentatonic hooks sit over every chord

    for (int s = 0; s < 128; ++s)
    {
        const char ch = line[(size_t) s];
        if (ch == '.') continue;
        if (ch == '-') { if (! hits.empty() && hits.back().step + hits.back().length == s) hits.back().length++; continue; }
        const int b = s / 16;
        int c = progression[(size_t) b]; if (c >= 4) c -= n;
        Hit h;
        h.step = s;
        h.length = 1;
        if (ch == 'x')
        {
            if (o.style != StyleDefault) h.degrees = styleVoicing (o.style, c, ninth, kind == 'S');
            else h.degrees = chordStack (c, ninth, kind == 'S');
        }
        else
        {
            int d = riffDegree (ch);
            h.chroma = riffChroma (ch);
            if (absolute && n != 7)
            {   // written for the 7-note minor scale: map onto the 5-note pentatonic
                static const int toPenta[7] { 0, 0, 1, 2, 3, 3, 4 };
                const int oct = (int) std::floor ((float) d / 7.0f);
                d = oct * n + toPenta[((d % 7) + 7) % 7];
            }
            h.degrees = { absolute ? d : c + d };
        }
        hits.push_back (h);
    }
    if (kind == 'B')
        for (auto& h : hits) h.accent = (h.step % 4 == 2) && chance (r, 0.3f);
    if (o.acid && kind == 'B')
        for (size_t i = 0; i + 1 < hits.size(); ++i)
            if (hits[i + 1].step - hits[i].step == 1 && chance (r, 0.4f)) hits[i].slide = true;
    if (kind == 'L' && o.glide)
        for (size_t i = 0; i + 1 < hits.size(); ++i)
            if (hits[i + 1].step == hits[i].step + hits[i].length && chance (r, 0.35f)) hits[i].slide = true;
    return true;
}

// =============================================================================
std::vector<Hit> Generator::build (const Options& o, Random& r)
{
    const int n = (int) scaleIntervals (o.scale).size();
    const int form = resolveForm (r, o.form, o.role);

    // ---- rhythm follows the sound: short sounds get busier figures, long ones calmer, held figures
    const bool shortSound = o.ring < 0.2f;
    const bool longSound  = o.ring > 0.75f;
    float density = o.density + (r.nextFloat() - 0.5f) * 0.24f;               // every dice feels a bit different
    if (o.role == Role::Pluck || o.role == Role::Stabs || o.role == Role::Arp || o.role == Role::Perc || o.role == Role::Chords)
        density += shortSound ? 0.22f : (longSound ? -0.25f : 0.0f);
    if (o.role == Role::Bass && longSound && o.glide && ! o.acid) density -= 0.35f;   // reese: fewer, longer notes
    density = juce::jlimit (0.0f, 1.0f, density);
    // displacement: the same figure started an 8th or 16th later is a new groove
    static const int shifts[] { 0, 0, 0, 0, 2, 2, 3, 4, 6, 8, 10 };
    const int shift = (o.role == Role::Pluck || o.role == Role::Stabs || o.role == Role::Perc || o.role == Role::Lead) ? shifts[r.nextInt (11)] : 0;
    auto shifted = [shift] (std::string s) { if (shift == 0 || s.size() != 16) return s; std::rotate (s.begin(), s.begin() + (16 - shift), s.end()); if (s[0] == '-') s[0] = 'x'; return s; };
    // one shared progression per bar, so every Nachtschicht track in the song agrees
    static const int progs[6][8] { { 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 5, 6, 0, 0, 5, 6 }, { 0, 0, 3, 3, 0, 0, 3, 3 },
                                   { 0, 0, 5, 5, 2, 2, 6, 6 }, { 0, 0, 4, 4, 5, 5, 3, 3 }, { 0, 0, 6, 6, 5, 5, 6, 6 } };
    for (int b = 0; b < 8; ++b) progression[(size_t) b] = o.role == Role::Perc ? 0 : progs[juce::jlimit (0, 5, o.chords)][b];
    auto rootAt = [&] (int bar) { int c = progression[(size_t) juce::jlimit (0, 7, bar)]; return c >= 4 ? c - n : c; };

    std::vector<Hit> hits;

    // a set of related bar rhythms: slot 0 is the main one, the others are variations or new bars
    auto makeSlots = [&] (const std::vector<std::string>& list, int count, bool related)
    {
        std::vector<std::string> slots;
        slots.push_back (pickByDensity (r, list, density));
        for (int i = 1; i < count; ++i)
        {
            if (related && chance (r, 0.55f)) slots.push_back (varyBar (r, slots[0]));
            else slots.push_back (pickByDensity (r, list, density, slots[0]));
        }
        for (auto& s : slots) s = shifted (s);
        return slots;
    };

    lively = false;
    const bool usedRiff = buildFromRiff (o, r, hits, density, shortSound, longSound);
    if (usedRiff && lively)
    {   // the turnaround of each 2-bar phrase speaks louder: notes that leave the root get an accent
        for (auto& h : hits)
            if ((h.step / 16) % 2 == 1 && h.step % 16 >= 8 && (h.chroma != 0 || (h.degrees.size() == 1 && h.degrees.front() != hits.front().degrees.front())))
                h.accent = true;
    }

    if (! usedRiff)
    switch (o.role)
    {
        case Role::Bass:
        {
            std::string tags = grooveTags (o.groove);
            if (o.acid) tags = "ar";                        // resonant + slides: rolling 16ths with slides
            else if (longSound && o.glide) tags = "lh";     // reese / hoover: longer, held notes
            else if (longSound) tags += "h";
            else if (shortSound) tags += "or";              // short knocky bass: offbeat / rolling
            std::vector<std::string> pool;
            if (auto* st = styleTemplates (o.style); st != nullptr && o.style == StyleDonk) pool = *st;
            else for (auto& t : bassTemplates()) if (tags.find (t.tag) != std::string::npos) pool.push_back (t.bar);
            auto slots = makeSlots (pool, 7, true);
            const std::string fill1 = pick (r, bassFills()), fill2 = pick (r, bassFills());
            const bool varyEven = chance (r, 0.5f);
            for (int b = 0; b < 8; ++b)
            {
                std::string bar = form == 1 ? slots[0] : slots[(size_t) slotFor (form, b)];
                if (b == 7) bar = bar.substr (0, 12) + fill2;
                else if (form == 1 && b % 2 == 1 && varyEven) bar = bar.substr (0, 12) + fill1;
                else if (form == 2 && b == 3) bar = bar.substr (0, 12) + fill1;
                const int root = rootAt (b);
                addBar (hits, bar, b, [&] (int, char c) { return std::vector<int> { root + letterDegree (c, n) }; });
            }
            for (auto& h : hits) h.accent = (h.slide || (h.step % 4 == 2)) && chance (r, 0.35f);
            break;
        }

        case Role::Stabs:
        case Role::Chords:
        {
            const bool stab = o.role == Role::Stabs;
            const auto* st = styleTemplates (o.style);
            const bool styled = st != nullptr && o.style != StyleDonk && o.style != StyleWhistle && o.style != StyleCowbell && o.style != StyleTalk;
            auto list = styled ? *st : (stab ? stabTemplates() : chordTemplates());
            if (! styled && ! stab && o.groove != 5 && density < 0.65f) list.resize (6);   // gated chords only when busy / rolling
            auto slots = makeSlots (list, 7, stab || styled);
            const bool ninth = chance (r, 0.5f);
            for (int b = 0; b < 8; ++b)
            {
                const std::string& bar = slots[(size_t) slotFor (form, b)];
                const int root = rootAt (b);
                addBar (hits, bar, b, [&] (int, char) { return styled ? styleVoicing (o.style, root, ninth, stab) : chordStack (root, ninth, stab); });
            }
            break;
        }

        case Role::Pluck:
        case Role::Lead:
        {
            const auto* st = styleTemplates (o.style);
            const auto& list = (st != nullptr && (o.style == StyleWhistle || o.style == StyleTalk)) ? *st : hookTemplates (o.role);
            auto slots = makeSlots (list, 7, true);
            const auto& cellA = pick (r, hookCells());
            const auto& cellB = pick (r, hookCells());
            const auto& contour = pick (r, contours());
            const int octave = chance (r, 0.3f) ? -n : 0;

            for (int b = 0; b < 8; ++b)
            {
                const std::string& bar = slots[(size_t) slotFor (form, b)];
                const int cnt = countNotes (bar);
                int start;
                const std::vector<int>* cell;
                if (form == 1)      { start = contour[0]; cell = &cellA; }                       // 2-bar motif
                else if (form == 2) { start = contour[(size_t) (b % 4)]; cell = (b % 2 == 0) ? &cellA : &cellB; }
                else                { start = contour[(size_t) b]; cell = (b % 2 == 0) ? &cellA : &cellB; }

                addBar (hits, bar, b, [&] (int i, char)
                {
                    int d = start + (*cell)[(size_t) (i % (int) cell->size())];
                    const bool last = i == cnt - 1;
                    if (form == 1 && last && b % 2 == 1 && b != 7) d = d == contour[0] ? d + 2 : d;   // call stays open
                    if (last && b == 7) d = 0;                                                        // answer resolves
                    if (i == cnt - 2 && b == 7 && d == 0) d = 2;
                    int dd = d;
                    while (dd > 11) dd -= n;                     // fold instead of clamp: no stuck repeated notes
                    while (dd < -4) dd += n;
                    if (octave != 0 && dd < 0) dd += n;          // an octave-down hook must not dive into the bass
                    return std::vector<int> { dd + octave };
                });
            }
            // long, ringing sounds phrase legato: notes are held up to the next one
            if (longSound && o.role == Role::Pluck)
                for (size_t i = 0; i + 1 < hits.size(); ++i)
                    hits[i].length = juce::jlimit (1, 4, hits[i + 1].step - hits[i].step);
            // no leaps wider than an octave: fold them back towards the previous note
            for (size_t i = 1; i < hits.size(); ++i)
            {
                const int prev = hits[i - 1].degrees.front();
                int& d = hits[i].degrees.front();
                while (d - prev > n) d -= n;
                while (prev - d > n) d += n;
            }
            // strong notes (on the beat or held) land on a tone of the chord underneath,
            // so the hook always agrees with the bass line and the chords
            for (auto& h : hits)
            {
                if (n != 7 || (h.step % 4 != 0 && h.length < 3)) continue;
                const int c = rootAt (h.step / 16);
                int& d = h.degrees.front();
                auto isChordTone = [&] (int x) { const int rel = ((x - c) % n + n) % n; return rel == 0 || rel == 2 || rel == 4; };
                if (isChordTone (d)) continue;
                if (isChordTone (d - 1)) d -= 1; else if (isChordTone (d + 1)) d += 1;
            }
            // ---- feeling: a peak, sighs and suspensions ---------------------------------
            if (n == 7 && hits.size() > 4)
            {
                // the phrase peaks in bar 6: its highest note goes above everything before it
                int before = -99; size_t peak = hits.size(); int peakVal = -99;
                for (size_t i = 0; i < hits.size(); ++i)
                {
                    const int bar = hits[i].step / 16, d = hits[i].degrees.front();
                    if (bar < 5) before = juce::jmax (before, d);
                    if (bar == 5 && d > peakVal) { peakVal = d; peak = i; }
                }
                if (form == 3 && peak < hits.size() && peakVal <= before && before + 2 <= 11)
                {
                    const int c = rootAt (5);
                    int t = before + 1;
                    while (((t - c) % n + n) % n != 0 && ((t - c) % n + n) % n != 2 && ((t - c) % n + n) % n != 4) ++t;
                    hits[peak].degrees.front() = t;
                    hits[peak].length = juce::jmax (hits[peak].length, 2);
                }
                // sighs: on the first note of bars 2, 4 and 6 lean on the note above and fall into place
                for (size_t i = 0; i + 1 < hits.size(); ++i)
                {
                    const int bar = hits[i].step / 16;
                    if ((bar != 1 && bar != 3 && bar != 5) || (i > 0 && hits[i - 1].step / 16 == bar)) continue;
                    if (hits[i + 1].step - hits[i].step > 4 || ! chance (r, 0.55f)) continue;
                    const int target = hits[i].degrees.front();
                    hits[i].degrees.front() = target + 1;             // tension: the step above
                    hits[i + 1].degrees.front() = target;             // release
                    hits[i].accent = true;
                }
            }
            if (o.role == Role::Lead)
                for (size_t i = 0; i + 1 < hits.size(); ++i)
                    if (hits[i + 1].step - hits[i].step <= 3 && chance (r, o.glide ? 0.45f : 0.15f)) hits[i].slide = true;
            break;
        }

        case Role::Arp:
        {
            const auto& cellA = pick (r, arpCells());
            const auto& cellB = pick (r, arpCells());
            const std::string gate = shifted (pickByDensity (r, arpGates(), density));
            int k = 0;
            for (int b = 0; b < 8; ++b)
            {
                const int root = rootAt (b);
                const auto& cell = (form == 3 && (b / 2) % 2 == 1) ? cellB : cellA;
                addBar (hits, gate, b, [&] (int, char) { return std::vector<int> { root + cell[(size_t) (k++ % (int) cell.size())] }; });
            }
            break;
        }

        case Role::Perc:
        {
            auto slots = makeSlots (o.style == StyleCowbell ? *styleTemplates (StyleCowbell) : percTemplates(), 7, true);
            for (int b = 0; b < 8; ++b)
                addBar (hits, slots[(size_t) slotFor (form, b)], b, [&] (int, char c) { return std::vector<int> { letterDegree (c, n) }; });
            for (auto& h : hits) h.accent = h.step % 4 == 2 && chance (r, 0.4f);
            break;
        }

        case Role::Pad:
            for (int sec = 0; sec < 4; ++sec)
            {
                const int root = rootAt (sec * 2);
                if (density > 0.65f && ! longSound) { hits.push_back ({ sec * 32, 14, { root, root + 4, root + 6, root + 9 } }); hits.push_back ({ sec * 32 + 16, 14, { root, root + 2, root + 6, root + 9 } }); }
                else hits.push_back ({ sec * 32, 30, { root, root + 4, root + 6, root + 9 } });
            }
            break;

        case Role::FX:
            hits.push_back ({ 0, 60, { 0 } });
            if (o.density > 0.4f) hits.push_back ({ 64, 60, { 0 } });
            break;
    }

    // ---- tension: the first half breathes, the second half is fuller -------------
    const bool thinnable = o.role == Role::Pluck || o.role == Role::Lead || o.role == Role::Stabs || o.role == Role::Arp || o.role == Role::Perc;
    if (thinnable && o.arc > 0.2f && ! usedRiff)
    {
        std::vector<Hit> kept;
        std::map<int, int> perBar;
        for (auto& h : hits) perBar[h.step / 16]++;
        for (auto& h : hits)
        {
            const int bar = h.step / 16;
            const bool weak = h.step % 4 != 0 && h.step % 16 != 2;
            if (bar < 4 && weak && perBar[bar] > 2 && chance (r, o.arc * 0.5f)) { perBar[bar]--; continue; }
            kept.push_back (h);
        }
        hits = kept;
    }

    // ---- gap fillers: quiet ghost notes, grace notes and little echoes --------------
    // (flagged as ghosts; the Ear Candy knob decides how many of them are heard)
    if ((! usedRiff || (lively && o.role != Role::Stabs)) && o.role != Role::Pad && o.role != Role::FX && o.role != Role::Chords && hits.size() > 1)
    {
        std::vector<Hit> extra;
        std::set<int> used;
        // decisions are remembered per position inside the repeating phrase, so fillers repeat with the motif
        const int period = (usedRiff && lively) ? 32 : (form == 1 ? 32 : (form == 2 ? 64 : 128));
        std::map<int, std::pair<bool, float>> decided;
        for (auto& h : hits) for (int k = 0; k < h.length; ++k) used.insert (h.step + k);
        for (size_t i = 0; i < hits.size(); ++i)
        {
            const auto& h = hits[i];
            const int next = i + 1 < hits.size() ? hits[i + 1].step : patternSteps;
            const int gapStart = h.step + h.length;
            const int gap = next - gapStart;
            if (gap < 2 || (h.step / 16) == 7) continue;          // keep the answer bar clean
            auto it = decided.find (h.step % period);
            if (it == decided.end()) it = decided.emplace (h.step % period, std::make_pair (chance (r, 0.45f), r.nextFloat())).first;
            if (! it->second.first) continue;
            juce::Random local ((juce::int64) (it->second.second * 100000.0f));
            Hit g;
            g.length = 1;
            g.fx = (usedRiff && lively) ? 0 : fxGhost;   // tech house riffs: ghosts are part of the line, always heard (quietly)
            g.soft = usedRiff && lively;
            const float x = it->second.second;
            const int base = h.degrees.front();
            if (o.role == Role::Bass)
            {   // octave ghost or root pickup right before the next note
                g.step = next - 1;
                g.degrees = { x < 0.5f ? base + n : base };
            }
            else if (o.role == Role::Perc)
            {
                g.step = gapStart + local.nextInt (gap);
                g.degrees = { letterDegree (x < 0.5f ? 'H' : 'M', n) };
            }
            else if (x < 0.4f && i + 1 < hits.size())
            {   // grace note: neighbour tone one 16th before the next note
                g.step = next - 1;
                g.degrees = { hits[i + 1].degrees.front() + (local.nextBool() ? 1 : -1) };
            }
            else if (x < 0.75f)
            {   // echo: repeat the last note quietly
                g.step = gapStart + (gap > 3 ? 1 : 0);
                g.degrees = { base };
            }
            else
            {   // octave sparkle (only where it stays in a singable range), else a soft echo
                g.step = gapStart + local.nextInt (gap);
                g.degrees = { base + n <= 9 ? base + n : base };
            }
            if (g.step >= 0 && g.step < patternSteps && used.count (g.step) == 0)
            {
                used.insert (g.step);
                extra.push_back (g);
            }
        }
        hits.insert (hits.end(), extra.begin(), extra.end());
        std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.step < b.step; });
    }

    // ---- ear candy marks (played only when the Ear Candy knob is up) --------------
    auto lastInBar = [&] (int bar) -> Hit*
    {
        Hit* last = nullptr;
        for (auto& h : hits) if (h.step / 16 == bar && (h.fx & fxGhost) == 0) last = &h;
        return last;
    };
    const bool melodic = o.role == Role::Pluck || o.role == Role::Lead || o.role == Role::Stabs || o.role == Role::Chords || o.role == Role::Arp;
    for (int bar : { 3, 7 })
        if (auto* h = lastInBar (bar))
        {
            if (melodic) h->fx |= fxThrow;
            const float x = r.nextFloat();
            if (bar == 3 && x < 0.5f) continue;
            switch (o.role)
            {
                case Role::Perc:  h->fx |= fxRatchet; break;
                case Role::Bass:  h->fx |= (x < 0.5f ? fxRatchet : fxDrop); break;
                case Role::Pluck: h->fx |= (x < 0.33f ? fxRatchet : (x < 0.66f ? fxDrop : fxOctave)); break;
                case Role::Lead:  h->fx |= (x < 0.5f ? fxDrop : fxOctave); break;
                case Role::Stabs: h->fx |= (x < 0.5f ? fxRatchet : fxDrop); break;
                case Role::Arp:   h->fx |= fxOctave; break;
                default: break;
            }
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
            h.slide = nt.slide; h.accent = nt.accent; h.fx = nt.fx;
        }
        std::vector<Hit> oldHits;
        for (auto& [s, h] : old) oldHits.push_back (h);

        if (o.lockRhythm)
        {
            for (size_t i = 0; i < oldHits.size(); ++i) oldHits[i].degrees = hits[i % hits.size()].degrees;
            hits = oldHits;
        }
        else
        {
            for (size_t i = 0; i < hits.size(); ++i) hits[i].degrees = oldHits[i % oldHits.size()].degrees;
        }
    }

    Pattern p;
    p.role = o.role;
    for (size_t i = 0; i < hits.size(); ++i)
    {
        const auto& h = hits[i];
        const bool offbeat = h.step % 4 == 2;
        float vel = juce::jlimit (0.5f, 1.0f, (offbeat ? 0.95f : 0.85f) + (r.nextFloat() - 0.5f) * 0.08f);
        if (lively)
        {   // house groove: offbeat 8ths push, the 16ths in between are lighter, every hit breathes a little
            static const float groove[4] { 0.82f, 0.62f, 1.0f, 0.7f };
            vel = juce::jlimit (0.35f, 1.0f, groove[h.step % 4] + (r.nextFloat() - 0.5f) * 0.12f);
            if (h.accent) vel = 1.0f;
            if (h.soft) vel = 0.38f + r.nextFloat() * 0.1f;
        }
        if (h.fx & fxGhost) vel = 0.4f + r.nextFloat() * 0.15f;
        int len = h.length;
        if (h.slide && i + 1 < hits.size()) len = juce::jmax (len, hits[i + 1].step - h.step + 1);
        for (int d : h.degrees)
        {
            Note nt { h.step, len, d, vel, h.accent, h.slide };
            nt.fx = h.fx;
            nt.chroma = h.degrees.size() == 1 ? h.chroma : 0;
            p.notes.push_back (nt);
        }
    }
    return p;
}

Pattern Generator::mutate (const Pattern& src, const Options& o, Random& r)
{
    if (src.notes.empty()) return generate (o, nullptr, r);
    Pattern p = src;
    const int n = (int) scaleIntervals (o.scale).size();

    if (! o.lockRhythm && chance (r, 0.5f))
    {
        // new answer for bars 7-8, in the old register
        Pattern fresh = generate (o, nullptr, r);
        p.notes.erase (std::remove_if (p.notes.begin(), p.notes.end(), [] (const Note& x) { return x.step >= 96; }), p.notes.end());
        int oldLow = 999, newLow = 999;
        for (auto& x : src.notes) oldLow = juce::jmin (oldLow, x.degree);
        for (auto& x : fresh.notes) newLow = juce::jmin (newLow, x.degree);
        for (auto x : fresh.notes) if (x.step >= 96) { x.degree += (oldLow - newLow) / n * n; p.notes.push_back (x); }
    }
    else if (! o.lockNotes)
    {
        std::vector<int> positions;
        for (auto& x : p.notes) positions.push_back (x.step % 32);
        const int pos = positions[(size_t) r.nextInt ((int) positions.size())];
        static const int moves[] { 1, -1, 2, -2 };
        const int mv = moves[r.nextInt (4)];
        const bool chordal = o.role == Role::Chords || o.role == Role::Stabs || o.role == Role::Pad;
        if (chordal)
        {
            for (auto& x : p.notes) if (x.step % 32 == pos) { if (x.degree < 2) x.degree += n; break; }
        }
        else
        {
            for (auto& x : p.notes)
                if (x.step % 32 == pos && x.step < 112)
                    x.degree += mv;
        }
    }
    std::sort (p.notes.begin(), p.notes.end(), [] (const Note& a, const Note& b) { return a.step < b.step; });
    return p;
}
} // namespace ns
