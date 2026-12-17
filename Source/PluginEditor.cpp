#include "PluginEditor.h"

namespace
{
    void setupToggle(juce::TextButton& btn, juce::Colour onCol)
    {
        btn.setClickingTogglesState(true);
        btn.setColour(juce::TextButton::buttonOnColourId, onCol);
        btn.setColour(juce::TextButton::textColourOnId, apex::Palette::bgDark);
    }
}

ApexCompProEditor::ApexCompProEditor(ApexCompProProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lnf);
    auto& apvts = processor.getAPVTS();

    // --- Header Bar ---
    modeBox.addItemList({ "Single-Band", "3-Band Multiband", "De-Esser" }, 1);
    styleBox.addItemList({ "Modern Clean", "VCA Glue", "FET Punch", "Opto Smooth", "Vari-Mu Tube", "Upward" }, 1);
    osBox.addItemList({ "1x OS", "2x OS", "4x OS" }, 1);
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem(processor.getProgramName(i), i + 1);
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0) processor.setCurrentProgram(idx);
    };

    modeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, apex::ParamID::mode, modeBox);
    styleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, apex::ParamID::style, styleBox);
    osAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, apex::ParamID::oversampling, osBox);

    abButton.onClick = [this] {
        processor.toggleAB();
        abButton.setButtonText(processor.isSlotBActive() ? "B" : "A");
        copyAbButton.setButtonText(processor.isSlotBActive() ? "B>A" : "A>B");
    };
    copyAbButton.onClick = [this] { processor.copyActiveToInactiveSlot(); };

    setupToggle(deltaBtn, apex::Palette::accentViolet);
    setupToggle(scListenBtn, apex::Palette::accentAmber);
    setupToggle(bypassBtn, apex::Palette::accentCoral);

    deltaAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::deltaListen, deltaBtn);
    scListenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::scListen, scListenBtn);
    bypassAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::bypass, bypassBtn);

    for (juce::Component* c : std::initializer_list<juce::Component*>{
             &modeBox, &styleBox, &presetBox, &osBox,
             &abButton, &copyAbButton, &deltaBtn, &scListenBtn, &bypassBtn })
        addAndMakeVisible(c);

    // --- Displays & Meters ---
    addAndMakeVisible(transferDisplay);
    addAndMakeVisible(historyDisplay);
    addAndMakeVisible(inMeter);
    addAndMakeVisible(grMeter);
    addAndMakeVisible(outMeter);

    // --- Main Dynamics Knobs ---
    using RK = apex::RotaryKnob;
    kInput   = std::make_unique<RK>(apvts, apex::ParamID::inputGain,  "INPUT",    "dB", apex::Palette::accentGreen);
    kThresh  = std::make_unique<RK>(apvts, apex::ParamID::threshold,  "THRESH",   "dB", apex::Palette::accentAmber);
    kRatio   = std::make_unique<RK>(apvts, apex::ParamID::ratio,      "RATIO",    ":1", apex::Palette::accentCyan);
    kKnee    = std::make_unique<RK>(apvts, apex::ParamID::knee,       "KNEE",     "dB", apex::Palette::accentCyan);
    kAttack  = std::make_unique<RK>(apvts, apex::ParamID::attack,     "ATTACK",   "ms", apex::Palette::accentCyan);
    kHold    = std::make_unique<RK>(apvts, apex::ParamID::hold,       "HOLD",     "ms", apex::Palette::accentCyan);
    kRelease = std::make_unique<RK>(apvts, apex::ParamID::release,    "RELEASE",  "ms", apex::Palette::accentCyan);
    kRange   = std::make_unique<RK>(apvts, apex::ParamID::range,      "RANGE",    "dB", apex::Palette::accentCoral);
    kMakeup  = std::make_unique<RK>(apvts, apex::ParamID::makeup,     "MAKEUP",   "dB", apex::Palette::accentGreen);
    kMix     = std::make_unique<RK>(apvts, apex::ParamID::mix,        "MIX (NY)", "%",  apex::Palette::accentViolet);
    kOutput  = std::make_unique<RK>(apvts, apex::ParamID::outputGain, "OUTPUT",   "dB", apex::Palette::accentGreen);

    for (auto* k : { kInput.get(), kThresh.get(), kRatio.get(), kKnee.get(), kAttack.get(),
                     kHold.get(), kRelease.get(), kRange.get(), kMakeup.get(), kMix.get(), kOutput.get() })
        addAndMakeVisible(k);

    setupToggle(autoRelBtn, apex::Palette::accentCyan);
    setupToggle(autoGainBtn, apex::Palette::accentGreen);
    autoRelAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::autoRelease, autoRelBtn);
    autoGainAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::autoGain, autoGainBtn);
    addAndMakeVisible(autoRelBtn);
    addAndMakeVisible(autoGainBtn);

    // --- Tab Selector Buttons ---
    auto setupTabBtn = [this](juce::TextButton& b, int idx) {
        b.setClickingTogglesState(false);
        b.onClick = [this, idx] { showExpertTab(idx); };
        addAndMakeVisible(b);
    };
    setupTabBtn(tabScBtn,   0);
    setupTabBtn(tabCharBtn, 1);
    setupTabBtn(tabGateBtn, 2);
    setupTabBtn(tabMbBtn,   3);

    // --- Tab 0: Sidechain & Stereo ---
    addAndMakeVisible(scPanel);
    setupToggle(scExtBtn, apex::Palette::accentAmber);
    setupToggle(scHpfBtn, apex::Palette::accentCyan);
    setupToggle(scLpfBtn, apex::Palette::accentCyan);
    scExtAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::scExternal, scExtBtn);
    scHpfAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::scHpfOn, scHpfBtn);
    scLpfAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::scLpfOn, scLpfBtn);

    linkModeBox.addItemList({ "Link: Sum (L+R)", "Link: Max GR" }, 1);
    msModeBox.addItemList({ "Stereo L/R", "Mid / Side", "Mid Only", "Side Only" }, 1);
    linkModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, apex::ParamID::stereoLinkMode, linkModeBox);
    msModeAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, apex::ParamID::msMode, msModeBox);

    kScHpf      = std::make_unique<RK>(apvts, apex::ParamID::scHpfFreq,    "SC HPF",    "Hz", apex::Palette::accentAmber);
    kScLpf      = std::make_unique<RK>(apvts, apex::ParamID::scLpfFreq,    "SC LPF",    "Hz", apex::Palette::accentAmber);
    kScBellF    = std::make_unique<RK>(apvts, apex::ParamID::scBellFreq,   "BELL/DE-S", "Hz", apex::Palette::accentAmber);
    kScBellG    = std::make_unique<RK>(apvts, apex::ParamID::scBellGain,   "BELL GAIN", "dB", apex::Palette::accentAmber);
    kScBellQ    = std::make_unique<RK>(apvts, apex::ParamID::scBellQ,      "BELL Q",    "",   apex::Palette::accentAmber);
    kAnalysis   = std::make_unique<RK>(apvts, apex::ParamID::analysis,     "PEAK/RMS",  "%",  apex::Palette::accentCyan);
    kCrest      = std::make_unique<RK>(apvts, apex::ParamID::crestRelease, "CREST REL", "%",  apex::Palette::accentCyan);
    kLookahead  = std::make_unique<RK>(apvts, apex::ParamID::lookahead,    "LOOKAHEAD", "ms", apex::Palette::accentViolet);
    kStereoLink = std::make_unique<RK>(apvts, apex::ParamID::stereoLink,   "ST LINK",   "%",  apex::Palette::accentGreen);

    for (juce::Component* c : std::initializer_list<juce::Component*>{
             &scExtBtn, &scHpfBtn, &scLpfBtn, &linkModeBox, &msModeBox,
             kScHpf.get(), kScLpf.get(), kScBellF.get(), kScBellG.get(), kScBellQ.get(),
             kAnalysis.get(), kCrest.get(), kLookahead.get(), kStereoLink.get() })
        scPanel.addAndMakeVisible(c);

    // --- Tab 1: Character & Output Limiter ---
    addAndMakeVisible(charPanel);
    charTypeBox.addItemList({ "Character: Off", "Tube (Warm Even)", "Diode / Tape Glue", "FET (Bright Odd)" }, 1);
    charTypeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, apex::ParamID::charType, charTypeBox);
    setupToggle(charPostBtn, apex::Palette::accentAmber);
    setupToggle(limOnBtn, apex::Palette::accentCoral);
    charPostAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::charPost, charPostBtn);
    limOnAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::limiterOn, limOnBtn);

    kCharDrive  = std::make_unique<RK>(apvts, apex::ParamID::charDrive,      "SAT DRIVE", "%",  apex::Palette::accentAmber);
    kLimCeiling = std::make_unique<RK>(apvts, apex::ParamID::limiterCeiling, "CEILING",   "dB", apex::Palette::accentCoral);

    for (juce::Component* c : std::initializer_list<juce::Component*>{
             &charTypeBox, &charPostBtn, &limOnBtn, kCharDrive.get(), kLimCeiling.get() })
        charPanel.addAndMakeVisible(c);

    // --- Tab 2: Pre-Gate / Expander ---
    addAndMakeVisible(gatePanel);
    gateModeBox.addItemList({ "Gate: Off", "Downward Expander", "Noise Gate (Hysteresis)" }, 1);
    gateModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, apex::ParamID::gateMode, gateModeBox);

    kGateThresh = std::make_unique<RK>(apvts, apex::ParamID::gateThreshold,  "G.THRESH", "dB", apex::Palette::accentCoral);
    kGateHyst   = std::make_unique<RK>(apvts, apex::ParamID::gateHysteresis, "HYSTER",   "dB", apex::Palette::accentAmber);
    kGateRange  = std::make_unique<RK>(apvts, apex::ParamID::gateRange,      "G.RANGE",  "dB", apex::Palette::accentCoral);
    kGateAtt    = std::make_unique<RK>(apvts, apex::ParamID::gateAttack,     "G.ATTACK", "ms", apex::Palette::accentCyan);
    kGateHold   = std::make_unique<RK>(apvts, apex::ParamID::gateHold,       "G.HOLD",   "ms", apex::Palette::accentCyan);
    kGateRel    = std::make_unique<RK>(apvts, apex::ParamID::gateRelease,    "G.REL",    "ms", apex::Palette::accentCyan);

    for (juce::Component* c : std::initializer_list<juce::Component*>{
             &gateModeBox, kGateThresh.get(), kGateHyst.get(),
             kGateRange.get(), kGateAtt.get(), kGateHold.get(), kGateRel.get() })
        gatePanel.addAndMakeVisible(c);

    // --- Tab 3: 3-Band Multiband ---
    addAndMakeVisible(mbPanel);
    kXover1 = std::make_unique<RK>(apvts, apex::ParamID::xoverLowMid,  "LO-MID X", "Hz", apex::Palette::accentViolet);
    kXover2 = std::make_unique<RK>(apvts, apex::ParamID::xoverMidHigh, "MID-HI X", "Hz", apex::Palette::accentViolet);
    mbPanel.addAndMakeVisible(kXover1.get());
    mbPanel.addAndMakeVisible(kXover2.get());

    const std::array<juce::String, 3> bNames = { "LOW", "MID", "HIGH" };
    const std::array<juce::Colour, 3> bCols  = { apex::Palette::accentAmber, apex::Palette::accentCyan, apex::Palette::accentGreen };

    for (size_t b = 0; b < 3; ++b)
    {
        kMbThresh[b] = std::make_unique<RK>(apvts, apex::ParamID::bandThresh[b], bNames[b] + " THR", "dB", bCols[b]);
        kMbRatio[b]  = std::make_unique<RK>(apvts, apex::ParamID::bandRatio[b],  bNames[b] + " RAT", ":1", bCols[b]);
        kMbMakeup[b] = std::make_unique<RK>(apvts, apex::ParamID::bandMakeup[b], bNames[b] + " MKP", "dB", bCols[b]);

        mbSoloBtns[b].setButtonText("S");
        mbBypassBtns[b].setButtonText("B");
        setupToggle(mbSoloBtns[b], apex::Palette::accentAmber);
        setupToggle(mbBypassBtns[b], apex::Palette::accentCoral);

        mbSoloAtts[b]   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::bandSolo[b], mbSoloBtns[b]);
        mbBypassAtts[b] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, apex::ParamID::bandBypass[b], mbBypassBtns[b]);

        mbPanel.addAndMakeVisible(kMbThresh[b].get());
        mbPanel.addAndMakeVisible(kMbRatio[b].get());
        mbPanel.addAndMakeVisible(kMbMakeup[b].get());
        mbPanel.addAndMakeVisible(mbSoloBtns[b]);
        mbPanel.addAndMakeVisible(mbBypassBtns[b]);
    }

    showExpertTab(0);
    setResizable(true, true);
    setResizeLimits(940, 620, 1600, 1000);
    setSize(1080, 680);
    startTimerHz(30);
}

