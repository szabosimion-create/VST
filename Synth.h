#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <vector>
#include <cmath>

namespace bw {

constexpr int kSize = 2048, kFrames = 8, kMips = 10, kTables = 8, kVoices = 16, kMaxUni = 7;
constexpr float kPi = 3.14159265358979f, kTwoPi = 2.0f * kPi;

// ---------------------------------------------------------------- wavetables
struct Wavetables
{
    // [table][frame][mip] -> single cycle
    std::vector<float> data;
    float* wave (int t, int f, int m) { return data.data() + ((t * kFrames + f) * kMips + m) * (kSize + 1); }

    static const Wavetables& get() { static Wavetables w; return w; }
    const float* read (int t, int f, int m) const { return data.data() + ((t * kFrames + f) * kMips + m) * (kSize + 1); }

    Wavetables()
    {
        data.assign ((size_t) kTables * kFrames * kMips * (kSize + 1), 0.0f);
        juce::dsp::FFT fft (11);
        std::vector<float> buf (kSize * 2);
        for (int t = 0; t < kTables; ++t)
            for (int f = 0; f < kFrames; ++f)
            {
                std::array<float, 1024> amp {}, ph {};
                spectrum (t, (float) f / (kFrames - 1), amp, ph);
                float norm = 0.0f;
                for (int m = 0; m < kMips; ++m)
                {
                    const int maxH = juce::jmin (1023, 1024 >> m);
                    std::fill (buf.begin(), buf.end(), 0.0f);
                    for (int h = 1; h <= maxH; ++h)
                    {
                        const float re = amp[(size_t) h] * std::sin (ph[(size_t) h]);
                        const float im = -amp[(size_t) h] * std::cos (ph[(size_t) h]);
                        buf[(size_t) (2 * h)] = re;               buf[(size_t) (2 * h + 1)] = im;
                        buf[(size_t) (2 * (kSize - h))] = re;     buf[(size_t) (2 * (kSize - h) + 1)] = -im;
                    }
                    fft.performRealOnlyInverseTransform (buf.data());
                    if (m == 0)
                    {
                        float pk = 1.0e-6f;
                        for (int i = 0; i < kSize; ++i) pk = juce::jmax (pk, std::abs (buf[(size_t) i]));
                        norm = 1.0f / pk;
                    }
                    float* d = wave (t, f, m);
                    for (int i = 0; i < kSize; ++i) d[i] = buf[(size_t) i] * norm;
                    d[kSize] = d[0];
                }
            }
    }

