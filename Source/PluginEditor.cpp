#include "PluginEditor.h"

#include "NameFont.h"

using namespace engraved;
using namespace engraved::colour;

namespace
{
    constexpr float w = 900.0f, h = 668.0f, railY = 54.0f, cabTop = 214.0f, shelfTop = 614.0f;
    const juce::Rectangle<int> block (40, 72, 604, 132);        // the marble
    constexpr float rule1 = 300.0f, rule2 = 424.0f;             // between the three groups of controls
    const juce::Colour skin (0xffe3c3a4), marbleWhite (0xfff1efe8), shirt (0xff8fa2b2), apron (0xffb2968a);
}

//==============================================================================
void IrWaveView::drawMarble (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.fillAll (ink);
    g.setColour (marbleWhite);
    g.fillRect (b.reduced (2.5f));
    juce::Random rnd (1937);
    g.setColour (steel);
    for (int i = 0; i < 9; ++i)             // veins
    {
        P at (rnd.nextFloat() * b.getWidth(), 0.0f);
        juce::Path vein;
        vein.startNewSubPath (at);
        while (at.y < b.getHeight())
        {
            at += P (6.0f + rnd.nextFloat() * 30.0f, 6.0f + rnd.nextFloat() * 16.0f);
            vein.lineTo (at);
        }
        g.strokePath (vein, juce::PathStrokeType (0.8f + rnd.nextFloat() * 1.6f, juce::PathStrokeType::curved));
    }
    g.setColour (ink);
    g.drawRect (b, 2.5f);
}

void IrWaveView::paint (juce::Graphics& g)
{
    marble.paint (g, getWidth(), getHeight(), [this] (juce::Graphics& ig) { drawMarble (ig); });
    const auto b = getLocalBounds().toFloat().reduced (9.0f, 6.0f);

    if (peaks.empty())
    {
        g.setFont (fonts->titleFont (19.0f));
        g.setColour (juce::Colours::white);
        g.drawText (message, getLocalBounds().translated (1, 1), juce::Justification::centred);
        g.setColour (ink.withAlpha (0.75f));
        g.drawText (message, getLocalBounds(), juce::Justification::centred);
        return;
    }

    // cut into the stone: dark inside, with the lower edge catching the light
    const float cy = b.getCentreY(), half = b.getHeight() * 0.5f - 2.0f;
    const float step = b.getWidth() / (float) peaks.size();
    juce::Path p;
    for (size_t i = 0; i < peaks.size(); ++i)
    {
        const float x = b.getX() + (float) i * step, a = juce::jlimit (0.0f, 1.0f, peaks[i]) * half;
        p.addRectangle (x, cy - a, juce::jmax (1.0f, step), juce::jmax (1.0f, a * 2.0f));
    }
    g.setColour (juce::Colours::white);
    g.fillPath (p, juce::AffineTransform::translation (1.4f, 1.8f));
    g.setColour (juce::Colour (0xff4a525b));
    g.fillPath (p);
}

