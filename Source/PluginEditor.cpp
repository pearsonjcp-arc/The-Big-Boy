#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

// ===========================================================================
Font BB::font (float height, bool semibold)
{
    static auto semi = Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedSemiBold_ttf,
                                                          (size_t) BinaryData::BarlowCondensedSemiBold_ttfSize);
    static auto med  = Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedMedium_ttf,
                                                          (size_t) BinaryData::BarlowCondensedMedium_ttfSize);
    return Font (FontOptions (semibold ? semi : med).withHeight (height));
}

static void spacedText (Graphics& g, const String& s, Rectangle<float> r, float height, float kerning,
                        Colour c, Justification j = Justification::centred, bool semibold = true)
{
    auto f = BB::font (height, semibold);
    f.setExtraKerningFactor (kerning);
    g.setFont (f);
    g.setColour (c);
    g.drawText (s, r, j, false);
}

// ===========================================================================
BigBoyLookAndFeel::BigBoyLookAndFeel()
{
    setColour (PopupMenu::backgroundColourId, Colour (0xff1f1e1b));
    setColour (PopupMenu::textColourId, BB::text);
    setColour (PopupMenu::highlightedBackgroundColourId, BB::btnOn);
    setColour (PopupMenu::highlightedTextColourId, BB::amber);
    setColour (ComboBox::textColourId, Colour (0xffe6dfcf));
    setColour (ComboBox::arrowColourId, BB::textOff);
    setColour (AlertWindow::backgroundColourId, Colour (0xff24221f));
    setColour (AlertWindow::textColourId, BB::text);
    setColour (TextEditor::backgroundColourId, Colour (0xff121110));
    setColour (TextEditor::textColourId, BB::text);
    setColour (TextEditor::outlineColourId, BB::edge);
    setColour (TextButton::buttonColourId, BB::btn);
    setColour (TextButton::textColourOffId, Colour (0xffcfc7b6));
}

Typeface::Ptr BigBoyLookAndFeel::getTypefaceForFont (const Font& f)
{
    return BB::font (f.getHeight(), false).getTypefacePtr();
}

Image BigBoyLookAndFeel::knobFace (int d)
{
    if (auto it = faces.find (d); it != faces.end()) return it->second;

    Image img (Image::ARGB, d, d, true);
    Graphics g (img);
    const float r = d * 0.5f;
    const Point<float> c (r, r);

    // brushed-aluminium "conic" look: thin wedges with varying brightness
    const int segs = 180;
    for (int i = 0; i < segs; ++i)
    {
        const float a0 = MathConstants<float>::twoPi * i / segs;
        const float a1 = MathConstants<float>::twoPi * (i + 1.2f) / segs;
        const float b = 0.66f + 0.17f * std::cos (4.0f * a0) + 0.04f * std::cos (11.0f * a0 + 1.3f);
        Path p; p.addPieSegment (0, 0, (float) d, (float) d, a0, a1, 0.0f);
        g.setColour (Colour::fromFloatRGBA (b, b * 0.995f, b * 0.98f, 1.0f));
        g.fillPath (p);
    }
    // depth: lit from the top, darker towards the bottom edge
    ColourGradient shade (Colours::white.withAlpha (0.18f), c.x, 0.0f, Colours::black.withAlpha (0.35f), c.x, (float) d, false);
    g.setGradientFill (shade);
    g.fillEllipse (0, 0, (float) d, (float) d);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.drawEllipse (1.0f, 1.0f, d - 2.0f, d - 2.0f, 1.2f);

    faces[d] = img;
    return img;
}

void BigBoyLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, Slider& s)
{
    const float size = (float) jmin (w, h);
    const Point<float> c (x + w * 0.5f, y + h * 0.5f);
    const int ticks = dynamic_cast<Knob*> (&s) != nullptr ? static_cast<Knob&> (s).numTicks : 11;

    // tick marks
    for (int i = 0; i < ticks; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * (float) i / (float) jmax (1, ticks - 1);
        const bool big = (i == 0 || i == ticks - 1 || (ticks % 2 == 1 && i == ticks / 2) || ticks == 4);
        const float r1 = size * (big ? 0.40f : 0.413f), r2 = size * (big ? 0.48f : 0.46f);
        g.setColour (BB::textDim);
        g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a), c.x + r2 * std::sin (a), c.y - r2 * std::cos (a),
                    ticks == 4 ? 3.0f : 2.0f);
    }

    // dark collar with drop shadow
    const float collar = size * 0.667f;
    DropShadow (Colours::black.withAlpha (0.7f), (int) (size * 0.1f), { 0, (int) (size * 0.05f) })
        .drawForPath (g, [&] { Path p; p.addEllipse (c.x - collar / 2, c.y - collar / 2, collar, collar); return p; }());
    g.setColour (Colour (0xff0d0c0b));
    g.fillEllipse (c.x - collar / 2, c.y - collar / 2, collar, collar);

    // brushed face
    const int face = roundToInt (size * 0.587f);
    g.drawImageAt (knobFace (face), roundToInt (c.x - face / 2.0f), roundToInt (c.y - face / 2.0f));

    // pointer
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float pw = jmax (3.0f, size * 0.027f), pl = face * 0.34f;
    Path ptr; ptr.addRoundedRectangle (-pw / 2, -face / 2.0f, pw, pl, pw / 2);
    g.setColour (Colour (0xff151413));
    g.fillPath (ptr, AffineTransform::rotation (angle).translated (c));
}

void BigBoyLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (b.getToggleState() ? BB::btnOn : (down ? BB::btnOn : (over ? Colour (0xff292723) : BB::btn)));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (BB::edge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void BigBoyLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? BB::amber : Colour (0xffcfc7b6));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

void BigBoyLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (BB::btn);   g.fillRoundedRectangle (r, 4.0f);
    g.setColour (BB::edge);  g.drawRoundedRectangle (r, 4.0f, 1.0f);
    Path arrow;
    const float ax = w - 20.0f, ay = h * 0.5f;
    arrow.addTriangle (ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 4);
    g.setColour (BB::textOff); g.fillPath (arrow);
}

void BigBoyLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 34, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

// ===========================================================================
void StageLed::paintButton (Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat();
    const auto led = Rectangle<float> (6, r.getCentreY() - 5, 10, 10);
    if (lit)
    {
        g.setColour (BB::amber.withAlpha (0.35f));
        g.fillEllipse (led.expanded (4));
    }
    g.setColour (lit ? BB::amber : BB::amberDim);
    g.fillEllipse (led);
    g.setColour (lit ? Colour (0xfff1e9d8) : (over ? BB::text : BB::textOff));
    g.setFont (BB::font (18.0f, false));
    g.drawText (getName(), r.withTrimmedLeft (26), Justification::centredLeft);
}

