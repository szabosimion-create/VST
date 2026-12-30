#pragma once
#include "Synth.h"

namespace bw {

// 63-tap halfband decimator (2x -> 1x)
struct Halfband
{
    static constexpr int N = 63;
    float h[N] {}, z[N * 2] {}; int w = 0;
    Halfband()
    {
        float sum = 0;
        for (int i = 0; i < N; ++i)
        {
            const float m = (float) (i - N / 2);
            const float sinc = m == 0 ? 0.5f : std::sin (kPi * m * 0.5f) / (kPi * m);
            const float win = 0.42f - 0.5f * std::cos (kTwoPi * (float) i / (N - 1)) + 0.08f * std::cos (2 * kTwoPi * (float) i / (N - 1));
            h[i] = sinc * win; sum += h[i];
        }
        for (auto& c : h) c /= sum;
    }
    void reset() { std::fill (std::begin (z), std::end (z), 0.0f); w = 0; }
    void push (float x) { z[w] = z[w + N] = x; w = (w + 1) % N; }
    float process (float a, float b)
    {
        push (a); push (b);
        float y = 0; const float* p = z + w;
        for (int i = 0; i < N; ++i) y += h[i] * p[i];
        return y;
    }
};

struct TexSettings { int type; float level, tone, move; bool always; float grMix, grSize, grDens; int grPitch; };

// Procedural ambience layers plus a small granular smear of the synth.
struct Texture
{
    float sr = 44100, gate = 0, ph1 = 0, ph2 = 0, pop = 0, popPan = 0.5f, toGrain = 0;
    float lpL = 0, lpR = 0, lp2L = 0, lp2R = 0, dropPh = 0, dropInc = 0, dropAmp = 0;
    Svf bandL, bandR;
    juce::Random r { 99 };
    std::vector<float> bufL, bufR; int w = 0;
    struct Grain { bool on = false; float pos = 0, rate = 1, ph = 0, inc = 0, pan = 0.5f; };
    std::array<Grain, 32> grains;

    void prepare (double s)
    {
        sr = (float) s; bufL.assign ((size_t) (sr * 2.0f), 0.0f); bufR = bufL; w = 0;
        gate = pop = dropAmp = 0; for (auto& g : grains) g.on = false;
        bandL.reset(); bandR.reset();
    }

