#pragma once
// Hand-written tech house bass lines (no dice, no randomness).
//
// Every line is a 2-bar phrase "A" and a 2-bar turnaround "B". The 8 bars play A A A B.
// One character = one 16th. Kick is on 1, 5, 9, 13 of each bar, so most lines start off the kick.
//   .  rest            -  hold the previous note       ~  hold and slide into the next note
//   r  root            h  half step above root (b2)    k  half step below root
//   b  minor 7th below m  minor 3rd                     f  fourth
//   q  fifth           o  octave up                     n  minor 7th above
//   upper case letter = accent (louder, filter opens a little more)

#include <array>
#include <string>
#include <vector>

namespace nb
{
struct Note
{
    int step = 0;          // 0..127
    int length = 1;        // in 16ths
    int semi = 0;          // relative to the root
    float velocity = 0.8f;
    bool slide = false;    // glides into the next note
    bool accent = false;
};

struct Pattern
{
    static constexpr int steps = 128;     // 8 bars of 16ths
    std::vector<Note> notes;
    std::array<int, steps> index {};      // step -> note index + 1 (0 = none)

    void build()
    {
        index.fill (0);
        for (size_t i = 0; i < notes.size(); ++i)
            if (notes[i].step >= 0 && notes[i].step < steps) index[(size_t) notes[i].step] = (int) i + 1;
    }
    const Note* at (int step) const
    {
        const int i = index[(size_t) step];
        return i > 0 ? &notes[(size_t) i - 1] : nullptr;
    }
};

struct Line
{
    const char* name;
    const char* a;     // 32 chars: bars 1-2 (also 3-4 and 5-6)
    const char* b;     // 32 chars: bars 7-8, the turnaround
};

inline const std::vector<Line>& bassLines()
{
    static const std::vector<Line> lines {
        // name                   A (2 bars)                           B (turnaround)
        { "Help Halbton",        "..R-..r-..r-..r-" "..R-..r-..r-..h-", "..R-..r-..r-..r-" "..R-..r-..H-.b--" },
        { "Rollend 3-3-2",       "R--r--r-R--r--r-" "R--r--r-R--b--h-", "R--r--r-R--r--r-" "R--r--r-O--b-h-." },
        { "Faith Roll",          ".rRr.rRr.rRr.rRr" ".rRr.rRr.rRr.hHb", ".rRr.rRr.rRr.rRr" ".rRr.oOo.bBb.hHh" },
        { "Marido Gehalten",     "R-------..o-r---" "R-------..o-b-h-", "R-------..o-r---" "R-----..o-O-h-b-" },
        { "Galopp",              ".rr..Rr..rr..Rr." ".rr..Rr..rr..bh.", ".rr..Rr..rr..Rr." ".rr..Rr..oo..hb." },
        { "Kriecher",            "..R-..r-..h-..r-" "..R-..r-..h-..k-", "..R-..r-..h-..r-" "..R-..h-..b-..k-" },
        { "Acid Slide",          "..R~o-..r-..R~h-" "..R~o-..r-.R~b-.", "..R~o-..r-..R~h-" "..R~o-.o~r-.H~b-" },
        { "Dub Stoss",           "..R-....r-....r-" "..R-....r-..b-h-", "..R-....r-....r-" "..R-..o-..b-..h-" },
        { "Doppel Bounce",       "..Rr..r...Rr..r." "..Rr..r...bb..h.", "..Rr..r...Rr..r." "..Oo..r...Bb..hh" },
        { "Tief Fallend",        "..O-..r-..b-..r-" "..O-..r-..b-.k-.", "..O-..r-..b-..r-" "..O-..O-..r-..b-" },
        { "Moll Walk",           "..R-..m-..r-..b-" "..R-..m-..f-..h-", "..R-..m-..r-..b-" "..R-..m-..q-..h-" },
        { "Hypno 16tel",         ".rrr.rrR.rrr.rrR" ".rrr.rrR.rrr.bbH", ".rrr.rrR.rrr.rrR" ".rrr.rrR.ooo.hhH" },
        { "Sub Halten",          "..R---r-..R---r-" "..R---r-..R---h-", "..R---r-..R---r-" "..R---r-..O-b-h-" },
        { "Peitsche",            "..R.r...R.r...R." "..R.r...R.r..bh.", "..R.r...R.r...R." "..R.r...O.o..Hb." },
    };
    return lines;
}

inline int semiFor (char c)
{
    switch (c)
    {
        case 'r': return 0;   case 'h': return 1;   case 'k': return -1;
        case 'b': return -2;  case 'm': return 3;   case 'f': return 5;
        case 'q': return 7;   case 'o': return 12;  case 'n': return 10;
        default:  return 0;
    }
}

inline bool isNoteChar (char c)
{
    const char l = (char) (c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    return std::string ("rhkbmfqon").find (l) != std::string::npos;
}

/** Turns a line into an 8-bar pattern (A A A B). */
inline Pattern patternFromLine (const Line& line)
{
    Pattern p;
    const std::string a (line.a), b (line.b);
    const std::string all = a + a + a + b;
    for (int i = 0; i < (int) all.size() && i < Pattern::steps; ++i)
    {
        const char c = all[(size_t) i];
        if (! isNoteChar (c)) continue;
        Note n;
        n.step = i;
        n.accent = c >= 'A' && c <= 'Z';
        n.semi = semiFor ((char) (n.accent ? c - 'A' + 'a' : c));
        int j = i + 1;
        while (j < (int) all.size() && (all[(size_t) j] == '-' || all[(size_t) j] == '~'))
        {
            if (all[(size_t) j] == '~') n.slide = true;
            ++j;
        }
        n.length = j - i;
        // a slide only makes sense into a directly following note
        if (n.slide && ! (j < (int) all.size() && isNoteChar (all[(size_t) j]))) n.slide = false;
        const int pos = i % 4;
        n.velocity = n.accent ? 1.0f : pos == 2 ? 0.82f : pos == 0 ? 0.78f : 0.66f;
        p.notes.push_back (n);
    }
    p.build();
    return p;
}
} // namespace nb
