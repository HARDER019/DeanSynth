#include "PluginEditor.h"
#include "Eq.h"

using namespace juce;

namespace Pal
{
const Colour violet (0xff8b6cff), cyan (0xff6ee7ff), gold (0xffffe2a8),
             pink (0xffff8ad8), text (0xffe9e4ff);
}

//==============================================================================
SpaceLookAndFeel::SpaceLookAndFeel()
{
    setColour (ComboBox::textColourId, Pal::text);
    setColour (PopupMenu::backgroundColourId, Colour (0xff120a2e));
    setColour (PopupMenu::textColourId, Pal::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Pal::violet.withAlpha (0.5f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TextButton::buttonColourId, Colour (0x33ffffff));
    setColour (TextButton::textColourOffId, Pal::gold);
    setColour (Label::textColourId, Pal::text);
}

void SpaceLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float a0, float a1, Slider& s)
{
    const auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool hot = s.isMouseOverOrDragging();

    // soft halo
    {
        ColourGradient halo (Pal::violet.withAlpha (hot ? 0.5f : 0.25f), c.x, c.y,
                             Colours::transparentBlack, c.x + r * 1.4f, c.y, true);
        g.setGradientFill (halo);
        g.fillEllipse (c.x - r * 1.4f, c.y - r * 1.4f, r * 2.8f, r * 2.8f);
    }

    // knob body
    const float br = r * 0.66f;
    {
        ColourGradient body (Colour (0xff4b3c9a), c.x - br * 0.5f, c.y - br * 0.7f,
                             Colour (0xff0b0722), c.x + br * 0.6f, c.y + br * 0.8f, false);
        g.setGradientFill (body);
        g.fillEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f);
        g.setColour (Pal::gold.withAlpha (0.4f));
        g.drawEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f, 1.2f);
    }

    // arc track + value
    const float ar = r * 0.9f;
    Path track;
    track.addCentredArc (c.x, c.y, ar, ar, 0.f, a0, a1, true);
    g.setColour (Colour (0x30ffffff));
    g.strokePath (track, PathStrokeType (3.f, PathStrokeType::curved, PathStrokeType::rounded));

    Path val;
    val.addCentredArc (c.x, c.y, ar, ar, 0.f, a0, jmax (a0 + 0.001f, ang), true);
    ColourGradient vg (Pal::cyan, c.x - ar, c.y, Pal::pink, c.x + ar, c.y, false);
    g.setGradientFill (vg);
    g.strokePath (val, PathStrokeType (3.8f, PathStrokeType::curved, PathStrokeType::rounded));

    // pointer
    const float sx = std::sin (ang), sy = -std::cos (ang);
    g.setColour (Pal::gold);
    g.drawLine (c.x + sx * br * 0.3f, c.y + sy * br * 0.3f,
                c.x + sx * br * 0.92f, c.y + sy * br * 0.92f, 2.4f);

    // glowing star at arc tip
    g.setColour (Colours::white.withAlpha (0.35f));
    g.fillEllipse (Rectangle<float> (11.f, 11.f).withCentre ({ c.x + sx * ar, c.y + sy * ar }));
    g.setColour (Colours::white);
    g.fillEllipse (Rectangle<float> (5.f, 5.f).withCentre ({ c.x + sx * ar, c.y + sy * ar }));
}

void SpaceLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    const auto bounds = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    const auto orb = Rectangle<float> (30.f, 30.f).withCentre ({ bounds.getCentreX(), bounds.getCentreY() - 10.f });

    if (on)
    {
        ColourGradient glow (Pal::gold.withAlpha (0.6f), orb.getCentreX(), orb.getCentreY(),
                             Colours::transparentBlack, orb.getCentreX() + 30.f, orb.getCentreY(), true);
        g.setGradientFill (glow);
        g.fillEllipse (orb.expanded (16.f));
    }
    ColourGradient fill (on ? Pal::gold : Colour (0xff2a2058), orb.getX(), orb.getY(),
                         on ? Pal::pink : Colour (0xff0b0722), orb.getRight(), orb.getBottom(), false);
    g.setGradientFill (fill);
    g.fillEllipse (orb);
    g.setColour (Pal::gold.withAlpha (over ? 0.9f : 0.5f));
    g.drawEllipse (orb, 1.4f);

    g.setColour (on ? Pal::gold : Pal::text.withAlpha (0.7f));
    g.setFont (12.f);
    g.drawText (b.getButtonText(), b.getLocalBounds().removeFromBottom (22), Justification::centred);
}

void SpaceLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    const auto r = Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (0.5f);
    g.setColour (Colour (0x80100a30));
    g.fillRoundedRectangle (r, 9.f);
    g.setColour (Pal::violet.withAlpha (0.8f));
    g.drawRoundedRectangle (r, 9.f, 1.3f);

    Path arrow;
    arrow.addTriangle ((float) w - 24.f, h * 0.5f - 3.f, (float) w - 12.f, h * 0.5f - 3.f,
                       (float) w - 18.f, h * 0.5f + 4.f);
    g.setColour (Pal::gold);
    g.fillPath (arrow);
}

//==============================================================================
String DeanSynthAudioProcessorEditor::formatValue (Fmt f, double v)
{
    switch (f)
    {
        case Fmt::Percent: return String (roundToInt (v * 100.0)) + "%";
        case Fmt::Hz:      return v >= 1000.0 ? String (v / 1000.0, 2) + " kHz" : String (roundToInt (v)) + " Hz";
        case Fmt::HzFine:  return String (v, 1) + " Hz";
        case Fmt::Sec:     return String (v, 2) + " s";
        case Fmt::Cents:   return String (roundToInt (v)) + " ct";
        case Fmt::Semi:    { const int s = roundToInt (v); return (s > 0 ? "+" : "") + String (s) + " st"; }
        case Fmt::Db:      return (v > 0.05 ? "+" : "") + String (v, 1) + " dB";
        case Fmt::Q:       return "Q " + String (v, 2);
    }
    return {};
}

DeanSynthAudioProcessorEditor::Panel& DeanSynthAudioProcessorEditor::addPanel (const String& title)
{
    panels.push_back ({ title, {}, {} });
    return panels.back();
}

void DeanSynthAudioProcessorEditor::addKnob (Panel& panel, const char* id, const char* name, Fmt fmt)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    k->slider.setTextBoxIsEditable (false);
    k->slider.setColour (Slider::textBoxTextColourId, Pal::gold);
    k->slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    k->slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);

    k->attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->slider);
    k->slider.textFromValueFunction = [fmt] (double v) { return formatValue (fmt, v); };
    k->slider.updateText();

    k->label.setText (name, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (Font (FontOptions (11.5f, Font::bold)));
    k->label.setColour (Label::textColourId, Pal::text.withAlpha (0.85f));
    k->label.setInterceptsMouseClicks (false, false);

    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    panel.items.push_back ({ &k->label, &k->slider });
    knobs.push_back (std::move (k));
}

void DeanSynthAudioProcessorEditor::addChoice (Panel& panel, const char* id, const char* name, const StringArray& options)
{
    auto ch = std::make_unique<Choice>();
    ch->box.addItemList (options, 1);
    ch->attachment = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, ch->box);

    ch->label.setText (name, dontSendNotification);
    ch->label.setJustificationType (Justification::centred);
    ch->label.setFont (Font (FontOptions (11.5f, Font::bold)));
    ch->label.setColour (Label::textColourId, Pal::text.withAlpha (0.85f));
    ch->label.setInterceptsMouseClicks (false, false);

    addAndMakeVisible (ch->box);
    addAndMakeVisible (ch->label);
    panel.items.push_back ({ &ch->label, &ch->box });
    choices.push_back (std::move (ch));
}

