#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Trim.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout BlantoProcessor::layout()
{
    APVTS::ParameterLayout l;
    auto num = [&l] (const juce::String& id, const juce::String& name, float lo, float hi, float def, float mid = 0.0f, float step = 0.0f)
    {
        juce::NormalisableRange<float> r (lo, hi, step);
        if (mid != 0.0f) r.setSkewForCentre (mid);
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def,
               juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
               { return std::abs (v) >= 100 ? juce::String (juce::roundToInt (v)) : juce::String (v, 2); })));
    };
    auto pick = [&l] (const juce::String& id, const juce::String& name, const juce::StringArray& c, int def)
    { l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, c, def)); };

    const juce::StringArray tables { "Analog", "PWM", "Bell", "Vocal", "Sync", "Organ", "Glass", "Grit" };
    for (auto o : { "oa", "ob" })
    {
        const juce::String k (o), n = k == "oa" ? "A " : "B ";
        pick (k + "_on", n + "On", { "Off", "On" }, k == "oa" ? 1 : 0);
        pick (k + "_tbl", n + "Wave", tables, 0);
        num (k + "_pos", n + "Position", 0, 1, 0.67f);
        num (k + "_crs", n + "Coarse", -36, 36, 0, 0, 1);
        num (k + "_fine", n + "Fine", -100, 100, 0);
        num (k + "_uni", n + "Voices", 1, 7, 1, 0, 1);
        num (k + "_det", n + "Detune", 0, 1, 0.2f);
        num (k + "_spr", n + "Stereo", 0, 1, 0.5f);
        num (k + "_lvl", n + "Level", 0, 1, 0.8f);
        num (k + "_fold", n + "Fold", 0, 1, 0);
    }
    num ("pm", "FM B>A", 0, 1, 0); num ("sub", "Sub", 0, 1, 0); pick ("sub_oct", "Sub Octave", { "0", "-1", "-2" }, 1); num ("noise", "Noise", 0, 1, 0);

    const juce::StringArray types { "Off", "LP 24", "LP 12", "Band", "High", "Notch", "Comb" };
    for (auto f : { "f1", "f2" })
    {
        const juce::String k (f), n = k == "f1" ? "Filter1 " : "Filter2 ";
        pick (k + "_type", n + "Type", types, 0);
        num (k + "_cut", n + "Cutoff", 20, 20000, 20000, 1000);
        num (k + "_res", n + "Reso", 0, 1, 0.1f);
        num (k + "_env", n + "Env", -1, 1, 0);
        num (k + "_key", n + "Keytrack", 0, 1, 0);
    }
    pick ("f_par", "Filter Routing", { "Serial", "Parallel" }, 0);

    for (auto e : { "a", "e" })
    {
        const juce::String k (e), n = k == "a" ? "Amp " : "Env2 ";
        num (k + "_a", n + "Attack", 0.001f, 8, 0.002f, 0.5f);
        num (k + "_d", n + "Decay", 0.005f, 10, 0.3f, 0.8f);
        num (k + "_s", n + "Sustain", 0, 1, k == "a" ? 1.0f : 0.0f);
        num (k + "_r", n + "Release", 0.005f, 12, 0.15f, 1.0f);
    }
    for (auto lf : { "l1", "l2" })
    {
        const juce::String k (lf), n = k == "l1" ? "LFO1 " : "LFO2 ";
        pick (k + "_shp", n + "Shape", { "Sine", "Triangle", "Saw", "Square", "S&H", "Smooth", "Turing" }, 0);
        pick (k + "_sync", n + "Sync", { "Free", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/8T" }, 0);
        num (k + "_rate", n + "Rate", 0.02f, 30, 2, 2);
    }
    for (int i = 1; i <= 4; ++i)
    {
        const juce::String k = "m" + juce::String (i), n = "Mod" + juce::String (i) + " ";
        pick (k + "_src", n + "Source", { "-", "LFO 1", "LFO 2", "Env 2", "Velocity", "Wheel", "Random" }, 0);
        pick (k + "_dst", n + "Target", { "-", "Pitch", "A Pos", "B Pos", "Cutoff 1", "Cutoff 2", "Amp", "Pan", "Fold", "FM", "B Pitch" }, 0);
        num (k + "_amt", n + "Amount", -1, 1, 0);
    }
    pick ("mode", "Voice Mode", { "Poly", "Mono", "Legato" }, 0);
    num ("glide", "Glide", 0, 1, 0); num ("bend", "Bend Range", 0, 24, 2, 0, 1); num ("vsens", "Velocity", 0, 1, 0.5f);
    num ("drive", "Drive", 0, 1, 0); num ("crush", "Crush", 0, 1, 0); num ("wobble", "Wobble", 0, 1, 0); num ("chorus", "Chorus", 0, 1, 0);
    num ("tone", "Tone", 0, 1, 1); num ("dmix", "Delay Mix", 0, 1, 0); num ("dfb", "Delay Feedback", 0, 0.9f, 0.35f);
    pick ("ddiv", "Delay Time", { "1/16", "1/8", "1/8 dot", "1/4", "1/4 dot" }, 1);
    num ("rmix", "Reverb Mix", 0, 1, 0); num ("rsize", "Reverb Size", 0, 0.98f, 0.7f); num ("width", "Width", 0, 2, 1);
    num ("gain", "Volume", -36, 12, 0);
    pick ("tex_type", "Texture", { "Off", "Vinyl", "Rain", "Tape", "Air", "Wind", "Ocean", "Radio", "Stardust" }, 0);
    num ("tex_lvl", "Texture Level", 0, 1, 0.4f); num ("tex_tone", "Texture Tone", 0, 1, 0.6f); num ("tex_move", "Texture Movement", 0, 1, 0.4f);
    pick ("tex_mode", "Texture Plays", { "With notes", "Always" }, 0);
    num ("gr_mix", "Grain Mix", 0, 1, 0); num ("gr_size", "Grain Size", 0, 1, 0.5f); num ("gr_dens", "Grain Density", 0, 1, 0.5f);
    pick ("gr_pitch", "Grain Pitch", { "-12", "0", "+7", "+12" }, 1);
    num ("mac1", "Macro Timbre", 0, 1, 0); num ("mac2", "Macro Time", 0, 1, 0); num ("mac3", "Macro Texture", 0, 1, 0); num ("mac4", "Macro Space", 0, 1, 0);
    return l;
}

BlantoProcessor::BlantoProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BLANTO", layout())
{
    for (auto* prm : getParameters())
        if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (prm))
            raw[w->paramID.toStdString()] = apvts.getRawParameterValue (w->paramID);
    loadPreset (0);
}

