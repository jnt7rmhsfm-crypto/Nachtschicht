#pragma once
// Hand-written tech house bass lines (no dice, no randomness).
//
// Every line is a 2-bar phrase "A" and a 2-bar turnaround "B". The 8 bars play A A A B.
// One character = one 16th. Kick is on 1, 5, 9, 13 of each bar, so most lines start off the kick.
//   .  rest            -  hold the previous note       ~  hold and slide into the next note
//   r  root            h  half step above root (b2)    k  half step below root
//   b  minor 7th below m  minor 3rd                     f  fourth
//   q  fifth           o  octave up                     n  minor 7th above
//   w  whole step up   e  major 3rd                     x  minor 3rd below   v  4 half steps below
//   u  fourth below (5 half steps)                      d  fifth below (7 half steps)
//   upper case letter = accent (louder, filter opens a little more)

#include <algorithm>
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
    int rootLow = 28;                     // lowest root: 28 = roots E1..D#2, 24 = C1..B1
    int lowest = 26;                      // notes below this jump up an octave

    /** MIDI pitch of a note for the key's pitch class (0 = C). */
    int pitchFor (int keyPc, int semi) const
    {
        int pitch = rootLow + ((keyPc - rootLow % 12 + 24) % 12) + semi;
        while (pitch < lowest) pitch += 12;
        return pitch;
    }
    /** How long the gate stays open, in beats. */
    double gateBeats (const Note& n) const
    {
        const double len = n.length / 4.0;
        if (n.slide) return len + 0.02;
        return len - std::min (0.035, len * 0.18);
    }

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
    const char* a;     // 32 chars: bars 1-2 (played in bars 1-2, 3-4, 5-6)  or 64 chars: bars 1-4
    const char* b;     // 32 chars: bars 7-8, the turnaround                  or 64 chars: bars 5-8
    const char* category = "Tech House";
    int rootLow = 28;  // 28: root E1..D#2, 24: root C1..B1
    int lowest = 26;   // notes below this jump up an octave
};

inline const char* lineCategories[] { "Tech House", "Groovy", "Add-ons", "Deine Loops" };