void AutoGainButton::paintButton (Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2);
    const bool on = getToggleState();
    if (! on && ! down)
    {
        g.setColour (Colour (0xff0c0b0a));
        g.fillRoundedRectangle (r.translated (0, 4), 8.0f);
    }
    auto face = (on || down) ? r.translated (0, 2) : r;
    ColourGradient grad (on ? Colour (0xffe9e3d4) : Colour (0xff8f8a80), 0, face.getY(),
                         on ? Colour (0xffbdb6a6) : Colour (0xff6d6960), 0, face.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (face, 8.0f);
    g.setColour (Colours::black);
    g.drawRoundedRectangle (face, 8.0f, 1.0f);
    if (over) { g.setColour (Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (face, 8.0f); }
    g.setColour (Colour (0xff1a1917));
    g.setFont (BB::font (18.0f));
    g.drawText (on ? "ON" : "OFF", face, Justification::centred);
}

// ===========================================================================
void LevelMeter::update (float l, float r)
{
    const float in[2] = { l, r };
    for (int c = 0; c < 2; ++c)
    {
        const float db = Decibels::gainToDecibels (in[c], -90.0f);
        level[c] = jmax (db, level[c] - 1.2f);                 // ~36 dB/s fall
        if (db >= peak[c]) { peak[c] = db; holdCount[c] = 45; } // 1.5 s hold
        else if (--holdCount[c] < 0) peak[c] = jmax (level[c], peak[c] - 0.8f);
        held[c] = jmax (held[c], db);
    }
    repaint();
}

void LevelMeter::paint (Graphics& g)
{
    // layout inside this component (150 x 610)
    const float barTop = 10.0f, barW = 30.0f;
    const float barH = (float) getHeight() - 80.0f;
    const float bx[2] = { 48.0f, 86.0f };

    g.setFont (BB::font (14.0f, false));
    g.setColour (BB::textDim);
    for (int d : { 6, 0, -3, -6, -12, -18, -24, -36, -48, -60 })
    {
        const float y = barTop + barH * (1.0f - pos ((float) d));
        g.drawText ((d > 0 ? "+" : "") + String (d), Rectangle<float> (0, y - 8, 40, 16), Justification::centredRight);
    }

    for (int c = 0; c < 2; ++c)
    {
        auto bar = Rectangle<float> (bx[c], barTop, barW, barH);
        g.setColour (Colour (0xff0b0b0a)); g.fillRoundedRectangle (bar, 3.0f);
        g.setColour (Colours::black);      g.drawRoundedRectangle (bar, 3.0f, 1.0f);

        const float fill = barH * pos (level[c]);
        ColourGradient grad (Colour (0xff5fa055), 0, bar.getBottom(), Colour (0xffe0463a), 0, bar.getY(), false);
        grad.addColour (0.55, Colour (0xff9cc45a));
        grad.addColour (0.80, Colour (0xffe6c34a));
        grad.addColour (0.90, Colour (0xffe8783a));
        g.saveState();
        g.reduceClipRegion (bar.withTop (bar.getBottom() - fill).reduced (1, 0).toNearestInt());
        g.setGradientFill (grad);
        g.fillRect (bar.reduced (1));
        // LED segments
        g.setColour (Colour (0xff0b0b0a));
        for (float y = bar.getBottom() - 5.0f; y > bar.getY(); y -= 7.0f) g.fillRect (bar.getX(), y - 2.0f, barW, 2.0f);
        g.restoreState();

        const float py = bar.getBottom() - barH * pos (peak[c]);
        if (peak[c] > -60.0f) { g.setColour (Colour (0xfff2e6cc)); g.fillRect (bar.getX() + 1, py - 1, barW - 2, 2.0f); }

        g.setColour (BB::text);
        g.setFont (BB::font (16.0f));
        g.drawText (c == 0 ? "L" : "R", Rectangle<float> (bx[c], bar.getBottom() + 4, barW, 18), Justification::centred);

        auto box = Rectangle<float> (14.0f + c * 62.0f, bar.getBottom() + 28, 56, 24);
        g.setColour (Colour (0xff121110)); g.fillRoundedRectangle (box, 3.0f);
        g.setColour (BB::edge);            g.drawRoundedRectangle (box, 3.0f, 1.0f);
        g.setColour (held[c] > 0.0f ? Colour (0xffff6a55) : BB::readout);
        g.setFont (BB::font (16.0f, false));
        g.drawText (held[c] <= -89.0f ? String ("-inf") : String (held[c], 1), box, Justification::centred);
    }
}

// ===========================================================================
BigBoyPanel::BigBoyPanel (BigBoyProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);

    for (auto* k : { (Knob*) &input, (Knob*) &output, (Knob*) &mix })
    {
        k->setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (*k);
    }
    stage.setRotaryParameters (MathConstants<float>::twoPi - MathConstants<float>::pi / 3.0f,
                               MathConstants<float>::twoPi + MathConstants<float>::pi / 3.0f, true);
    stage.setMouseDragSensitivity (120);
    addAndMakeVisible (stage);

    input.setTitle ("Input");  output.setTitle ("Output");  mix.setTitle ("Mix");  stage.setTitle ("Stage");
    input.setDoubleClickReturnValue (true, 0.0);
    output.setDoubleClickReturnValue (true, 0.0);
    mix.setDoubleClickReturnValue (true, 100.0);

    auto& st = proc.apvts;
    inAtt    = std::make_unique<SA> (st, ParamIDs::input,  input);
    outAtt   = std::make_unique<SA> (st, ParamIDs::output, output);
    mixAtt   = std::make_unique<SA> (st, ParamIDs::mix,    mix);
    stageAtt = std::make_unique<SA> (st, ParamIDs::stage,  stage);
    agAtt    = std::make_unique<BA> (st, ParamIDs::autoGain, autoGain);
    addAndMakeVisible (autoGain);

    const char* names[] = { "I  CLEAN", "II  WARM", "III  CRUNCH", "IV  FILTH" };
    for (int i = 0; i < 4; ++i)
    {
        auto* l = leds.add (new StageLed (names[i]));
        l->onClick = [this, i] { stage.setValue (i, sendNotificationSync); };
        addAndMakeVisible (l);
    }

    for (auto* k : { (Slider*) &input, (Slider*) &output, (Slider*) &mix, (Slider*) &stage })
        k->onValueChange = [this] { repaint(); };
    autoGain.onClick = [this] { repaint(); };

    // top bar
    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &aBtn, &bBtn, &copyBtn, &helpBtn, &meterInBtn, &meterOutBtn })
        addAndMakeVisible (b);
    prevBtn.onClick = [this] { proc.presets.previous(); refreshPresetBox(); };
    nextBtn.onClick = [this] { proc.presets.next();     refreshPresetBox(); };
    saveBtn.onClick = [this] { showSaveDialog(); };
    helpBtn.onClick = [this] { showHelp(); };
    aBtn.onClick    = [this] { proc.selectAB (0); timerCallback(); };
    bBtn.onClick    = [this] { proc.selectAB (1); timerCallback(); };
    copyBtn.onClick = [this] { proc.copyAToB(); };
    copyBtn.setTooltip ("Copy A settings to B");
    meterInBtn.onClick  = [this] { meterShowsOut = false; repaint(); };
    meterOutBtn.onClick = [this] { meterShowsOut = true;  repaint(); };

    presetBox.setTitle ("Preset");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.presets.getCurrentIndex()) proc.presets.load (idx);
        lastPresetName = proc.presets.getCurrentName();
    };
    addAndMakeVisible (presetBox);
    refreshPresetBox();

    osBox.addItemList ({ "1x", "2x", "4x", "8x" }, 1);
    osBox.setTitle ("Oversampling");
    osAtt = std::make_unique<CA> (st, ParamIDs::oversampling, osBox);
    addAndMakeVisible (osBox);

    addAndMakeVisible (meter);
    meter.addMouseListener (this, false);

    wordmark = ImageCache::getFromMemory (BinaryData::BleakAudioWordmark_png, BinaryData::BleakAudioWordmark_pngSize);
    addChildComponent (about);

    currentStage = roundToInt (stage.getValue());
    for (int i = 0; i < 4; ++i) { valveGlow[i] = (i == currentStage) ? 1.0f : 0.0f; leds[i]->lit = (i == currentStage); }
    startTimerHz (30);
}

