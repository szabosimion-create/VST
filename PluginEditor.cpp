#include "PluginEditor.h"
#include <BinaryData.h>

static const Theme kThemes[] = {
    { "Paper",    0xffefebe2, 0xff1c1a17, 0xff7d776c, 0xffcfc9bc },
    { "Chalk",    0xfff7f7f5, 0xff111111, 0xff77777a, 0xffdadad6 },
    { "Graphite", 0xff1b1b1d, 0xffece9e2, 0xff8e8b85, 0xff37373a },
    { "Sage",     0xffd9ded3, 0xff1f2a22, 0xff66725f, 0xffbcc4b4 },
    { "Cobalt",   0xff1a2a9c, 0xfff3f1ea, 0xffaab2e6, 0xff3c4cbb } };
static const juce::uint32 kAccents[] = { 0xffe2502a, 0xff2f56d9, 0xff1f8a5b, 0xffc9a227, 0xffb04a8f };
static const char* const kSurfaces[] = { "Smooth", "Grain", "Fibre", "Linen", "Brushed" };
static const int kSizes[] = { 0, 60, 70, 80, 90, 100, 115, 130, 150 };
static const char* const kCats[] = { "Lead", "Pluck", "Bell", "Keys", "Pad", "Ambient", "Texture", "Experimental", "Init" };
static const char* const kTex[] = { "Off", "Vinyl", "Rain", "Tape", "Air", "Wind", "Ocean", "Radio", "Stardust" };

static juce::PropertiesFile::Options propOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "BlantoWave"; o.filenameSuffix = ".settings"; o.folderName = "Blanto"; o.osxLibrarySubFolder = "Application Support";
    return o;
}
void UiSettings::load()
{
    juce::PropertiesFile f (propOptions());
    theme = juce::jlimit (0, 4, f.getIntValue ("theme", 0)); surface = juce::jlimit (0, 4, f.getIntValue ("surface", 1));
    accent = juce::jlimit (0, 4, f.getIntValue ("accent", 0)); size = f.getIntValue ("size", 0);
}
void UiSettings::save() const
{
    juce::PropertiesFile f (propOptions());
    f.setValue ("theme", theme); f.setValue ("surface", surface); f.setValue ("accent", accent); f.setValue ("size", size);
    f.saveIfNeeded();
}

FlatLook::FlatLook()
{
    serif   = juce::Typeface::createSystemTypefaceFor (BinaryData::Serif_ttf, BinaryData::Serif_ttfSize);
    italic  = juce::Typeface::createSystemTypefaceFor (BinaryData::SerifItalic_ttf, BinaryData::SerifItalic_ttfSize);
    mono    = juce::Typeface::createSystemTypefaceFor (BinaryData::Mono_ttf, BinaryData::Mono_ttfSize);
    monoMed = juce::Typeface::createSystemTypefaceFor (BinaryData::MonoMedium_ttf, BinaryData::MonoMedium_ttfSize);
}
void FlatLook::apply (const UiSettings& s)
{
    const auto& t = kThemes[s.theme];
    paper = juce::Colour (t.paper); ink = juce::Colour (t.ink); soft = juce::Colour (t.soft); line = juce::Colour (t.line);
    accent = juce::Colour (kAccents[s.accent]);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::Label::textColourId, ink);
    setColour (juce::PopupMenu::backgroundColourId, paper);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ink);
    setColour (juce::PopupMenu::highlightedTextColourId, paper);
}

void FlatLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto b = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 1.0f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0), mid = s.getMinimum() < 0 ? 0.5f : 0.0f;
    const int ticks = R > 34 ? 41 : 23;
    for (int i = 0; i < ticks; ++i)
    {
        const float t = (float) i / (float) (ticks - 1), a = a0 + t * (a1 - a0);
        const bool lit = t >= juce::jmin (mid, pos) - 0.001f && t <= juce::jmax (mid, pos) + 0.001f;
        g.setColour (lit ? accent : line);
        g.drawLine ({ c.getPointOnCircumference (R - 4.0f, a), c.getPointOnCircumference (R, a) }, lit ? 1.6f : 1.0f);
    }
    const float r = R - 7.5f;
    g.setColour (ink); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (paper); g.drawLine ({ c.getPointOnCircumference (r * 0.35f, ang), c.getPointOnCircumference (r - 2.0f, ang) }, 1.8f);
}

void FlatLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cy = (float) y + (float) h * 0.5f, mid = (float) x + (float) w * 0.5f;
    g.setColour (line); g.fillRect ((float) x, cy, (float) w, 1.0f); g.fillRect (mid, cy - 4, 1.0f, 9.0f);
    g.setColour (accent); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (mid, pos), cy - 1, juce::jmax (mid, pos), cy + 1.5f));
    g.setColour (ink); g.fillRect (pos - 2.0f, cy - 7.0f, 4.0f, 15.0f);
}

void FlatLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    g.setColour (line); g.fillRect (0, h - 1, w, 1);
    juce::Path p; const float cx = (float) w - 6, cy = (float) h * 0.5f;
    p.addTriangle (cx - 3.5f, cy - 2, cx + 3.5f, cy - 2, cx, cy + 2.5f);
    g.setColour (ink); g.fillPath (p);
}

void FlatLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    const auto name = b.getButtonText();
    const bool on = b.getToggleState();
    g.setColour (on || over ? ink : soft); g.setFont (M (12.5f, on));
    g.drawText (name, b.getLocalBounds(), juce::Justification::centred);
    if (on) { g.setColour (accent); g.fillRect (6, b.getHeight() - 2, b.getWidth() - 12, 2); }
}

Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& t, FlatLook& l) : look (l), title (t)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    if (auto* p = s.getParameter (id)) slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    slider.onValueChange = slider.onDragStart = slider.onDragEnd = [this] { repaint(); };
}
void Knob::resized() { slider.setBounds (0, 0, getWidth(), getHeight() - 18); }
void Knob::paint (juce::Graphics& g)
{
    const bool drag = slider.isMouseButtonDown();
    g.setColour (drag ? look.ink : look.soft); g.setFont (look.M (11.0f, drag));
    g.drawText (drag ? slider.getTextFromValue (slider.getValue()) : title, 0, getHeight() - 16, getWidth(), 14, juce::Justification::centred);
}

// ------------------------------------------------------------------ main view
static constexpr int kTop = 84, kTabs = 124, kPageY = 236, kFoot = 578;
static const int kColX[] = { 28, 300, 572, 832 };