DeanSynthAudioProcessorEditor::DeanSynthAudioProcessorEditor (DeanSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);
    setOpaque (true);

    { auto& pn = addPanel ("OSCILLATORS");
      addKnob (pn, "wave1",   "OSC 1 SHAPE", Fmt::Percent);
      addKnob (pn, "wave2",   "OSC 2 SHAPE", Fmt::Percent);
      addKnob (pn, "osc2semi","OSC 2 PITCH", Fmt::Semi);
      addKnob (pn, "detune",  "OSC 2 FINE",  Fmt::Cents);
      addKnob (pn, "sub",     "SUB",         Fmt::Percent); }

    { auto& pn = addPanel ("FILTER");
      addKnob (pn, "cutoff", "CUTOFF",     Fmt::Hz);
      addKnob (pn, "res",    "RESONANCE",  Fmt::Percent);
      addKnob (pn, "fenv",   "ENV AMOUNT", Fmt::Percent);
      addKnob (pn, "fdecay", "ENV DECAY",  Fmt::Sec);
      addKnob (pn, "drive",  "DRIVE",      Fmt::Percent); }

    { auto& pn = addPanel ("ENVELOPE");
      addKnob (pn, "attack",  "ATTACK",  Fmt::Sec);
      addKnob (pn, "decay",   "DECAY",   Fmt::Sec);
      addKnob (pn, "sustain", "SUSTAIN", Fmt::Percent);
      addKnob (pn, "release", "RELEASE", Fmt::Sec); }

    { auto& pn = addPanel ("VOICE");
      addKnob (pn, "glide", "GLIDE", Fmt::Sec);
      addAndMakeVisible (monoButton);
      monoAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "mono", monoButton);
      pn.items.push_back ({ nullptr, &monoButton });
      addKnob (pn, "master", "MASTER", Fmt::Percent); }

    const StringArray shapes { "Sine", "Triangle", "Saw", "Square", "S&H" };

    { auto& pn = addPanel ("LFO 1");
      addChoice (pn, "lfoShape", "WAVE", shapes);
      addKnob (pn, "lfoRate", "RATE",       Fmt::HzFine);
      addKnob (pn, "vibrato", "> PITCH",    Fmt::Percent);
      addKnob (pn, "lfoCut",  "> CUTOFF",   Fmt::Percent);
      addKnob (pn, "lfoAmp",  "> VOLUME",   Fmt::Percent);
      addKnob (pn, "lfoWave", "> TIMBRE",   Fmt::Percent); }

    { auto& pn = addPanel ("LFO 2");
      addChoice (pn, "lfo2Shape", "WAVE", shapes);
      addKnob (pn, "lfo2Rate",  "RATE",     Fmt::HzFine);
      addKnob (pn, "lfo2Pitch", "> PITCH",  Fmt::Percent);
      addKnob (pn, "lfo2Cut",   "> CUTOFF", Fmt::Percent);
      addKnob (pn, "lfo2Amp",   "> VOLUME", Fmt::Percent);
      addKnob (pn, "lfo2Wave",  "> TIMBRE", Fmt::Percent); }

    eqPanel = (int) panels.size();
    { auto& pn = addPanel ("EQUALIZER");
      addKnob (pn, "eqLowFreq",  "LOW FREQ",  Fmt::Hz);
      addKnob (pn, "eqLowGain",  "LOW GAIN",  Fmt::Db);
      addKnob (pn, "eqMidFreq",  "MID FREQ",  Fmt::Hz);
      addKnob (pn, "eqMidGain",  "MID GAIN",  Fmt::Db);
      addKnob (pn, "eqMidQ",     "MID WIDTH", Fmt::Q);
      addKnob (pn, "eqHighFreq", "HIGH FREQ", Fmt::Hz);
      addKnob (pn, "eqHighGain", "HIGH GAIN", Fmt::Db); }

    { auto& pn = addPanel ("SPACE FX");
      addKnob (pn, "chorus",    "CHORUS",      Fmt::Percent);
      addKnob (pn, "delayTime", "DELAY TIME",  Fmt::Sec);
      addKnob (pn, "delayMix",  "DELAY MIX",   Fmt::Percent);
      addKnob (pn, "reverb",    "REVERB",      Fmt::Percent);
      addKnob (pn, "revSize",   "REVERB SIZE", Fmt::Percent); }

    // presets
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) proc.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox);

    auto step = [this] (int d)
    {
        const int n = proc.getNumPrograms();
        const int idx = (proc.getCurrentProgram() + d + n) % n;
        presetBox.setSelectedId (idx + 1, sendNotificationSync);
    };
    prevButton.onClick = [step] { step (-1); };
    nextButton.onClick = [step] { step (1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    // stars
    Random rng (1234);
    const Colour tints[] { Colours::white, Pal::cyan, Pal::gold, Pal::pink, Pal::violet };
    for (int i = 0; i < 170; ++i)
        stars.push_back ({ rng.nextFloat(), rng.nextFloat(),
                           0.8f + rng.nextFloat() * rng.nextFloat() * 3.2f,
                           rng.nextFloat() * 6.28f, 0.6f + rng.nextFloat() * 2.2f,
                           tints[rng.nextInt (5)] });

    setSize (1100, 800);
    startTimerHz (30);
}

DeanSynthAudioProcessorEditor::~DeanSynthAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DeanSynthAudioProcessorEditor::timerCallback()
{
    time += 1.f / 30.f;
    const int want = proc.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != want && ! presetBox.isPopupActive())
        presetBox.setSelectedId (want, dontSendNotification);
    repaint();
}