    void process (float* L, float* R, int num, const TexSettings& p, bool playing)
    {
        const int n = (int) bufL.size();
        const float target = (p.always || playing) ? 1.0f : 0.0f;
        const float up = 1.0f - std::exp (-1.0f / (0.08f * sr)), down = 1.0f - std::exp (-1.0f / (0.7f * sr));
        const float cut = 500.0f * std::pow (28.0f, p.tone);
        const float a = 1.0f - std::exp (-kTwoPi * juce::jmin (cut, sr * 0.45f) / sr);

        for (int i = 0; i < num; ++i)
        {
            const float dl = L[i], dr = R[i];
            bufL[(size_t) w] = dl; bufR[(size_t) w] = dr;

            if (p.grMix > 0.001f)
            {
                const float len = sr * (0.04f + p.grSize * 0.36f);
                toGrain -= 1.0f;
                if (toGrain <= 0)
                {
                    toGrain = sr / (4.0f + p.grDens * 46.0f) * (0.6f + 0.8f * r.nextFloat());
                    for (auto& g : grains)
                        if (! g.on)
                        {
                            static const float rates[] = { 0.5f, 1.0f, 1.498307f, 2.0f };
                            g.on = true; g.rate = rates[juce::jlimit (0, 3, p.grPitch)];
                            g.pos = (float) w - (len * 2.0f + r.nextFloat() * sr * 0.6f); if (g.pos < 0) g.pos += (float) n;
                            g.ph = 0; g.inc = 1.0f / len; g.pan = 0.15f + 0.7f * r.nextFloat();
                            break;
                        }
                }
                float gl = 0, gr = 0;
                for (auto& g : grains)
                {
                    if (! g.on) continue;
                    const int k = (int) g.pos % n; const float fr = g.pos - std::floor (g.pos);
                    const float win = 0.5f - 0.5f * std::cos (kTwoPi * g.ph);
                    gl += (bufL[(size_t) k] + fr * (bufL[(size_t) ((k + 1) % n)] - bufL[(size_t) k])) * win * (1 - g.pan);
                    gr += (bufR[(size_t) k] + fr * (bufR[(size_t) ((k + 1) % n)] - bufR[(size_t) k])) * win * g.pan;
                    g.pos += g.rate; if (g.pos >= (float) n) g.pos -= (float) n;
                    g.ph += g.inc; if (g.ph >= 1) g.on = false;
                }
                const float comp = 1.6f / std::sqrt (1.0f + (4.0f + p.grDens * 46.0f) * len / sr * 0.35f);
                L[i] += gl * comp * p.grMix; R[i] += gr * comp * p.grMix;
            }
            if (++w >= n) w = 0;

            gate += (target - gate) * (target > gate ? up : down);
            if (p.type == 0 || gate < 0.0001f) continue;

            ph1 += (0.05f + p.move * 0.3f) / sr; if (ph1 >= 1) ph1 -= 1;
            ph2 += (0.13f + p.move * 0.9f) / sr; if (ph2 >= 1) ph2 -= 1;
            const float s1 = std::sin (kTwoPi * ph1), s2 = std::sin (kTwoPi * ph2);
            const float nl = r.nextFloat() * 2 - 1, nr = r.nextFloat() * 2 - 1;
            float l = 0, rr = 0;
            lp2L += 0.02f * (nl - lp2L); lp2R += 0.02f * (nr - lp2R);
            switch (p.type)
            {
                case 1: // vinyl: soft hiss and crackle
                    if (r.nextFloat() < (6.0f + p.move * 30.0f) / sr) { pop = (r.nextFloat() - 0.5f) * 2.4f; popPan = r.nextFloat(); }
                    pop *= 0.985f;
                    l = nl * 0.05f + pop * (1 - popPan) + lp2L * 0.25f; rr = nr * 0.05f + pop * popPan + lp2R * 0.25f; break;
                case 2: // rain
                    if (r.nextFloat() < (25.0f + p.move * 160.0f) / sr) { dropAmp = 0.15f + r.nextFloat() * 0.45f; dropInc = (900.0f + r.nextFloat() * 4200.0f) / sr; popPan = r.nextFloat(); }
                    dropPh += dropInc; if (dropPh >= 1) dropPh -= 1;
                    dropAmp *= 0.992f;
                    { const float d = std::sin (kTwoPi * dropPh) * dropAmp; l = nl * 0.16f + d * (1 - popPan); rr = nr * 0.16f + d * popPan; } break;
                case 3: // tape hiss
                    l = nl * 0.2f * (1 + 0.2f * s2 * p.move); rr = nr * 0.2f * (1 - 0.2f * s2 * p.move); break;
                case 4: // air
                    bandL.set (5200.0f + 2000.0f * s1 * p.move, 0.55f, sr); bandR.set (6100.0f + 2000.0f * s2 * p.move, 0.55f, sr);
                    l = bandL.tick (nl, 1) * 0.6f; rr = bandR.tick (nr, 1) * 0.6f; break;
                case 5: // wind
                    bandL.set (550.0f * std::pow (2.0f, s1 * (0.4f + p.move)), 0.82f, sr); bandR.set (640.0f * std::pow (2.0f, s2 * (0.4f + p.move)), 0.82f, sr);
                    l = bandL.tick (nl, 1) * 0.9f; rr = bandR.tick (nr, 1) * 0.9f; break;
                case 6: // ocean
                {
                    const float swell = std::pow (0.5f + 0.5f * s1, 2.0f);
                    l = lp2L * (0.6f + 4.0f * swell) + nl * 0.12f * swell; rr = lp2R * (0.6f + 4.0f * swell) + nr * 0.12f * swell; break;
                }
                case 7: // radio
                    bandL.set (1500.0f + 900.0f * s2, 0.9f, sr); bandR.set (1500.0f + 900.0f * s2, 0.9f, sr);
                    l = rr = bandL.tick (nl, 1) * 0.5f * (0.5f + 0.5f * std::abs (s1)) + nl * 0.03f; break;
                default: // stardust: sparse high pings
                    if (r.nextFloat() < (3.0f + p.move * 14.0f) / sr) { static const float f[] = { 2093, 2349, 2794, 3136, 3520, 4186 }; dropAmp = 0.35f; dropInc = f[r.nextInt (6)] / sr; popPan = r.nextFloat(); }
                    dropPh += dropInc; if (dropPh >= 1) dropPh -= 1;
                    dropAmp *= std::exp (-9.0f / sr);
                    { const float d = std::sin (kTwoPi * dropPh) * dropAmp; l = d * (1 - popPan) + nl * 0.015f; rr = d * popPan + nr * 0.015f; } break;
            }
            lpL += a * (l - lpL); lpR += a * (rr - lpR);
            const float g = gate * p.level * p.level * 0.5f;
            L[i] += lpL * g; R[i] += lpR * g;
        }
    }
};

} // namespace bw
