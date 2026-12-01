#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace Theme;

//==============================================================================
DBassLookAndFeel::DBassLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff14161a));
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, cardEdge);
    setColour (juce::ComboBox::arrowColourId, dim);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff14161a));
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::headerTextColourId, accent);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, text);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, text);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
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
    return juce::Font (juce::FontOptions (12.5f));
}

void DBassLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float startAngle, float endAngle,
                                         juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (8.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float trackR = radius - 2.0f;

    const bool enabled = slider.isEnabled();
    const float alpha = enabled ? 1.0f : 0.5f;

    // background track
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, trackR, trackR, 0.0f, startAngle, endAngle, true);
    g.setColour (Theme::track);
    g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // value arc (bipolar knobs light up from the centre)
    const bool bipolar = slider.getMinimum() < 0.0 && std::abs (slider.getMinimum() + slider.getMaximum()) < 1.0e-6;
    float from = startAngle, to = angle;
    if (bipolar)
    {
        const float mid = startAngle + 0.5f * (endAngle - startAngle);
        from = juce::jmin (mid, angle);
        to   = juce::jmax (mid, angle);
    }

    if (to - from > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, trackR, trackR, 0.0f, from, to, true);
        g.setColour (accent.withAlpha (0.22f * alpha));
        g.strokePath (value, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent.withAlpha (alpha));
        g.strokePath (value, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // knob body
    const float bodyR = trackR - 9.0f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR + 3.0f, bodyR * 2.0f, bodyR * 2.0f);

    g.setGradientFill (juce::ColourGradient (knobTop, centre.x, centre.y - bodyR,
                                             knobBottom, centre.x, centre.y + bodyR, false));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // pointer
    const auto p1 = centre.getPointOnCircumference (bodyR * 0.40f, angle);
    const auto p2 = centre.getPointOnCircumference (bodyR * 0.88f, angle);
    g.setColour (text.withAlpha (alpha));
    g.drawLine (juce::Line<float> (p1, p2), 2.5f);
}

void DBassLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto area = b.getLocalBounds().toFloat();
    const auto c = area.getCentre();
    const float r = 7.0f;
    const bool on = b.getToggleState();

    if (on)
    {
        g.setColour (accent.withAlpha (0.25f));
        g.fillEllipse (c.x - r - 4.0f, c.y - r - 4.0f, (r + 4.0f) * 2.0f, (r + 4.0f) * 2.0f);
    }

    g.setColour (on ? accent : juce::Colour (0xff3a3d45));
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    g.setColour (highlighted ? text : dim);
    g.drawEllipse (c.x - r - 2.0f, c.y - r - 2.0f, (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f, 1.0f);
}

void DBassLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? juce::Colour (0xff2b2e35) : highlighted ? juce::Colour (0xff23262c) : juce::Colour (0xff1b1d22));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (cardEdge);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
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

        const bool lit = displayDb >= segDb - 1.0f;
        const bool peak = std::abs (peakDb - segDb) < (60.0f / (float) segments) * 0.5f + 0.01f
                          || (peakDb > segDb - 1.0f && peakDb <= segDb + 1.0f);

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

    // bezel
    g.setColour (juce::Colour (0xff0a0b0d));
    g.fillRoundedRectangle (area, 8.0f);
    g.setColour (cardEdge);
    g.drawRoundedRectangle (area, 8.0f, 1.5f);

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
DBassAudioProcessorEditor::DBassAudioProcessorEditor (DBassAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p),
      inMeter (p.inputPeak), outMeter (p.outputPeak), vuMeter (p.outputLevel)
{
    setLookAndFeel (&look);

    addKnob (gainKnob,    "GAIN",     ParamIDs::inputGain,     " dB");
    addKnob (gateKnob,    "GATE",     ParamIDs::gateThreshold, " dB");
    addKnob (threshKnob,  "THRESH",   ParamIDs::compThreshold, " dB");
    addKnob (ratioKnob,   "RATIO",    ParamIDs::compRatio,     " :1");
    addKnob (makeupKnob,  "MAKEUP",   ParamIDs::compMakeup,    " dB");
    addKnob (driveKnob,   "DRIVE",    ParamIDs::drive,         " %");
    addKnob (blendKnob,   "BLEND",    ParamIDs::blend,         " %");
    addKnob (bassKnob,    "BASS",     ParamIDs::bass,          " dB");
    addKnob (midKnob,     "MID",      ParamIDs::mid,           " dB");
    addKnob (midFreqKnob, "MID FREQ", ParamIDs::midFreq,       " Hz");
    addKnob (trebleKnob,  "TREBLE",   ParamIDs::treble,        " dB");
    addKnob (masterKnob,  "MASTER",   ParamIDs::master,        " dB");

    addPower (compPower,  compPowerAtt,  ParamIDs::compOn);
    addPower (drivePower, drivePowerAtt, ParamIDs::driveOn);
    addPower (tonePower,  tonePowerAtt,  ParamIDs::toneOn);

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

    setSize (940, 560);
    startTimerHz (20);
}

