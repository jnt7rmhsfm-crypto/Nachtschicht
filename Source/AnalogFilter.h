#pragma once
#include <algorithm>
#include <cmath>
#include <sst/filters.h>

namespace ns
{
/** One stereo voice filter built on the analog models of the Surge Synth Team (sst-filters, GPL-3.0):
    left in SIMD lane 0, right in lane 1. Coefficients are set at control rate and the
    library interpolates them sample by sample, so sweeps stay smooth. */
class AnalogFilter
{
public:
    /** NACHTSCHICHT filter types: 0 LP 24, 1 LP 12, 2 BP, 3 HP, 4 Ladder, 5 Acid (diode), 6 Vintage (OB 24 dB). */
    static void typeFor (int t, sst::filters::FilterType& type, sst::filters::FilterSubType& sub)
    {
        using namespace sst::filters;
        switch (t)
        {
            case 0:  type = fut_lp24;          sub = st_Driven; break;
            case 1:  type = fut_lp12;          sub = st_Driven; break;
            case 2:  type = fut_bp12;          sub = st_Standard; break;
            case 3:  type = fut_hp12;          sub = st_Standard; break;
            case 4:  type = fut_vintageladder; sub = (FilterSubType) st_vintage_type3_compensated; break;
            case 5:  type = fut_diode;         sub = (FilterSubType) st_diode_18dB; break;
            case 7:  type = fut_lpmoog;        sub = (FilterSubType) 3; break;                             // used by NACHTBASS
            case 8:  type = fut_k35_lp;        sub = (FilterSubType) 3; break;                     // Korg 35 (MS-20), heavy saturation
            default: type = fut_obxd_4pole;    sub = (FilterSubType) st_obxd4pole_24dB; break;
        }
    }

    void prepare (float sampleRate, int controlBlock)
    {
        maker.setSampleRateAndBlockSize (sampleRate, controlBlock);
        reset();
    }

    void reset()
    {
        for (int i = 0; i < 4; ++i)
        {
            std::fill (delay[i], delay[i] + delayLength, 0.0f);
            state.DB[i] = delay[i];
            state.active[i] = (int) 0xffffffff;
            state.WP[i] = 0;
        }
        std::fill (state.R, &state.R[sst::filters::n_filter_registers], SIMD_MM (setzero_ps)());
        maker.Reset();
        primed = false;
    }

    /** Call once per control block. cutoff in Hz, resonance 0..1. */
    void setParams (int nsType, float cutoffHz, float resonance)
    {
        if (nsType != currentType)
        {
            currentType = nsType;
            typeFor (nsType, type, sub);
            fn = sst::filters::GetQFPtrFilterUnit (type, sub);
            reset();
        }
        if (primed) maker.updateCoefficients (state);
        const float note = 12.0f * std::log2 (std::max (cutoffHz, 10.0f) / 440.0f);
        maker.MakeCoeffs (note, std::clamp (resonance, 0.0f, 0.98f), type, sub, nullptr, false);
        maker.updateState (state);
        primed = true;
    }

    inline void process (float& l, float& r)
    {
        if (fn == nullptr) return;
        const auto out = fn (&state, SIMD_MM (set_ps) (0.0f, 0.0f, r, l));
        float o alignas (16)[4];
        SIMD_MM (store_ps) (o, out);
        l = o[0];
        r = o[1];
    }

private:
    static constexpr int delayLength = sst::filters::utilities::MAX_FB_COMB + sst::filters::utilities::SincTable::FIRipol_N;
    sst::filters::QuadFilterUnitState state {};
    sst::filters::FilterCoefficientMaker<> maker;
    sst::filters::FilterUnitQFPtr fn = nullptr;
    sst::filters::FilterType type = sst::filters::fut_lp24;
    sst::filters::FilterSubType sub = sst::filters::st_Standard;
    int currentType = -1;
    bool primed = false;
    float delay[4][delayLength] {};
};
} // namespace ns