float BlantoProcessor::p (const char* id) const { return raw.find (std::string_view (id))->second->load(); }

bw::Settings BlantoProcessor::settings() const
{
    // parameter pointers are looked up once, so the audio thread never builds strings
    bw::Settings s {};
   #define F(x) p (x)
   #define I(x) juce::roundToInt (p (x))
    const float m1 = F ("mac1"), m2 = F ("mac2"), m3 = F ("mac3");
    s.oa = { I ("oa_on") == 1, I ("oa_tbl"), I ("oa_uni"), juce::jmin (1.0f, F ("oa_pos") + m1 * 0.4f), F ("oa_crs"), F ("oa_fine"), F ("oa_det"), F ("oa_spr"), F ("oa_lvl"), F ("oa_fold") };
    s.ob = { I ("ob_on") == 1, I ("ob_tbl"), I ("ob_uni"), juce::jmin (1.0f, F ("ob_pos") + m1 * 0.4f), F ("ob_crs"), F ("ob_fine"), F ("ob_det"), F ("ob_spr"), F ("ob_lvl"), F ("ob_fold") };
    s.pm = F ("pm"); s.sub = F ("sub"); s.subOct = I ("sub_oct"); s.noise = F ("noise");
    const float open = std::pow (2.0f, m1 * 2.5f);
    s.f1 = { I ("f1_type"), F ("f1_cut") * (I ("f1_type") == 6 ? 1.0f : open), F ("f1_res"), F ("f1_env"), F ("f1_key") };
    s.f2 = { I ("f2_type"), F ("f2_cut") * (I ("f2_type") == 6 ? 1.0f : open), F ("f2_res"), F ("f2_env"), F ("f2_key") };
    s.parallel = I ("f_par") == 1;
    s.amp  = { F ("a_a") + m2 * m2 * 1.5f, F ("a_d") * (1 + m2 * 2), F ("a_s"), F ("a_r") * (1 + m2 * 5) + m2 * 0.5f };
    s.env2 = { F ("e_a"), F ("e_d") * (1 + m2 * 2), F ("e_s"), F ("e_r") };
    s.lfo[0] = { I ("l1_shp"), I ("l1_sync"), F ("l1_rate") };
    s.lfo[1] = { I ("l2_shp"), I ("l2_sync"), F ("l2_rate") };
    s.mod[0] = { I ("m1_src"), I ("m1_dst"), F ("m1_amt") };
    s.mod[1] = { I ("m2_src"), I ("m2_dst"), F ("m2_amt") };
    s.mod[2] = { I ("m3_src"), I ("m3_dst"), F ("m3_amt") };
    s.mod[3] = { I ("m4_src"), I ("m4_dst"), F ("m4_amt") };
    s.voiceMode = I ("mode"); s.glide = F ("glide"); s.bendRange = F ("bend"); s.velSens = F ("vsens");
    return s;
}