//==============================================================================
SculptorEditor::SculptorEditor (SculptorProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    nameFace = juce::Typeface::createSystemTypefaceFor (nameplate::font, sizeof nameplate::font);
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);     // so the controls have it as they are made
    content.setInterceptsMouseClicks (false, true);
    auto& s = processor.apvts;

    content.addAndMakeVisible (wave);

    info.setFont (look.fonts->labelFont (16.0f));
    info.setMinimumHorizontalScale (0.7f);
    content.addAndMakeVisible (info);

    for (auto* b : { &loadBtn, &pairBtn, &folderBtn, &clearBtn, &prevIr, &nextIr }) content.addAndMakeVisible (b);
    loadBtn.onClick = [this] { chooseFile(); };
    pairBtn.onClick = [this] { choosePair(); };
    folderBtn.onClick = [this] { chooseFolder(); };
    clearBtn.onClick = [this] { processor.clearIr(); };
    prevIr.onClick = [this] { juce::String e; if (! processor.stepIrList (-1, e) && e.isNotEmpty()) info.setText (e, juce::dontSendNotification); };
    nextIr.onClick = [this] { juce::String e; if (! processor.stepIrList (1, e) && e.isNotEmpty()) info.setText (e, juce::dontSendNotification); };
    loadBtn.setTooltip ("Load a mono or stereo impulse response (WAV, AIFF or FLAC). A file named like Cab_L / Cab_R loads with its partner. "
                        "You can also drop files on the window.");
    pairBtn.setTooltip ("Pick two mono files, left and right, to use as one stereo IR");
    folderBtn.setTooltip ("Pick a folder of IRs (sub-folders included). Left / right files are joined into pairs. Step through them with < and >.");
    prevIr.setTooltip ("Previous IR in the folder");
    nextIr.setTooltip ("Next IR in the folder");
    listBox.setTextWhenNothingSelected ("No IR folder: click Folder...");
    listBox.setTextWhenNoChoicesAvailable ("No IR files in the folder");
    listBox.onChange = [this]
    {
        const int i = listBox.getSelectedId() - 1;
        if (i >= 0 && i != processor.getIrListIndex())
        {
            juce::String e;
            if (! processor.loadIrListEntry (i, e)) info.setText (e, juce::dontSendNotification);
        }
    };
    content.addAndMakeVisible (listBox);
    storeToggle.setTooltip ("Keep the impulse response itself in the session and in presets, so they work without the file "
                            "(on another computer, or after the file has moved)");
    storeToggle.setToggleState (processor.getStoreIrInState(), juce::dontSendNotification);
    storeToggle.onClick = [this] { processor.setStoreIrInState (storeToggle.getToggleState()); };
    content.addAndMakeVisible (storeToggle);

    content.addAndMakeVisible (monoToggle);
    aMono = std::make_unique<BA> (s, "irmono", monoToggle);
    content.addAndMakeVisible (eqOn);
    aEqOn = std::make_unique<BA> (s, "eqon", eqOn);

    setupKnob (mix,      "mix",      "IR Mix",    " %");
    setupKnob (attack,   "attack",   "Attack",    " ms");
    setupKnob (decay,    "decay",    "Decay",     " %");
    setupKnob (gate,     "gate",     "Gate",      " %");
    setupKnob (predelay, "predelay", "Pre-Delay", " ms");
    decay.s.setTooltip ("How fast the tail dies away. With GATE up, this sets when the gate shuts (10 ms to 2 s)");
    gate.s.setTooltip ("0 % = natural decay. Turn up to even out the tail and shut it off at the decay time; 100 % = a flat wall with a hard gate");
    setupKnob (irStart,  "irstart",  "Start",     " ms");
    setupKnob (irLength, "irlength", "Length",    "");
    setupKnob (irSize,   "irsize",   "Size",      " %");
    irStart.s.setTooltip ("Trims the start of the IR");
    irLength.s.setTooltip ("How long the IR is (after the start trim), with a short fade at the end. Full = all of it");
    irSize.s.setTooltip ("Stretches or squeezes the IR in time: a bigger or smaller room or cabinet");
    setupKnob (irLevel,  "irlevel",  "IR Level",  " dB");
    setupKnob (output,   "output",   "Output",    " dB");

    setupKnob (lowBoost,  "lowboost",  "Low Boost", "");
    setupKnob (lowAtten,  "lowatten",  "Low Atten", "");
    setupKnob (hiBoost,   "hiboost",   "Hi Boost",  "");
    setupKnob (bandwidth, "bw",        "Bandwidth", "");
    setupKnob (hiAtten,   "hiatten",   "Hi Atten",  "");
    setupKnob (tube,      "tube",      "Tube",      " %");

    setupSelector (eqPos,       "eqpos",       "EQ Position", { "Before IR", "IR only", "Output" });
    setupSelector (lowFreq,     "lowfreq",     "Low Freq",    { "20 Hz", "30 Hz", "60 Hz", "100 Hz" });
    setupSelector (hiFreq,      "hiboostfreq", "Boost Freq",  { "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" });
    setupSelector (hiAttenFreq, "hiattenfreq", "Atten Freq",  { "5 kHz", "10 kHz", "20 kHz" });

    juce::StringArray factory;
    for (int i = 0; i < processor.getNumPresets(); ++i) factory.add (processor.getPresetName (i));
    presets = std::make_unique<ufx::PresetBar> (processor, "The Sculptor", factory, [this] (int i) { processor.applyPreset (i); });
    content.addAndMakeVisible (*presets);

    setOpaque (true);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (baseW * 2 / 3, baseH * 2 / 3, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);

    processor.addChangeListener (this);
    refreshIrInfo();
}

