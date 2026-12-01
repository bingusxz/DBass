#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"

//==============================================================================
// LEARN tab: interactive bass fretboard with scales, modes and arpeggios.
// Click any fret to hear that note; PLAY plays the whole pattern up and down.
class LearnPanel : public juce::Component, private juce::Timer
{
public:
    explicit LearnPanel (DBassAudioProcessor& p) : processor (p)
    {
        setOpaque (true);

        rootBox.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
        rootBox.setSelectedId (rootPc + 1, juce::dontSendNotification);
        rootBox.onChange = [this] { rootPc = rootBox.getSelectedId() - 1; repaint(); };
        addAndMakeVisible (rootBox);

        setupToggle (scalesBtn, 201, true,  [this] { mode = 0; rebuildPatternList(); });
        setupToggle (arpsBtn,   201, false, [this] { mode = 1; rebuildPatternList(); });

        patternBox.onChange = [this] { patternIndex = juce::jmax (0, patternBox.getSelectedId() - 1); repaint(); };
        addAndMakeVisible (patternBox);

        setupToggle (notesBtn,   202, true,  [this] { showDegrees = false; repaint(); });
        setupToggle (degreesBtn, 202, false, [this] { showDegrees = true;  repaint(); });

        setupToggle (strings4Btn, 203, true,  [this] { fiveString = false; resized(); repaint(); });
        setupToggle (strings5Btn, 203, false, [this] { fiveString = true;  resized(); repaint(); });

        addAndMakeVisible (playBtn);
        addAndMakeVisible (stopBtn);
        playBtn.onClick = [this] { playPattern(); };
        stopBtn.onClick = [this] { processor.stopPractice(); };

        bpmSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        bpmSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
        bpmSlider.setRange (40.0, 180.0, 1.0);
        bpmSlider.setValue (90.0);
        bpmSlider.setTextValueSuffix (" BPM");
        bpmSlider.setColour (juce::Slider::thumbColourId, Theme::accent);
        bpmSlider.setColour (juce::Slider::trackColourId, Theme::accent);
        bpmSlider.setColour (juce::Slider::backgroundColourId, Theme::track);
        addAndMakeVisible (bpmSlider);

        rebuildPatternList();
        startTimerHz (30);
    }

    ~LearnPanel() override
    {
        stopTimer();
        processor.stopPractice();
    }

    void visibilityChanged() override
    {
        if (! isVisible())
            processor.stopPractice();
    }

    //==============================================================================
    void resized() override
    {
        const int w = getWidth();

        rootBox.setBounds     (24, 12, 80, 28);
        scalesBtn.setBounds   (112, 12, 84, 28);
        arpsBtn.setBounds     (200, 12, 110, 28);
        patternBox.setBounds  (322, 12, 230, 28);
        notesBtn.setBounds    (572, 12, 70, 28);
        degreesBtn.setBounds  (646, 12, 90, 28);
        strings4Btn.setBounds (756, 12, 64, 28);
        strings5Btn.setBounds (824, 12, 64, 28);
        // PLAY / STOP sit on the second row next to the tempo slider (no overlap with the top row)
        bpmSlider.setBounds   (w - 24 - 260, 48, 260, 24);
        stopBtn.setBounds     (w - 24 - 260 - 10 - 60, 46, 60, 28);
        playBtn.setBounds     (w - 24 - 260 - 10 - 60 - 6 - 96, 46, 96, 28);

        // fretboard geometry
        const int numStrings = fiveString ? 5 : 4;
        boardX = 40;
        boardY = 84;
        boardW = w - 80;
        stringGap = 44;
        boardH = (numStrings - 1) * stringGap + 70;
        nutX = (float) boardX + 90.0f;
        endX = (float) (boardX + boardW) - 30.0f;
        infoY = boardY + boardH + 44;
    }