void BigBoyPanel::mouseDown (const MouseEvent& e)
{
    if (e.eventComponent == &meter)
        for (int c = 0; c < 2; ++c) meter.held[c] = -90.0f;
}

BigBoyPanel::~BigBoyPanel() { setLookAndFeel (nullptr); }

void BigBoyPanel::refreshPresetBox()
{
    presetBox.clear (dontSendNotification);
    const auto names = proc.presets.getNames();
    for (int i = 0; i < names.size(); ++i)
    {
        if (i == proc.presets.getNumFactory() && i > 0) presetBox.addSeparator();
        presetBox.addItem (names[i], i + 1);
    }
    presetBox.setSelectedId (proc.presets.getCurrentIndex() + 1, dontSendNotification);
    if (proc.presets.getCurrentIndex() < 0) presetBox.setText (proc.presets.getCurrentName(), dontSendNotification);
    lastPresetName = proc.presets.getCurrentName();
}

void BigBoyPanel::showSaveDialog()
{
    auto* w = new AlertWindow ("Save preset", "Preset name:", MessageBoxIconType::NoIcon);
    w->setLookAndFeel (&lnf);
    w->addTextEditor ("name", proc.presets.getCurrentName());
    w->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    SafePointer<BigBoyPanel> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r == 1 && safe != nullptr)
        {
            safe->proc.presets.saveUser (w->getTextEditorContents ("name"));
            safe->refreshPresetBox();
        }
    }), true);
}