Content::Content (BlantoProcessor& p, FlatLook& l, UiSettings& u) : proc (p), look (l), ui (u)
{
    setSize (W, H);
    auto top = [this] (const juce::String& t, int x, int w, std::function<void()> f) { button (t, { x, 30, w, 26 }, f); };
    top (juce::String::charToString (0x2190), 270, 34, [this] { step (-1); });
    top (juce::String::charToString (0x2192), 710, 34, [this] { step (1); });
    top ("Library", 762, 76, [this] { setPage (page == Library ? Sound : Library); });
    top ("Save", 844, 54, [this]
    {
        BlantoProcessor::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Preset mentese", BlantoProcessor::userFolder().getChildFile ("Sajat.blanto"), "*.blanto");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) proc.saveUserPreset (fc.getResult().withFileExtension ("blanto")); });
    });
    top ("Load", 902, 54, [this]
    {
        BlantoProcessor::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Preset betoltese", BlantoProcessor::userFolder(), "*.blanto");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) proc.loadUserPreset (fc.getResult()); });
    });
    top ("Settings", 974, 98, [this] { setPage (page == Settings ? Sound : Settings); });

    const char* tabs[] = { "Sound", "Movement", "Texture", "Effects" };
    for (int i = 0; i < 4; ++i)
        button (tabs[i], { 28 + i * 112, kTop + 8, 100, 28 }, [this, i] { setPage ((Page) i); });

    // SOUND
    for (int e = 0; e < 2; ++e)
    {
        const juce::String k = e == 0 ? "oa" : "ob";
        const int x = kColX[e];
        combo (Sound, k + "_on", x + 160, kPageY + 2, 70);
        combo (Sound, k + "_tbl", x, kPageY + 36, 230);
        const char* ids[2][9] = { { "oa_pos", "oa_crs", "oa_fine", "oa_uni", "oa_det", "oa_spr", "oa_lvl", "oa_fold", "pm" },
                                  { "ob_pos", "ob_crs", "ob_fine", "ob_uni", "ob_det", "ob_spr", "ob_lvl", "ob_fold", nullptr } };
        const char* names[] = { "position", "coarse", "fine", "unison", "detune", "stereo", "level", "fold", "fm" };
        for (int i = 0; i < 9; ++i)
            if (ids[e][i] != nullptr) knob (Sound, ids[e][i], names[i], x + (i % 3) * 80, kPageY + 68 + (i / 3) * 90);
    }
    for (int i = 0; i < 2; ++i)
    {
        const int x = kColX[2], y = kPageY + 36 + i * 128;
        const bool a = i == 0;
        combo (Sound, a ? "f1_type" : "f2_type", x, y, 232);
        knob (Sound, a ? "f1_cut" : "f2_cut", "cutoff", x, y + 30, 60, 76); knob (Sound, a ? "f1_res" : "f2_res", "reso", x + 58, y + 30, 60, 76);
        knob (Sound, a ? "f1_env" : "f2_env", "env", x + 116, y + 30, 60, 76); knob (Sound, a ? "f1_key" : "f2_key", "key", x + 174, y + 30, 60, 76);
    }
    combo (Sound, "f_par", kColX[2], kPageY + 298, 232);
    {
        const int x = kColX[3];
        const char* ids[2][4] = { { "a_a", "a_d", "a_s", "a_r" }, { "e_a", "e_d", "e_s", "e_r" } };
        const char* names[] = { "atk", "dec", "sus", "rel" };
        for (int i = 0; i < 2; ++i)
            for (int k = 0; k < 4; ++k) knob (Sound, ids[i][k], names[k], x + k * 60, kPageY + 112 + i * 150, 60, 76);
    }

    // MOVEMENT
    for (int i = 0; i < 2; ++i)
    {
        const int x = kColX[i];
        const juce::String k = i == 0 ? "l1" : "l2";
        combo (Movement, k + "_shp", x, kPageY + 156, 110); combo (Movement, k + "_sync", x + 124, kPageY + 156, 110);
        knob (Movement, i == 0 ? "l1_rate" : "l2_rate", "rate", x + 72, kPageY + 200, 90, 104);
    }
    for (int i = 0; i < 4; ++i)
    {
        const juce::String k = "m" + juce::String (i + 1);
        const int x = kColX[2], y = kPageY + 38 + i * 78;
        combo (Movement, k + "_src", x, y, 108); combo (Movement, k + "_dst", x + 124, y, 108);
        auto* s = amounts.add (new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox));
        s->setBounds (x, y + 30, 232, 24);
        addChildComponent (s); paged.push_back ({ s, Movement });
        sAtt.add (new juce::AudioProcessorValueTreeState::SliderAttachment (proc.apvts, k + "_amt", *s));
        s->setDoubleClickReturnValue (true, 0.0);
    }
    {
        const int x = kColX[3];
        combo (Movement, "mode", x, kPageY + 36, 236);
        knob (Movement, "glide", "glide", x, kPageY + 74); knob (Movement, "bend", "bend", x + 80, kPageY + 74); knob (Movement, "vsens", "velocity", x + 160, kPageY + 74);
        knob (Movement, "sub", "sub", x, kPageY + 180); knob (Movement, "noise", "noise", x + 80, kPageY + 180);
        combo (Movement, "sub_oct", x + 170, kPageY + 204, 62);
    }

    // TEXTURE (layer list is painted, see paintPage)
    knob (TexturePage, "tex_lvl", "level", 300, kPageY + 76, 100, 116);
    knob (TexturePage, "tex_tone", "tone", 410, kPageY + 76, 100, 116);
    knob (TexturePage, "tex_move", "movement", 520, kPageY + 76, 100, 116);
    combo (TexturePage, "tex_mode", 320, kPageY + 240, 280);
    knob (TexturePage, "gr_mix", "amount", 700, kPageY + 76, 100, 116);
    knob (TexturePage, "gr_size", "size", 810, kPageY + 76, 100, 116);
    knob (TexturePage, "gr_dens", "density", 920, kPageY + 76, 100, 116);
    combo (TexturePage, "gr_pitch", 720, kPageY + 240, 280);

    // EFFECTS
    {
        const char* ids[] = { "drive", "crush", "wobble", "chorus", "tone", "width" };
        for (int i = 0; i < 6; ++i) knob (Effects, ids[i], ids[i], 28 + (i % 3) * 120, kPageY + 50 + (i / 3) * 130, 100, 112);
        knob (Effects, "dmix", "mix", 440, kPageY + 50, 100, 112); knob (Effects, "dfb", "feedback", 550, kPageY + 50, 100, 112);
        combo (Effects, "ddiv", 460, kPageY + 205, 170);
        knob (Effects, "rmix", "mix", 760, kPageY + 50, 100, 112); knob (Effects, "rsize", "size", 870, kPageY + 50, 100, 112);
    }

    // macros, always visible on the four sound pages
    const char* mIds[] = { "mac1", "mac2", "mac3", "mac4", "gain" };
    const char* mNames[] = { "timbre", "time", "texture", "space", "volume" };
    for (int i = 0; i < 5; ++i)
    {
        auto* k = knob (Sound, mIds[i], mNames[i], i < 4 ? 190 + i * 130 : 960, kFoot + 8, 100, 86);
        paged.pop_back(); k->setVisible (true);
    }
    refreshTheme();
    setPage (Sound);
    startTimerHz (30);
}