bw::FxSettings BlantoProcessor::fx() const
{
    const float m2 = F ("mac2"), m4 = F ("mac4");
    const int cur = current.load();
    const float trim = cur >= 0 ? bw::kPresetTrim[cur] : 0.0f;
    return { F ("drive"), F ("crush"),
             F ("wobble"), F ("chorus"), juce::jmin (1.0f, F ("dmix") + m4 * 0.3f), juce::jmin (0.9f, F ("dfb") + m2 * 0.25f),
             juce::jmin (1.0f, F ("rmix") + m4 * 0.6f), juce::jmin (0.98f, F ("rsize") + m4 * 0.2f), F ("width"), F ("tone"),
             I ("ddiv"), juce::Decibels::decibelsToGain (F ("gain") + trim) };
   #undef F
   #undef I
}

void BlantoProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr * 2.0); // voices run at 2x to keep fold/FM clean
    chain.prepare (sr, block);
    texture.prepare (sr);
    decL.reset(); decR.reset();
    osL.assign (8192, 0.0f); osR.assign (8192, 0.0f);
}

void BlantoProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;
    const int num = buf.getNumSamples();
    keys.processNextMidiBuffer (midi, 0, num, true);
    buf.clear();
    if (buf.getNumChannels() < 2 || num == 0) return;
    if (flush.exchange (false)) engine.panic();

    const auto s = settings();
    auto* L = buf.getWritePointer (0);
    auto* R = buf.getWritePointer (1);
    int pos = 0;
    auto renderTo = [&] (int end)
    {
        while (end > pos)
        {
            const int n = juce::jmin (4096, end - pos);
            std::fill (osL.begin(), osL.begin() + 2 * n, 0.0f);
            std::fill (osR.begin(), osR.begin() + 2 * n, 0.0f);
            engine.render (osL.data(), osR.data(), 2 * n, s, bpm);
            for (int i = 0; i < n; ++i)
            {
                L[pos + i] = decL.process (osL[(size_t) (2 * i)], osL[(size_t) (2 * i + 1)]);
                R[pos + i] = decR.process (osR[(size_t) (2 * i)], osR[(size_t) (2 * i + 1)]);
            }
            pos += n;
        }
    };
    for (const auto meta : midi)
    {
        renderTo (juce::jlimit (0, num, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity(), s);
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber(), s);
        else if (m.isPitchWheel()) engine.bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isController() && m.getControllerNumber() == 1) engine.wheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isSustainPedalOn()) engine.setSustain (true);
        else if (m.isSustainPedalOff()) engine.setSustain (false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.panic();
    }
    renderTo (num);

    bool playing = false;
    for (const auto& v : engine.v) playing = playing || v.active;
    const float m3 = p ("mac3");
    const int type = juce::roundToInt (p ("tex_type"));
    // the Texture macro adds vinyl if the preset has no layer of its own
    const bw::TexSettings tx { type == 0 && m3 > 0.001f ? 1 : type,
                               type == 0 ? m3 * 0.7f : juce::jmin (1.0f, p ("tex_lvl") + m3 * 0.5f),
                               p ("tex_tone"), p ("tex_move"), juce::roundToInt (p ("tex_mode")) == 1,
                               juce::jmin (1.0f, p ("gr_mix") + m3 * 0.5f), p ("gr_size"), p ("gr_dens"), juce::roundToInt (p ("gr_pitch")) };
    texture.process (L, R, num, tx, playing);

    const auto f = fx();
    for (int off = 0; off < num; off += 4096)
        chain.process (L + off, R + off, juce::jmin (4096, num - off), f, bpm);
    meter.store (juce::jmax (meter.load() * 0.85f, buf.getMagnitude (0, num)));
    int w = scopePos.load();
    for (int i = 0; i < num; ++i) { scope[(size_t) w].store (0.5f * (L[i] + R[i]), std::memory_order_relaxed); w = (w + 1) % kScope; }
    scopePos.store (w);
}

