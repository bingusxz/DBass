#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace Theme;

//==============================================================================
// Pre-rendered textures: black tolex (vinyl) and brushed gold faceplate
namespace
{
    juce::Image makeTolex()
    {
        juce::Image img (juce::Image::RGB, 160, 160, false);
        juce::Graphics g (img);
        g.fillAll (juce::Colour (0xff121212));

        juce::Random r (7);
        for (int i = 0; i < 5200; ++i)
        {
            const int x = r.nextInt (160), y = r.nextInt (160);
            g.setColour (juce::Colour::greyLevel (0.04f + r.nextFloat() * 0.13f));
            g.fillRect (x, y, 1 + r.nextInt (2), 1 + r.nextInt (2));
        }
        return img;
    }

    juce::Image makeFaceplate (int w, int h)
    {
        w = juce::jmax (1, w);
        h = juce::jmax (1, h);

        juce::Image img (juce::Image::RGB, w, h, false);
        juce::Graphics g (img);

        g.setGradientFill (juce::ColourGradient (Retro::goldLight, 0.0f, 0.0f,
                                                 Retro::goldDark, 0.0f, (float) h, false));
        g.fillAll();

        // horizontal brushed-metal streaks
        juce::Random r (11);
        for (int y = 0; y < h; ++y)
        {
            const float a = r.nextFloat() * 0.04f;   // very subtle brushing, not wood grain
            g.setColour (r.nextBool() ? juce::Colours::white.withAlpha (a) : juce::Colours::black.withAlpha (a));
            g.drawHorizontalLine (y, 0.0f, (float) w);
        }
        return img;
    }
}

//==============================================================================
DBassLookAndFeel::DBassLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, Retro::black);
    setColour (juce::ComboBox::textColourId, Retro::cream);
    setColour (juce::ComboBox::outlineColourId, Retro::goldDark);
    setColour (juce::ComboBox::arrowColourId, Retro::goldLight);
    setColour (juce::PopupMenu::backgroundColourId, Retro::black);
    setColour (juce::PopupMenu::textColourId, Retro::cream);
    setColour (juce::PopupMenu::headerTextColourId, Retro::goldLight);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Retro::goldDark.withAlpha (0.5f));
    setColour (juce::PopupMenu::highlightedTextColourId, Retro::cream);
    setColour (juce::TextButton::textColourOffId, Retro::goldLight);
    setColour (juce::TextButton::textColourOnId, Retro::cream);
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2a2112));

    // value read-outs under the knobs: little black recessed displays
    setColour (juce::Slider::textBoxTextColourId, Retro::cream);
    setColour (juce::Slider::textBoxBackgroundColourId, Retro::black);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff4a3a1c));
    setColour (juce::Slider::textBoxHighlightColourId, Retro::goldDark.withAlpha (0.5f));

    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff14161a));
    setColour (juce::AlertWindow::textColourId, text);
    setColour (juce::AlertWindow::outlineColourId, cardEdge);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0e0f12));
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, cardEdge);
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
}

juce::Font DBassLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (12.0f, juce::Font::bold));
}

// Value read-out under each knob: forced to a small black recessed display
juce::Label* DBassLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setColour (juce::Label::backgroundColourId, Retro::black);
    l->setColour (juce::Label::outlineColourId, juce::Colour (0xff4a3a1c));
    l->setColour (juce::Label::textColourId, Retro::cream);
    l->setColour (juce::TextEditor::backgroundColourId, Retro::black);
    l->setColour (juce::TextEditor::textColourId, Retro::cream);
    l->setColour (juce::TextEditor::outlineColourId, Retro::goldDark);
    l->setColour (juce::TextEditor::focusedOutlineColourId, Retro::goldLight);
    l->setFont (juce::FontOptions (12.0f, juce::Font::bold));
    l->setJustificationType (juce::Justification::centred);
    return l;
}