inline const std::vector<Line>& bassLines()
{
    // 71 slots: automation clips on "Basslinie" store a position in this list, so keep count and order
    static const std::vector<Line> lines {
        // Tech House. Two or four bar phrases: a clear first hit, room for the kick, an answer in the second bar
        { "Help Halbton",           "R-.r..r-.rr-..h-" "R-.r..r-.rr-..b-", "R-.r..r-.rr-..h-" "R-.r..b-.bb-h-r-" },
        { "Rollend 3-3-2",          "R-rR-rR-R-rR-r.." "R-rR-rR-b-.b..h-", "R-rR-rR-R-rR-r.." "m-rm-rm-f-.m..h-" },
        { "Faith Roll",             "..rR.rr...rR.r.." "..rR.rr...rb.h..", "..rR.rr...rR.r.." "..oO.oo...mm.h.." },
        { "Marido Gehalten",        "R-------.r.o.r.." "R-----r-..b-..h-", "R-------.r.o.r.." "R-----m-..f-..h-" },
        { "Galopp",                 ".rR-.rR-.rR-.r.." ".rR-.rR-.rm-.h..", ".rR-.rR-.rR-.r.." ".rO-.rO-.rm-.b.." },
        { "Kriecher",               "..R---..r-..h---" "..R---..r-..b---", "..R---..r-..h---" "..m---..h-..b-k-" },
        { "Acid Slide",             "R.r~o-r..r~m-r.h" "R.r~o-r..r~b-...", "R.r~o-r..r~m-r.h" "R.o~m-r..f~m-h.r" },
        { "Dub Stoss",              "..R-........r-.." "..R-......b-....", "..R-........r-.." "..R-..o-....b-h-" },
        { "Doppel Bounce",          "..Rr..r..rR..r.." "..Rr..r..rm..h..", "..Rr..r..rR..r.." "..Oo..m..mr..bb." },
        { "Tief Fallend",           "..O-..r-....r-r-" "..n-..r-....r-r-" "..q-..r-....r-r-" "..f-..m-....h-r-",
                                  "..O-..r-....r-r-" "..n-..r-....r-r-" "..q-..r-....r-r-" "..f-..m-..h-..b-" },
        { "Moll Walk",              "..R-.r..m-..r-.." "..R-.r..f-..m-.." "..v-.v..r-..v-.." "..b-.b..h-..b-..",
                                  "..R-.r..m-..r-.." "..R-.r..f-..m-.." "..v-.v..r-..v-.." "..b-.b..m-f-q-.." },
        { "Hypno 16tel",            ".rR.rrR..rR.rR.o" ".rR.rrR..rb.bB.h", ".rR.rrR..rR.rR.o" ".mM.rrR..bB.hH.r" },
        { "Sub Halten",             "..R-----..r-----" "..R-----..b-----", "..R-----..r-----" "..v-----..b---h-" },
        { "Peitsche",               "R..r..R...r.R..." "R..r..R...b.h...", "R..r..R...r.R..." "O..r..O...m.h.r." },
        // roll right after the kick, a stab on the last 16th before the next one
        { "Ice Roll",               ".rrR.rrM.rrR.rrF" ".rrR.rrM.bbB.hhR", ".rrR.rrM.rrR.rrF" ".rrQ.rrF.rrM.hhB" },
        { "Ice Oktave",             ".r.O.rrO.r.O.r.o" ".r.O.rrO.b.N.h.O", ".r.O.rrO.r.O.r.o" ".r.O.mmO.f.O.hhO" },
        { "Tresillo Halbton",       "R--r--r-R--r--h-" "R--r--r-b--b--h-", "R--r--r-R--r--h-" "m--m--r-b--b--h-" },
        { "Offbeat Oktave",         "..R-..o...R-.ro." "..R-..o...b-.bn.", "..R-..o...R-.ro." "..m-..f...b-.ho." },
        { "Rumble 16tel",           "Rrr.Rrr.Rrr.RrrR" ".rr.Rrr.Bbb.Bbbh", "Rrr.Rrr.Rrr.RrrR" ".mm.Mmm.Bbb.Hhhh" },
        { "Pre-Kick Stoss",         "...R..r....R..r." "...R..r....b.hR.", "...R..r....R..r." "...O..m....b.hR." },
        { "Lang und Tief",          "R-----------..r-" "v-----------..b-" "d-----------..v-" "u---------..b-k-",
                                  "R-----------..r-" "v-----------..b-" "d-----------..v-" "u-------b---k-h-" },
        { "Quart Pendel",           "R-..r-.u--..u-r-" "R-..r-.u--..b-h-", "R-..r-.u--..u-r-" "R-..r-.m--..f-h-" },
        { "Synkope Off",            ".R-.r-.R..r-.r.." ".R-.r-.R..m-.h..", ".R-.r-.R..r-.r.." ".R-.r-.f..m-.b.h" },
        { "Stotter",                "R.rr..r.R.rr...." "R.rr..r.b.bb..h.", "R.rr..r.R.rr...." "O.oo..m.R.rr.hh." },
        // one long dirty note per beat, root with octave, b7 and fifth
        { "Street Offbeat",         "r---r---r---r-r-" "o---r---b---b-h-" "r---r---r---q-o-" "o---r---b---h---",
                                  "r---r---r---r-r-" "o---r---b---b-h-" "r---r---r---q-o-" "o---O---b---h-k-" },
        { "Street Lang",            "..r---r-..r---r-" "..o---r-..b---b-" "..r---r-..r---q-" "..o---r-..b---h-",
                                  "..r---r-..r---r-" "..o---r-..b---b-" "..r---r-..r---q-" "..o---O-..b-h-k-" },
        // Groovy: octaves, syncopation, walking answers
        { "Funk Oktave",            "R.o.r..oR..r.o.." "R.o.r..ob..n.m.h", "R.o.r..oR..r.o.." "f.m.r..ob..n.h.r", "Groovy" },
        { "Disco Walk",             "R-.oR-.oR-.or-m-" "b-.nb-.nb-.nb-h-" "R-.oR-.oR-.om-f-" "q-.qf-.fm-.mb-h-",
                                  "R-.oR-.oR-.or-m-" "b-.nb-.nb-.nb-h-" "R-.oR-.oR-.om-f-" "f-.fm-.mb-.bh-k-", "Groovy" },
        { "Ice Riff",               "R.rfR.rmR.rfm.h." "R.rfR.rmb.bmh.r.", "R.rfR.rmR.rfm.h." "R.rqR.rfm.rmh.b.", "Groovy" },
        { "Bounce Synkope",         "R..r.oR..r.o..m." "R..r.oR..b.n..h.", "R..r.oR..r.o..m." "R..r.om..m.f..h.", "Groovy" },
        { "Slap Groove",            "R.rO..r.R..mr.f." "R.rO..r.b..bh.r.", "R.rO..r.R..mr.f." "R.rO..m.F..mr.h.", "Groovy" },
        { "Sliding Moll",           "R-..r~m---r-..b-" "R-..r~f---m-..h-", "R-..r~m---r-..b-" "R-..m~o---q~f-m-", "Groovy" },
        { "Groove 3er",             "R.rr.rR.rr.rm.r." "R.rr.rR.rb.bh.r.", "R.rr.rR.rr.rm.r." "M.mm.mR.rb.bh.h.", "Groovy" },
        { "Ghost Funk",             "R..r.r.o..rr.m.." "R..r.r.o..bb.h..", "R..r.r.o..rr.m.." "F..m.r.o..bb.hr.", "Groovy" },
        { "Oktav Huepfer",          "..rO..r...rO.ro." "..rO..r...bN.bh.", "..rO..r...rO.ro." "..mO..f...bN.hr.", "Groovy" },
        { "Sonntag Groove",         "R--r.rm-..r-.r.." "v--v.vr-..v-.v.." "b--b.bm-..b-.b.." "r--r.rf-..m-.h..",
                                  "R--r.rm-..r-.r.." "v--v.vr-..v-.v.." "b--b.bm-..b-.b.." "r--r.rq-f-m-h-b-", "Groovy" },
        { "Chromatisch Rauf",       "R-r..r-.b-b..k-." "R-r..r-.m-w..h-.", "R-r..r-.b-b..k-." "R-r..m-.e-f..q-.", "Groovy" },
        { "Moll Pendel",            ".R.r..m.rR.r..fm" ".R.r..m.rb.b..hr", ".R.r..m.rR.r..fm" ".R.r..q.fm.r..bh", "Groovy" },
        // Add-ons: play only now and then, on top of your main bass
        { "Fill Abwaerts",          "................" "..........Q.m.h.", "................" "......O.q.f.m.h.", "Add-ons" },
        { "Pre-Kick Stab",          "...............R" "..........R....R", "...............R" "......R..R.R...R", "Add-ons" },
        { "Roll Ins",               "................" "............rrrR", "................" "........r.rrrrRR", "Add-ons" },
        { "Oktav Pop",              "......O........." "......O......o..", "......O........." "..O...O..o.O..oO", "Add-ons" },
        { "Slide Hoch",             "................" "................" "................" "..........r~~~O-",
                                  "................" "................" "............r~O-" "....r~O-..r~~~O-", "Add-ons" },
        { "Pitch Fall",             "................" "................" "................" "........O~~~r---",
                                  "................" "............O~r-" "................" "O~b-....O~~~r---", "Add-ons" },
        { "Halbton Zucken",         "......R.h......." "..........r.h.h.", "......R.h......." "..h.r.h...r.h.hH", "Add-ons" },
        { "Takt 8 Breaker",         "................" "................", "................" "R.rR..rR.rRr.RRR", "Add-ons" },
        { "Ghost Antwort",          "...r......r....." "...r..m.........", "...r......r....." "...r..m...b..h.r", "Add-ons" },
        { "Ice Stoss",              "...............M" ".......M.......R", "...M.......M...F" "...M...M.rrR.hhR", "Add-ons" },
        { "Turnaround Walk",        "................" "................" "................" "........u-b-k-r-",
                                  "................" "................" "................" "..r-m-r-u-b-k-r-", "Add-ons" },
        // dirty hits on the 1 and in the gaps the main bass leaves
        { "Dreck auf die Eins",     "R---............" "................", "R---............" "........R-......", "Add-ons" },
        { "Detroit Eins",           "R--............." "R--.......b-....", "R--............." "R--...O-..b-..h.", "Add-ons" },
        { "Zwischenraum",           "....r..r......b." "....r..r........", "....r..r......b." "....r..m..b..h.r", "Add-ons" },
        { "Eins und Antwort",       "R--.......r.r..." "................", "R--.......r.r..." "R--.......m.h.b.", "Add-ons" },
        { "Detroit Stoss",          "R..r..r........." "R..r..r....b.h..", "R..r..r........." "R..r..r.O..m.h..", "Add-ons" },
        { "Doppel Echo",            "..R..r..r......." "................", "..R..r..r......." "..O..o..o..m..h.", "Add-ons" },
        // Deine Loops: Door Stop, JD Orgel, Sugar Orgel and Freedom are copied 1:1 from the user's reference loops (do not change), each with three relatives
        { "Door Stop",            "R---..r-..r~q---" "R---..r-..r~m---", "R---..r-..r~q---" "R---..r-..r~m---", "Deine Loops", 24, 24 },
        { "Door Stop Quinte",       "R---..r-..r~q---" "R---..r-..m~f---", "R---..r-..r~q---" "b---..b-..r~q-m-", "Deine Loops", 24, 24 },
        { "Door Stop Kurz",         "R-.r..r-..rq-..." "R-.r..r-..rm-...", "R-.r..r-..rq-..." "R-.r..m-..mf-q-.", "Deine Loops", 24, 24 },
        { "Door Stop Halbton",      "R--.r.r-..r~h---" "R--.r.r-..h~r---", "R--.r.r-..r~h---" "R--.r.r-..h~b-r-", "Deine Loops", 24, 24 },
        { "JD Orgel",             "R-............b-" "R--.....R-.m--f-", "R-............b-" "R--.....R-.m--f-", "Deine Loops" },
        { "JD Orgel Antwort",       "R-......r-....b-" "R--.....m-.f--m-", "R-......r-....b-" "R--.....q-.f--h-", "Deine Loops" },
        { "JD Orgel Offbeat",       "..R-......r-..b-" "..R-..r-..m--f-.", "..R-......r-..b-" "..R-..r-..q--m-.", "Deine Loops" },
        { "JD Orgel Synkope",       "R-.R-.....r-..b-" "R-.R-....m--f-..", "R-.R-.....r-..b-" "R-.R-..m-.f-q-f-", "Deine Loops" },
        { "Sugar Orgel",          "R---..r--.r--.r~" "v---..v--.v~b--~" "d---..d--.d--.d~" "v---..v--.v--.fq",
                                  "R---..r--.r--.r~" "v---..v--.v~b--~" "d---..d--.d--.d~" "v---..v--.v--.fq", "Deine Loops", 28, 24 },
        { "Sugar Orgel Turnaround", "R---..r--.r--.r~" "v---..v--.v~b--~" "u---..u--.u--.u~" "b---..b--.b--.hr",
                                  "R---..r--.r--.r~" "v---..v--.v~b--~" "u---..u--.u--.u~" "b---..b--.b-k-h-", "Deine Loops", 28, 24 },
        { "Sugar Orgel Kurz",       "R-...r..r-...r.." "v-...v..v-..b-.." "d-...d..d-...d.." "v-...v..v-..f.q.",
                                  "R-...r..r-...r.." "v-...v..v-..b-.." "d-...d..d-...d.." "v-...v..b-..k.h.", "Deine Loops", 28, 24 },
        { "Sugar Orgel Halten",     "R-------r---r-m~" "v-------v---v-b~" "d-------d---d-v~" "b-------b---h-b-",
                                  "R-------r---r-m~" "v-------v---v-b~" "d-------d---d-v~" "b-------b-m-h-k-", "Deine Loops", 28, 24 },
        { "Freedom",              "R--.r-ru-u-u----" "..v-v-vd-d-d----", "R--.r-ru-u-u----" "..v-v-vd-d-d----", "Deine Loops" },
        { "Freedom Antwort",        "R--.r-ru-u-u----" "..v-v-vb-b-b----", "R--.r-ru-u-u----" "..v-v-vd-u-b-k--", "Deine Loops" },
        { "Freedom Gerade",         "R-..r-r-u-..u-u-" "v-..v-v-d-..d-u-", "R-..r-r-u-..u-u-" "v-..v-v-b-..b-k-", "Deine Loops" },
        { "Freedom Halbton",        "R--.r--r-r.h----" "..v-.v-v-v.b----", "R--.r--r-r.h----" "..v-.d-d-d.u-k--", "Deine Loops" },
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
        case 'w': return 2;   case 'e': return 4;   case 'x': return -3;  case 'v': return -4;
        case 'u': return -5;  case 'd': return -7;
        default:  return 0;
    }
}

inline bool isNoteChar (char c)
{
    const char l = (char) (c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    return std::string ("rhkbmfqonwexvud").find (l) != std::string::npos;
}

/** Turns a line into an 8-bar pattern (A A A B). */
inline Pattern patternFromLine (const Line& line)
{
    Pattern p;
    p.rootLow = line.rootLow; p.lowest = line.lowest;
    const std::string a (line.a), b (line.b);
    const std::string all = a.size() >= 64 ? a + b : a + a + a + b;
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