    //==============================================================================
    void paint (juce::Graphics& g) override
    {
        g.fillAll (Theme::bg);

        const auto& pat = currentPattern();

        // fretboard backdrop
        const juce::Rectangle<float> board ((float) boardX, (float) boardY, (float) boardW, (float) boardH);
        g.setColour (Theme::card);
        g.fillRoundedRectangle (board, 10.0f);
        g.setColour (Theme::cardEdge);
        g.drawRoundedRectangle (board.reduced (0.5f), 10.0f, 1.0f);

        const int numStrings = fiveString ? 5 : 4;
        const float topY = stringY (0), botY = stringY (numStrings - 1);

        // inlay markers
        g.setColour (Theme::cardEdge.brighter (0.25f));
        for (int f : { 3, 5, 7, 9, 15 })
            g.fillEllipse (fretCentreX (f) - 6.0f, (topY + botY) * 0.5f - 6.0f, 12.0f, 12.0f);
        g.fillEllipse (fretCentreX (12) - 6.0f, (topY + botY) * 0.5f - 6.0f - 22.0f, 12.0f, 12.0f);
        g.fillEllipse (fretCentreX (12) - 6.0f, (topY + botY) * 0.5f - 6.0f + 22.0f, 12.0f, 12.0f);

        // frets and nut
        g.setColour (Theme::dim.withAlpha (0.6f));
        for (int f = 1; f <= 15; ++f)
            g.drawLine (fretX (f), topY - 14.0f, fretX (f), botY + 14.0f, 1.5f);
        g.setColour (Theme::text);
        g.drawLine (nutX, topY - 14.0f, nutX, botY + 14.0f, 4.0f);

        // strings (thicker towards the bottom)
        for (int s = 0; s < numStrings; ++s)
        {
            g.setColour (Theme::dim.withAlpha (0.8f));
            g.drawLine (nutX - 40.0f, stringY (s), endX, stringY (s), 1.0f + 0.6f * (float) s);
        }

        // fret numbers
        g.setColour (Theme::dim);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        for (int f : { 3, 5, 7, 9, 12, 15 })
            g.drawText (juce::String (f), juce::Rectangle<float> (30.0f, 14.0f).withCentre ({ fretCentreX (f), (float) (boardY + boardH + 12) }),
                        juce::Justification::centred);

        // notes of the current pattern
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        for (int s = 0; s < numStrings; ++s)
        {
            for (int f = 0; f <= 15; ++f)
            {
                const int midi = openStrings()[(size_t) s] + f;
                const int interval = ((midi % 12) - rootPc + 12) % 12;
                const bool isPlaying = (s == playingString && f == playingFret);   // the one spot being played
                if (! contains (pat.intervals, interval) && ! isPlaying)
                    continue;

                const juce::Point<float> c (dotX (f), stringY (s));
                const bool isRoot = interval == 0;

                if (isPlaying)
                {
                    g.setColour (Theme::ledGreen.withAlpha (0.35f));
                    g.fillEllipse (c.x - 21.0f, c.y - 21.0f, 42.0f, 42.0f);
                }

                g.setColour (isPlaying ? Theme::ledGreen : isRoot ? Theme::accent : juce::Colour (0xff343841));
                g.fillEllipse (c.x - 14.0f, c.y - 14.0f, 28.0f, 28.0f);
                g.setColour (isRoot ? juce::Colours::transparentBlack : Theme::text.withAlpha (0.6f));
                g.drawEllipse (c.x - 14.0f, c.y - 14.0f, 28.0f, 28.0f, 1.0f);

                g.setColour (isPlaying || isRoot ? juce::Colour (0xff101010) : Theme::text);
                g.drawText (showDegrees ? degreeNames()[interval] : noteNames()[midi % 12],
                            juce::Rectangle<float> (28.0f, 28.0f).withCentre (c), juce::Justification::centred);
            }
        }

        // string names
        g.setColour (Theme::dim);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        const char* labels[5] = { "G", "D", "A", "E", "B" };
        for (int s = 0; s < numStrings; ++s)
            g.drawText (labels[s], boardX + 8, (int) stringY (s) - 10, 24, 20, juce::Justification::centred);

        g.setColour (Theme::dim);
        g.setFont (juce::FontOptions (11.5f));
        g.drawText ("Orange = root note.  Click any note on the fretboard to hear it.",
                    boardX, boardY + boardH + 26, boardW, 16, juce::Justification::centredLeft);

        // info cards
        const int gap = 12;
        const int cardH = getHeight() - infoY - 16;
        const int w1 = 270, w2 = 270;
        const int w3 = boardW - w1 - w2 - 2 * gap;

        drawCard (g, { boardX, infoY, w1, cardH }, "NOTES IN THIS " + juce::String (mode == 0 ? "SCALE" : "CHORD"),
                  noteListText (pat) + "\n\nDegrees:  " + degreeListText (pat));

        drawCard (g, { boardX + w1 + gap, infoY, w2, cardH }, "FORMULA", juce::String (pat.formula));

        drawCard (g, { boardX + w1 + w2 + 2 * gap, infoY, w3, cardH }, "HOW BASS PLAYERS USE IT", juce::String (pat.tip));
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int numStrings = fiveString ? 5 : 4;
        const auto p = e.position;

        for (int s = 0; s < numStrings; ++s)
            for (int f = 0; f <= 15; ++f)
                if (p.getDistanceFrom ({ dotX (f), stringY (s) }) < 16.0f)
                {
                    forcedString = s;
                    forcedFret = f;
                    playingNote = -1;      // make the next timer tick re-evaluate the position
                    processor.playPractice ({ openStrings()[(size_t) s] + f }, 120.0f);
                    return;
                }
    }

private:
    // Light up PLAY while a sequence is sounding and track the current note on the fretboard
    void timerCallback() override
    {
        const bool playing = processor.isPracticePlaying();
        const int note = playing ? processor.getPracticeNote() : -1;

        if (playing != playingNow)
        {
            playingNow = playing;
            playBtn.setToggleState (playing, juce::dontSendNotification);
            playBtn.setButtonText (playing ? "PLAYING" : "PLAY");
        }

        if (note != playingNote)
        {
            playingNote = note;
            playingString = playingFret = -1;

            if (note >= 0)
            {
                const int numStrings = fiveString ? 5 : 4;

                if (forcedString >= 0 && forcedString < numStrings
                    && openStrings()[(size_t) forcedString] + forcedFret == note)
                {
                    // you clicked this exact fret
                    playingString = forcedString;
                    playingFret = forcedFret;
                }
                else
                {
                    // otherwise show just one spot: the lowest fret where the note can be played
                    for (int s = 0; s < numStrings; ++s)
                    {
                        const int f = note - openStrings()[(size_t) s];
                        if (f >= 0 && f <= 15 && (playingFret < 0 || f < playingFret))
                        {
                            playingFret = f;
                            playingString = s;
                        }
                    }
                }
            }

            repaint();
        }
    }