DBassAudioProcessorEditor::~DBassAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DBassAudioProcessorEditor::addKnob (Knob& k, const juce::String& textStr, const char* paramId,
                                         const juce::String& suffix)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                  juce::MathConstants<float>::pi * 2.75f, true);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
    k.slider.setTextValueSuffix (suffix);
    k.slider.setDoubleClickReturnValue (true, audioProcessor.apvts.getParameter (paramId)->convertFrom0to1 (
                                                  audioProcessor.apvts.getParameter (paramId)->getDefaultValue()));
    addAndMakeVisible (k.slider);

    k.label.setText (textStr, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, dim);
    k.label.setFont (juce::FontOptions (11.5f, juce::Font::bold).withKerningFactor (0.10f));
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, paramId, k.slider);
}

void DBassAudioProcessorEditor::addPower (juce::ToggleButton& b,
                                          std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& a,
                                          const char* paramId)
{
    addAndMakeVisible (b);
    a = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, paramId, b);
}

// Dim the knobs of any module that's switched off
void DBassAudioProcessorEditor::timerCallback()
{
    auto setGroup = [] (bool on, std::initializer_list<Knob*> knobs)
    {
        for (auto* k : knobs)
        {
            k->slider.setAlpha (on ? 1.0f : 0.35f);
            k->label.setAlpha  (on ? 1.0f : 0.35f);
        }
    };

    setGroup (compPower.getToggleState(),  { &threshKnob, &ratioKnob, &makeupKnob });
    setGroup (drivePower.getToggleState(), { &driveKnob, &blendKnob });
    setGroup (tonePower.getToggleState(),  { &bassKnob, &midKnob, &midFreqKnob, &trebleKnob });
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
    // background
    g.setGradientFill (juce::ColourGradient (bgTop, 0.0f, 0.0f, bg, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // header
    g.setColour (cardEdge);
    g.fillRect (0, 62, getWidth(), 1);

    g.setColour (text);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold).withKerningFactor (0.22f));
    g.drawText ("DBASS", 48, 12, 160, 30, juce::Justification::centredLeft);
    g.setColour (accent);
    g.fillRect (48, 44, 22, 2);

    // meter captions
    g.setColour (dim);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold).withKerningFactor (0.12f));
    g.drawText ("IN",  12, 70, 28, 14, juce::Justification::centred);
    g.drawText ("OUT", getWidth() - 40, 70, 28, 14, juce::Justification::centred);

    // module cards
    for (const auto& c : cards)
    {
        auto r = c.bounds.toFloat();
        g.setColour (card);
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (cardEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.0f);

        g.setColour (dim);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold).withKerningFactor (0.18f));
        g.drawText (c.title, c.bounds.getX() + 16, c.bounds.getY() + 8, 160, 18, juce::Justification::centredLeft);

        g.setColour (cardEdge);
        g.fillRect (c.bounds.getX() + 1, c.bounds.getY() + 32, c.bounds.getWidth() - 2, 1);
    }
}

void DBassAudioProcessorEditor::resized()
{
    const int W = getWidth();

    // header controls
    saveButton.setBounds (W - 48 - 72, 16, 72, 30);
    nextButton.setBounds (W / 2 + 150 + 6, 16, 32, 30);
    presetBox.setBounds  (W / 2 - 150, 16, 300, 30);
    prevButton.setBounds (W / 2 - 150 - 6 - 32, 16, 32, 30);

    // meters at the edges
    inMeter.setBounds  (16, 90, 20, 440);
    outMeter.setBounds (W - 36, 90, 20, 440);

    // 7-column grid for the modules
    const int gap = 12;
    const int contentX = 52, contentW = W - 2 * contentX;
    const int cw = (contentW - 6 * gap) / 7;
    const int rowH = 222;
    const int row1 = 74, row2 = row1 + rowH + gap;

    auto colX = [&] (int col) { return contentX + col * (cw + gap); };
    auto span = [&] (int n)   { return n * cw + (n - 1) * gap; };

    cards.clear();
    auto addCard = [&] (const juce::String& title, int col, int n, int rowY)
    {
        cards.push_back ({ title, { colX (col), rowY, span (n), rowH } });
    };

    addCard ("INPUT",      0, 2, row1);
    addCard ("COMPRESSOR", 2, 3, row1);
    addCard ("PREAMP",     5, 2, row1);
    addCard ("TONE",       0, 4, row2);
    addCard ("OUTPUT",     4, 3, row2);

    auto place = [&] (Knob& k, int col, int rowY)
    {
        juce::Rectangle<int> cell (colX (col), rowY + 36, cw, rowH - 36 - 8);
        k.label.setBounds (cell.removeFromBottom (20));
        k.slider.setBounds (cell);
    };

    place (gainKnob,   0, row1);
    place (gateKnob,   1, row1);
    place (threshKnob, 2, row1);
    place (ratioKnob,  3, row1);
    place (makeupKnob, 4, row1);
    place (driveKnob,  5, row1);
    place (blendKnob,  6, row1);

    place (bassKnob,    0, row2);
    place (midKnob,     1, row2);
    place (midFreqKnob, 2, row2);
    place (trebleKnob,  3, row2);
    place (masterKnob,  6, row2);

    vuMeter.setBounds (colX (4) + 6, row2 + 44, span (2) - 12, rowH - 44 - 14);

    // power switches in the card headers
    auto power = [&] (juce::ToggleButton& b, int col, int n, int rowY)
    {
        b.setBounds (colX (col) + span (n) - 16 - 22, rowY + 5, 22, 22);
    };
    power (compPower,  2, 3, row1);
    power (drivePower, 5, 2, row1);
    power (tonePower,  0, 4, row2);
}