void BigBoyPanel::showHelp()
{
    about.setVisible (true);
    about.toFront (false);
}

AboutOverlay::AboutOverlay()
{
    logo = ImageCache::getFromMemory (BinaryData::BleakAudioLogo_png, BinaryData::BleakAudioLogo_pngSize);
    setInterceptsMouseClicks (true, false);
}

void AboutOverlay::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.82f));
    auto card = getLocalBounds().toFloat().withSizeKeepingCentre (720, 640);
    g.setColour (Colour (0xff1f1d1a)); g.fillRoundedRectangle (card, 8.0f);
    g.setColour (Colour (0xff6d665a)); g.drawRoundedRectangle (card, 8.0f, 1.0f);

    auto logoArea = card.reduced (60, 40).withHeight (260);
    g.drawImage (logo, logoArea, RectanglePlacement::centred);

    spacedText (g, String::fromUTF8 ("THE BIG BOY  \xc2\xb7  v" JucePlugin_VersionString), card.withTrimmedTop (310).withHeight (30), 26.0f, 0.06f,
                Colour (0xffece4d2));
    const char* lines[] = {
        "4-stage stereo preamp by Bleak Audio",
        "",
        "INPUT drives the selected stage harder",
        "STAGE picks the voice, I Clean to IV Filth (click or drag the knob, or click a light)",
        "AUTO GAIN keeps the output as loud as the input; OUTPUT then trims",
        "MIX blends the dry signal back in",
        "",
        "Drag knobs up/down, double-click to reset. Click the meter to clear its peaks.",
        "User presets: ~/Library/Audio/Presets/Bleak Audio/The Big Boy",
    };
    float y = card.getY() + 350;
    for (auto* l : lines)
    {
        spacedText (g, String::fromUTF8 (l), { card.getX() + 30, y, card.getWidth() - 60, 22 }, 18.0f, 0.02f,
                    BB::textDim, Justification::centred, false);
        y += 24;
    }
    spacedText (g, "click anywhere to close", { card.getX(), card.getBottom() - 40, card.getWidth(), 20 }, 15.0f, 0.04f,
                BB::amber.withAlpha (0.8f), Justification::centred, false);
}

void BigBoyPanel::timerCallback()
{
    const int s = roundToInt (stage.getValue());
    currentStage = s;
    bool glowChanged = false;
    for (int i = 0; i < 4; ++i)
    {
        const float target = (i == s) ? 1.0f : 0.0f;
        if (std::abs (valveGlow[i] - target) > 0.002f) { valveGlow[i] += (target - valveGlow[i]) * 0.18f; glowChanged = true; }
        leds[i]->lit = (i == s);
        leds[i]->repaint();
    }

    auto& src = meterShowsOut ? proc.meterOut : proc.meterIn;
    meter.update (src[0].exchange (0.0f), src[1].exchange (0.0f));
    (meterShowsOut ? proc.meterIn : proc.meterOut)[0] = 0.0f;
    (meterShowsOut ? proc.meterIn : proc.meterOut)[1] = 0.0f;

    aBtn.setToggleState (proc.getABSlot() == 0, dontSendNotification);
    bBtn.setToggleState (proc.getABSlot() == 1, dontSendNotification);
    meterInBtn.setToggleState  (! meterShowsOut, dontSendNotification);
    meterOutBtn.setToggleState (meterShowsOut,   dontSendNotification);

    if (proc.presets.getCurrentName() != lastPresetName) refreshPresetBox();

    if (glowChanged) repaint (14, 70, 1082, 370);
    repaint (600, 700, 140, 60);   // auto gain readout
}