Knob* Content::knob (Page pg, const char* id, const char* title, int x, int y, int w, int h)
{
    auto* k = knobs.add (new Knob (proc.apvts, id, title, look));
    k->setBounds (x, y, w, h);
    addChildComponent (k); paged.push_back ({ k, pg });
    return k;
}

void Content::combo (Page pg, const juce::String& id, int x, int y, int w)
{
    auto* c = combos.add (new juce::ComboBox());
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id))) c->addItemList (p->choices, 1);
    c->setBounds (x, y, w, 24);
    addChildComponent (c); paged.push_back ({ c, pg });
    cAtt.add (new juce::AudioProcessorValueTreeState::ComboBoxAttachment (proc.apvts, id, *c));
}

juce::TextButton* Content::button (const juce::String& t, juce::Rectangle<int> r, std::function<void()> f)
{
    auto* b = buttons.add (new juce::TextButton (t));
    b->setBounds (r); b->onClick = std::move (f);
    addAndMakeVisible (b);
    return b;
}

void Content::setPage (Page p)
{
    page = p;
    for (auto& [c, pg] : paged) c->setVisible (pg == p);
    for (auto* k : knobs)
        if (k->getY() >= kFoot) k->setVisible (p <= Effects);
    for (auto* b : buttons)
    {
        const auto t = b->getButtonText();
        b->setToggleState ((t == "Sound" && p == Sound) || (t == "Movement" && p == Movement) || (t == "Texture" && p == TexturePage)
                           || (t == "Effects" && p == Effects) || (t == "Library" && p == Library) || (t == "Settings" && p == Settings), juce::dontSendNotification);
    }
    if (p == Library && proc.current.load() > 0) libCat = bw::kPresets[proc.current.load()].cat;
    repaint();
}

void Content::refreshTheme()
{
    look.apply (ui);
    makeSurface();
    sendLookAndFeelChange();
    repaint();
}

