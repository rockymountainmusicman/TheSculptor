#pragma once

#include "PluginProcessor.h"
#include "Engraved.h"
#include "UserPresets.h"

// The marble block: the (shaped) impulse response, carved into the stone as a mirrored peak display.
class IrWaveView : public juce::Component
{
public:
    void setPeaks (std::vector<float> p) { peaks = std::move (p); repaint(); }
    void setMessage (const juce::String& m) { message = m; repaint(); }
    void paint (juce::Graphics&) override;

private:
    void drawMarble (juce::Graphics&);
    engraved::Still marble;
    engraved::SharedFonts fonts;
    std::vector<float> peaks;
    juce::String message;
};

class SculptorEditor : public juce::AudioProcessorEditor,
                       public juce::FileDragAndDropTarget,
                       private juce::ChangeListener
{
public:
    explicit SculptorEditor (SculptorProcessor&);
    ~SculptorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<SA> att;
    };
    struct Selector
    {
        juce::ComboBox box;
        juce::Label l;
        std::unique_ptr<CA> att;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void setupKnob (Knob&, const juce::String& id, const juce::String& title, const juce::String& suffix);
    void setupSelector (Selector&, const juce::String& id, const juce::String& title, const juce::StringArray& items);
    void chooseFile();
    void choosePair();
    void chooseFolder();
    void refreshList();
    void loadFile (const juce::File&);
    void refreshIrInfo();
    void layout();

    engraved::Look look { { engraved::colour::chalk, juce::Colour (0xffb9c1bd), juce::Colour (0xff5a626b), juce::Colour (0xffcdd2d3), 10, 0.035f } };   // slate knobs; must stay the first member

    SculptorProcessor& processor;

    juce::Component content;   // all controls live here and are scaled to the window size
    static constexpr int baseW = 900, baseH = 668;
    engraved::Still scene;
    juce::Typeface::Ptr nameFace;
    void drawStill (juce::Graphics&);

    IrWaveView wave;
    juce::Label info;
    juce::TextButton loadBtn { "Load IR" }, pairBtn { "Load L+R" }, folderBtn { "Folder..." }, clearBtn { "Clear" };
    juce::TextButton prevIr { "<" }, nextIr { ">" };
    juce::ComboBox listBox;
    juce::ToggleButton monoToggle { "Force mono IR" }, storeToggle { "Store IR in session" }, eqOn { "EQ on" };
    std::unique_ptr<ufx::PresetBar> presets;
    Selector eqPos, lowFreq, hiFreq, hiAttenFreq;
    Knob mix, attack, decay, gate, predelay, irStart, irLength, irSize, irLevel, output;
    Knob lowBoost, lowAtten, hiBoost, bandwidth, hiAtten, tube;

    std::unique_ptr<BA> aMono, aEqOn;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SculptorEditor)
};