    static void spectrum (int t, float x, std::array<float, 1024>& a, std::array<float, 1024>& p)
    {
        juce::Random r (1234 + t);
        for (int h = 1; h < 1024; ++h)
        {
            const float n = (float) h;
            const bool odd = (h & 1) != 0;
            float v = 0.0f;
            switch (t)
            {
                case 0: // Analog: sine > triangle > saw > square
                {
                    const float sine = h == 1 ? 1.0f : 0.0f;
                    const float tri  = odd ? ((h % 4 == 1) ? 1.0f : -1.0f) / (n * n) : 0.0f;
                    const float saw  = 1.0f / n;
                    const float sq   = odd ? 1.0f / n : 0.0f;
                    const float s = x * 3.0f;
                    v = s < 1.0f ? juce::jmap (s, sine, tri) : s < 2.0f ? juce::jmap (s - 1.0f, tri, saw) : juce::jmap (s - 2.0f, saw, sq);
                    break;
                }
                case 1: // PWM
                    v = std::sin (kPi * n * (0.5f - 0.45f * x)) / n; break;
                case 2: // Bell
                {
                    const int partials[] = { 1, 3, 5, 9, 14, 17, 23, 31 };
                    for (int k = 0; k < 8; ++k)
                        if (h == partials[k]) v = std::pow (0.45f + 0.45f * x, (float) k);
                    break;
                }
                case 3: // Vocal formants
                {
                    const float f1 = juce::jmap (x, 7.0f, 3.0f), f2 = juce::jmap (x, 11.0f, 22.0f);
                    auto peak = [n] (float c, float w) { return std::exp (-((n - c) * (n - c)) / (w * w)); };
                    v = (0.25f + 2.5f * peak (f1, 2.0f) + 1.8f * peak (f2, 3.0f) + 0.7f * peak (28.0f, 4.0f)) / n;
                    break;
                }
                case 4: // Digital: hard-sync sweep
                {
                    const float ratio = 1.0f + 6.0f * x;
                    const float d = n - ratio;
                    v = (std::abs (d) < 0.001f ? 1.0f : std::sin (kPi * d) / (kPi * d)) + 0.35f / n;
                    break;
                }
                case 5: // Organ
                {
                    const int bars[] = { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
                    for (int k = 0; k < 9; ++k)
                        if (h == bars[k]) v = juce::jmax (0.0f, 1.0f - std::abs ((float) k - x * 8.0f) * 0.22f);
                    break;
                }
                case 6: // Glass: sparse bright harmonics
                    v = (h == 1 ? 1.0f : (h < 48 && (h % (3 + (int) (x * 5.0f)) == 1) ? 0.9f / std::sqrt (n) : 0.0f)); break;
                default: // Grit
                    v = (r.nextFloat() * (0.3f + x) + 0.4f) / std::pow (n, 1.35f - 0.55f * x); break;
            }
            a[(size_t) h] = v;
            p[(size_t) h] = t == 7 ? r.nextFloat() * kTwoPi : t == 1 ? kPi * 0.5f : 0.0f;
        }
    }
};

// ---------------------------------------------------------------- settings snapshot
struct Osc   { bool on; int table, uni; float pos, coarse, fine, detune, spread, level, fold; };
struct Filt  { int type; float cutoff, res, env, key; };
struct Env   { float a, d, s, r; };
struct Lfo   { int shape, sync; float rate; };
struct Slot  { int src, dst; float amt; };

struct Settings
{
    Osc oa, ob;
    float pm, sub, noise; int subOct;
    Filt f1, f2; bool parallel;
    Env amp, env2;
    Lfo lfo[2];
    Slot mod[4];
    int voiceMode; float glide, bendRange;
    float velSens;
};

inline float lfoHz (const Lfo& l, double bpm)
{
    static const float beats[] = { 0, 4, 2, 1, 0.5f, 0.25f, 0.125f, 1.0f / 3.0f };
    return l.sync <= 0 ? l.rate : (float) (bpm / 60.0) / beats[juce::jlimit (1, 7, l.sync)];
}

// ---------------------------------------------------------------- building blocks
struct Adsr
{
    int stage = 0; float v = 0.0f;
    void on()  { stage = 1; }
    void off() { if (stage != 0) stage = 4; }
    float tick (const Env& e, float sr)
    {
        switch (stage)
        {
            case 1: v += 1.0f / juce::jmax (1.0f, e.a * sr); if (v >= 1.0f) { v = 1.0f; stage = 2; } break;
            case 2: v += (e.s - v) * (1.0f - std::exp (-4.6f / juce::jmax (1.0f, e.d * sr))); break;
            case 4: v *= std::exp (-6.9f / juce::jmax (1.0f, e.r * sr)); if (v < 0.0001f) { v = 0; stage = 0; } break;
            default: break;
        }
        return v;
    }
};

struct Svf
{
    float ic1 = 0, ic2 = 0, g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;
    void set (float hz, float res, float sr)
    {
        g = std::tan (kPi * juce::jlimit (20.0f, sr * 0.45f, hz) / sr);
        k = 2.0f - 1.94f * res;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float tick (float x, int type) // 0 LP, 1 BP, 2 HP, 3 notch
    {
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        if (type == 0) return v2;
        if (type == 1) return v1 * k;
        if (type == 2) return x - k * v1 - v2;
        return x - k * v1;
    }
    void reset() { ic1 = ic2 = 0; }
};

// filter types: 0 Off, 1 LP24, 2 LP12, 3 BP, 4 HP, 5 Notch, 6 Comb
struct Filter
{
    Svf a, b;
    std::array<float, 8192> line {}; int w = 0; float delay = 100, fb = 0;
    void reset() { a.reset(); b.reset(); line.fill (0); w = 0; }
    void set (int type, float hz, float res, float sr)
    {
        if (type == 6) { delay = juce::jlimit (2.0f, 8000.0f, sr / juce::jmax (25.0f, hz)); fb = 0.35f + res * 0.62f; return; }
        a.set (hz, type == 1 ? res * 0.6f : res, sr);
        b.set (hz, res * 0.85f, sr);
    }
    float tick (float x, int type)
    {
        switch (type)
        {
            case 1: return b.tick (a.tick (x, 0), 0);
            case 2: return a.tick (x, 0);
            case 3: return a.tick (x, 1);
            case 4: return a.tick (x, 2);
            case 5: return a.tick (x, 3);
            case 6:
            {
                float rp = (float) w - delay; if (rp < 0) rp += 8192.0f;
                const int i = (int) rp; const float fr = rp - (float) i;
                const float d = line[(size_t) (i & 8191)] * (1 - fr) + line[(size_t) ((i + 1) & 8191)] * fr;
                const float y = x + d * fb;
                line[(size_t) w] = y; w = (w + 1) & 8191;
                return y * (1.0f - fb * 0.6f);
            }
            default: return x;
        }
    }
};

struct LfoState
{
    float ph = 0, held = 0, prev = 0; juce::uint8 reg = 0xB5;
    void reset (juce::Random& r) { ph = 0; held = r.nextFloat() * 2 - 1; prev = r.nextFloat() * 2 - 1; reg = (juce::uint8) 0xB5; }
    float tick (int shape, float inc, juce::Random& r)
    {
        ph += inc;
        if (ph >= 1.0f)
        {
            ph -= std::floor (ph);
            prev = held;
            if (shape == 6) // turing: looping shift register with rare flips
            {
                int bit = (reg >> 7) & 1; if (r.nextFloat() < 0.08f) bit ^= 1;
                reg = (juce::uint8) ((reg << 1) | bit);
                held = (float) reg / 127.5f - 1.0f;
            }
            else held = r.nextFloat() * 2 - 1;
        }
        switch (shape)
        {
            case 0: return std::sin (kTwoPi * ph);
            case 1: return 4.0f * std::abs (ph - 0.5f) - 1.0f;
            case 2: return 1.0f - 2.0f * ph;
            case 3: return ph < 0.5f ? 1.0f : -1.0f;
            case 5: return prev + (held - prev) * (0.5f - 0.5f * std::cos (kPi * ph));
            default: return held;
        }
    }
};

// ---------------------------------------------------------------- voice
struct Voice
{
    bool active = false, held = false, sustained = false;
    int note = 60; float vel = 1, pitch = 60, target = 60, rnd = 0;
    juce::uint32 age = 0;
    Adsr amp, env2;
    float phA[kMaxUni] {}, phB[kMaxUni] {}, subPh = 0;
    Filter f1L, f1R, f2L, f2R;
    LfoState lfo[2];