// procedural surface texture, drawn once per theme change
void Content::makeSurface()
{
    surface = juce::Image (juce::Image::ARGB, W, H, true);
    if (ui.surface == 0) return;
    juce::Graphics g (surface);
    juce::Random r (7);
    const auto ink = look.ink;
    auto speck = [&] (int n, float alpha)
    {
        juce::Image::BitmapData d (surface, juce::Image::BitmapData::readWrite);
        for (int i = 0; i < n; ++i) d.setPixelColour (r.nextInt (W), r.nextInt (H), (r.nextBool() ? ink : juce::Colours::white).withAlpha (r.nextFloat() * alpha));
    };
    if (ui.surface == 1) speck (W * H / 2, 0.11f);
    if (ui.surface == 2)
    {
        speck (W * H / 6, 0.09f);
        for (int i = 0; i < 2600; ++i)
        {
            const float x = r.nextFloat() * W, y = r.nextFloat() * H, a = r.nextFloat() * bw::kTwoPi, len = 4 + r.nextFloat() * 14;
            g.setColour (ink.withAlpha (0.03f + r.nextFloat() * 0.06f));
            g.drawLine (x, y, x + std::cos (a) * len, y + std::sin (a) * len, 0.6f);
        }
    }
    if (ui.surface == 3)
    {
        for (int y = 0; y < H; y += 2) { g.setColour (ink.withAlpha (0.015f + r.nextFloat() * 0.045f)); g.fillRect (0, y, W, 1); }
        for (int x = 0; x < W; x += 2) { g.setColour (ink.withAlpha (0.01f + r.nextFloat() * 0.04f)); g.fillRect (x, 0, 1, H); }
    }
    if (ui.surface == 4)
        for (int i = 0; i < 5200; ++i)
        {
            g.setColour ((r.nextBool() ? ink : juce::Colours::white).withAlpha (r.nextFloat() * 0.07f));
            g.fillRect (r.nextFloat() * W - 100, (float) r.nextInt (H), 40 + r.nextFloat() * 220, 1.0f);
        }
}

void Content::setParam (const juce::String& id, float v)
{
    if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
}

void Content::step (int d)
{
    const int c = proc.current.load();
    proc.loadPreset (((c < 0 ? 0 : c) + d + bw::kNumPresets) % bw::kNumPresets);
    repaint();
}

// hit areas of painted controls
static juce::Rectangle<int> catRect (int i)     { return { 28, 130 + i * 42, 190, 36 }; }
static juce::Rectangle<int> itemRect (int i)    { return { 250 + (i / 16) * 205, 130 + (i % 16) * 32, 195, 28 }; }
static juce::Rectangle<int> texRect (int i)     { return { 28, kPageY + 36 + i * 31, 200, 30 }; }
static juce::Rectangle<int> sizeRect (int i)    { return { 250 + i * 88, 156, 80, 34 }; }
static juce::Rectangle<int> themeRect (int i)   { return { 250 + i * 160, 250, 144, 86 }; }
static juce::Rectangle<int> surfRect (int i)    { return { 250 + i * 160, 396, 144, 34 }; }
static juce::Rectangle<int> accentRect (int i)  { return { 250 + i * 56, 490, 40, 40 }; }
static const juce::Rectangle<int> nameRect { 312, 14, 390, 58 };

void Content::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (nameRect.contains (p)) { setPage (page == Library ? Sound : Library); return; }
    if (page == TexturePage)
        for (int i = 0; i < 9; ++i) if (texRect (i).contains (p)) setParam ("tex_type", (float) i);
    if (page == Library)
    {
        for (int i = 0; i < 9; ++i) if (catRect (i).contains (p)) libCat = kCats[i];
        for (int i = 0, n = 0; i < bw::kNumPresets; ++i)
            if (libCat == bw::kPresets[i].cat && itemRect (n++).contains (p)) proc.loadPreset (i);
    }
    if (page == Settings)
    {
        bool changed = false;
        for (int i = 0; i < 9; ++i) if (sizeRect (i).contains (p))   { ui.size = kSizes[i]; changed = true; }
        for (int i = 0; i < 5; ++i) if (themeRect (i).contains (p))  { ui.theme = i; changed = true; }
        for (int i = 0; i < 5; ++i) if (surfRect (i).contains (p))   { ui.surface = i; changed = true; }
        for (int i = 0; i < 5; ++i) if (accentRect (i).contains (p)) { ui.accent = i; changed = true; }
        if (changed) { ui.save(); refreshTheme(); if (onSettingsChanged) onSettingsChanged(); }
    }
    repaint();
}

void Content::section (juce::Graphics& g, const juce::String& num, const juce::String& title, int x, int y, int w) const
{
    g.setColour (look.accent); g.setFont (look.M (11.0f, true)); g.drawText (num, x, y + 4, 24, 16, juce::Justification::centredLeft);
    g.setColour (look.ink); g.setFont (look.S (24.0f, true)); g.drawText (title, x + 26, y - 4, w - 26, 30, juce::Justification::centredLeft);
}