// Marshall-style knob: black knurled skirt, gold cap, white pointer, printed 0-10 scale
void DBassLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float startAngle, float endAngle,
                                         juce::Slider& slider)
{
    // generous margin so the printed scale never touches a neighbouring knob or the box lines
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (8.0f);
    const float R = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float alpha = slider.isEnabled() ? 1.0f : 0.45f;

    const float bodyR = R * 0.52f;

    // printed scale: a tick for every step, numbers only at 0, 5 and 10 (clean, no collisions)
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const bool major = (i % 5) == 0;

        g.setColour (Retro::ink.withAlpha (alpha));
        g.drawLine (juce::Line<float> (centre.getPointOnCircumference (bodyR + 4.0f, a),
                                       centre.getPointOnCircumference (bodyR + (major ? 11.0f : 8.0f), a)),
                    major ? 1.8f : 1.0f);

        if (major)
            g.drawText (juce::String (i),
                        juce::Rectangle<float> (18.0f, 12.0f).withCentre (centre.getPointOnCircumference (bodyR + 19.0f, a)),
                        juce::Justification::centred);
    }

    // shadow
    g.setColour (juce::Colours::black.withAlpha (0.45f * alpha));
    g.fillEllipse (centre.x - bodyR - 1.0f, centre.y - bodyR + 2.5f, bodyR * 2.0f + 2.0f, bodyR * 2.0f + 2.0f);

    // black body
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d3d3d), centre.x - bodyR * 0.4f, centre.y - bodyR * 0.5f,
                                             juce::Colour (0xff050505), centre.x + bodyR, centre.y + bodyR, true));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    // knurled edge
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    for (int k = 0; k < 48; ++k)
    {
        const float a = (float) k / 48.0f * juce::MathConstants<float>::twoPi;
        g.drawLine (juce::Line<float> (centre.getPointOnCircumference (bodyR * 0.90f, a),
                                       centre.getPointOnCircumference (bodyR * 0.99f, a)), 1.0f);
    }

    // gold cap
    const float capR = bodyR * 0.56f;
    g.setGradientFill (juce::ColourGradient (Retro::goldLight, centre.x - capR, centre.y - capR,
                                             Retro::goldDark, centre.x + capR, centre.y + capR, false));
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.2f);

    // white pointer line along the skirt
    g.setColour (juce::Colours::white.withAlpha (alpha));
    g.drawLine (juce::Line<float> (centre.getPointOnCircumference (capR + 1.5f, angle),
                                   centre.getPointOnCircumference (bodyR * 0.95f, angle)), 3.0f);
}

// Red jewel pilot lamp in a chrome bezel
void DBassLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto c = b.getLocalBounds().toFloat().getCentre();
    const float r = 7.5f;
    const bool on = b.getToggleState();

    // chrome bezel
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f4f4), c.x - r - 3.0f, c.y - r - 3.0f,
                                             juce::Colour (0xff6a6a6a), c.x + r + 3.0f, c.y + r + 3.0f, false));
    g.fillEllipse (c.x - r - 3.0f, c.y - r - 3.0f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f);

    if (on)
    {
        // soft glow, kept inside the button bounds so it is never clipped into a square
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff3b2a).withAlpha (0.45f), c.x, c.y,
                                                 juce::Colour (0xffff3b2a).withAlpha (0.0f), c.x + r + 8.0f, c.y, true));
        g.fillEllipse (c.x - r - 8.0f, c.y - r - 8.0f, (r + 8.0f) * 2.0f, (r + 8.0f) * 2.0f);
    }

    g.setGradientFill (on ? juce::ColourGradient (juce::Colour (0xffff7a66), c.x - 2.0f, c.y - 3.0f,
                                                  juce::Colour (0xffa80f06), c.x + r, c.y + r, true)
                          : juce::ColourGradient (juce::Colour (0xff5a1a14), c.x - 2.0f, c.y - 3.0f,
                                                  juce::Colour (0xff240806), c.x + r, c.y + r, true));
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (on ? 0.55f : 0.2f));
    g.fillEllipse (c.x - 4.0f, c.y - 5.5f, 5.0f, 3.0f);

    if (highlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.4f));
        g.drawEllipse (c.x - r - 3.0f, c.y - r - 3.0f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f, 1.0f);
    }
}

void DBassLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();

    g.setGradientFill (juce::ColourGradient (juce::Colour (down || on ? 0xff2c2314 : highlighted ? 0xff25201a : 0xff1b1814), 0.0f, r.getY(),
                                             juce::Colour (0xff0a0908), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? Retro::goldLight : Retro::goldDark);
    g.drawRoundedRectangle (r, 4.0f, on ? 1.6f : 1.0f);
}

//==============================================================================
LedMeter::LedMeter (std::atomic<float>& s) : source (s) { startTimerHz (30); }
LedMeter::~LedMeter() { stopTimer(); }

void LedMeter::timerCallback()
{
    const float db = juce::Decibels::gainToDecibels (source.load(), -80.0f);

    displayDb = db >= displayDb ? db : juce::jmax (db, displayDb - 2.5f);

    if (db >= peakDb)           { peakDb = db; holdFrames = 24; }
    else if (holdFrames > 0)    { --holdFrames; }
    else                        { peakDb = juce::jmax (db, peakDb - 0.8f); }

    repaint();
}