void BigBoyPanel::resized()
{
    prevBtn.setBounds (156, 10, 44, 36);
    nextBtn.setBounds (199, 10, 44, 36);
    presetBox.setBounds (255, 10, 280, 36);
    saveBtn.setBounds (543, 10, 52, 36);
    aBtn.setBounds (611, 10, 44, 36);
    bBtn.setBounds (654, 10, 44, 36);
    copyBtn.setBounds (708, 10, 52, 36);
    about.setBounds (getLocalBounds());
    osBox.setBounds (1140, 10, 80, 36);
    helpBtn.setBounds (1228, 10, 40, 36);

    input.setBounds  (60,  500, 150, 150);
    stage.setBounds  (300, 518, 150, 150);
    for (int i = 0; i < 4; ++i) leds[i]->setBounds (462, 546 + i * 34, 140, 30);
    autoGain.setBounds (642, 600, 76, 76);
    output.setBounds (790, 500, 150, 150);
    mix.setBounds    (960, 520, 120, 120);

    meterInBtn.setBounds (1139, 126, 56, 34);
    meterOutBtn.setBounds (1194, 126, 56, 34);
    meter.setBounds (1120, 186, 150, 610);
}

void BigBoyPanel::drawValveBay (Graphics& g, Rectangle<float> bay)
{
    g.setColour (Colour (0xff0f0e0d));
    g.fillRoundedRectangle (bay, 6.0f);

    const float vw = 96, vh = 230, gap = 56, plate = 330;
    const float rowW = vw * 4 + gap * 4 + plate;
    const float x0 = bay.getX() + (bay.getWidth() - rowW) * 0.5f;
    float vx[4];
    vx[0] = x0; vx[1] = x0 + vw + gap;
    vx[2] = vx[1] + vw + gap + plate + gap; vx[3] = vx[2] + vw + gap;
    const float vy = bay.getBottom() - 34 - vh;

    for (int i = 0; i < 4; ++i)
    {
        auto glass = Rectangle<float> (vx[i], vy, vw, vh);
        const float glow = 0.07f + 0.93f * valveGlow[i];

        // warm halo
        ColourGradient halo (Colour (0xfff29632).withAlpha (0.35f * glow), glass.getCentreX(), vy + 105,
                             Colour (0x00f29632), glass.getCentreX() + 90, vy + 105, true);
        g.setGradientFill (halo);
        g.fillEllipse (glass.getCentreX() - 90, vy + 30, 180, 150);

        Path bulb; bulb.addRoundedRectangle (glass.getX(), glass.getY(), vw, vh, 46.0f, 46.0f, true, true, false, false);
        g.setColour (Colour (0xffbec8cd).withAlpha (0.07f)); g.fillPath (bulb);
        g.setColour (Colour (0xffdce1e6).withAlpha (0.18f)); g.strokePath (bulb, PathStrokeType (1.0f));

        auto anode = Rectangle<float> (vx[i] + 18, vy + 40, vw - 36, 120);
        g.setColour (Colour (0xff2a2723)); g.fillRoundedRectangle (anode, 8.0f);
        g.setColour (Colour (0xff4a453e)); g.drawRoundedRectangle (anode, 8.0f, 1.0f);

        ColourGradient fil (Colour (0xffffd58a).withAlpha (glow), anode.getCentreX(), vy + 105,
                            Colour (0x00f0781e), anode.getCentreX() + 20, vy + 105, true);
        fil.addColour (0.55, Colour (0xfff08a24).withAlpha (glow));
        g.setGradientFill (fil);
        g.fillRoundedRectangle (vx[i] + 30, vy + 70, vw - 60, 70, 30.0f);

        g.setColour (Colour (0xff141312));
        g.fillRoundedRectangle (vx[i] + 8, vy + vh - 25, vw - 16, 26, 6.0f);
        g.setColour (Colour (0xff3a3631));
        g.drawRoundedRectangle (vx[i] + 8, vy + vh - 25, vw - 16, 26, 6.0f, 1.0f);
    }

    // grille slats
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (bay.toNearestInt());
        g.setColour (Colour (0xff262420).withAlpha (0.92f));
        for (float y = bay.getY() + 11; y < bay.getBottom(); y += 17) g.fillRect (bay.getX(), y, bay.getWidth(), 6.0f);
    }

    // edge shadow
    g.setColour (Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (bay, 6.0f, 3.0f);

    // nameplate
    auto np = Rectangle<float> (0, 0, 330, 150).withCentre (bay.getCentre());
    DropShadow (Colours::black.withAlpha (0.7f), 24, { 0, 8 }).drawForRectangle (g, np.toNearestInt());
    g.setColour (Colour (0xff1f1d1a)); g.fillRoundedRectangle (np, 4.0f);
    g.setColour (Colour (0xff6d665a)); g.drawRoundedRectangle (np, 4.0f, 1.0f);
    g.setColour (Colour (0xff3f3a33)); g.drawRoundedRectangle (np.reduced (5), 2.0f, 1.0f);
    spacedText (g, "THE BIG BOY", np.withHeight (60).translated (0, 22), 56.0f, 0.08f, Colour (0xffece4d2));
    spacedText (g, String::fromUTF8 ("\xe2\x80\x94  4-STAGE STEREO PREAMP  \xe2\x80\x94"),
                np.withHeight (20).translated (0, 86), 17.0f, 0.18f, Colour (0xffb3ab99), Justification::centred, false);

    const char* nm[] = { "I  \xc2\xb7  CLEAN", "II  \xc2\xb7  WARM", "III  \xc2\xb7  CRUNCH", "IV  \xc2\xb7  FILTH" };
    auto line = np.withHeight (20).translated (0, 114);
    g.setColour (BB::amber.withAlpha (0.4f)); g.fillEllipse (line.getCentreX() - 68, line.getCentreY() - 7, 14, 14);
    g.setColour (BB::amber);                  g.fillEllipse (line.getCentreX() - 65, line.getCentreY() - 4, 9, 9);
    spacedText (g, "STAGE " + String::fromUTF8 (nm[currentStage]), line.translated (12, 0), 16.0f, 0.04f, BB::text,
                Justification::centred, false);

    for (auto pt : { bay.getTopLeft() + Point<float> (16, 16), bay.getTopRight() + Point<float> (-16, 16),
                     bay.getBottomLeft() + Point<float> (16, -16), bay.getBottomRight() + Point<float> (-16, -16) })
    {
        g.setColour (Colour (0xff2a2723)); g.fillEllipse (pt.x - 6, pt.y - 6, 12, 12);
        g.setColour (Colour (0xff4a463f)); g.fillEllipse (pt.x - 3, pt.y - 3, 6, 6);
    }
}