void Content::paintHero (juce::Graphics& g)
{
    const juce::Rectangle<float> r (28, (float) kTabs + 8, W - 56, 90);
    g.setColour (look.line);
    for (int i = 0; i <= 80; ++i) g.fillRect (r.getX() + r.getWidth() * (float) i / 80.0f, r.getBottom() - (i % 10 == 0 ? 8.0f : 4.0f), 1.0f, i % 10 == 0 ? 8.0f : 4.0f);

    std::array<float, BlantoProcessor::kScope> s {};
    const int w = proc.scopePos.load();
    float peak = 0;
    for (int i = 0; i < BlantoProcessor::kScope; ++i) { s[(size_t) i] = proc.scope[(size_t) ((w + i) % BlantoProcessor::kScope)].load(); peak = juce::jmax (peak, std::abs (s[(size_t) i])); }
    juce::Path path;
    if (peak > 0.002f)
    {
        int start = 0;
        for (int i = 1; i < 800; ++i) if (s[(size_t) i - 1] < 0 && s[(size_t) i] >= 0) { start = i; break; }
        const float scale = 36.0f / juce::jmax (0.12f, peak);
        for (int i = 0; i < 1200; ++i)
        {
            const float x = r.getX() + r.getWidth() * (float) i / 1199.0f, y = r.getCentreY() - 3 - s[(size_t) (start + i)] * scale;
            if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
        }
        g.setColour (look.ink); g.strokePath (path, juce::PathStrokeType (1.2f));
    }
    else // idle: the oscillator A shape, repeated
    {
        const auto& wt = bw::Wavetables::get();
        const int t = juce::roundToInt (val ("oa_tbl"));
        const float pos = val ("oa_pos") * (bw::kFrames - 1);
        const int f = juce::jmin (bw::kFrames - 2, (int) pos);
        for (int i = 0; i <= 1040; ++i)
        {
            const float v = bw::Voice::readWave (wt.read (t, f, 3), wt.read (t, f + 1, 3), pos - (float) f, std::fmod ((float) i / 260.0f, 0.9999f));
            const float x = r.getX() + r.getWidth() * (float) i / 1040.0f, y = r.getCentreY() - 3 - v * 32.0f;
            if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
        }
        g.setColour (look.soft); g.strokePath (path, juce::PathStrokeType (1.0f));
    }
}