void DeanSynthAudioProcessorEditor::drawEqCurve (Graphics& g, Rectangle<int> area)
{
    auto get = [this] (const char* id) { return (double) proc.apvts.getRawParameterValue (id)->load(); };
    const double sr = proc.getSampleRate() > 0.0 ? proc.getSampleRate() : 44100.0;

    Biquad lo, mid, hi;
    lo.set  (Biquad::LowShelf,  sr, get ("eqLowFreq"),  get ("eqLowGain"),  0.7);
    mid.set (Biquad::Peak,      sr, get ("eqMidFreq"),  get ("eqMidGain"),  get ("eqMidQ"));
    hi.set  (Biquad::HighShelf, sr, get ("eqHighFreq"), get ("eqHighGain"), 0.7);

    const auto r = area.toFloat();
    const float midY = r.getCentreY();
    constexpr double range = 18.0;     // +/- dB shown

    g.setColour (Colours::white.withAlpha (0.10f));
    g.drawLine (r.getX(), midY, r.getRight(), midY, 1.f);

    Path line;
    constexpr int N = 140;
    for (int i = 0; i < N; ++i)
    {
        const double t = (double) i / (N - 1);
        const double f = 20.0 * std::pow (1000.0, t);
        const double db = lo.magnitudeDb (f, sr) + mid.magnitudeDb (f, sr) + hi.magnitudeDb (f, sr);
        const float y = jlimit (r.getY(), r.getBottom(), midY - (float) (db / range) * r.getHeight() * 0.5f);
        const float x = r.getX() + (float) t * r.getWidth();
        if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
    }

    Path fillPath (line);
    fillPath.lineTo (r.getRight(), midY);
    fillPath.lineTo (r.getX(), midY);
    fillPath.closeSubPath();
    g.setColour (Pal::cyan.withAlpha (0.10f));
    g.fillPath (fillPath);

    g.setColour (Pal::cyan.withAlpha (0.25f));
    g.strokePath (line, PathStrokeType (6.f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Pal::cyan.withAlpha (0.9f));
    g.strokePath (line, PathStrokeType (2.f, PathStrokeType::curved, PathStrokeType::rounded));
}

void DeanSynthAudioProcessorEditor::buildBackground()
{
    const int w = getWidth(), h = getHeight();
    background = Image (Image::ARGB, w, h, true);
    Graphics g (background);

    ColourGradient sky (Colour (0xff04020e), 0.f, 0.f, Colour (0xff0a1a42), 0.f, (float) h, false);
    sky.addColour (0.5, Colour (0xff170a3a));
    g.setGradientFill (sky);
    g.fillAll();

    auto nebula = [&] (float cx, float cy, float rad, Colour col)
    {
        ColourGradient n (col, cx, cy, Colours::transparentBlack, cx + rad, cy, true);
        g.setGradientFill (n);
        g.fillEllipse (cx - rad, cy - rad, rad * 2.f, rad * 2.f);
    };
    nebula (w * 0.15f, h * 0.30f, w * 0.45f, Pal::violet.withAlpha (0.28f));
    nebula (w * 0.85f, h * 0.65f, w * 0.50f, Pal::pink.withAlpha (0.18f));
    nebula (w * 0.55f, h * 0.95f, w * 0.45f, Pal::cyan.withAlpha (0.16f));

    // heavenly light from above
    ColourGradient halo (Pal::gold.withAlpha (0.35f), w * 0.5f, -20.f,
                         Colours::transparentBlack, w * 0.5f, h * 0.45f, true);
    g.setGradientFill (halo);
    g.fillRect (0, 0, w, (int) (h * 0.5f));
}

void DeanSynthAudioProcessorEditor::paint (Graphics& g)
{
    g.drawImageAt (background, 0, 0);
    const float W = (float) getWidth(), H = (float) getHeight();

    // twinkling stars
    for (auto& s : stars)
    {
        const float tw = 0.5f + 0.5f * std::sin (s.phase + time * s.speed);
        const float a = 0.25f + 0.75f * tw;
        const float px = s.x * W, py = s.y * H;
        g.setColour (s.colour.withAlpha (a));
        g.fillEllipse (px - s.size * 0.5f, py - s.size * 0.5f, s.size, s.size);
        if (s.size > 2.4f)
        {
            g.setColour (s.colour.withAlpha (a * 0.6f));
            const float L = s.size * 2.2f * (0.6f + tw);
            g.drawLine (px - L, py, px + L, py, 0.8f);
            g.drawLine (px, py - L, px, py + L, 0.8f);
        }
    }

    // panels
    for (auto& p : panels)
    {
        const auto r = p.bounds.toFloat();
        ColourGradient fill (Colour (0xaa1a1042), r.getX(), r.getY(), Colour (0xaa080520), r.getX(), r.getBottom(), false);
        g.setGradientFill (fill);
        g.fillRoundedRectangle (r, 14.f);
        g.setColour (Pal::violet.withAlpha (0.55f));
        g.drawRoundedRectangle (r.reduced (0.5f), 14.f, 1.3f);

        g.setColour (Pal::gold);
        g.setFont (Font (FontOptions (12.5f, Font::bold)));
        g.drawText (p.title, (int) r.getX() + 16, (int) r.getY() + 7, 220, 18, Justification::left);
        g.setColour (Pal::gold.withAlpha (0.25f));
        g.drawLine (r.getX() + 14.f, r.getY() + 27.f, r.getRight() - 14.f, r.getY() + 27.f, 1.f);
    }

    if (eqPanel >= 0)
        drawEqCurve (g, panels[(size_t) eqPanel].bounds.reduced (14, 8).withTrimmedTop (30));

    // title
    auto head = headerArea.toFloat();
    ColourGradient glow (Pal::gold.withAlpha (0.28f), head.getX() + 160.f, head.getCentreY(),
                         Colours::transparentBlack, head.getX() + 360.f, head.getCentreY(), true);
    g.setGradientFill (glow);
    g.fillEllipse (head.getX() - 200.f, head.getY() - 40.f, 720.f, head.getHeight() + 80.f);

    g.setFont (Font (FontOptions (38.f, Font::bold)));
    g.setColour (Pal::gold.withAlpha (0.35f));
    g.drawText ("DEANSYNTH", headerArea.translated (0, 2), Justification::centredLeft);
    g.setColour (Colours::white);
    g.drawText ("DEANSYNTH", headerArea, Justification::centredLeft);
    g.setFont (11.5f);
    g.setColour (Pal::cyan.withAlpha (0.85f));
    g.drawText ("CELESTIAL ANALOG SYNTH", headerArea.translated (3, 30), Justification::centredLeft);
}

void DeanSynthAudioProcessorEditor::resized()
{
    buildBackground();

    auto area = getLocalBounds().reduced (18);
    auto header = area.removeFromTop (72);
    headerArea = header.withWidth (420);

    auto presetArea = header.removeFromRight (330).withSizeKeepingCentre (330, 32);
    prevButton.setBounds (presetArea.removeFromLeft (34));
    nextButton.setBounds (presetArea.removeFromRight (34));
    presetArea.reduce (6, 0);
    presetBox.setBounds (presetArea);

    area.removeFromTop (8);
    const int gap = 12;
    const int rowH = (area.getHeight() - 3 * gap) / 4;

    auto row = [&] (int rowIndex, int leftPanel, int rightPanel, float leftFraction)
    {
        auto r = area.withY (area.getY() + rowIndex * (rowH + gap)).withHeight (rowH);
        const int lw = (int) ((r.getWidth() - gap) * leftFraction);
        panels[(size_t) leftPanel].bounds  = r.removeFromLeft (lw);
        r.removeFromLeft (gap);
        panels[(size_t) rightPanel].bounds = r;
    };
    row (0, 0, 1, 0.5f);    // oscillators | filter
    row (1, 2, 3, 0.55f);   // envelope | voice
    row (2, 4, 5, 0.5f);    // LFO 1 | LFO 2
    row (3, 6, 7, 0.58f);   // EQ | space fx

    for (auto& p : panels)
    {
        auto inner = p.bounds.reduced (8, 6).withTrimmedTop (28);
        const int n = (int) p.items.size();
        if (n == 0) continue;
        const int cw = inner.getWidth() / n;
        for (int i = 0; i < n; ++i)
        {
            auto cell = Rectangle<int> (inner.getX() + i * cw, inner.getY(), cw, inner.getHeight());
            if (p.items[(size_t) i].label != nullptr)
                p.items[(size_t) i].label->setBounds (cell.removeFromTop (18));
            if (dynamic_cast<ComboBox*> (p.items[(size_t) i].comp) != nullptr)
                p.items[(size_t) i].comp->setBounds (cell.withSizeKeepingCentre (jmax (60, cw - 14), 28).translated (0, -22));
            else
                p.items[(size_t) i].comp->setBounds (cell);
        }
    }
}