void LedMeter::paint (juce::Graphics& g)
{
    const int segments = 30;
    const auto area = getLocalBounds().toFloat();
    const float segH = area.getHeight() / (float) segments;

    for (int i = 0; i < segments; ++i)
    {
        const float segDb = juce::jmap ((float) (i + 1), 0.0f, (float) segments, -60.0f, 0.0f);
        auto colour = segDb > -3.0f ? ledRed : segDb > -12.0f ? accent : ledGreen;

        const bool lit  = displayDb >= segDb - 1.0f;
        const bool peak = peakDb > segDb - 1.0f && peakDb <= segDb + 1.0f;

        auto seg = juce::Rectangle<float> (area.getX(), area.getBottom() - (float) (i + 1) * segH + 1.0f,
                                           area.getWidth(), segH - 2.0f);
        g.setColour (colour.withAlpha (lit ? 1.0f : peak ? 0.9f : 0.14f));
        g.fillRoundedRectangle (seg, 1.5f);
    }
}

//==============================================================================
VUMeter::VUMeter (std::atomic<float>& levelSource) : level (levelSource) { startTimerHz (30); }
VUMeter::~VUMeter() { stopTimer(); }

void VUMeter::timerCallback()
{
    const float db = juce::Decibels::gainToDecibels (level.load(), -60.0f);
    const float target = juce::jmap (juce::jlimit (-40.0f, 3.0f, db), -40.0f, 3.0f, 0.0f, 1.0f);

    // quick rise, slower fall - like a real needle
    const float coef = target > needle ? 0.35f : 0.08f;
    needle += (target - needle) * coef;
    repaint();
}

void VUMeter::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced (1.0f);

    // chrome-ish black bezel
    g.setColour (juce::Colour (0xff0a0b0d));
    g.fillRoundedRectangle (area, 8.0f);
    g.setColour (juce::Colour (0xff6a6a6a));
    g.drawRoundedRectangle (area, 8.0f, 2.0f);

    auto face = area.reduced (7.0f);

    // glowing backlight: gets brighter as the needle swings up
    const float glow = 0.55f + 0.45f * needle;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffe7a0).withMultipliedBrightness (glow),
                                             face.getCentreX(), face.getBottom(),
                                             juce::Colour (0xffc7842c).withMultipliedBrightness (glow),
                                             face.getX(), face.getY(), true));
    g.fillRoundedRectangle (face, 5.0f);

    g.saveState();
    g.reduceClipRegion (face.toNearestInt());

    // scale arc around a pivot below the face
    const auto pivot = juce::Point<float> (face.getCentreX(), face.getBottom() + face.getHeight() * 0.12f);
    const float arcR = face.getHeight() * 1.0f;
    const float a0 = juce::degreesToRadians (-48.0f), a1 = juce::degreesToRadians (48.0f);

    auto angleForDb = [&] (float db)
    {
        const float pos = juce::jmap (db, -40.0f, 3.0f, 0.0f, 1.0f);
        return a0 + pos * (a1 - a0);
    };

    // red zone (0 dB and above)
    juce::Path redArc;
    redArc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0.0f, angleForDb (0.0f), a1, true);
    g.setColour (juce::Colour (0xffb02a1a));
    g.strokePath (redArc, juce::PathStrokeType (4.0f));

    juce::Path blackArc;
    blackArc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0.0f, a0, angleForDb (0.0f), true);
    g.setColour (juce::Colour (0xff2a1a0c));
    g.strokePath (blackArc, juce::PathStrokeType (2.0f));

    // ticks and numbers
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    const float marks[] = { -40.0f, -30.0f, -20.0f, -10.0f, -5.0f, 0.0f, 3.0f };
    for (float m : marks)
    {
        const float a = angleForDb (m);
        const bool red = m >= 0.0f;
        g.setColour (red ? juce::Colour (0xffb02a1a) : juce::Colour (0xff2a1a0c));
        g.drawLine (juce::Line<float> (pivot.getPointOnCircumference (arcR - 8.0f, a),
                                       pivot.getPointOnCircumference (arcR + 2.0f, a)), 2.0f);

        auto tp = pivot.getPointOnCircumference (arcR - 20.0f, a);
        g.drawText (m > 0.0f ? "+" + juce::String ((int) m) : juce::String ((int) m),
                    juce::Rectangle<float> (30.0f, 14.0f).withCentre (tp),
                    juce::Justification::centred);
    }

    g.setColour (juce::Colour (0xff2a1a0c));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("VU", juce::Rectangle<float> (40.0f, 20.0f).withCentre ({ face.getCentreX(), face.getBottom() - 22.0f }),
                juce::Justification::centred);

    // needle
    const float na = a0 + needle * (a1 - a0);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawLine (juce::Line<float> (pivot.translated (2.0f, 2.0f),
                                   pivot.getPointOnCircumference (arcR - 4.0f, na).translated (2.0f, 2.0f)), 2.0f);
    g.setColour (juce::Colour (0xff1a1008));
    g.drawLine (juce::Line<float> (pivot, pivot.getPointOnCircumference (arcR - 4.0f, na)), 2.0f);

    g.restoreState();
}