void Content::paintPage (juce::Graphics& g)
{
    auto divider = [&] (int x) { g.setColour (look.line); g.fillRect (x, kPageY + 4, 1, kFoot - kPageY - 20); };
    auto note = [&] (const juce::String& t, int x, int y, int w) { g.setColour (look.soft); g.setFont (look.M (11.0f)); g.drawText (t, x, y, w, 14, juce::Justification::centredLeft); };

    if (page == Sound)
    {
        section (g, "A", "oscillator", kColX[0], kPageY, 160);
        section (g, "B", "oscillator", kColX[1], kPageY, 160);
        section (g, "C", "filters", kColX[2], kPageY, 232);
        section (g, "D", "envelopes", kColX[3], kPageY, 232);
        for (int i = 1; i < 4; ++i) divider (kColX[i] - 20);
        for (int i = 0; i < 2; ++i)
        {
            const float x0 = (float) kColX[3], y0 = (float) kPageY + 40 + (float) i * 150;
            const float a = std::sqrt (val (i == 0 ? "a_a" : "e_a")), d = std::sqrt (val (i == 0 ? "a_d" : "e_d")),
                        s = val (i == 0 ? "a_s" : "e_s"), rl = std::sqrt (val (i == 0 ? "a_r" : "e_r"));
            const float sx = 236.0f / (a + d + rl + 1.0f), h = 54.0f, base = y0 + h + 6;
            float x = x0;
            juce::Path p; p.startNewSubPath (x, base); x += a * sx; p.lineTo (x, base - h);
            p.quadraticTo (x + d * sx * 0.25f, base - h * s, x + d * sx, base - h * s); x += d * sx;
            x += sx; p.lineTo (x, base - h * s); p.quadraticTo (x + rl * sx * 0.25f, base, x + rl * sx, base);
            g.setColour (look.ink); g.strokePath (p, juce::PathStrokeType (1.3f));
            note (i == 0 ? "amplitude" : "modulation", (int) x0 + 150, (int) y0, 90);
        }
    }
    else if (page == Movement)
    {
        section (g, "A", "lfo one", kColX[0], kPageY, 230);
        section (g, "B", "lfo two", kColX[1], kPageY, 230);
        section (g, "C", "routing", kColX[2], kPageY, 232);
        section (g, "D", "voice", kColX[3], kPageY, 232);
        for (int i = 1; i < 4; ++i) divider (kColX[i] - 20);
        for (int i = 0; i < 2; ++i)
        {
            const int shape = juce::roundToInt (val (i == 0 ? "l1_shp" : "l2_shp"));
            bw::LfoState l; juce::Random rnd (5 + i); l.reset (rnd);
            juce::Path p;
            for (int x = 0; x <= 230; ++x)
            {
                const float v = l.tick (shape, (shape >= 4 ? 8.0f : 2.0f) / 230.0f, rnd);
                const float px = (float) (kColX[i] + x), py = (float) kPageY + 90 - v * 36.0f;
                if (x == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
            }
            g.setColour (look.ink); g.strokePath (p, juce::PathStrokeType (1.3f));
        }
    }
    else if (page == TexturePage)
    {
        section (g, "A", "layer", 28, kPageY, 250);
        section (g, "B", "grain", 700, kPageY, 250);
        divider (660);
        const int type = juce::roundToInt (val ("tex_type"));
        for (int i = 0; i < 9; ++i)
        {
            const auto rc = texRect (i);
            const bool on = i == type;
            if (on) { g.setColour (look.accent); g.fillEllipse ((float) rc.getX(), (float) rc.getCentreY() - 4, 8, 8); }
            g.setColour (on ? look.ink : look.soft); g.setFont (look.S (23.0f, on));
            g.drawText (kTex[i], rc.withTrimmedLeft (20), juce::Justification::centredLeft);
        }
        note ("plays", 320, kPageY + 222, 100);
        note ("grain pitch (semitones)", 720, kPageY + 222, 220);
        note ("Slices the synth into small grains and scatters them.", 700, kPageY + 290, 380);
    }
    else if (page == Effects)
    {
        section (g, "A", "colour", 28, kPageY, 250);
        section (g, "B", "delay", 440, kPageY, 250);
        section (g, "C", "reverb", 760, kPageY, 250);
        divider (410); divider (720);
        note ("time", 460, kPageY + 188, 80);
    }
}

void Content::paint (juce::Graphics& g)
{
    g.fillAll (look.paper);
    g.drawImageAt (surface, 0, 0);

    g.setColour (look.ink); g.setFont (look.S (40.0f, true)); g.drawText ("Blanto", 28, 14, 110, 54, juce::Justification::centredLeft);
    g.setFont (look.M (11.0f, true)); g.drawText ("W A V E", 134, 36, 90, 16, juce::Justification::centredLeft);
    g.setColour (look.accent); g.fillEllipse (200, 40, 7, 7);

    const int cur = proc.current.load();
    g.setColour (look.ink); g.setFont (look.S (32.0f)); g.drawText (proc.presetName, nameRect.withTrimmedBottom (18), juce::Justification::centred);
    g.setColour (look.soft); g.setFont (look.M (10.5f));
    g.drawText (cur >= 0 ? juce::String (bw::kPresets[cur].cat).toLowerCase() + "  /  " + juce::String (cur + 1) + " of " + juce::String (bw::kNumPresets) : "your preset",
                nameRect.withTrimmedTop (42), juce::Justification::centred);
    g.setColour (look.ink); g.fillRect (28, kTop, W - 56, 1);

    if (page <= Effects)
    {
        paintHero (g);
        g.setColour (look.ink); g.fillRect (28, kPageY - 8, W - 56, 1);
        paintPage (g);
        g.setColour (look.ink); g.fillRect (28, kFoot, W - 56, 1);
        g.setFont (look.S (26.0f, true)); g.drawText ("macros", 28, kFoot + 22, 140, 36, juce::Justification::centredLeft);
        g.setColour (look.line); g.fillRect (920, kFoot + 14, 1, 72);
    }
    else if (page == Library)
    {
        for (int i = 0; i < 9; ++i)
        {
            const bool on = libCat == kCats[i];
            const auto rc = catRect (i);
            if (on) { g.setColour (look.accent); g.fillRect (rc.getX(), rc.getBottom() - 2, 150, 2); }
            g.setColour (on ? look.ink : look.soft); g.setFont (look.S (28.0f, on));
            g.drawText (juce::String (kCats[i]).toLowerCase(), rc, juce::Justification::centredLeft);
        }
        g.setColour (look.line); g.fillRect (228, 132, 1, 500);
        for (int i = 0, n = 0; i < bw::kNumPresets; ++i)
            if (libCat == bw::kPresets[i].cat)
            {
                const auto rc = itemRect (n++);
                const bool on = i == cur;
                if (on) { g.setColour (look.ink); g.fillRect (rc); }
                g.setColour (on ? look.paper : look.ink); g.setFont (look.M (13.0f, on));
                g.drawText (bw::kPresets[i].name, rc.reduced (8, 0), juce::Justification::centredLeft);
            }
    }
    else
    {
        auto head = [&] (const juce::String& t, int y) { g.setColour (look.ink); g.setFont (look.S (28.0f, true)); g.drawText (t, 28, y, 200, 34, juce::Justification::centredLeft); };
        auto chip = [&] (juce::Rectangle<int> rc, const juce::String& t, bool on)
        {
            g.setColour (on ? look.ink : look.line); if (on) g.fillRect (rc); else g.drawRect (rc);
            g.setColour (on ? look.paper : look.ink); g.setFont (look.M (12.5f, on)); g.drawText (t, rc, juce::Justification::centred);
        };
        head ("size", 156); head ("colour", 270); head ("surface", 396); head ("accent", 492);
        for (int i = 0; i < 9; ++i) chip (sizeRect (i), kSizes[i] == 0 ? "fit" : juce::String (kSizes[i]) + "%", ui.size == kSizes[i]);
        for (int i = 0; i < 5; ++i)
        {
            const auto rc = themeRect (i);
            g.setColour (juce::Colour (kThemes[i].paper)); g.fillRect (rc);
            g.setColour (juce::Colour (kThemes[i].ink)); g.setFont (look.S (24.0f)); g.drawText (kThemes[i].name, rc.reduced (12), juce::Justification::topLeft);
            g.fillEllipse ((float) rc.getX() + 12, (float) rc.getBottom() - 26, 14, 14);
            g.setColour (ui.theme == i ? look.accent : look.line); g.drawRect (rc, ui.theme == i ? 3 : 1);
        }
        for (int i = 0; i < 5; ++i) chip (surfRect (i), kSurfaces[i], ui.surface == i);
        for (int i = 0; i < 5; ++i)
        {
            const auto rc = accentRect (i).toFloat();
            g.setColour (juce::Colour (kAccents[i])); g.fillEllipse (rc.reduced (6));
            if (ui.accent == i) { g.setColour (look.ink); g.drawEllipse (rc.reduced (1), 1.5f); }
        }
    }
}

// ------------------------------------------------------------------ editor
BlantoEditor::BlantoEditor (BlantoProcessor& p) : AudioProcessorEditor (p)
{
    ui.load();
    look.apply (ui);
    setLookAndFeel (&look);
    content = std::make_unique<Content> (p, look, ui);
    addAndMakeVisible (*content);
    content->onSettingsChanged = [this] { applySize(); };
    applySize();
}
BlantoEditor::~BlantoEditor() { content.reset(); setLookAndFeel (nullptr); }

void BlantoEditor::applySize()
{
    float s = (float) ui.size / 100.0f;
    if (ui.size == 0)
    {
        s = 1.0f;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            s = juce::jlimit (0.6f, 1.2f, juce::jmin ((float) d->userArea.getWidth() * 0.82f / Content::W, (float) d->userArea.getHeight() * 0.76f / Content::H));
    }
    setSize (juce::roundToInt (Content::W * s), juce::roundToInt (Content::H * s));
    resized();
}
void BlantoEditor::resized() { if (content != nullptr) content->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) Content::W)); }