static void valueBox (Graphics& g, Rectangle<float> r, const String& s)
{
    g.setColour (Colour (0xff121110)); g.fillRoundedRectangle (r, 3.0f);
    g.setColour (BB::edge);            g.drawRoundedRectangle (r, 3.0f, 1.0f);
    g.setColour (BB::readout);
    g.setFont (BB::font (17.0f, false));
    g.drawText (s, r, Justification::centred);
}

static String dbText (double v) { return (v > 0.05 ? "+" : "") + String (v, 1) + " dB"; }

void BigBoyPanel::drawKnobLabels (Graphics& g)
{
    auto title = [&] (const String& s, float cx, float y) { spacedText (g, s, { cx - 80, y, 160, 26 }, 23.0f, 0.04f, BB::text); };
    auto scale = [&] (const String& l, const String& m, const String& r, float cx, float y, float w)
    {
        g.setFont (BB::font (15.0f, false)); g.setColour (BB::textDim);
        g.drawText (l, Rectangle<float> (cx - w / 2, y, w, 18), Justification::centredLeft);
        g.drawText (m, Rectangle<float> (cx - w / 2, y, w, 18), Justification::centred);
        g.drawText (r, Rectangle<float> (cx - w / 2, y, w, 18), Justification::centredRight);
    };

    title ("INPUT", 135, 472);
    scale ("-24", "dB", "+24", 135, 652, 150);
    valueBox (g, { 95, 680, 80, 26 }, dbText (input.getValue()));

    title ("STAGE", 375, 490);
    spacedText (g, String::fromUTF8 ("CLEAN  \xe2\x86\x92  DIRTY"), { 300, 684, 300, 18 }, 15.0f, 0.04f, BB::textDim,
                Justification::centred, false);

    const bool ag = autoGain.getToggleState();
    g.setColour (ag ? BB::amber.withAlpha (0.35f) : Colours::transparentBlack);
    g.fillEllipse (674, 510, 16, 16);
    g.setColour (ag ? BB::amber : BB::amberDim);
    g.fillEllipse (676, 512, 12, 12);
    spacedText (g, "AUTO", { 600, 534, 164, 24 }, 23.0f, 0.04f, BB::text);
    spacedText (g, "GAIN", { 600, 558, 164, 24 }, 23.0f, 0.04f, BB::text);
    const String agTxt = ag ? ("AG " + dbText (proc.autoGainDb.load())) : String ("matches out to in");
    spacedText (g, agTxt, { 600, 690, 164, 18 }, 15.0f, 0.03f, ag ? BB::readout : BB::textDim, Justification::centred, false);

    title ("OUTPUT", 865, 472);
    scale ("-24", "dB", "+24", 865, 652, 150);
    valueBox (g, { 815, 680, 100, 26 }, (ag ? "TRIM " : "") + dbText (output.getValue()));

    title ("MIX", 1020, 492);
    scale ("DRY", "", "WET", 1020, 642, 130);
    valueBox (g, { 985, 668, 70, 26 }, String (roundToInt (mix.getValue())) + "%");
}