//==============================================================================
TunerPanel::TunerPanel (DBassAudioProcessor& p) : processor (p)
{
    setOpaque (true);
}

TunerPanel::~TunerPanel() { stopTimer(); }

void TunerPanel::visibilityChanged()
{
    if (isVisible())
    {
        hasNote = false;
        missedFrames = 0;
        startTimerHz (12);
    }
    else
    {
        stopTimer();
    }
}

void TunerPanel::timerCallback()
{
    constexpr int numSamples = 1450;      // ~120 ms of the decimated (sr/4) input
    float buf[numSamples];

    const double sr = processor.getSampleRate();
    if (sr <= 0.0 || ! processor.getTunerSamples (buf, numSamples))
        return;

    const auto result = detectPitchYin (buf, numSamples, (float) (sr / 4.0), 28.0f, 500.0f);

    if (result.valid)
    {
        const float midi = 69.0f + 12.0f * std::log2 (result.frequency / 440.0f);
        const int nearest = juce::roundToInt (midi);
        const float c = (midi - (float) nearest) * 100.0f;

        // jump straight to a new note, smooth within the same note
        cents = (hasNote && nearest == midiNote) ? cents + 0.4f * (c - cents) : c;
        midiNote = nearest;
        frequency = result.frequency;
        hasNote = true;
        missedFrames = 0;
    }
    else if (++missedFrames > 8)
    {
        hasNote = false;
    }

    repaint();
}

void TunerPanel::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    auto area = getLocalBounds();
    const auto centreX = (float) area.getCentreX();

    g.setColour (dim);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold).withKerningFactor (0.18f));
    g.drawText ("TUNER   -   OUTPUT IS MUTED WHILE TUNING", area.removeFromTop (60), juce::Justification::centred);

    const bool inTune = hasNote && std::abs (cents) < 5.0f;
    const auto noteColour = ! hasNote ? dim.withAlpha (0.5f) : inTune ? ledGreen : accent;

    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

    // big note name
    g.setColour (noteColour);
    g.setFont (juce::FontOptions (150.0f, juce::Font::bold));
    const juce::String noteText = hasNote ? juce::String (names[((midiNote % 12) + 12) % 12]) : juce::String ("--");
    g.drawText (noteText, juce::Rectangle<int> (getWidth(), 170).withY (110), juce::Justification::centred);

    if (hasNote)
    {
        g.setColour (dim);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText (juce::String (midiNote / 12 - 1) + "   -   " + juce::String (frequency, 1) + " Hz",
                    juce::Rectangle<int> (getWidth(), 30).withY (285), juce::Justification::centred);
    }

    // cents scale
    const float barW = juce::jmin (640.0f, (float) getWidth() - 140.0f);
    const float barY = 370.0f;
    const float left = centreX - barW / 2.0f;

    g.setColour (Theme::track);
    g.fillRoundedRectangle (left, barY, barW, 10.0f, 5.0f);

    for (int c = -50; c <= 50; c += 10)
    {
        const float x = centreX + (float) c / 50.0f * (barW / 2.0f);
        g.setColour (c == 0 ? ledGreen : dim.withAlpha (0.7f));
        g.fillRect (x - 1.0f, barY - (c == 0 ? 16.0f : 8.0f), 2.0f, c == 0 ? 42.0f : 26.0f);
    }

    if (hasNote)
    {
        const float x = centreX + juce::jlimit (-50.0f, 50.0f, cents) / 50.0f * (barW / 2.0f);
        g.setColour (noteColour.withAlpha (0.3f));
        g.fillEllipse (x - 18.0f, barY - 13.0f, 36.0f, 36.0f);
        g.setColour (noteColour);
        g.fillEllipse (x - 10.0f, barY - 5.0f, 20.0f, 20.0f);

        g.setColour (dim);
        g.setFont (juce::FontOptions (16.0f));
        g.drawText ((cents >= 0 ? "+" : "") + juce::String (juce::roundToInt (cents)) + " cents",
                    juce::Rectangle<int> (getWidth(), 24).withY (430), juce::Justification::centred);

        g.setColour (noteColour);
        g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
        g.drawText (inTune ? "IN TUNE" : cents < 0 ? "TOO LOW  (tune up)" : "TOO HIGH  (tune down)",
                    juce::Rectangle<int> (getWidth(), 28).withY (465), juce::Justification::centred);
    }
    else
    {
        g.setColour (dim);
        g.setFont (juce::FontOptions (16.0f));
        g.drawText ("Play a note...", juce::Rectangle<int> (getWidth(), 24).withY (430), juce::Justification::centred);
    }
}