ApexCompProEditor::~ApexCompProEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ApexCompProEditor::showExpertTab(int tabIndex)
{
    activeTab = tabIndex;
    scPanel.setVisible(tabIndex == 0);
    charPanel.setVisible(tabIndex == 1);
    gatePanel.setVisible(tabIndex == 2);
    mbPanel.setVisible(tabIndex == 3);

    const std::array<juce::TextButton*, 4> btns = { &tabScBtn, &tabCharBtn, &tabGateBtn, &tabMbBtn };
    for (int i = 0; i < 4; ++i)
    {
        btns[static_cast<size_t>(i)]->setColour(juce::TextButton::buttonColourId,
            (i == tabIndex) ? apex::Palette::accentCyan.withAlpha(0.22f) : apex::Palette::trackDark);
        btns[static_cast<size_t>(i)]->setColour(juce::TextButton::textColourOffId,
            (i == tabIndex) ? apex::Palette::accentCyan : apex::Palette::textMuted);
    }
    repaint();
}

void ApexCompProEditor::timerCallback()
{
    const auto& m = processor.getMeteringData();
    const auto s = processor.getCurrentCompSettings();

    const float inPk  = m.inputPeakDb.load(std::memory_order_relaxed);
    const float inRms = m.inputRmsDb.load(std::memory_order_relaxed);
    const float outPk = m.outputPeakDb.load(std::memory_order_relaxed);
    const float outRms= m.outputRmsDb.load(std::memory_order_relaxed);
    const float grDb  = m.gainRedDb.load(std::memory_order_relaxed);

    inMeter.setValues(inPk, inRms);
    grMeter.setValues(grDb);
    outMeter.setValues(outPk, outRms);

    transferDisplay.update(s, inPk);
    historyDisplay.update(m, s.thresholdDb, s.style == apex::CompressorStyle::Upward);
}

