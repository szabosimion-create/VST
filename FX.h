#pragma once
#include "Synth.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace bw {

struct FxSettings { float drive, crush, wobble, chorus, dlyMix, dlyFb, revMix, revSize, width, tone; int dlyDiv; float gain; };

struct Line
{
    std::vector<float> b; int w = 0;
    void prepare (int n) { b.assign ((size_t) n, 0.0f); w = 0; }
    void push (float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    float read (float d) const
    {
        const int n = (int) b.size();
        float p = (float) w - juce::jlimit (1.0f, (float) n - 2, d); if (p < 0) p += (float) n;
        const int i = (int) p; const float f = p - (float) i;
        return b[(size_t) (i % n)] * (1 - f) + b[(size_t) ((i + 1) % n)] * f;
    }
};

struct FxChain
{
    float sr = 44100, wowPh = 0, flutPh = 0, chPh = 0, holdL = 0, holdR = 0, holdCnt = 0, dlyT = 10000;
    Line wl, wr, cl, cr, dl, dr;
    juce::Reverb rev;
    Svf toneL, toneR;
    float hpXL = 0, hpXR = 0, hpYL = 0, hpYR = 0, lpL = 0, lpR = 0;
    std::vector<float> wetL, wetR;

    void prepare (double s, int block)
    {
        sr = (float) s;
        wl.prepare ((int) (sr * 0.05f)); wr.prepare ((int) (sr * 0.05f));
        cl.prepare ((int) (sr * 0.05f)); cr.prepare ((int) (sr * 0.05f));
        dl.prepare ((int) (sr * 3.0f));  dr.prepare ((int) (sr * 3.0f));
        rev.setSampleRate (s); rev.reset();
        toneL.reset(); toneR.reset();
        wetL.assign ((size_t) juce::jmax (block, 8192), 0); wetR = wetL;
        hpXL = hpXR = hpYL = hpYR = lpL = lpR = 0;
    }

    void process (float* L, float* R, int num, const FxSettings& p, double bpm)
    {
        static const float beats[] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f };
        const float target = juce::jmin (sr * 2.9f, (float) (60.0 / juce::jmax (40.0, bpm)) * beats[juce::jlimit (0, 4, p.dlyDiv)] * sr);
        const float toneHz = 400.0f * std::pow (50.0f, p.tone);
        toneL.set (toneHz, 0.1f, sr); toneR.set (toneHz, 0.1f, sr);
        const float dg = 1.0f + p.drive * 14.0f, dn = 1.0f / std::tanh (dg * 0.6f);

        for (int i = 0; i < num; ++i)
        {
            float l = L[i], r = R[i];
            if (p.drive > 0.001f)
            {
                const float m = juce::jmin (1.0f, p.drive * 4.0f);
                l += m * (std::tanh (l * dg) * dn * 0.6f - l);
                r += m * (std::tanh (r * dg) * dn * 0.6f - r);
            }
            if (p.crush > 0.001f)
            {
                holdCnt += 1.0f;
                if (holdCnt >= 1.0f + p.crush * 14.0f)
                {
                    holdCnt -= 1.0f + p.crush * 14.0f;
                    const float q = std::pow (2.0f, 14.0f - p.crush * 9.0f);
                    holdL = std::round (l * q) / q; holdR = std::round (r * q) / q;
                }
                l = holdL; r = holdR;
            }
            if (p.tone < 0.995f) { l = toneL.tick (l, 0); r = toneR.tick (r, 0); }

            wl.push (l); wr.push (r);
            if (p.wobble > 0.001f)
            {
                wowPh += 0.55f / sr; if (wowPh >= 1) wowPh -= 1;
                flutPh += 6.3f / sr; if (flutPh >= 1) flutPh -= 1;
                const float d = sr * (0.008f + p.wobble * (0.0045f * std::sin (kTwoPi * wowPh) + 0.00022f * std::sin (kTwoPi * flutPh)));
                l = wl.read (d); r = wr.read (d);
            }

            cl.push (l); cr.push (r);
            if (p.chorus > 0.001f)
            {
                chPh += 0.8f / sr; if (chPh >= 1) chPh -= 1;
                const float a = std::sin (kTwoPi * chPh), b = std::cos (kTwoPi * chPh);
                const float m = p.chorus * 0.7f;
                const float ol = l, orr = r;
                l = ol * (1 - m * 0.4f) + cl.read (sr * (0.012f + 0.004f * a)) * m;
                r = orr * (1 - m * 0.4f) + cr.read (sr * (0.017f + 0.004f * b)) * m;
            }

            dlyT += (target - dlyT) * 0.0004f;
            const float el = dl.read (dlyT), er = dr.read (dlyT);
            lpL += 0.45f * (el - lpL); lpR += 0.45f * (er - lpR);
            const float send = p.dlyMix > 0.001f ? 1.0f : 0.0f;
            dl.push ((l + r) * 0.5f * send + lpR * p.dlyFb);
            dr.push (lpL * p.dlyFb);
            l += el * p.dlyMix; r += er * p.dlyMix;

            L[i] = l; R[i] = r;
            wetL[(size_t) i] = l; wetR[(size_t) i] = r;
        }

        juce::Reverb::Parameters rp;
        rp.roomSize = p.revSize; rp.damping = 0.35f; rp.wetLevel = 0.33f; rp.dryLevel = 0.0f; rp.width = 1.0f;
        rev.setParameters (rp);
        rev.processStereo (wetL.data(), wetR.data(), num);

        for (int i = 0; i < num; ++i)
        {
            float l = L[i] + wetL[(size_t) i] * p.revMix, r = R[i] + wetR[(size_t) i] * p.revMix;
            const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * p.width;
            l = mid + side; r = mid - side;
            // DC blocker
            const float yl = l - hpXL + 0.9995f * hpYL, yr = r - hpXR + 0.9995f * hpYR;
            hpXL = l; hpXR = r; hpYL = yl; hpYR = yr;
            // soft clip ceiling
            auto clip = [] (float x) { const float a = std::abs (x); return a < 0.7f ? x : std::copysign (0.7f + 0.28f * std::tanh ((a - 0.7f) / 0.28f), x); };
            L[i] = clip (yl * p.gain); R[i] = clip (yr * p.gain);
        }
    }
};

} // namespace bw