//==============================================================================
DBassAudioProcessorEditor::DBassAudioProcessorEditor (DBassAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p),
      inMeter (p.inputPeak), outMeter (p.outputPeak), vuMeter (p.outputLevel), tunerPanel (p), learnPanel (p)
{
    setLookAndFeel (&look);
    tolexTile = makeTolex();

    addKnob (gainKnob,    "GAIN",      ParamIDs::inputGain,     " dB");
    addKnob (gateKnob,    "GATE",      ParamIDs::gateThreshold, " dB");
    addKnob (threshKnob,  "THRESH",    ParamIDs::compThreshold, " dB");
    addKnob (ratioKnob,   "RATIO",     ParamIDs::compRatio,     " :1");
    addKnob (makeupKnob,  "MAKEUP",    ParamIDs::compMakeup,    " dB");
    addKnob (wahPosKnob,  "POSITION",  ParamIDs::wahPos,        " %");
    addKnob (wahAutoKnob, "AUTO",      ParamIDs::wahAuto,       " %");
    addKnob (wahResKnob,  "RESONANCE", ParamIDs::wahRes,        "");
    addKnob (driveKnob,   "DRIVE",     ParamIDs::drive,         " %");
    addKnob (blendKnob,   "BLEND",     ParamIDs::blend,         " %");
    addKnob (bassKnob,    "BASS",      ParamIDs::bass,          " dB");
    addKnob (midKnob,     "MID",       ParamIDs::mid,           " dB");
    addKnob (midFreqKnob, "MID FREQ",  ParamIDs::midFreq,       " Hz");
    addKnob (trebleKnob,  "TREBLE",    ParamIDs::treble,        " dB");
    addKnob (cabLowKnob,  "LOW CUT",   ParamIDs::cabLowCut,     " Hz");
    addKnob (cabHighKnob, "HIGH CUT",  ParamIDs::cabHighCut,    " Hz");
    addKnob (sizeKnob,    "SIZE",      ParamIDs::reverbSize,    " %");
    addKnob (dampKnob,    "DAMPING",   ParamIDs::reverbDamp,    " %");
    addKnob (mixKnob,     "MIX",       ParamIDs::reverbMix,     " %");
    addKnob (masterKnob,  "MASTER",    ParamIDs::master,        " dB");

    addPower (compPower,   compPowerAtt,   ParamIDs::compOn);
    addPower (wahPower,    wahPowerAtt,    ParamIDs::wahOn);
    addPower (drivePower,  drivePowerAtt,  ParamIDs::driveOn);
    addPower (tonePower,   tonePowerAtt,   ParamIDs::toneOn);
    addPower (cabPower,    cabPowerAtt,    ParamIDs::cabOn);
    addPower (reverbPower, reverbPowerAtt, ParamIDs::reverbOn);

    // cabinet selector + IR loader
    cabBox.addItemList ({ "Classic 8x10", "Punch 4x10", "Vintage 1x15", "Modern 2x12", "Custom IR" }, 1);
    addAndMakeVisible (cabBox);
    cabBoxAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.apvts, ParamIDs::cabType, cabBox);

    addAndMakeVisible (loadIrButton);
    loadIrButton.onClick = [this] { chooseIR(); };

    irLabel.setJustificationType (juce::Justification::centred);
    irLabel.setColour (juce::Label::textColourId, Retro::ink);
    irLabel.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    irLabel.setMinimumHorizontalScale (0.7f);
    addAndMakeVisible (irLabel);

    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (vuMeter);

    addAndMakeVisible (presetBox);
    presetBox.onChange = [this] { presetChosen(); };
    refreshPresetList();
    presetBox.setTextWhenNothingSelected ("Choose a preset...");

    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);
    addAndMakeVisible (saveButton);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    saveButton.onClick = [this] { askToSavePreset(); };

    // PREVIEW: when on, choosing a preset plays a demo riff through it
    addAndMakeVisible (previewButton);
    previewButton.setClickingTogglesState (true);
    previewButton.setToggleState (true, juce::dontSendNotification);
    previewButton.setTooltip ("Play a demo bass riff through the amp whenever you pick a preset");
    previewButton.onClick = [this]
    {
        if (previewButton.getToggleState())
            audioProcessor.playDemo();
        else
            audioProcessor.stopDemo();
    };

    addAndMakeVisible (tunerButton);
    tunerButton.setClickingTogglesState (true);
    tunerButton.onClick = [this]
    {
        const bool on = tunerButton.getToggleState();
        audioProcessor.tunerActive = on;
        tunerPanel.setVisible (on);
    };

    // AMP / LEARN tabs
    for (auto* b : { &ampTab, &learnTab })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (301);
        addAndMakeVisible (*b);
    }
    ampTab.setToggleState (true, juce::dontSendNotification);
    ampTab.onClick   = [this] { learnPanel.setVisible (false); };
    learnTab.onClick = [this] { learnPanel.setVisible (true); };

    addChildComponent (learnPanel);   // hidden until the LEARN tab is chosen
    addChildComponent (tunerPanel);   // hidden until the TUNER button is pressed (drawn on top)

    setSize (1038, 700);
    startTimerHz (20);
}