void BlantoProcessor::loadPreset (int i)
{
    i = juce::jlimit (0, bw::kNumPresets - 1, i);
    std::map<juce::String, float> vals;
    for (const auto& t : juce::StringArray::fromTokens (bw::kPresets[i].data, ";", ""))
        if (t.contains ("="))
            vals[t.upToFirstOccurrenceOf ("=", false, false)] = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const auto it = vals.find (r->paramID);
            r->setValueNotifyingHost (it != vals.end() ? r->convertTo0to1 (it->second) : r->getDefaultValue());
        }
    apvts.state.setProperty ("trim", 0.0f, nullptr);
    current = i;
    presetName = bw::kPresets[i].name;
    flush = true;
}

juce::File BlantoProcessor::userFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Blanto Wave Presets");
}

bool BlantoProcessor::saveUserPreset (const juce::File& f)
{
    auto state = apvts.copyState();
    state.setProperty ("name", f.getFileNameWithoutExtension(), nullptr);
    state.setProperty ("trim", current.load() >= 0 ? bw::kPresetTrim[current.load()] : (float) apvts.state.getProperty ("trim", 0.0f), nullptr);
    if (auto xml = state.createXml())
        if (xml->writeTo (f)) { presetName = f.getFileNameWithoutExtension(); return true; }
    return false;
}

bool BlantoProcessor::loadUserPreset (const juce::File& f)
{
    if (auto xml = juce::parseXML (f))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            const float trim = tree.getProperty ("trim", 0.0f);
            apvts.replaceState (tree);
            // bake the loudness trim of the source preset into the volume knob
            if (auto* g = apvts.getParameter ("gain"))
                g->setValueNotifyingHost (g->convertTo0to1 (p ("gain") + trim));
            apvts.state.setProperty ("trim", 0.0f, nullptr);
            current = -1;
            presetName = f.getFileNameWithoutExtension();
            flush = true;
            return true;
        }
    return false;
}

void BlantoProcessor::getStateInformation (juce::MemoryBlock& mb)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", current.load(), nullptr);
    state.setProperty ("name", presetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, mb);
}

void BlantoProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            current = juce::jlimit (-1, bw::kNumPresets - 1, (int) tree.getProperty ("preset", -1));
            presetName = tree.getProperty ("name", "Init").toString();
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* BlantoProcessor::createEditor() { return new BlantoEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlantoProcessor(); }