    void start (int n, float v, float from, juce::Random& r, bool retrig)
    {
        note = n; vel = v; target = (float) n; pitch = from; held = true; sustained = false;
        if (retrig)
        {
            if (! active)
            {
                f1L.reset(); f1R.reset(); f2L.reset(); f2R.reset();
                for (int i = 0; i < kMaxUni; ++i)
                {
                    phA[i] = i == 0 ? 0.0f : r.nextFloat();
                    phB[i] = i == 0 ? 0.0f : r.nextFloat();
                }
                subPh = 0; amp.v = env2.v = 0;
            }
            for (auto& l : lfo) l.reset (r);
            rnd = r.nextFloat() * 2 - 1;
            amp.on(); env2.on();
        }
        active = true;
    }
    void release() { held = false; amp.off(); env2.off(); }

    static float readWave (const float* a, const float* b, float frac, float ph)
    {
        const float x = ph * kSize; const int i = (int) x; const float f = x - (float) i;
        const float s0 = a[i] + f * (a[i + 1] - a[i]);
        const float s1 = b[i] + f * (b[i + 1] - b[i]);
        return s0 + frac * (s1 - s0);
    }

    struct OscBlock
    {
        const float* wa; const float* wb; float frac; int n;
        float inc[kMaxUni], gl[kMaxUni], gr[kMaxUni];
    };