DBassAudioProcessorEditor::~DBassAudioProcessorEditor()
{
    stopTimer();
    audioProcessor.tunerActive = false;
    setLookAndFeel (nullptr);
}

void DBassAudioProcessorEditor::addKnob (Knob& k, const juce::String& textStr, const char* paramId,
                                         const juce::String& suffix)
{
    auto* param = audioProcessor.apvts.getParameter (paramId);

    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                  juce::MathConstants<float>::pi * 2.75f, true);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 18);
    k.slider.setTextValueSuffix (suffix);
    k.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    addAndMakeVisible (k.slider);

    // screen-printed name in black ink on the gold panel
    k.label.setText (textStr, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, Retro::ink);
    k.label.setFont (juce::FontOptions (12.0f, juce::Font::bold).withKerningFactor (0.10f));
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, paramId, k.slider);
}

void DBassAudioProcessorEditor::addPower (juce::ToggleButton& b, std::unique_ptr<ButtonAtt>& a, const char* paramId)
{
    addAndMakeVisible (b);
    a = std::make_unique<ButtonAtt> (audioProcessor.apvts, paramId, b);
}

// Dim the controls of any module that's switched off, keep the IR name current
void DBassAudioProcessorEditor::timerCallback()
{
    auto setGroup = [] (bool on, std::initializer_list<Knob*> knobs)
    {
        for (auto* k : knobs)
        {
            k->slider.setAlpha (on ? 1.0f : 0.45f);
            k->label.setAlpha  (on ? 1.0f : 0.45f);
        }
    };

    setGroup (compPower.getToggleState(),   { &threshKnob, &ratioKnob, &makeupKnob });
    setGroup (wahPower.getToggleState(),    { &wahPosKnob, &wahAutoKnob, &wahResKnob });
    setGroup (drivePower.getToggleState(),  { &driveKnob, &blendKnob });
    setGroup (tonePower.getToggleState(),   { &bassKnob, &midKnob, &midFreqKnob, &trebleKnob });
    setGroup (cabPower.getToggleState(),    { &cabLowKnob, &cabHighKnob });
    setGroup (reverbPower.getToggleState(), { &sizeKnob, &dampKnob, &mixKnob });

    const float cabAlpha = cabPower.getToggleState() ? 1.0f : 0.45f;
    cabBox.setAlpha (cabAlpha);
    loadIrButton.setAlpha (cabAlpha);
    irLabel.setAlpha (cabAlpha);

    const auto irName = audioProcessor.getIRName();
    if (irLabel.getText() != irName)
        irLabel.setText (irName, juce::dontSendNotification);
}

//==============================================================================
void DBassAudioProcessorEditor::chooseIR()
{
    irChooser = std::make_unique<juce::FileChooser> ("Choose a cabinet impulse response (.wav)",
                                                     juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                     "*.wav;*.aif;*.aiff;*.flac");

    juce::Component::SafePointer<DBassAudioProcessorEditor> safeThis (this);

    irChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                            [safeThis] (const juce::FileChooser& fc)
                            {
                                if (safeThis == nullptr)
                                    return;

                                const auto file = fc.getResult();
                                if (file.existsAsFile())
                                    safeThis->audioProcessor.loadIR (file);
                            });
}

//==============================================================================
void DBassAudioProcessorEditor::refreshPresetList (const juce::String& selectName)
{
    presetBox.clear (juce::dontSendNotification);

    // factory presets: ids 1..N, grouped
    juce::String lastGroup;
    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
    {
        const auto group = audioProcessor.getProgramGroup (i);
        if (group != lastGroup)
        {
            if (lastGroup.isNotEmpty())
                presetBox.addSeparator();
            presetBox.addSectionHeading (group);
            lastGroup = group;
        }
        presetBox.addItem (audioProcessor.getProgramName (i), i + 1);
    }

    // user presets: ids 101+
    userPresetFiles = audioProcessor.getUserPresetFiles();
    if (userPresetFiles.size() > 0)
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("My Presets");
        for (int i = 0; i < userPresetFiles.size(); ++i)
            presetBox.addItem (userPresetFiles[i].getFileNameWithoutExtension(), 101 + i);
    }

    if (selectName.isNotEmpty())
        for (int i = 0; i < userPresetFiles.size(); ++i)
            if (userPresetFiles[i].getFileNameWithoutExtension() == selectName)
                presetBox.setSelectedId (101 + i, juce::dontSendNotification);
}