SculptorEditor::~SculptorEditor()
{
    processor.removeChangeListener (this);
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void SculptorEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& title, const juce::String& suffix)
{
    content.addAndMakeVisible (k.s);      // first, so its value box is made with our colours
    k.s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 18);
    k.s.setTextValueSuffix (suffix);

    k.l.setText (title, juce::dontSendNotification);
    k.l.setJustificationType (juce::Justification::centred);
    k.l.setFont (look.fonts->titleFont (15.0f));
    k.l.setBorderSize ({});
    content.addAndMakeVisible (k.l);

    k.att = std::make_unique<SA> (processor.apvts, id, k.s);
}

void SculptorEditor::setupSelector (Selector& sel, const juce::String& id, const juce::String& title, const juce::StringArray& items)
{
    sel.box.addItemList (items, 1);
    content.addAndMakeVisible (sel.box);
    sel.l.setText (title, juce::dontSendNotification);
    sel.l.setJustificationType (juce::Justification::centred);
    sel.l.setFont (look.fonts->titleFont (15.0f));
    sel.l.setBorderSize ({});
    content.addAndMakeVisible (sel.l);
    sel.att = std::make_unique<CA> (processor.apvts, id, sel.box);
}

void SculptorEditor::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Load an impulse response", processor.getLastIrFolder(),
                                                   "*.wav;*.aif;*.aiff;*.flac");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f != juce::File()) loadFile (f);
                          });
}

void SculptorEditor::choosePair()
{
    chooser = std::make_unique<juce::FileChooser> ("Pick the left and the right IR (two files)", processor.getLastIrFolder(),
                                                   "*.wav;*.aif;*.aiff;*.flac");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::canSelectMultipleItems,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto files = fc.getResults();
                              if (files.size() != 2) { if (! files.isEmpty()) info.setText ("Pick exactly two files: the left and the right IR", juce::dontSendNotification); return; }
                              // the file whose name says right goes right; otherwise in the order picked
                              std::string base;
                              if (irlib::sideOf (files[0].getFileNameWithoutExtension().toStdString(), base) == 1) files.swap (0, 1);
                              juce::String err;
                              if (! processor.loadIrPair (files[0], files[1], err)) info.setText (err, juce::dontSendNotification);
                          });
}

void SculptorEditor::chooseFolder()
{
    chooser = std::make_unique<juce::FileChooser> ("Pick a folder of impulse responses", processor.getLastIrFolder());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto dir = fc.getResult();
                              if (! dir.isDirectory()) return;
                              const int n = processor.setIrFolder (dir);
                              juce::String err;
                              if (n > 0 && processor.getIrListIndex() < 0) processor.loadIrListEntry (0, err);
                              if (n == 0) info.setText ("No WAV, AIFF or FLAC files in " + dir.getFullPathName(), juce::dontSendNotification);
                          });
}