    //==============================================================================
    struct Pattern
    {
        juce::String name;
        std::vector<int> intervals;
        const char* formula;
        const char* tip;
    };

    static const std::vector<Pattern>& scalePatterns()
    {
        static const std::vector<Pattern> p =
        {
            { "Major (Ionian)", { 0, 2, 4, 5, 7, 9, 11 },
              "Whole, Whole, Half, Whole, Whole, Whole, Half\n(W W H W W W H)",
              "The foundation of Western music. Most pop and rock bass lines live here. Learn where the root, 3rd and 5th sit first, and you can play along with almost any song in that key." },
            { "Natural Minor (Aeolian)", { 0, 2, 3, 5, 7, 8, 10 },
              "W H W W H W W",
              "The sad, serious sibling of major. It uses the same notes as the major scale that starts a minor 3rd above (C major = A minor). Rock ballads, metal and pop minor-key songs." },
            { "Major Pentatonic", { 0, 2, 4, 7, 9 },
              "1  2  3  5  6\n(major scale without the 4th and 7th)",
              "Five notes that never clash. Great for Motown, country and classic-rock grooves, and for fills that always sound right." },
            { "Minor Pentatonic", { 0, 3, 5, 7, 10 },
              "1  b3  4  5  b7",
              "The rock and blues workhorse. If you only learn one scale for bass, learn this one. Most riffs and walking lines are built from it." },
            { "Blues", { 0, 3, 5, 6, 7, 10 },
              "Minor pentatonic + the b5 \"blue note\"",
              "Add the b5 as a quick passing note between the 4th and 5th for that bluesy slide. Don't rest on it." },
            { "Dorian", { 0, 2, 3, 5, 7, 9, 10 },
              "Natural minor with a raised 6th",
              "The funky minor sound. Funk, soul and Chili Peppers-style lines love Dorian over minor 7 chords." },
            { "Mixolydian", { 0, 2, 4, 5, 7, 9, 10 },
              "Major scale with a flat 7th",
              "The dominant 7 sound. Use it over 12-bar blues and rock songs built on dominant chords (A7, E7)." },
            { "Phrygian", { 0, 1, 3, 5, 7, 8, 10 },
              "Natural minor with a flat 2nd",
              "Dark and heavy. The flat 2nd gives metal and Spanish flavour. Great for riffs that sit on one low note." },
            { "Lydian", { 0, 2, 4, 6, 7, 9, 11 },
              "Major scale with a raised 4th",
              "Dreamy and floating. Often used in film music and some progressive rock." },
            { "Locrian", { 0, 1, 3, 5, 6, 8, 10 },
              "Natural minor with b2 and b5",
              "Unstable and rarely used. Mostly heard over half-diminished chords." },
            { "Harmonic Minor", { 0, 2, 3, 5, 7, 8, 11 },
              "Natural minor with a raised 7th",
              "Dramatic classical and metal sound with that exotic jump between the b6 and the 7." },
        };
        return p;
    }