void DBassAudioProcessorEditor::presetChosen()
{
    const int id = presetBox.getSelectedId();

    if (id >= 1 && id <= audioProcessor.getNumPrograms())
        audioProcessor.setCurrentProgram (id - 1);
    else if (id >= 101 && id - 101 < userPresetFiles.size())
        audioProcessor.loadUserPreset (userPresetFiles[id - 101]);
    else
        return;

    // play the demo riff through the new settings so you can hear the preset
    if (previewButton.getToggleState())
        audioProcessor.playDemo();
}

void DBassAudioProcessorEditor::stepPreset (int delta)
{
    juce::Array<int> ids;
    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        ids.add (i + 1);
    for (int i = 0; i < userPresetFiles.size(); ++i)
        ids.add (101 + i);

    if (ids.isEmpty())
        return;

    int index = ids.indexOf (presetBox.getSelectedId());
    index = index < 0 ? (delta > 0 ? 0 : ids.size() - 1)
                      : (index + delta + ids.size()) % ids.size();

    presetBox.setSelectedId (ids[index], juce::sendNotificationSync);
}

void DBassAudioProcessorEditor::askToSavePreset()
{
    auto* aw = new juce::AlertWindow ("Save preset", "Give your preset a name:",
                                      juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("name", "", "");
    aw->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<DBassAudioProcessorEditor> safeThis (this);

    aw->enterModalState (true,
        juce::ModalCallbackFunction::create ([safeThis, aw] (int result)
        {
            if (result != 1 || safeThis == nullptr)
                return;

            const auto name = aw->getTextEditorContents ("name").trim();
            if (name.isEmpty())
                return;

            if (safeThis->audioProcessor.saveUserPreset (name))
                safeThis->refreshPresetList (juce::File::createLegalFileName (name));
        }),
        true);
}

//==============================================================================
void DBassAudioProcessorEditor::paint (juce::Graphics& g)
{
    // black tolex covering the whole cabinet
    g.setTiledImageFill (tolexTile, 0, 0, 1.0f);
    g.fillAll();

    // white piping around the faceplate
    const auto plateF = plate.toFloat();
    g.setColour (Retro::black);
    g.drawRoundedRectangle (plateF.expanded (4.5f), 7.0f, 3.0f);
    g.setColour (Retro::cream);
    g.drawRoundedRectangle (plateF.expanded (2.0f), 6.0f, 2.2f);

    // brushed gold faceplate
    g.setFillType (juce::FillType (faceplateImage, juce::AffineTransform::translation ((float) plate.getX(), (float) plate.getY())));
    g.fillRoundedRectangle (plateF, 5.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (plateF.reduced (0.5f), 5.0f, 1.2f);

    // corner screws
    for (auto p : { juce::Point<float> (plateF.getX() + 11.0f, plateF.getY() + 11.0f),
                    juce::Point<float> (plateF.getRight() - 11.0f, plateF.getY() + 11.0f),
                    juce::Point<float> (plateF.getX() + 11.0f, plateF.getBottom() - 11.0f),
                    juce::Point<float> (plateF.getRight() - 11.0f, plateF.getBottom() - 11.0f) })
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2f2f2), p.x - 4.5f, p.y - 4.5f,
                                                 juce::Colour (0xff6c6c6c), p.x + 4.5f, p.y + 4.5f, false));
        g.fillEllipse (p.x - 4.5f, p.y - 4.5f, 9.0f, 9.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawLine (p.x - 3.0f, p.y + 1.0f, p.x + 3.0f, p.y - 1.0f, 1.3f);
    }

    // logo: white script on the tolex
    const juce::Font logoFont (juce::FontOptions ("Segoe Script", 34.0f, juce::Font::bold));
    g.setFont (logoFont);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawText ("DBass", 50, 12, 200, 44, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white);
    g.drawText ("DBass", 48, 10, 200, 44, juce::Justification::centredLeft);

    // meter captions on the tolex
    g.setColour (Retro::goldLight);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold).withKerningFactor (0.12f));
    g.drawText ("IN",  6, 70, 28, 14, juce::Justification::centred);
    g.drawText ("OUT", getWidth() - 34, 70, 28, 14, juce::Justification::centred);

    // screen-printed section boxes
    for (const auto& c : cards)
    {
        auto r = c.bounds.toFloat();
        g.setColour (Retro::ink.withAlpha (0.85f));
        g.drawRoundedRectangle (r.reduced (0.8f), 4.0f, 1.6f);

        g.setFont (juce::FontOptions (12.0f, juce::Font::bold).withKerningFactor (0.20f));
        g.drawText (c.title, c.bounds.getX() + 14, c.bounds.getY() + 7, 170, 18, juce::Justification::centredLeft);

        g.fillRect (c.bounds.getX() + 1, c.bounds.getY() + 31, c.bounds.getWidth() - 2, 1);
    }
}