void BigBoyPanel::paint (Graphics& g)
{
    g.fillAll (BB::bg);

    // ---- top bar ----
    g.setColour (BB::bar); g.fillRect (0, 0, 1280, 56);
    g.setColour (Colours::black); g.fillRect (0, 56, 1280, 1);
    g.setOpacity (0.92f);
    g.drawImage (wordmark, Rectangle<float> (16, 12, 120, 32), RectanglePlacement::xLeft | RectanglePlacement::yMid);
    g.setOpacity (1.0f);
    g.setFont (BB::font (17.0f, false)); g.setColour (BB::textDim);
    g.drawText ("Oversampling", Rectangle<int> (1030, 10, 100, 36), Justification::centredRight);

    // ---- valve bay ----
    drawValveBay (g, { 14, 70, 1082, 370 });

    // ---- control panel ----
    auto panel = Rectangle<float> (14, 454, 1082, 352);
    ColourGradient pg (Colour (0xff2a2824), 0, panel.getY(), Colour (0xff211f1c), 0, panel.getBottom(), false);
    g.setGradientFill (pg); g.fillRoundedRectangle (panel, 6.0f);
    g.setColour (Colours::black); g.drawRoundedRectangle (panel, 6.0f, 1.0f);
    g.setColour (Colours::white.withAlpha (0.05f)); g.drawHorizontalLine (455, 20, 1090);
    g.setColour (Colour (0xff3b3832));
    for (float x : { 258.0f, 600.0f, 764.0f }) g.fillRect (x, panel.getY() + 30, 1.0f, panel.getHeight() - 60);
    drawKnobLabels (g);

    // ---- meter column ----
    g.setColour (Colour (0xff181715)); g.fillRect (1110, 57, 170, 763);
    g.setColour (Colours::black); g.fillRect (1110, 57, 1, 763);
    spacedText (g, "LEVEL", { 1110, 84, 170, 26 }, 21.0f, 0.06f, BB::text);
    spacedText (g, String::fromUTF8 ("PEAK dBFS  \xc2\xb7  ") + (meterShowsOut ? "OUTPUT" : "INPUT"), { 1110, 796, 170, 18 }, 14.0f, 0.04f,
                BB::textDim, Justification::centred, false);
}

// ===========================================================================
BigBoyEditor::BigBoyEditor (BigBoyProcessor& p) : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (640, 410, 1600, 1025);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setSize (1024, 656);
}

void BigBoyEditor::resized()
{
    const float s = (float) getWidth() / (float) W;
    panel.setBounds (0, 0, W, H);
    panel.setTransform (AffineTransform::scale (s));
}