    static const std::vector<Pattern>& arpeggioPatterns()
    {
        static const std::vector<Pattern> p =
        {
            { "Major triad", { 0, 4, 7 }, "Root  3  5",
              "The happy chord: root, major third, fifth. When the chart says C, G or A, outline it with these three notes. Root-5 alone is always safe." },
            { "Minor triad", { 0, 3, 7 }, "Root  b3  5",
              "Same as major but with a flat third. That one note flips the mood from happy to sad. Play the 3rd to tell the listener major or minor." },
            { "Dominant 7", { 0, 4, 7, 10 }, "Root  3  5  b7",
              "Bluesy and unresolved. The default chord in blues, funk and R&B. The b7 makes it want to move to the next chord." },
            { "Major 7", { 0, 4, 7, 11 }, "Root  3  5  7",
              "Smooth and dreamy. Common in soul, pop and jazz ballads." },
            { "Minor 7", { 0, 3, 7, 10 }, "Root  b3  5  b7",
              "Smooth and soulful. Everywhere in funk, Motown and jazz. Pair it with the Dorian scale." },
            { "Diminished", { 0, 3, 6 }, "Root  b3  b5",
              "Tense and unstable. Used as a passing chord that leads somewhere else." },
            { "Half-diminished (m7b5)", { 0, 3, 6, 10 }, "Root  b3  b5  b7",
              "Dark, jazzy tension. Common in minor ii-V-i progressions." },
            { "Diminished 7", { 0, 3, 6, 9 }, "Root  b3  b5  bb7",
              "Very tense. Every note is a minor third apart, so it repeats every 3 frets." },
            { "Augmented", { 0, 4, 8 }, "Root  3  #5",
              "Eerie and floating. Rare, but great for a dramatic moment." },
            { "Suspended 2 (sus2)", { 0, 2, 7 }, "Root  2  5",
              "Open and neutral because there's no 3rd. Works over both major and minor." },
            { "Suspended 4 (sus4)", { 0, 5, 7 }, "Root  4  5",
              "Wants to resolve down to the 3rd. Classic rock and pop trick." },
            { "Power chord (root + 5th)", { 0, 7 }, "Root  5",
              "The two-note foundation of rock and metal. Root and fifth is also the safest bass line under almost any chord." },
        };
        return p;
    }

    static const char* const* noteNames()
    {
        static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return n;
    }

    static const char* const* degreeNames()
    {
        static const char* d[12] = { "R", "b2", "2", "b3", "3", "4", "b5", "5", "b6", "6", "b7", "7" };
        return d;
    }

    // top string first: G D A E B   (MIDI: G2 = 43, D2 = 38, A1 = 33, E1 = 28, B0 = 23)
    static const std::array<int, 5>& openStrings()
    {
        static const std::array<int, 5> s { 43, 38, 33, 28, 23 };
        return s;
    }

    static bool contains (const std::vector<int>& v, int x)
    {
        return std::find (v.begin(), v.end(), x) != v.end();
    }

    const Pattern& currentPattern() const
    {
        const auto& list = mode == 0 ? scalePatterns() : arpeggioPatterns();
        return list[(size_t) juce::jlimit (0, (int) list.size() - 1, patternIndex)];
    }