void DBassAudioProcessorEditor::resized()
{
    const int W = getWidth(), H = getHeight();

    // faceplate (images are regenerated when the size changes)
    plate = { 40, 66, W - 80, H - 66 - 10 };
    faceplateImage = makeFaceplate (plate.getWidth(), plate.getHeight());

    // header controls (on the tolex)
    ampTab.setBounds   (200, 16, 60, 30);
    learnTab.setBounds (264, 16, 70, 30);
    saveButton.setBounds  (W - 52 - 72, 16, 72, 30);
    tunerButton.setBounds (W - 52 - 72 - 8 - 78, 16, 78, 30);
    prevButton.setBounds  (W / 2 - 150 - 6 - 32 + 40, 16, 32, 30);
    presetBox.setBounds   (W / 2 - 150 + 40, 16, 260, 30);
    nextButton.setBounds  (W / 2 - 150 + 40 + 260 + 6, 16, 32, 30);
    previewButton.setBounds (W / 2 - 150 + 40 + 260 + 6 + 32 + 10, 16, 84, 30);

    // LED meters on the tolex at the sides
    inMeter.setBounds  (10, 90, 18, H - 90 - 24);
    outMeter.setBounds (W - 28, 90, 18, H - 90 - 24);

    // 8-column grid for the modules, 3 rows
    const int gap = 10;
    const int contentX = 62, contentW = W - 2 * contentX;
    const int cw = (contentW - 7 * gap) / 8;
    const int rowH = 190;
    const int row1 = 86, row2 = row1 + rowH + gap, row3 = row2 + rowH + gap;

    auto colX = [&] (int col) { return contentX + col * (cw + gap); };
    auto span = [&] (int n)   { return n * cw + (n - 1) * gap; };

    cards.clear();
    auto addCard = [&] (const juce::String& title, int col, int n, int rowY)
    {
        cards.push_back ({ title, { colX (col), rowY, span (n), rowH } });
    };

    addCard ("INPUT",      0, 2, row1);
    addCard ("COMPRESSOR", 2, 3, row1);
    addCard ("WAH",        5, 3, row1);
    addCard ("PREAMP",     0, 2, row2);
    addCard ("TONE",       2, 4, row2);
    addCard ("LEVEL",      6, 2, row2);
    addCard ("CABINET",    0, 3, row3);
    addCard ("REVERB",     3, 3, row3);
    addCard ("OUTPUT",     6, 2, row3);

    auto place = [&] (Knob& k, int col, int rowY, int nCols = 1)
    {
        juce::Rectangle<int> cell (colX (col), rowY + 34, span (nCols), rowH - 34 - 6);
        k.label.setBounds (cell.removeFromBottom (18));
        k.slider.setBounds (cell);
    };

    place (gainKnob,   0, row1);
    place (gateKnob,   1, row1);
    place (threshKnob, 2, row1);
    place (ratioKnob,  3, row1);
    place (makeupKnob, 4, row1);
    place (wahPosKnob,  5, row1);
    place (wahAutoKnob, 6, row1);
    place (wahResKnob,  7, row1);

    place (driveKnob,   0, row2);
    place (blendKnob,   1, row2);
    place (bassKnob,    2, row2);
    place (midKnob,     3, row2);
    place (midFreqKnob, 4, row2);
    place (trebleKnob,  5, row2);
    vuMeter.setBounds (colX (6) + 8, row2 + 42, span (2) - 16, rowH - 42 - 12);

    // cabinet card: selector column + two knobs
    {
        const int x = colX (0) + 10, w = cw - 20;
        cabBox.setBounds (x, row3 + 46, w, 28);
        loadIrButton.setBounds (x, row3 + 82, w, 28);
        irLabel.setBounds (x - 4, row3 + 116, w + 8, 34);
    }
    place (cabLowKnob,  1, row3);
    place (cabHighKnob, 2, row3);

    place (sizeKnob, 3, row3);
    place (dampKnob, 4, row3);
    place (mixKnob,  5, row3);

    place (masterKnob, 6, row3, 2);

    // pilot lamps in the section headers
    auto power = [&] (juce::ToggleButton& b, int col, int n, int rowY)
    {
        b.setBounds (colX (col) + span (n) - 14 - 12 - 16, rowY + 16 - 16, 32, 32);   // 32px so the glow has room
    };
    power (compPower,   2, 3, row1);
    power (wahPower,    5, 3, row1);
    power (drivePower,  0, 2, row2);
    power (tonePower,   2, 4, row2);
    power (cabPower,    0, 3, row3);
    power (reverbPower, 3, 3, row3);

    // tuner and learn tab cover everything below the header
    tunerPanel.setBounds (0, 63, W, H - 63);
    learnPanel.setBounds (0, 63, W, H - 63);
}
