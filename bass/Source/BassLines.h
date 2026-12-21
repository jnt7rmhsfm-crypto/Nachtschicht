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
    static const std::vector<Line> lines {
        // ---- Tech House: rolling, held, off the kick ----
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
        // in the style of bass house drops: roll right after the kick, a stab on the last 16th before the next kick
        { "Ice Roll",            ".rrW.rrW.rbW.bbW" ".rrW.rrr.Wbr.rrW", ".rrW.rrW.rbW.bbW" ".rrW.rrW.kkW.bbW" },
        { "Ice Oktave",          ".rrO.rrO.rrO.rrO" ".rrO.rrO.bbO.kkO", ".rrO.rrO.rrO.rrO" ".rrO.rrO.bbO.hHO" },
        { "Tresillo Halbton",    "r--r--h-r--r--h-" "r--r--h-r--b--k-", "r--r--h-r--r--h-" "r--h--b-o--k--r-" },
        { "Offbeat Oktave",      "..r-..o-..r-..o-" "..r-..o-..r-..h-", "..r-..o-..r-..o-" "..r-..o-..b-.O-." },
        { "Rumble 16tel",        "RrrrRrrrRrrrRrrr" "RrrrRrrrRrrrBbbb", "RrrrRrrrRrrrRrrr" "RrrrRrrrHhhhBbbb" },
        { "Pre-Kick Stoss",      "...R...R...R...R" "...R...R...R..HB", "...R...R...R...R" "...R...R...O..HB" },
        { "Lang und Tief",       "r-------r---..h-" "r-------b---..k-", "r-------r---..o-" "r-------b---h-k-" },
        { "Quart Pendel",        "..r-..f-..r-..f-" "..r-..f-..b-..h-", "..r-..f-..r-..f-" "..r-..f-..o-..h-" },
        { "Synkope Off",         ".r--r--r.r--r--r" ".r--r--r.r--b--h", ".r--r--r.r--r--r" ".r--o--r.b--h--k" },
        { "Stotter",             "..RR.r..RR.r..RR" "..RR.r..RR.r..BH", "..RR.r..RR.r..RR" "..OO.r..BB.r..HH" },

        // dirty offbeat sub held into the next kick, root with b7, b2 and fifth (4-bar phrase)
        { "Street Offbeat",      "r---r---r---r---" "o---r---b---b---" "r---r---r---q---" "o---r---b---h---",
                                 "r---r---r---r---" "o---r---b---b---" "r---r---r---q---" "o---O---b---h-r-" },
        { "Street Lang",         "..r-..r-..r-..r-" "..o-..r-..b-..b-" "..r-..r-..r-..q-" "..o-..r-..b-..h-",
                                 "..r-..r-..r-..r-" "..o-..r-..b-..b-" "..r-..r-..r-..q-" "..o-..O-..b-.h-." },
        // ---- Groovy: octaves, syncopation, chromatic walks ----
        { "Funk Oktave",         "r.o.r.o..rr.o.r." "r.o.r.o..rr.m.f.", "r.o.r.o..rr.o.r." "r.o.r.o..mm.f.h.", "Groovy" },
        { "Disco Walk",          "r-o-r-o-r-o-r-o-" "b-n-b-n-f-o-q-o-", "r-o-r-o-r-o-r-o-" "m-o-f-o-q-o-h-o-", "Groovy" },
        { "Ice Riff",            "rfrHrfrHhmmExemw" "rfrHrfrHhmmErfrH", "rfrHrfrHhmmExemw" "rfrHrfrHhmmEoxmw", "Groovy" },
        { "Bounce Synkope",      ".r.r..o..r.r..m." ".r.r..o..r.r..f.", ".r.r..o..r.r..m." ".r.r..o..b.b..h.", "Groovy" },
        { "Slap Groove",         "R.r.o-r.R.r.m-f." "R.r.o-r.R.r.b-h.", "R.r.o-r.R.r.m-f." "R.r.o-r.O.o.m-f.", "Groovy" },
        { "Sliding Moll",        "..r~m-..r-..r~f-" "..r~m-..r-.f~m-.", "..r~m-..r-..r~f-" "..r~o-.o~m-.f~h-", "Groovy" },
        { "Groove 3er",          ".rr.rr.rr.rr.r.." ".rr.rr.rr.bb.h..", ".rr.rr.rr.rr.r.." ".rr.oo.mm.ff.h..", "Groovy" },
        { "Ghost Funk",          "r..rr.o.r..rm.f." "r..rr.o.r..rb.h.", "r..rr.o.r..rm.f." "r..rr.o.o..om.f.", "Groovy" },
        { "Oktav Huepfer",       "..ro..ro..ro..ro" "..ro..ro..bn..ho", "..ro..ro..ro..ro" "..ro..ro..mo..fo", "Groovy" },
        { "Sonntag Groove",      "r-.rm-.rf-.ro-.r" "r-.rm-.rf-.rh-.b", "r-.rm-.rf-.ro-.r" "r-.ro-.rm-.rf-.h", "Groovy" },
        { "Chromatisch Rauf",    "..r-..h-..w-..m-" "..r-..h-..w-..e-", "..r-..h-..w-..m-" "..f-..e-..m-..w-", "Groovy" },
        { "Moll Pendel",         ".r.m.r.m.r.m.r.f" ".r.m.r.m.r.m.o.h", ".r.m.r.m.r.m.r.f" ".r.m.r.m.o.m.f.h", "Groovy" },

        // ---- Add-ons: play only now and then, on top of your main bass ----
        { "Fill Abwaerts",       "................" "............Okbx", "................" "........O-k-b-x-", "Add-ons" },
        { "Pre-Kick Stab",       "................" "...............R", "...............R" "...R.......R...R", "Add-ons" },
        { "Roll Ins",            "................" "............rrrr", "................" "........rrrrRRRR", "Add-ons" },
        { "Oktav Pop",           "................" "..........O..o..", "......O......O.." "..O...O...O.oOoO", "Add-ons" },
        { "Slide Hoch",          "................................" "................" "............r~O-",
                                 "................................" "................" "........r~O-r~O-", "Add-ons" },
        { "Pitch Fall",          "................................" "................" "............O~r-",
                                 "................................" "................" "........O~b-O~r-", "Add-ons" },
        { "Halbton Zucken",      "................" "..........h.h.h.", "......h........." "..h.h.h...h.h.hH", "Add-ons" },
        { "Takt 8 Breaker",      "................" "................", "................" "R.rR.rR.rR.rRrRr", "Add-ons" },
        { "Ghost Antwort",       "................" "...r..r...r.....", "...r..r...r....." "...r..r...b..h..", "Add-ons" },
        { "Ice Stoss",           "...............W" "...W...........W", "...W...W...W...W" "...W...W.rrW.rrW", "Add-ons" },
        { "Turnaround Walk",     "................................" "................" "........r-h-w-m-",
                                 "................................" "................" "....r-h-w-m-e-f-", "Add-ons" },
        // dirty hits on the 1 and in the gaps (Detroit flavour): they fill the space the main bass leaves
        { "Dreck auf die Eins",  "R-..............................", "R-..............................", "Add-ons" },
        { "Detroit Eins",        "R-.............." "R-..........b...", "R-.............." "R-......O...h.R.", "Add-ons" },
        { "Zwischenraum",        "R-.....r...b...." "........R-.....h", "R-.....r...b...." "R-.....o..R..h.r", "Add-ons" },
        { "Eins und Antwort",    "R-..........r..." "R-..............", "R-..........r..." "R-......R-..h-b-", "Add-ons" },
        { "Detroit Stoss",       "R..r.......R...." "R..r.......b..h.", "R..r.......R...." "R..r...O..R.b.h.", "Add-ons" },
        { "Doppel Echo",         "................" "..........RR..rr", "..........RR..rr" "..RR..rr..RR..rr", "Add-ons" },
        // ---- Deine Loops: copied 1:1 from the user's reference loops, each with similar variations ----
        // "door stop" (Splice, 128 BPM, really D# minor): held root, short offbeat hit, slide up to the fifth / minor third
        { "Door Stop",            "R---..r-..r~q---" "R---..r-..r~m---", "R---..r-..r~q---" "R---..r-..r~m---", "Deine Loops", 24, 24 },
        { "Door Stop Quinte",     "R---..r-..r~q---" "R---..r-..q~o---", "R---..r-..r~q---" "R---..r-..m~f-q-", "Deine Loops", 24, 24 },
        { "Door Stop Kurz",       "R-..r-r-..r-q-.." "R-..r-r-..r-m-..", "R-..r-r-..r-q-.." "R-..r-r-..m-f-q-", "Deine Loops", 24, 24 },
        { "Door Stop Halbton",    "R---..r-..r~h---" "R---..r-..r~b---", "R---..r-..r~h---" "R---..r-..h~m---", "Deine Loops", 24, 24 },
        // "jd org" (Splice, 130 BPM, C minor): sparse organ plucks, minor 7th below as pickup, minor third and fourth answer
        { "JD Orgel",             "R-............b-" "R--.....R-.m--f-", "R-............b-" "R--.....R-.m--f-", "Deine Loops" },
        { "JD Orgel Antwort",     "R-............b-" "R--.....R-.m--f-", "R-......r-....b-" "R--.....R-.f--q-", "Deine Loops" },
        { "JD Orgel Offbeat",     "..R-..r-..R-..r-" "..R-..r-..m-.f-.", "..R-..r-..R-..r-" "..R-..b-..m-.f-q", "Deine Loops" },
        { "JD Orgel Synkope",     "R-.r..R-.r..b-.." "R-.r..R-.m..f-..", "R-.r..R-.r..b-.." "R-.r..m-.f..q-..", "Deine Loops" },
        // "sugar org" (Splice, 128 BPM, G minor): 4-bar organ walk root - minor 6th - minor 7th - fifth below
        { "Sugar Orgel",          "R---..r--.r--.r~" "v---..v--.v~b--~" "d---..d--.d--.d~" "v---..v--.v--.fq",
                                  "R---..r--.r--.r~" "v---..v--.v~b--~" "d---..d--.d--.d~" "v---..v--.v--.fq", "Deine Loops", 28, 24 },
        { "Sugar Orgel Turnaround","R---..r--.r--.r~" "v---..v--.v~b--~" "d---..d--.d--.d~" "v---..v--.v--.fq",
                                  "R---..r--.r--.r~" "v---..v--.v~b--~" "d---..d--.d--.d~" "v---..v--.b-r-q-", "Deine Loops", 28, 24 },
        { "Sugar Orgel Kurz",     "R-...r-...r-..r-" "v-...v-...v-..b-" "d-...d-...d-..d-" "v-...v-...v-.fq-",
                                  "R-...r-...r-..r-" "v-...v-...v-..b-" "d-...d-...d-..d-" "v-...v-...o-.q-.", "Deine Loops", 28, 24 },
        { "Sugar Orgel Halten",   "R-------r-----r~" "v-------v-----b~" "d-------d-----d~" "v-------v---f-q-",
                                  "R-------r-----r~" "v-------v-----b~" "d-------d-----d~" "v-------v---o-q-", "Deine Loops", 28, 24 },
        // "freedom" (124 BPM, B minor): plucks root - fourth below, then minor 6th - fifth below, in a pushed 3+3+2 feel
        { "Freedom",              "R--.r-ru-u-u----" "..v-v-vd-d-d----", "R--.r-ru-u-u----" "..v-v-vd-d-d----", "Deine Loops" },
        { "Freedom Antwort",      "R--.r-ru-u-u----" "..v-v-vd-d-d----", "R--.r-ru-u-u----" "..v-v-vd-d-u-r--", "Deine Loops" },
        { "Freedom Gerade",       "..R-..r-.u-u.u--" "..v-..v-.d-d.d--", "..R-..r-.u-u.u--" "..v-..v-.d-u.r--", "Deine Loops" },
        { "Freedom Halbton",      "R--.r-rh-h-h----" "..v-v-vu-u-u----", "R--.r-rh-h-h----" "..v-v-vd-d-k----", "Deine Loops" },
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
