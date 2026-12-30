#pragma once
#include "PluginProcessor.h"

struct Theme { const char* name; juce::uint32 paper, ink, soft, line; };

// look settings shared by every instance, saved to disk
struct UiSettings
{
    int theme = 0, surface = 1, accent = 0, size = 0; // size 0 = fit to screen
    void load(); void save() const;
};

struct FlatLook : juce::LookAndFeel_V4
{
    FlatLook();
    juce::Colour paper, ink, soft, line, accent;
    juce::Typeface::Ptr serif, italic, mono, monoMed;
    void apply (const UiSettings&);
    juce::Font S (float h, bool it = false) const { return juce::Font (juce::FontOptions (it ? italic : serif).withHeight (h)); }
    juce::Font M (float h, bool med = false) const { return juce::Font (juce::FontOptions (med ? monoMed : mono).withHeight (h)); }
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return M (13.0f); }
    juce::Font getPopupMenuFont() override { return M (14.0f); }
    void positionComboBoxText (juce::ComboBox& c, juce::Label& l) override { l.setBounds (0, 0, c.getWidth() - 14, c.getHeight()); l.setFont (M (13.0f)); l.setBorderSize ({}); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override {}
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

struct Knob : juce::Component
{
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& title, FlatLook&);
    void resized() override;
    void paint (juce::Graphics&) override;
    FlatLook& look;
    juce::Slider slider;
    juce::String title;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

struct Content : juce::Component, private juce::Timer
{
    enum Page { Sound, Movement, TexturePage, Effects, Library, Settings };
    Content (BlantoProcessor&, FlatLook&, UiSettings&);
    ~Content() override = default;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void setPage (Page);
    void refreshTheme();
    std::function<void()> onSettingsChanged;
    static constexpr int W = 1100, H = 680;

private:
    void timerCallback() override { repaint(); }
    Knob* knob (Page, const char* id, const char* title, int x, int y, int w = 76, int h = 86);
    void combo (Page, const juce::String& id, int x, int y, int w);
    juce::TextButton* button (const juce::String&, juce::Rectangle<int>, std::function<void()>);
    void step (int);
    float val (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const juce::String&, float);
    void makeSurface();
    void paintHero (juce::Graphics&);
    void paintPage (juce::Graphics&);
    void section (juce::Graphics&, const juce::String& num, const juce::String& title, int x, int y, int w) const;

    BlantoProcessor& proc;
    FlatLook& look;
    UiSettings& ui;
    Page page = Sound;
    juce::String libCat { "Lead" };
    juce::Image surface;
    std::vector<std::pair<juce::Component*, Page>> paged;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
    juce::OwnedArray<juce::Slider> amounts;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::FileChooser> chooser;
};

class BlantoEditor : public juce::AudioProcessorEditor
{
public:
    explicit BlantoEditor (BlantoProcessor&);
    ~BlantoEditor() override;
    void resized() override;
    Content& view() { return *content; }
private:
    void applySize();
    UiSettings ui;
    FlatLook look;
    std::unique_ptr<Content> content;
};