void SculptorEditor::refreshList()
{
    const auto names = processor.getIrListNames();
    bool same = names.size() == listBox.getNumItems();
    for (int i = 0; same && i < names.size(); ++i) same = listBox.getItemText (i) == names[i];
    if (! same)
    {
        listBox.clear (juce::dontSendNotification);
        for (int i = 0; i < names.size(); ++i) listBox.addItem (names[i], i + 1);
    }
    const int idx = processor.getIrListIndex();
    if (idx >= 0) listBox.setSelectedId (idx + 1, juce::dontSendNotification);
    else listBox.setSelectedId (0, juce::dontSendNotification);
    listBox.setTooltip (processor.getIrFolder().getFullPathName());
    prevIr.setEnabled (names.size() > 0);
    nextIr.setEnabled (names.size() > 0);
}

void SculptorEditor::loadFile (const juce::File& f)
{
    juce::String err;
    if (! processor.loadIrFile (f, err))
        info.setText (err, juce::dontSendNotification);
}

bool SculptorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac") || juce::File (f).isDirectory()) return true;
    return false;
}

void SculptorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    // a dropped folder becomes the IR list; two dropped files become a left / right pair; one file loads on its own
    juce::Array<juce::File> irs;
    for (const auto& f : files)
    {
        const juce::File file (f);
        if (file.isDirectory())
        {
            juce::String err;
            if (processor.setIrFolder (file) > 0) processor.loadIrListEntry (0, err);
            return;
        }
        if (file.hasFileExtension ("wav;aif;aiff;flac")) irs.add (file);
    }
    if (irs.size() == 2)
    {
        std::string base;
        if (irlib::sideOf (irs[0].getFileNameWithoutExtension().toStdString(), base) == 1) irs.swap (0, 1);
        juce::String err;
        if (! processor.loadIrPair (irs[0], irs[1], err)) info.setText (err, juce::dontSendNotification);
    }
    else if (! irs.isEmpty()) loadFile (irs[0]);
}

void SculptorEditor::changeListenerCallback (juce::ChangeBroadcaster*) { refreshIrInfo(); }

void SculptorEditor::refreshIrInfo()
{
    info.setText (processor.getIrInfo(), juce::dontSendNotification);
    storeToggle.setToggleState (processor.getStoreIrInState(), juce::dontSendNotification);
    refreshList();
    wave.setMessage ("Drop an impulse response here");
    wave.setPeaks (processor.getIrPreview());
}