    juce::String noteListText (const Pattern& pat) const
    {
        juce::StringArray out;
        for (int iv : pat.intervals)
            out.add (noteNames()[(rootPc + iv) % 12]);
        return out.joinIntoString ("   ");
    }

    juce::String degreeListText (const Pattern& pat) const
    {
        juce::StringArray out;
        for (int iv : pat.intervals)
            out.add (degreeNames()[iv]);
        return out.joinIntoString ("   ");
    }

    void drawCard (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, const juce::String& body)
    {
        g.setColour (Theme::card);
        g.fillRoundedRectangle (r.toFloat(), 9.0f);
        g.setColour (Theme::cardEdge);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 9.0f, 1.0f);

        g.setColour (Theme::dim);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold).withKerningFactor (0.14f));
        g.drawText (title, r.getX() + 14, r.getY() + 8, r.getWidth() - 28, 18, juce::Justification::centredLeft);

        g.setColour (Theme::text);
        g.setFont (juce::FontOptions (14.0f));
        g.drawFittedText (body, r.reduced (14, 0).withTrimmedTop (34).withTrimmedBottom (10),
                          juce::Justification::topLeft, 12);
    }

    //==============================================================================
    float fretX (int fret) const
    {
        const float span = 1.0f - std::pow (2.0f, -15.0f / 12.0f);
        return nutX + (endX - nutX) * (1.0f - std::pow (2.0f, -(float) fret / 12.0f)) / span;
    }

    float fretCentreX (int fret) const { return 0.5f * (fretX (fret - 1) + fretX (fret)); }

    // x position of the note dot: open strings sit just left of the nut
    float dotX (int fret) const { return fret == 0 ? nutX - 24.0f : fretCentreX (fret); }

    float stringY (int s) const { return (float) boardY + 35.0f + (float) s * (float) stringGap; }

    void setupToggle (juce::TextButton& b, int group, bool on, std::function<void()> onClick)
    {
        b.setClickingTogglesState (true);
        b.setRadioGroupId (group);
        b.setToggleState (on, juce::dontSendNotification);
        b.onClick = std::move (onClick);
        addAndMakeVisible (b);
    }

    void rebuildPatternList()
    {
        patternBox.clear (juce::dontSendNotification);

        const auto& list = mode == 0 ? scalePatterns() : arpeggioPatterns();
        for (size_t i = 0; i < list.size(); ++i)
            patternBox.addItem (list[i].name, (int) i + 1);

        patternBox.setSelectedId (1, juce::dontSendNotification);
        patternIndex = 0;
        repaint();
    }

    // up one octave then back down, starting on the lowest root that fits a bass (E1..D#2)
    void playPattern()
    {
        const auto& pat = currentPattern();
        const int rootMidi = 28 + ((rootPc - 4 + 12) % 12);
        forcedString = -1;                 // pattern playback picks the positions itself
        playingNote = -1;

        std::vector<int> seq;
        for (int iv : pat.intervals)
            seq.push_back (rootMidi + iv);
        seq.push_back (rootMidi + 12);
        for (int i = (int) pat.intervals.size() - 1; i >= 0; --i)
            seq.push_back (rootMidi + pat.intervals[(size_t) i]);

        processor.playPractice (seq, (float) bpmSlider.getValue());
    }

    //==============================================================================
    DBassAudioProcessor& processor;

    juce::ComboBox rootBox, patternBox;
    juce::TextButton scalesBtn { "SCALES" }, arpsBtn { "ARPEGGIOS" },
                     notesBtn { "NOTES" }, degreesBtn { "DEGREES" },
                     strings4Btn { "4 STR" }, strings5Btn { "5 STR" },
                     playBtn { "PLAY" }, stopBtn { "STOP" };
    juce::Slider bpmSlider;

    int  rootPc = 4;            // E
    int  mode = 0;              // 0 = scales, 1 = arpeggios
    int  patternIndex = 0;
    bool showDegrees = false;
    bool fiveString = false;
    bool playingNow = false;
    int  playingNote = -1;
    int  playingString = -1, playingFret = -1;   // the single spot that glows
    int  forcedString = -1, forcedFret = -1;     // spot you clicked

    int boardX = 40, boardY = 84, boardW = 900, boardH = 200, stringGap = 44, infoY = 340;
    float nutX = 130.0f, endX = 900.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LearnPanel)
};