    static OscBlock prep (const Osc& o, float semis, float posMod, float sr)
    {
        OscBlock b {};
        b.n = juce::jlimit (1, kMaxUni, o.uni);
        const float hz = 440.0f * std::pow (2.0f, (semis + o.coarse + o.fine * 0.01f - 69.0f) / 12.0f);
        const float pos = juce::jlimit (0.0f, 1.0f, o.pos + posMod) * (kFrames - 1);
        const int fr = juce::jmin (kFrames - 2, (int) pos);
        b.frac = pos - (float) fr;
        const float top = hz * (1.0f + o.detune * 0.03f);
        int mip = 0; while (mip < kMips - 1 && (float) (1024 >> mip) * top > sr * 0.46f) ++mip;
        const auto& wt = Wavetables::get();
        b.wa = wt.read (o.table, fr, mip); b.wb = wt.read (o.table, fr + 1, mip);
        const float norm = o.level / std::sqrt ((float) b.n);
        for (int i = 0; i < b.n; ++i)
        {
            const float u = b.n == 1 ? 0.0f : 2.0f * (float) i / (float) (b.n - 1) - 1.0f;
            b.inc[i] = juce::jmin (0.49f, hz * std::pow (2.0f, u * o.detune * 0.5f / 12.0f) / sr);
            const float pan = u * o.spread * ((i & 1) ? -1.0f : 1.0f);
            b.gl[i] = norm * std::sqrt (0.5f * (1 - pan)) * 1.414f;
            b.gr[i] = norm * std::sqrt (0.5f * (1 + pan)) * 1.414f;
        }
        return b;
    }

    static float fold (float x, float amt)
    {
        if (amt <= 0.001f) return x;
        return std::sin (x * (1.0f + amt * 4.0f) * kPi * 0.5f);
    }

    void render (float* L, float* R, int num, const Settings& s, float sr, double bpm,
                 float bend, float wheel, juce::Random& r)
    {
        float src[7] { 0, 0, 0, env2.v, vel, wheel, rnd };
        for (int i = 0; i < 2; ++i)
            src[1 + i] = lfo[i].tick (s.lfo[i].shape, lfoHz (s.lfo[i], bpm) * (float) num / sr, r);

        // destinations: 0 none,1 pitch,2 A pos,3 B pos,4 cut1,5 cut2,6 amp,7 pan,8 fold,9 PM,10 pitch B
        float d[11] {};
        for (const auto& m : s.mod)
            if (m.src > 0 && m.dst > 0) d[m.dst] += src[m.src] * m.amt;

        if (s.glide > 0.001f) pitch += (target - pitch) * (1.0f - std::exp (-(float) num / (s.glide * sr * 0.3f)));
        else pitch = target;

        const float base = pitch + bend * s.bendRange + d[1] * 24.0f;
        Osc oa = s.oa, ob = s.ob;
        oa.fold = juce::jlimit (0.0f, 1.0f, oa.fold + d[8]);
        const auto A = prep (oa, base, d[2], sr);
        const auto B = prep (ob, base + d[10] * 24.0f, d[3], sr);
        const float pm = juce::jlimit (0.0f, 1.0f, s.pm + d[9]);
        const float subInc = 440.0f * std::pow (2.0f, (base - 12.0f * (float) s.subOct - 69.0f) / 12.0f) / sr;

        auto cut = [&] (const Filt& f, float mod)
        {
            const float oct = f.env * env2.v * 7.0f + mod * 6.0f + f.key * (pitch - 60.0f) / 12.0f;
            return juce::jlimit (20.0f, 20000.0f, f.cutoff * std::pow (2.0f, oct));
        };
        const float c1 = cut (s.f1, d[4]), c2 = cut (s.f2, d[5]);
        f1L.set (s.f1.type, c1, s.f1.res, sr); f1R.set (s.f1.type, c1, s.f1.res, sr);
        f2L.set (s.f2.type, c2, s.f2.res, sr); f2R.set (s.f2.type, c2, s.f2.res, sr);

        const float velGain = 1.0f - s.velSens * (1.0f - vel);
        const float g = velGain * juce::jlimit (0.0f, 2.0f, 1.0f + d[6]) * 0.3f;
        const float pl = juce::jlimit (0.0f, 1.0f, 1.0f - d[7]), pr = juce::jlimit (0.0f, 1.0f, 1.0f + d[7]);

        for (int n = 0; n < num; ++n)
        {
            const float env = amp.tick (s.amp, sr);
            env2.tick (s.env2, sr);

            float bl = 0, br = 0, modSig = 0;
            if (s.ob.on || pm > 0.001f)
                for (int i = 0; i < B.n; ++i)
                {
                    const float v = readWave (B.wa, B.wb, B.frac, phB[i]);
                    if (i == 0) modSig = v;
                    phB[i] += B.inc[i]; if (phB[i] >= 1) phB[i] -= 1;
                    const float fv = fold (v, ob.fold);
                    bl += fv * B.gl[i]; br += fv * B.gr[i];
                }
            float l = 0, rr = 0;
            if (s.oa.on)
                for (int i = 0; i < A.n; ++i)
                {
                    float p = phA[i] + modSig * pm * 0.6f; p -= std::floor (p);
                    const float v = fold (readWave (A.wa, A.wb, A.frac, juce::jmin (p, 0.99999f)), oa.fold);
                    phA[i] += A.inc[i]; if (phA[i] >= 1) phA[i] -= 1;
                    l += v * A.gl[i]; rr += v * A.gr[i];
                }
            if (s.ob.on) { l += bl; rr += br; }
            float common = 0;
            if (s.sub > 0.001f) { common += std::sin (kTwoPi * subPh) * s.sub; subPh += subInc; if (subPh >= 1) subPh -= 1; }
            if (s.noise > 0.001f) common += (r.nextFloat() * 2 - 1) * s.noise * 0.5f;
            l += common; rr += common;

            float yl, yr;
            if (s.parallel && s.f1.type != 0 && s.f2.type != 0)
            {
                yl = 0.6f * (f1L.tick (l, s.f1.type)  + f2L.tick (l, s.f2.type));
                yr = 0.6f * (f1R.tick (rr, s.f1.type) + f2R.tick (rr, s.f2.type));
            }
            else
            {
                yl = f2L.tick (f1L.tick (l, s.f1.type), s.f2.type);
                yr = f2R.tick (f1R.tick (rr, s.f1.type), s.f2.type);
            }
            L[n] += yl * env * g * pl;
            R[n] += yr * env * g * pr;

            if (amp.stage == 0) { active = false; break; }
        }
    }
};

// ---------------------------------------------------------------- engine
struct Engine
{
    std::array<Voice, kVoices> v;
    std::vector<int> stack; // held notes for mono modes
    juce::Random rng;
    juce::uint32 counter = 0;
    float sr = 44100, bend = 0, wheel = 0, lastPitch = 60;
    bool sustain = false;