void ApexCompProEditor::paint(juce::Graphics& g)
{
    g.fillAll(apex::Palette::bgDark);

    // Header bar background
    auto topBar = getLocalBounds().removeFromTop(46);
    g.setColour(apex::Palette::headerBg);
    g.fillRect(topBar);
    g.setColour(apex::Palette::panelBorder);
    g.drawHorizontalLine(topBar.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));

    // Logo
    g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    g.setColour(apex::Palette::accentCyan);
    g.drawText("APEXCOMP", 14, 6, 110, 20, juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.setColour(apex::Palette::textMuted);
    g.drawText("PRO DYNAMICS 2026", 14, 24, 130, 14, juce::Justification::centredLeft);
}

void ApexCompProEditor::resized()
{
    auto area = getLocalBounds();

    // 1. Header Bar (46 px)
    auto header = area.removeFromTop(46).reduced(8, 9);
    header.removeFromLeft(138); // logo space

    modeBox.setBounds(header.removeFromLeft(132));
    header.removeFromLeft(6);
    styleBox.setBounds(header.removeFromLeft(132));
    header.removeFromLeft(6);
    presetBox.setBounds(header.removeFromLeft(210));
    header.removeFromLeft(8);

    bypassBtn.setBounds(header.removeFromRight(62));
    header.removeFromRight(5);
    scListenBtn.setBounds(header.removeFromRight(36));
    header.removeFromRight(5);
    deltaBtn.setBounds(header.removeFromRight(54));
    header.removeFromRight(5);
    osBox.setBounds(header.removeFromRight(72));
    header.removeFromRight(6);
    copyAbButton.setBounds(header.removeFromRight(42));
    header.removeFromRight(4);
    abButton.setBounds(header.removeFromRight(30));

    area.reduce(10, 8);

    // 2. Visual Analysis Deck (38% of remaining height)
    auto visualRow = area.removeFromTop(static_cast<int>(area.getHeight() * 0.39f));
    auto metersBox = visualRow.removeFromRight(156);
    visualRow.removeFromRight(8);

    transferDisplay.setBounds(visualRow.removeFromLeft(230));
    visualRow.removeFromLeft(8);
    historyDisplay.setBounds(visualRow);

    const int mW = metersBox.getWidth() / 3;
    inMeter.setBounds(metersBox.removeFromLeft(mW));
    grMeter.setBounds(metersBox.removeFromLeft(mW));
    outMeter.setBounds(metersBox);

    area.removeFromTop(8);

    // 3. Main Dynamics Row (122 px)
    auto mainRow = area.removeFromTop(122);
    auto autoRow = mainRow.removeFromBottom(22);
    const int numMain = 11;
    const int kw = mainRow.getWidth() / numMain;

    std::array<apex::RotaryKnob*, 11> mainKnobs = {
        kInput.get(), kThresh.get(), kRatio.get(), kKnee.get(), kAttack.get(),
        kHold.get(), kRelease.get(), kRange.get(), kMakeup.get(), kMix.get(), kOutput.get()
    };
    for (int i = 0; i < numMain; ++i)
        mainKnobs[static_cast<size_t>(i)]->setBounds(mainRow.removeFromLeft(kw).reduced(2, 0));

    autoRelBtn.setBounds(autoRow.getX() + kw * 6 + 6, autoRow.getY(), kw - 12, 20);
    autoGainBtn.setBounds(autoRow.getX() + kw * 8 + 6, autoRow.getY(), kw - 12, 20);

    area.removeFromTop(10);

    // 4. Expert Tab Bar (28 px)
    auto tabBar = area.removeFromTop(28);
    const int tw = tabBar.getWidth() / 4;
    tabScBtn.setBounds(tabBar.removeFromLeft(tw).reduced(2, 0));
    tabCharBtn.setBounds(tabBar.removeFromLeft(tw).reduced(2, 0));
    tabGateBtn.setBounds(tabBar.removeFromLeft(tw).reduced(2, 0));
    tabMbBtn.setBounds(tabBar.reduced(2, 0));

    area.removeFromTop(6);

    // 5. Expert Drawer Panels
    scPanel.setBounds(area);
    charPanel.setBounds(area);
    gatePanel.setBounds(area);
    mbPanel.setBounds(area);

    // Layout Tab 0: Sidechain & Stereo
    {
        auto b = scPanel.getLocalBounds().reduced(4);
        auto leftCol = b.removeFromLeft(160);
        auto r1 = leftCol.removeFromTop(28);
        scExtBtn.setBounds(r1.removeFromLeft(74));
        r1.removeFromLeft(4);
        scHpfBtn.setBounds(r1.removeFromLeft(38));
        r1.removeFromLeft(4);
        scLpfBtn.setBounds(r1);
        leftCol.removeFromTop(8);
        linkModeBox.setBounds(leftCol.removeFromTop(26));
        leftCol.removeFromTop(8);
        msModeBox.setBounds(leftCol.removeFromTop(26));

        b.removeFromLeft(8);
        const int w = b.getWidth() / 9;
        for (auto* k : { kScHpf.get(), kScLpf.get(), kScBellF.get(), kScBellG.get(), kScBellQ.get(),
                         kAnalysis.get(), kCrest.get(), kLookahead.get(), kStereoLink.get() })
            k->setBounds(b.removeFromLeft(w).reduced(2, 4));
    }

    // Layout Tab 1: Character & Limiter
    {
        auto b = charPanel.getLocalBounds().reduced(12);
        auto left = b.removeFromLeft(220);
        charTypeBox.setBounds(left.removeFromTop(30));
        left.removeFromTop(10);
        charPostBtn.setBounds(left.removeFromTop(28).removeFromLeft(120));
        b.removeFromLeft(16);
        kCharDrive->setBounds(b.removeFromLeft(105).reduced(4));
        b.removeFromLeft(40);
        auto right = b.removeFromLeft(130);
        limOnBtn.setBounds(right.removeFromTop(32));
        b.removeFromLeft(12);
        kLimCeiling->setBounds(b.removeFromLeft(105).reduced(4));
    }

    // Layout Tab 2: Pre-Gate / Expander
    {
        auto b = gatePanel.getLocalBounds().reduced(8);
        auto left = b.removeFromLeft(200);
        gateModeBox.setBounds(left.removeFromTop(32));
        b.removeFromLeft(12);
        const int w = b.getWidth() / 6;
        for (auto* k : { kGateThresh.get(), kGateHyst.get(), kGateRange.get(),
                         kGateAtt.get(), kGateHold.get(), kGateRel.get() })
            k->setBounds(b.removeFromLeft(w).reduced(4));
    }

    // Layout Tab 3: 3-Band Multiband
    {
        auto b = mbPanel.getLocalBounds().reduced(4);
        auto xo = b.removeFromLeft(165);
        kXover1->setBounds(xo.removeFromLeft(80).reduced(2));
        kXover2->setBounds(xo.reduced(2));
        b.removeFromLeft(8);

        const int bw = b.getWidth() / 3;
        for (size_t i = 0; i < 3; ++i)
        {
            auto bandArea = b.removeFromLeft(bw).reduced(4, 0);
            auto btnStrip = bandArea.removeFromBottom(24);
            mbSoloBtns[i].setBounds(btnStrip.removeFromLeft(btnStrip.getWidth() / 2).reduced(3, 1));
            mbBypassBtns[i].setBounds(btnStrip.reduced(3, 1));

            const int kw3 = bandArea.getWidth() / 3;
            kMbThresh[i]->setBounds(bandArea.removeFromLeft(kw3).reduced(1));
            kMbRatio[i]->setBounds(bandArea.removeFromLeft(kw3).reduced(1));
            kMbMakeup[i]->setBounds(bandArea.reduced(1));
        }
    }
}