//==============================================================================
// a sculptor in cap and apron, at work on the end of the block
static void drawSculptor (juce::Graphics& g)
{
    auto limb = [&g] (std::initializer_list<P> pts, float thick, juce::Colour c, float shade)
    {
        juce::Path line, p;
        bool first = true;
        for (auto pt : pts) { if (first) line.startNewSubPath (pt); else line.lineTo (pt); first = false; }
        juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (p, line);
        inked (g, p, c, 2.6f, shade, 4.2f);
    };

    // the far arm, holding the mallet up
    limb ({ { 800, 152 }, { 846, 142 }, { 838, 104 } }, 23.0f, shirt, 0.45f);
    limb ({ { 836, 100 }, { 812, 78 } }, 6.0f, wood, 0.0f);
    {
        juce::Path head;
        head.addRoundedRectangle (-17.0f, -13.0f, 34.0f, 26.0f, 4.0f);
        head.applyTransform (juce::AffineTransform::rotation (0.75f).translated (806.0f, 73.0f));
        inked (g, head, wood, 2.6f, 0.45f, 3.6f);
    }
    drawBall (g, { 837, 99 }, 9.5f, skin, 2.4f);

    // body and apron
    juce::Path body;
    body.startNewSubPath (722, 222);
    body.cubicTo (718, 180, 716, 146, 742, 138);
    body.lineTo (786, 136);
    body.cubicTo (816, 140, 820, 176, 818, 222);
    body.closeSubPath();
    inked (g, body, shirt, 2.8f, 0.42f, 4.4f);
    juce::Path bib;
    bib.startNewSubPath (728, 222);
    bib.lineTo (734, 164);
    bib.lineTo (778, 164);
    bib.lineTo (790, 222);
    bib.closeSubPath();
    inked (g, bib, apron, 2.4f, 0.4f, 4.4f);
    g.setColour (ink);
    g.drawLine (736, 164, 748, 139, 3.0f);
    g.drawLine (777, 164, 780, 137, 3.0f);

    // neck and head, in profile, looking at the block
    inked (g, box ({ 750, 116, 25, 26 }, 5.0f), skin, 2.4f, 0.5f, 3.6f);
    juce::Path head;
    head.startNewSubPath (738, 84);
    head.lineTo (737, 93);                                  // brow
    head.lineTo (726, 106);                                 // nose
    head.lineTo (735, 109);
    head.lineTo (735, 118);
    head.quadraticTo (737, 130, 750, 129);                  // chin
    head.quadraticTo (770, 126, 780, 112);                  // jaw
    head.lineTo (782, 84);
    head.closeSubPath();
    inked (g, head, skin, 2.6f, 0.22f, 3.8f);
    juce::Path hair;
    hair.startNewSubPath (764, 84); hair.lineTo (766, 100); hair.lineTo (774, 116); hair.quadraticTo (788, 108, 785, 84); hair.closeSubPath();
    g.setColour (ink); g.fillPath (hair);
    inked (g, [] { juce::Path e; e.addEllipse (761, 96, 9, 13); return e; }(), skin, 1.8f, 0.0f);
    g.setColour (ink);
    g.fillEllipse (742, 94, 4.4f, 5.4f);
    g.drawLine (738, 90, 750, 89, 2.4f);
    juce::Path moustache;
    moustache.startNewSubPath (729, 111); moustache.quadraticTo (744, 106, 756, 117); moustache.quadraticTo (744, 117, 731, 117); moustache.closeSubPath();
    g.fillPath (moustache);
    juce::Path cap;                                         // a flat cap
    cap.startNewSubPath (724, 87);
    cap.quadraticTo (728, 80, 740, 79);
    cap.cubicTo (742, 62, 784, 58, 790, 82);
    cap.lineTo (787, 88);
    cap.quadraticTo (760, 82, 724, 87);
    cap.closeSubPath();
    inked (g, cap, steel, 2.6f, 0.45f, 3.4f);

    // the chisel and the near arm
    juce::Path chisel;
    chisel.addQuadrilateral (647, 141, 652, 135, 700, 143, 699, 151);
    inked (g, chisel, steel, 2.2f, 0.0f);
    limb ({ { 740, 158 }, { 726, 194 }, { 692, 160 } }, 23.0f, shirt, 0.4f);
    drawBall (g, { 685, 149 }, 10.0f, skin, 2.4f);

    // chips of marble
    juce::Random rnd (12);
    for (int i = 0; i < 11; ++i)
    {
        const P c (652.0f + rnd.nextFloat() * 44.0f, 84.0f + rnd.nextFloat() * 42.0f);
        juce::Path chip;
        chip.addPolygon (c, 3 + rnd.nextInt (2), 2.5f + rnd.nextFloat() * 3.5f, rnd.nextFloat() * 6.0f);
        inked (g, chip, marbleWhite, 1.5f, 0.0f);
    }
}

void SculptorEditor::drawStill (juce::Graphics& g)
{
    const Room room { w, h, railY, shelfTop };
    drawWall (g, look.theme, room);
    drawShelf (g, *look.fonts, room, "Impulse Response Shaper and Passive EQ");
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (nameFace).withHeight (30.0f)));
    g.drawText ("The Sculptor", R (20, 6, 340, 42), juce::Justification::centredLeft, false);

    // the thickness of the block, below and to the right of its face
    const auto face = block.toFloat();
    juce::Path side;
    side.startNewSubPath (face.getTopRight());
    side.lineTo (face.getRight() + 9.0f, face.getY() + 7.0f);
    side.lineTo (face.getRight() + 6.0f, face.getBottom() + 7.0f);
    side.lineTo (face.getX() + 6.0f, face.getBottom() + 7.0f);
    side.lineTo (face.getBottomLeft());
    side.closeSubPath();
    inked (g, side, steel, 2.6f, 0.0f);
    drawSculptor (g);

    drawCabinet (g, look.theme.cabinet, { 20.0f, cabTop, w - 40.0f, shelfTop - cabTop });
    g.setColour (ink);
    for (float y : { rule1, rule2 }) g.fillRect (38.0f, y, w - 76.0f, 1.0f);
}

void SculptorEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    scene.paint (g, baseW, baseH, [this] (juce::Graphics& ig) { drawStill (ig); });
}

void SculptorEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, baseW, baseH);
    layout();
}

void SculptorEditor::layout()
{
    presets->setBounds (baseW - 490, 12, 470, 28);
    wave.setBounds (block);

    // loading an impulse response
    auto in = juce::Rectangle<int> (38, (int) cabTop + 14, baseW - 76, 66);
    {
        auto row = in.removeFromTop (28);
        loadBtn.setBounds (row.removeFromLeft (86)); row.removeFromLeft (6);
        pairBtn.setBounds (row.removeFromLeft (86)); row.removeFromLeft (6);
        folderBtn.setBounds (row.removeFromLeft (86)); row.removeFromLeft (6);
        clearBtn.setBounds (row.removeFromLeft (62)); row.removeFromLeft (16);
        monoToggle.setBounds (row.removeFromLeft (150)); row.removeFromLeft (8);
        storeToggle.setBounds (row.removeFromLeft (190));
        in.removeFromTop (8);
        auto row2 = in.removeFromTop (28);
        prevIr.setBounds (row2.removeFromLeft (28)); row2.removeFromLeft (4);
        listBox.setBounds (row2.removeFromLeft (330)); row2.removeFromLeft (4);
        nextIr.setBounds (row2.removeFromLeft (28)); row2.removeFromLeft (12);
        info.setBounds (row2);
    }

    // shaping knobs
    in = juce::Rectangle<int> (38, (int) rule1 + 7, baseW - 76, (int) (rule2 - rule1) - 10);
    {
        const int cellW = in.getWidth() / 10;
        Knob* ks[] { &mix, &irStart, &irLength, &irSize, &attack, &decay, &gate, &predelay, &irLevel, &output };
        for (auto* k : ks)
        {
            auto cell = in.removeFromLeft (cellW);
            k->l.setBounds (cell.removeFromTop (18));
            k->s.setBounds (cell);
        }
    }

    // EQ
    in = juce::Rectangle<int> (38, (int) rule2 + 9, baseW - 76, (int) (shelfTop - rule2) - 19);
    {
        auto row = in.removeFromTop (28);
        eqOn.setBounds (row.removeFromLeft (90));
        row.removeFromLeft (20);
        eqPos.l.setBounds (row.removeFromLeft (100));
        eqPos.box.setBounds (row.removeFromLeft (130).reduced (0, 1));
        in.removeFromTop (8);

        const int cellW = in.getWidth() / 9;
        auto knob = [&] (Knob& k)
        {
            auto cell = in.removeFromLeft (cellW);
            k.l.setBounds (cell.removeFromTop (18));
            k.s.setBounds (cell);
        };
        auto selector = [&] (Selector& sel)
        {
            auto cell = in.removeFromLeft (cellW).reduced (4, 0);
            sel.l.setBounds (cell.removeFromTop (18));
            sel.box.setBounds (cell.withTrimmedTop (35).withHeight (28));
        };
        knob (lowBoost);  knob (lowAtten);  selector (lowFreq);
        knob (hiBoost);   knob (bandwidth); selector (hiFreq);
        knob (hiAtten);   selector (hiAttenFreq);
        knob (tube);
    }
}