    void prepare (double s) { sr = (float) s; Wavetables::get(); panic(); stack.reserve (128); }
    void panic()
    {
        for (auto& x : v) { x.active = x.held = x.sustained = false; x.amp = {}; x.env2 = {}; }
        stack.clear(); sustain = false; bend = 0;
    }

    void noteOn (int n, float vel, const Settings& s)
    {
        if (s.voiceMode > 0) // 1 mono, 2 legato
        {
            const bool legato = ! stack.empty();
            stack.erase (std::remove (stack.begin(), stack.end(), n), stack.end());
            stack.push_back (n);
            for (int i = 1; i < kVoices; ++i) if (v[(size_t) i].active && v[(size_t) i].held) v[(size_t) i].release();
            auto& x = v[0];
            const float from = (x.active && (s.voiceMode == 1 || legato)) ? x.pitch : (float) n;
            x.start (n, vel, from, rng, ! (s.voiceMode == 2 && legato && x.active));
            x.age = ++counter;
        }
        else
        {
            Voice* best = nullptr;
            for (auto& x : v) if (! x.active) { best = &x; break; }
            if (best == nullptr)
                for (auto& x : v)
                    if (best == nullptr || (! x.held && best->held) || (x.held == best->held && x.age < best->age)) best = &x;
            best->start (n, vel, s.glide > 0.001f ? lastPitch : (float) n, rng, true);
            best->age = ++counter;
        }
        lastPitch = (float) n;
    }

    void noteOff (int n, const Settings& s)
    {
        if (s.voiceMode > 0)
        {
            const bool wasTop = ! stack.empty() && stack.back() == n;
            stack.erase (std::remove (stack.begin(), stack.end(), n), stack.end());
            if (wasTop && ! stack.empty()) { v[0].target = (float) stack.back(); v[0].note = stack.back(); return; }
            if (! stack.empty()) return;
        }
        for (auto& x : v)
            if (x.active && x.held && x.note == n)
            {
                if (sustain) x.sustained = true; else x.release();
            }
    }

    void setSustain (bool on)
    {
        sustain = on;
        if (! on) for (auto& x : v) if (x.sustained) { x.sustained = false; x.release(); }
    }

    void render (float* L, float* R, int num, const Settings& s, double bpm)
    {
        for (int pos = 0; pos < num; pos += 32)
        {
            const int n = juce::jmin (32, num - pos);
            for (auto& x : v) if (x.active) x.render (L + pos, R + pos, n, s, sr, bpm, bend, wheel, rng);
        }
    }
};

} // namespace bw
