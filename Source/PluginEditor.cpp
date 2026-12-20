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

static void drawLabel (Graphics& g, const String& s, Rectangle<float> r, float height, float kerning, Colour c,
                  Justification j = Justification::centred, bool semibold = true, bool engraved = false)
{
    auto f = BB::font (height, semibold);
    f.setExtraKerningFactor (kerning);
    g.setFont (f);
    if (engraved)
    {
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawText (s, r.translated (0, 1.0f), j, false);
    }
    g.setColour (c);
    g.drawText (s, r, j, false);
}

static void screw (Graphics& g, Point<float> c, float r = 6.0f, float angle = 0.6f)
{
    ColourGradient head (Colour (0xff5a5650), c.x - r, c.y - r, Colour (0xff1d1b19), c.x + r, c.y + r, false);
    g.setGradientFill (head);
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.0f);
    g.setColour (Colour (0xff141311));
    const float dx = std::cos (angle) * r * 0.75f, dy = std::sin (angle) * r * 0.75f;
    g.drawLine (c.x - dx, c.y - dy, c.x + dx, c.y + dy, 1.6f);
}

// engraved vertical rule
static void rule (Graphics& g, float x, float y0, float y1)
{
    g.setColour (Colours::black.withAlpha (0.55f)); g.fillRect (x, y0, 1.0f, y1 - y0);
    g.setColour (Colours::white.withAlpha (0.05f)); g.fillRect (x + 1.0f, y0, 1.0f, y1 - y0);
}

// recessed readout window
static void readout (Graphics& g, Rectangle<float> r, const String& s, Colour c = BB::readout)
{
    g.setColour (Colour (0xff0e0d0c)); g.fillRoundedRectangle (r, 3.0f);
    ColourGradient inner (Colours::black.withAlpha (0.6f), 0, r.getY(), Colours::transparentBlack, 0, r.getY() + 6, false);
    g.setGradientFill (inner); g.fillRoundedRectangle (r, 3.0f);
    g.setColour (Colours::white.withAlpha (0.06f)); g.drawLine (r.getX() + 3, r.getBottom() + 0.5f, r.getRight() - 3, r.getBottom() + 0.5f, 1.0f);
    g.setColour (Colours::black.withAlpha (0.8f));  g.drawRoundedRectangle (r, 3.0f, 1.0f);
    auto f = BB::font (16.0f, false); f.setExtraKerningFactor (0.04f);
    g.setFont (f); g.setColour (c);
    g.drawText (s, r, Justification::centred);
}

// ===========================================================================
BigBoyLookAndFeel::BigBoyLookAndFeel()
{
    setColour (PopupMenu::backgroundColourId, Colour (0xff1d1c19));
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

    // brushed aluminium: fine concentric "conic" banding
    const int segs = 240;
    for (int i = 0; i < segs; ++i)
    {
        const float a0 = MathConstants<float>::twoPi * i / segs;
        const float a1 = MathConstants<float>::twoPi * (i + 1.3f) / segs;
        const float b = 0.68f + 0.14f * std::cos (4.0f * a0 + 0.4f) + 0.035f * std::cos (13.0f * a0 + 1.3f)
                      + 0.02f * std::cos (37.0f * a0);
        Path p; p.addPieSegment (0, 0, (float) d, (float) d, a0, a1, 0.0f);
        g.setColour (Colour::fromFloatRGBA (b, b * 0.992f, b * 0.975f, 1.0f));
        g.fillPath (p);
    }
    // soft top-left specular, darker lower edge
    ColourGradient spec (Colours::white.withAlpha (0.28f), r * 0.6f, r * 0.45f, Colours::transparentWhite, r * 1.3f, r * 1.4f, true);
    g.setGradientFill (spec);
    g.fillEllipse (0, 0, (float) d, (float) d);
    ColourGradient shade (Colours::transparentBlack, r, r * 0.9f, Colours::black.withAlpha (0.35f), r, (float) d, false);
    g.setGradientFill (shade);
    g.fillEllipse (0, 0, (float) d, (float) d);
    // bevel
    g.setColour (Colours::white.withAlpha (0.45f));
    g.drawEllipse (1.0f, 1.0f, d - 2.0f, d - 2.0f, 1.0f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawEllipse (0.5f, 0.5f, d - 1.0f, d - 1.0f, 1.0f);

    faces[d] = img;
    return img;
}

Image BigBoyLookAndFeel::knobSkirt (int d)
{
    if (auto it = skirts.find (d); it != skirts.end()) return it->second;

    Image img (Image::ARGB, d, d, true);
    Graphics g (img);
    const float r = d * 0.5f;
    ColourGradient base (Colour (0xff2b2926), r, 0, Colour (0xff0b0a09), r, (float) d, false);
    g.setGradientFill (base);
    g.fillEllipse (0, 0, (float) d, (float) d);
    // knurling
    const int ridges = 72;
    for (int i = 0; i < ridges; ++i)
    {
        const float a = MathConstants<float>::twoPi * i / ridges;
        const float light = 0.5f + 0.5f * std::cos (a + 2.4f);   // lit from top-left
        g.setColour (Colours::white.withAlpha (0.03f + 0.09f * light));
        g.drawLine (r + std::sin (a) * r * 0.80f, r - std::cos (a) * r * 0.80f,
                    r + std::sin (a) * r * 0.97f, r - std::cos (a) * r * 0.97f, 1.2f);
    }
    g.setColour (Colours::black.withAlpha (0.8f));
    g.drawEllipse (0.5f, 0.5f, d - 1.0f, d - 1.0f, 1.0f);

    skirts[d] = img;
    return img;
}

void BigBoyLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, Slider& s)
{
    const float size = (float) jmin (w, h);
    const Point<float> c (x + w * 0.5f, y + h * 0.5f);
    auto* knob = dynamic_cast<Knob*> (&s);
    const int ticks = knob != nullptr ? knob->numTicks : 11;
    const ArcMode arc = knob != nullptr ? knob->arcMode : ArcMode::none;
    const float angle = startAngle + pos * (endAngle - startAngle);

    // tick marks
    for (int i = 0; i < ticks; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * (float) i / (float) jmax (1, ticks - 1);
        const bool big = (i == 0 || i == ticks - 1 || (ticks % 2 == 1 && i == ticks / 2) || ticks == 4);
        const float r1 = size * (big ? 0.445f : 0.455f), r2 = size * 0.495f;
        g.setColour (big ? BB::textDim : BB::textDim.withAlpha (0.55f));
        g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a), c.x + r2 * std::sin (a), c.y - r2 * std::cos (a),
                    ticks == 4 ? 2.5f : (big ? 1.8f : 1.2f));
    }

    // value arc
    if (arc != ArcMode::none)
    {
        const float ar = size * 0.405f;
        Path track; track.addCentredArc (c.x, c.y, ar, ar, 0, startAngle, endAngle, true);
        g.setColour (Colour (0xff0c0b0a));
        g.strokePath (track, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));
        const float from = arc == ArcMode::fromCentre ? (startAngle + endAngle) * 0.5f : startAngle;
        if (std::abs (angle - from) > 0.01f)
        {
            Path val; val.addCentredArc (c.x, c.y, ar, ar, 0, jmin (from, angle), jmax (from, angle), true);
            g.setColour (BB::amber.withAlpha (0.25f));
            g.strokePath (val, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (BB::amber);
            g.strokePath (val, PathStrokeType (2.5f, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }

    // knurled skirt with drop shadow
    const int skirt = roundToInt (size * 0.70f);
    {
        Path sh; sh.addEllipse (c.x - skirt / 2.0f, c.y - skirt / 2.0f, (float) skirt, (float) skirt);
        DropShadow (Colours::black.withAlpha (0.75f), (int) (size * 0.09f), { 0, (int) (size * 0.045f) }).drawForPath (g, sh);
    }
    g.drawImageAt (knobSkirt (skirt), roundToInt (c.x - skirt / 2.0f), roundToInt (c.y - skirt / 2.0f));

    // brushed cap
    const int face = roundToInt (size * 0.54f);
    g.drawImageAt (knobFace (face), roundToInt (c.x - face / 2.0f), roundToInt (c.y - face / 2.0f));

    // pointer: ivory line inset into the cap, plus a notch on the skirt
    const float pw = jmax (3.0f, size * 0.024f), pl = face * 0.36f;
    Path ptr; ptr.addRoundedRectangle (-pw / 2, -face / 2.0f + 3.0f, pw, pl, pw / 2);
    auto t = AffineTransform::rotation (angle).translated (c);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillPath (ptr, AffineTransform::rotation (angle).translated (c.x, c.y + 1.0f));
    g.setColour (BB::ivory);
    g.fillPath (ptr, t);
    Path notch; notch.addRectangle (-1.0f, -skirt / 2.0f + 1.0f, 2.0f, skirt * 0.07f);
    g.setColour (BB::ivory.withAlpha (0.7f));
    g.fillPath (notch, t);
}

void BigBoyLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState() || down;
    ColourGradient grad (on ? Colour (0xff2c2925) : (over ? Colour (0xff2a2824) : Colour (0xff24221f)), 0, r.getY(),
                         on ? Colour (0xff1c1a18) : Colour (0xff1a1917), 0, r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Colours::black.withAlpha (0.85f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    if (! on)
    {
        g.setColour (Colours::white.withAlpha (0.06f));
        g.drawLine (r.getX() + 4, r.getY() + 1.5f, r.getRight() - 4, r.getY() + 1.5f, 1.0f);
    }
}

void BigBoyLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool over, bool)
{
    auto f = getTextButtonFont (b, b.getHeight()); f.setExtraKerningFactor (0.06f);
    g.setFont (f);
    g.setColour (b.getToggleState() ? BB::amber : (over ? BB::text : Colour (0xffbdb5a4)));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

void BigBoyLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (Colour (0xff0f0e0d)); g.fillRoundedRectangle (r, 4.0f);
    ColourGradient inner (Colours::black.withAlpha (0.5f), 0, r.getY(), Colours::transparentBlack, 0, r.getY() + 6, false);
    g.setGradientFill (inner); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Colours::black.withAlpha (0.9f)); g.drawRoundedRectangle (r, 4.0f, 1.0f);
    g.setColour (Colours::white.withAlpha (0.05f));
    g.drawLine (r.getX() + 4, r.getBottom() + 0.5f, r.getRight() - 4, r.getBottom() + 0.5f, 1.0f);
    Path arrow;
    const float ax = w - 16.0f, ay = h * 0.5f;
    arrow.startNewSubPath (ax - 4, ay - 2); arrow.lineTo (ax, ay + 2); arrow.lineTo (ax + 4, ay - 2);
    g.setColour (BB::textDim); g.strokePath (arrow, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));
}

void BigBoyLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

// ===========================================================================
void StageLed::paintButton (Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat();
    const auto led = Rectangle<float> (6, r.getCentreY() - 4.5f, 9, 9);
    // bezel
    g.setColour (Colours::black.withAlpha (0.8f)); g.fillEllipse (led.expanded (2.0f));
    if (lit)
    {
        ColourGradient halo (BB::amber.withAlpha (0.45f), led.getCentreX(), led.getCentreY(),
                             BB::amber.withAlpha (0.0f), led.getCentreX() + 12, led.getCentreY(), true);
        g.setGradientFill (halo); g.fillEllipse (led.expanded (10));
        ColourGradient lamp (Colour (0xffffe0a6), led.getCentreX() - 1, led.getCentreY() - 2, BB::amber, led.getCentreX(), led.getBottom(), true);
        g.setGradientFill (lamp);
    }
    else g.setColour (BB::amberDim);
    g.fillEllipse (led);

    const Colour c = lit ? BB::text : (over ? Colour (0xffc9c1b0) : BB::textOff);
    drawLabel (g, numeral, r.withTrimmedLeft (24).withWidth (30), 16.0f, 0.04f, c, Justification::centredLeft, true);
    drawLabel (g, getName(), r.withTrimmedLeft (54), 16.0f, 0.08f, c, Justification::centredLeft, lit);
}

void AutoGainButton::paintButton (Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (3);
    const bool on = getToggleState();
    // recess
    g.setColour (Colour (0xff0b0a09)); g.fillRoundedRectangle (r.expanded (3), 9.0f);
    const float press = (on || down) ? 2.0f : 0.0f;
    auto face = r.withTrimmedBottom (4 - press).translated (0, press);
    if (! on && ! down)
    {
        g.setColour (Colour (0xff4a4640));
        g.fillRoundedRectangle (face.translated (0, 4), 7.0f);
    }
    ColourGradient grad (on ? Colour (0xffece6d7) : Colour (0xffa29c90), 0, face.getY(),
                         on ? Colour (0xffc2bba9) : Colour (0xff7a756b), 0, face.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (face, 7.0f);
    g.setColour (Colours::white.withAlpha (on ? 0.6f : 0.35f));
    g.drawLine (face.getX() + 6, face.getY() + 1.5f, face.getRight() - 6, face.getY() + 1.5f, 1.0f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (face, 7.0f, 1.0f);
    if (over) { g.setColour (Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (face, 7.0f); }
    drawLabel (g, on ? "ON" : "OFF", face, 17.0f, 0.1f, Colour (0xff23211e));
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
    const float barTop = 10.0f, barW = 24.0f;
    const float barH = (float) getHeight() - 84.0f;
    const float bx[2] = { 58.0f, 90.0f };

    // scale + tick lines
    for (int d : { 6, 0, -3, -6, -9, -12, -18, -24, -30, -36, -48, -60 })
    {
        const float y = barTop + barH * (1.0f - pos ((float) d));
        const bool major = (d == 0 || d == -6 || d == -12 || d == -18 || d == -24 || d == -36 || d == -48 || d == -60 || d == 6);
        g.setColour (d == 0 ? BB::amber.withAlpha (0.7f) : BB::textDim.withAlpha (major ? 0.6f : 0.3f));
        g.fillRect (44.0f, y - 0.5f, major ? 9.0f : 5.0f, 1.0f);
        if (major)
            drawLabel (g, (d > 0 ? "+" : "") + String (d), { 0, y - 8, 40, 16 }, 13.0f, 0.02f,
                  d == 0 ? BB::text : BB::textDim, Justification::centredRight, false);
    }

    for (int c = 0; c < 2; ++c)
    {
        auto bar = Rectangle<float> (bx[c], barTop, barW, barH);
        g.setColour (Colour (0xff090908)); g.fillRoundedRectangle (bar.expanded (2), 3.0f);
        g.setColour (Colours::white.withAlpha (0.05f));
        g.drawLine (bar.getX(), bar.getBottom() + 2.5f, bar.getRight(), bar.getBottom() + 2.5f, 1.0f);

        // unlit segments
        const float seg = 6.0f;
        for (float yb = bar.getBottom(); yb > bar.getY() + seg - 1; yb -= seg)
        {
            g.setColour (Colour (0xff151413));
            g.fillRect (bar.getX(), yb - seg + 1.5f, barW, seg - 1.5f);
        }

        const float fill = barH * pos (level[c]);
        ColourGradient grad (Colour (0xff5fa055), 0, bar.getBottom(), Colour (0xffe0463a), 0, bar.getY(), false);
        grad.addColour (0.55, Colour (0xff9cc45a));
        grad.addColour (0.80, Colour (0xffe6c34a));
        grad.addColour (0.90, Colour (0xffe8783a));
        g.setGradientFill (grad);
        for (float yb = bar.getBottom(); yb > bar.getBottom() - fill && yb > bar.getY() + seg - 1; yb -= seg)
            g.fillRect (bar.getX(), yb - seg + 1.5f, barW, seg - 1.5f);

        if (peak[c] > -60.0f)
        {
            const float py = bar.getBottom() - barH * pos (peak[c]);
            g.setColour (BB::ivory); g.fillRect (bar.getX(), py - 1.0f, barW, 2.0f);
        }

        drawLabel (g, c == 0 ? "L" : "R", { bx[c], bar.getBottom() + 8, barW, 16 }, 15.0f, 0.04f, BB::text);
        readout (g, { 22.0f + c * 64.0f, bar.getBottom() + 34, 58, 24 },
                 held[c] <= -89.0f ? String ("-inf") : String (held[c], 1),
                 held[c] > 0.0f ? Colour (0xffff6a55) : BB::readout);
    }
}

// ===========================================================================
AboutOverlay::AboutOverlay()
{
    logo = ImageCache::getFromMemory (BinaryData::BleakAudioLogo_png, BinaryData::BleakAudioLogo_pngSize);
}

void AboutOverlay::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.82f));
    auto card = getLocalBounds().toFloat().withSizeKeepingCentre (720, 640);
    g.setColour (Colour (0xff1f1d1a)); g.fillRoundedRectangle (card, 8.0f);
    g.setColour (Colour (0xff6d665a)); g.drawRoundedRectangle (card, 8.0f, 1.0f);

    g.drawImage (logo, card.reduced (60, 40).withHeight (260), RectanglePlacement::centred);

    drawLabel (g, String::fromUTF8 ("THE BIG BOY  \xc2\xb7  v" JucePlugin_VersionString), card.withTrimmedTop (310).withHeight (30),
          26.0f, 0.06f, Colour (0xffece4d2));
    const char* lines[] = {
        "4-stage stereo preamp by Bleak Audio",
        "",
        "INPUT drives the selected stage harder",
        "STAGE picks the voice, I Clean to IV Filth (click or drag the knob, or click a light)",
        "DRIVE adds or removes harmonics for the selected stage - noon is the stage's own sound",
        "AUTO GAIN keeps the output as loud as the input; OUTPUT then trims; MIX blends in dry",
        "",
        "Drag knobs up/down, double-click to reset. Click the meter to clear its peaks.",
        "User presets: ~/Library/Audio/Presets/Bleak Audio/The Big Boy",
    };
    float y = card.getY() + 350;
    for (auto* l : lines)
    {
        drawLabel (g, String::fromUTF8 (l), { card.getX() + 30, y, card.getWidth() - 60, 22 }, 17.5f, 0.02f,
              BB::textDim, Justification::centred, false);
        y += 24;
    }
    drawLabel (g, "click anywhere to close", { card.getX(), card.getBottom() - 40, card.getWidth(), 20 }, 15.0f, 0.04f,
          BB::amber.withAlpha (0.8f), Justification::centred, false);
}

// ===========================================================================
BigBoyPanel::BigBoyPanel (BigBoyProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);

    for (auto* k : { (Knob*) &input, (Knob*) &output, (Knob*) &mix, (Knob*) &drive })
    {
        k->setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (*k);
    }
    stage.setRotaryParameters (MathConstants<float>::twoPi - MathConstants<float>::pi / 3.0f,
                               MathConstants<float>::twoPi + MathConstants<float>::pi / 3.0f, true);
    stage.setMouseDragSensitivity (120);
    addAndMakeVisible (stage);

    input.setTitle ("Input");  output.setTitle ("Output");  mix.setTitle ("Mix");  stage.setTitle ("Stage");  drive.setTitle ("Drive");
    input.setDoubleClickReturnValue (true, 0.0);
    output.setDoubleClickReturnValue (true, 0.0);
    mix.setDoubleClickReturnValue (true, 100.0);
    drive.setDoubleClickReturnValue (true, 0.0);

    auto& st = proc.apvts;
    inAtt    = std::make_unique<SA> (st, ParamIDs::input,  input);
    outAtt   = std::make_unique<SA> (st, ParamIDs::output, output);
    mixAtt   = std::make_unique<SA> (st, ParamIDs::mix,    mix);
    stageAtt = std::make_unique<SA> (st, ParamIDs::stage,  stage);
    agAtt    = std::make_unique<BA> (st, ParamIDs::autoGain, autoGain);
    addAndMakeVisible (autoGain);

    const char* nums[]  = { "I", "II", "III", "IV" };
    const char* names[] = { "CLEAN", "WARM", "CRUNCH", "FILTH" };
    for (int i = 0; i < 4; ++i)
    {
        auto* l = leds.add (new StageLed (nums[i], names[i]));
        l->onClick = [this, i] { stage.setValue (i, sendNotificationSync); };
        addAndMakeVisible (l);
    }

    for (auto* k : { (Slider*) &input, (Slider*) &output, (Slider*) &mix, (Slider*) &drive })
        k->onValueChange = [this] { repaint (14, 454, 1082, 352); };
    stage.onValueChange = [this] { attachDriveToStage (roundToInt (stage.getValue())); repaint(); };
    autoGain.onClick = [this] { repaint(); };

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

    // fine grain texture, tiled over the panels
    grain = Image (Image::ARGB, 256, 256, true);
    {
        Random rng (7);
        for (int y = 0; y < 256; ++y)
            for (int x = 0; x < 256; ++x)
            {
                const float v = rng.nextFloat();
                grain.setPixelAt (x, y, v > 0.5f ? Colours::white.withAlpha ((v - 0.5f) * 0.05f)
                                                 : Colours::black.withAlpha ((0.5f - v) * 0.09f));
            }
    }

    currentStage = roundToInt (stage.getValue());
    attachDriveToStage (currentStage);
    for (int i = 0; i < 4; ++i) { valveGlow[i] = (i == currentStage) ? 1.0f : 0.0f; leds[i]->lit = (i == currentStage); }
    startTimerHz (30);
}

BigBoyPanel::~BigBoyPanel() { setLookAndFeel (nullptr); }

void BigBoyPanel::attachDriveToStage (int s)
{
    s = jlimit (0, 3, s);
    if (s == driveStage) return;
    driveStage = s;
    driveAtt.reset();
    driveAtt = std::make_unique<SA> (proc.apvts, ParamIDs::drive (s), drive);
    const char* nums[] = { "I", "II", "III", "IV" };
    drive.setTitle (String ("Drive, stage ") + nums[s]);
}

void BigBoyPanel::mouseDown (const MouseEvent& e)
{
    if (e.eventComponent == &meter)
        for (int c = 0; c < 2; ++c) meter.held[c] = -90.0f;
}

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

void BigBoyPanel::timerCallback()
{
    const int s = roundToInt (stage.getValue());
    currentStage = s;
    attachDriveToStage (s);
    bool glowChanged = false;
    for (int i = 0; i < 4; ++i)
    {
        const float target = (i == s) ? 1.0f : 0.0f;
        if (std::abs (valveGlow[i] - target) > 0.002f) { valveGlow[i] += (target - valveGlow[i]) * 0.18f; glowChanged = true; }
        if (leds[i]->lit != (i == s)) { leds[i]->lit = (i == s); leds[i]->repaint(); }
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

    if (glowChanged) repaint (14, 66, 1082, 378);
    repaint (700, 698, 110, 28);   // auto gain readout
}

// ---------------------------------------------------------------------------
// Layout (panel coordinates, 1280 x 820)
namespace L
{
    constexpr float plateX = 14, plateY = 456, plateW = 1082, plateH = 350;
    constexpr float titleY = 500, knobY = 534, scaleY = 670, boxY = 700;
    constexpr float inputCx = 112, stageCx = 282, driveCx = 602, agCx = 754, outputCx = 890, mixCx = 1028;
    constexpr int   knob = 132, mixKnob = 112;
}

void BigBoyPanel::resized()
{
    prevBtn.setBounds (156, 12, 32, 32);
    nextBtn.setBounds (187, 12, 32, 32);
    presetBox.setBounds (227, 12, 280, 32);
    saveBtn.setBounds (515, 12, 56, 32);
    aBtn.setBounds (591, 12, 34, 32);
    bBtn.setBounds (624, 12, 34, 32);
    copyBtn.setBounds (666, 12, 64, 32);
    osBox.setBounds (1150, 12, 72, 32);
    helpBtn.setBounds (1232, 12, 34, 32);

    auto knobAt = [] (Component& c, float cx, float y, int size) { c.setBounds (roundToInt (cx - size / 2.0f), roundToInt (y), size, size); };
    knobAt (input,  L::inputCx,  L::knobY, L::knob);
    knobAt (stage,  L::stageCx,  L::knobY + 6, L::knob);
    knobAt (drive,  L::driveCx,  L::knobY, L::knob);
    knobAt (output, L::outputCx, L::knobY, L::knob);
    knobAt (mix,    L::mixCx,    L::knobY + 10, L::mixKnob);
    for (int i = 0; i < 4; ++i) leds[i]->setBounds (362, 554 + i * 30, 140, 28);
    autoGain.setBounds (roundToInt (L::agCx - 38), 616, 76, 76);

    meterInBtn.setBounds (1141, 120, 52, 30);
    meterOutBtn.setBounds (1192, 120, 52, 30);
    meter.setBounds (1112, 170, 166, 620);
    about.setBounds (getLocalBounds());
}

// ---------------------------------------------------------------------------
void BigBoyPanel::drawValveBay (Graphics& g, Rectangle<float> bay)
{
    // recessed bay with bevelled frame
    g.setColour (Colour (0xff2a2824)); g.fillRoundedRectangle (bay.expanded (4), 8.0f);
    g.setColour (Colours::white.withAlpha (0.06f)); g.drawRoundedRectangle (bay.expanded (3.5f), 8.0f, 1.0f);
    g.setColour (Colour (0xff0d0c0b)); g.fillRoundedRectangle (bay, 6.0f);

    // warm back glow behind the lit valve
    const float vw = 92, vh = 236, gap = 60, plate = 340;
    const float rowW = vw * 4 + gap * 4 + plate;
    const float x0 = bay.getX() + (bay.getWidth() - rowW) * 0.5f;
    float vx[4];
    vx[0] = x0; vx[1] = x0 + vw + gap;
    vx[2] = vx[1] + vw + gap + plate + gap; vx[3] = vx[2] + vw + gap;
    const float vy = bay.getBottom() - 30 - vh;

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (bay.toNearestInt());
        for (int i = 0; i < 4; ++i)
        {
            const float glow = valveGlow[i];
            if (glow < 0.01f) continue;
            ColourGradient back (Colour (0xffd2701e).withAlpha (0.22f * glow), vx[i] + vw / 2, vy + 110,
                                 Colour (0x00d2701e), vx[i] + vw / 2 + 170, vy + 110, true);
            g.setGradientFill (back);
            g.fillEllipse (vx[i] + vw / 2 - 170, vy - 40, 340, 300);
        }
    }

    for (int i = 0; i < 4; ++i)
    {
        const float glow = 0.06f + 0.94f * valveGlow[i];
        auto glass = Rectangle<float> (vx[i], vy, vw, vh - 22);

        // socket
        auto sock = Rectangle<float> (vx[i] - 6, vy + vh - 26, vw + 12, 26);
        ColourGradient sg (Colour (0xff2a2724), 0, sock.getY(), Colour (0xff0e0d0c), 0, sock.getBottom(), false);
        g.setGradientFill (sg); g.fillRoundedRectangle (sock, 4.0f);
        g.setColour (Colours::white.withAlpha (0.07f)); g.drawLine (sock.getX() + 4, sock.getY() + 1, sock.getRight() - 4, sock.getY() + 1, 1.0f);

        Path bulb; bulb.addRoundedRectangle (glass.getX(), glass.getY(), glass.getWidth(), glass.getHeight(), 44.0f, 44.0f, true, true, false, false);
        g.setColour (Colour (0xffbec8cd).withAlpha (0.06f)); g.fillPath (bulb);

        // getter flash (silvered top)
        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (bulb);
            ColourGradient getter (Colour (0xffa9aeb2).withAlpha (0.55f), 0, glass.getY(), Colour (0x00a9aeb2), 0, glass.getY() + 46, false);
            g.setGradientFill (getter); g.fillRect (glass.withHeight (46));
        }

        // mica + anode
        g.setColour (Colour (0xff6b655c).withAlpha (0.5f)); g.fillRect (vx[i] + 10, vy + 38, vw - 20, 3.0f);
        auto anode = Rectangle<float> (vx[i] + 20, vy + 50, vw - 40, 118);
        ColourGradient an (Colour (0xff35322d), anode.getX(), 0, Colour (0xff1b1a18), anode.getRight(), 0, false);
        an.addColour (0.5, Colour (0xff2a2723));
        g.setGradientFill (an); g.fillRoundedRectangle (anode, 6.0f);
        g.setColour (Colour (0xff4a453e)); g.drawRoundedRectangle (anode, 6.0f, 1.0f);
        g.setColour (Colours::black.withAlpha (0.5f)); g.fillRect (anode.getCentreX() - 4, anode.getY() + 8, 8.0f, anode.getHeight() - 16);
        g.setColour (Colour (0xff6b655c).withAlpha (0.5f)); g.fillRect (vx[i] + 10, vy + 172, vw - 20, 3.0f);

        // filament glow
        ColourGradient fil (Colour (0xffffdc9a).withAlpha (glow), anode.getCentreX(), vy + 108,
                            Colour (0x00f0781e), anode.getCentreX() + 24, vy + 108, true);
        fil.addColour (0.45, Colour (0xfff08a24).withAlpha (glow * 0.9f));
        g.setGradientFill (fil);
        g.fillRoundedRectangle (anode.getCentreX() - 24, vy + 74, 48, 68, 24.0f);

        // glass edge + reflection
        g.setColour (Colour (0xffdce1e6).withAlpha (0.16f)); g.strokePath (bulb, PathStrokeType (1.0f));
        ColourGradient refl (Colours::white.withAlpha (0.0f), glass.getX() + 8, 0, Colours::white.withAlpha (0.0f), glass.getX() + 22, 0, false);
        refl.addColour (0.5, Colours::white.withAlpha (0.10f));
        g.setGradientFill (refl);
        g.fillRoundedRectangle (glass.getX() + 8, glass.getY() + 30, 14, glass.getHeight() - 50, 7.0f);
    }

    // louvred grille
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (bay.toNearestInt());
        for (float y = bay.getY() + 12; y < bay.getBottom(); y += 20)
        {
            ColourGradient slat (Colour (0xff302d29).withAlpha (0.93f), 0, y, Colour (0xff1a1917).withAlpha (0.93f), 0, y + 5, false);
            g.setGradientFill (slat);
            g.fillRect (bay.getX(), y, bay.getWidth(), 5.0f);
            g.setColour (Colours::white.withAlpha (0.08f)); g.fillRect (bay.getX(), y, bay.getWidth(), 1.0f);
            g.setColour (Colours::black.withAlpha (0.35f)); g.fillRect (bay.getX(), y + 5, bay.getWidth(), 1.5f);
        }
        // inner shadow at the edges of the bay
        ColourGradient top (Colours::black.withAlpha (0.7f), 0, bay.getY(), Colours::transparentBlack, 0, bay.getY() + 30, false);
        g.setGradientFill (top); g.fillRect (bay.withHeight (30));
        ColourGradient left (Colours::black.withAlpha (0.5f), bay.getX(), 0, Colours::transparentBlack, bay.getX() + 40, 0, false);
        g.setGradientFill (left); g.fillRect (bay.withWidth (40));
        ColourGradient right (Colours::transparentBlack, bay.getRight() - 40, 0, Colours::black.withAlpha (0.5f), bay.getRight(), 0, false);
        g.setGradientFill (right); g.fillRect (bay.withTrimmedLeft (bay.getWidth() - 40));
    }

    // nameplate
    auto np = Rectangle<float> (0, 0, 340, 156).withCentre (bay.getCentre());
    DropShadow (Colours::black.withAlpha (0.8f), 26, { 0, 10 }).drawForRectangle (g, np.toNearestInt());
    ColourGradient plateGrad (Colour (0xff2b2925), 0, np.getY(), Colour (0xff1b1a17), 0, np.getBottom(), false);
    g.setGradientFill (plateGrad); g.fillRoundedRectangle (np, 5.0f);
    g.setTiledImageFill (grain, 0, 0, 1.0f); g.fillRoundedRectangle (np, 5.0f);
    g.setColour (Colours::white.withAlpha (0.12f)); g.drawLine (np.getX() + 6, np.getY() + 1.0f, np.getRight() - 6, np.getY() + 1.0f, 1.0f);
    g.setColour (Colours::black.withAlpha (0.9f)); g.drawRoundedRectangle (np, 5.0f, 1.0f);
    auto inset = np.reduced (14, 12);
    g.setColour (Colours::black.withAlpha (0.5f)); g.drawRoundedRectangle (inset, 3.0f, 1.0f);
    g.setColour (Colours::white.withAlpha (0.05f)); g.drawRoundedRectangle (inset.translated (0, 1), 3.0f, 1.0f);
    for (auto pt : { np.getTopLeft() + Point<float> (8, 8), np.getTopRight() + Point<float> (-8, 8),
                     np.getBottomLeft() + Point<float> (8, -8), np.getBottomRight() + Point<float> (-8, -8) })
        screw (g, pt, 3.5f, 0.9f);

    drawLabel (g, "THE BIG BOY", np.withHeight (60).translated (0, 24), 56.0f, 0.09f, Colour (0xffefe7d5), Justification::centred, true, true);
    drawLabel (g, String::fromUTF8 ("\xe2\x80\x94   4-STAGE STEREO PREAMP   \xe2\x80\x94"), np.withHeight (18).translated (0, 86), 15.0f, 0.16f,
          Colour (0xffa9a18f), Justification::centred, false, true);

    const char* nm[] = { "I  \xc2\xb7  CLEAN", "II  \xc2\xb7  WARM", "III  \xc2\xb7  CRUNCH", "IV  \xc2\xb7  FILTH" };
    auto line = np.withHeight (20).translated (0, 116);
    const float lx = line.getCentreX() - 64, ly = line.getCentreY();
    ColourGradient halo (BB::amber.withAlpha (0.5f), lx, ly, BB::amber.withAlpha (0.0f), lx + 9, ly, true);
    g.setGradientFill (halo); g.fillEllipse (lx - 9, ly - 9, 18, 18);
    g.setColour (BB::amber); g.fillEllipse (lx - 4, ly - 4, 8, 8);
    drawLabel (g, "STAGE  " + String::fromUTF8 (nm[currentStage]), line.translated (10, 0), 15.0f, 0.08f, BB::text,
          Justification::centred, false);

    for (auto pt : { bay.getTopLeft() + Point<float> (14, 14), bay.getTopRight() + Point<float> (-14, 14),
                     bay.getBottomLeft() + Point<float> (14, -14), bay.getBottomRight() + Point<float> (-14, -14) })
        screw (g, pt, 5.0f);
}

static String dbText (double v) { return (v > 0.05 ? "+" : "") + String (v, 1) + " dB"; }

void BigBoyPanel::drawControlPlate (Graphics& g)
{
    using namespace L;
    auto plate = Rectangle<float> (plateX, plateY, plateW, plateH);
    DropShadow (Colours::black.withAlpha (0.6f), 14, { 0, 4 }).drawForRectangle (g, plate.toNearestInt());
    ColourGradient pg (Colour (0xff2c2a26), 0, plate.getY(), Colour (0xff201e1b), 0, plate.getBottom(), false);
    g.setGradientFill (pg); g.fillRoundedRectangle (plate, 6.0f);
    g.setTiledImageFill (grain, 0, 0, 1.0f); g.fillRoundedRectangle (plate, 6.0f);
    g.setColour (Colours::white.withAlpha (0.09f));
    g.drawLine (plate.getX() + 6, plate.getY() + 1.0f, plate.getRight() - 6, plate.getY() + 1.0f, 1.0f);
    g.setColour (Colours::black.withAlpha (0.9f)); g.drawRoundedRectangle (plate, 6.0f, 1.0f);
    for (auto pt : { plate.getTopLeft() + Point<float> (14, 14), plate.getTopRight() + Point<float> (-14, 14),
                     plate.getBottomLeft() + Point<float> (14, -14), plate.getBottomRight() + Point<float> (-14, -14) })
        screw (g, pt, 5.0f, 2.2f);

    for (float x : { 194.0f, 520.0f, 686.0f, 822.0f }) rule (g, x, plate.getY() + 34, plate.getBottom() - 34);

    auto title = [&] (const String& s, float cx, float y) { drawLabel (g, s, { cx - 90, y, 180, 24 }, 20.0f, 0.14f, BB::text, Justification::centred, true, true); };
    auto scale = [&] (const String& l, const String& r, float cx, float y, float w)
    {
        drawLabel (g, l, { cx - w / 2, y, w, 16 }, 13.5f, 0.06f, BB::textDim, Justification::centredLeft, false);
        drawLabel (g, r, { cx - w / 2, y, w, 16 }, 13.5f, 0.06f, BB::textDim, Justification::centredRight, false);
    };

    title ("INPUT", inputCx, titleY);
    scale ("-24", "+24", inputCx, scaleY, 124);
    readout (g, { inputCx - 40, boxY, 80, 24 }, dbText (input.getValue()));

    title ("STAGE", stageCx + 72, titleY);
    drawLabel (g, String::fromUTF8 ("CLEAN  \xe2\x80\x94  DIRTY"), { stageCx - 30, boxY + 4, 240, 16 }, 13.5f, 0.12f, BB::textDim,
          Justification::centred, false);

    const char* nums[] = { "I", "II", "III", "IV" };
    title ("DRIVE", driveCx, titleY);
    scale ("LESS", "MORE", driveCx, scaleY, 124);
    readout (g, { driveCx - 46, boxY, 92, 24 },
             String (nums[jlimit (0, 3, currentStage)]) + String::fromUTF8 ("  \xc2\xb7  ") + String ((drive.getValue() + 1.0) * 5.0, 1));

    const bool ag = autoGain.getToggleState();
    {
        const float lx = agCx, ly = 540;
        g.setColour (Colours::black.withAlpha (0.8f)); g.fillEllipse (lx - 7, ly - 7, 14, 14);
        if (ag)
        {
            ColourGradient halo (BB::amber.withAlpha (0.45f), lx, ly, BB::amber.withAlpha (0.0f), lx + 16, ly, true);
            g.setGradientFill (halo); g.fillEllipse (lx - 16, ly - 16, 32, 32);
            ColourGradient lamp (Colour (0xffffe0a6), lx - 1, ly - 2, BB::amber, lx, ly + 5, true);
            g.setGradientFill (lamp);
        }
        else g.setColour (BB::amberDim);
        g.fillEllipse (lx - 5, ly - 5, 10, 10);
    }
    title ("AUTO", agCx, 556);
    title ("GAIN", agCx, 578);
    readout (g, { agCx - 50, boxY, 100, 24 }, ag ? ("AG " + dbText (proc.autoGainDb.load())) : String ("OFF"),
             ag ? BB::readout : BB::textDim);

    title ("OUTPUT", outputCx, titleY);
    scale ("-24", "+24", outputCx, scaleY, 124);
    readout (g, { outputCx - 50, boxY, 100, 24 }, (ag ? "TRIM " : "") + dbText (output.getValue()));

    title ("MIX", mixCx, titleY);
    scale ("DRY", "WET", mixCx, scaleY, 112);
    readout (g, { mixCx - 34, boxY, 68, 24 }, String (roundToInt (mix.getValue())) + "%");
}

void BigBoyPanel::paint (Graphics& g)
{
    g.fillAll (BB::bg);
    g.setTiledImageFill (grain, 0, 0, 1.0f);
    g.fillAll();

    // ---- top bar ----
    ColourGradient tb (Colour (0xff1a1917), 0, 0, Colour (0xff121110), 0, 56, false);
    g.setGradientFill (tb); g.fillRect (0, 0, 1280, 56);
    g.setColour (Colours::black); g.fillRect (0, 56, 1280, 1);
    g.setColour (Colours::white.withAlpha (0.04f)); g.fillRect (0, 57, 1280, 1);
    g.setOpacity (0.9f);
    g.drawImage (wordmark, Rectangle<float> (18, 13, 118, 30), RectanglePlacement::xLeft | RectanglePlacement::yMid);
    g.setOpacity (1.0f);
    for (float x : { 144.0f, 581.0f, 740.0f, 1140.0f }) rule (g, x, 16, 40);
    drawLabel (g, "OVERSAMPLING", { 1010, 12, 128, 32 }, 13.5f, 0.12f, BB::textDim, Justification::centredRight, false);

    // ---- valve bay ----
    drawValveBay (g, { 18, 72, 1074, 366 });

    // ---- control plate ----
    drawControlPlate (g);

    // ---- meter column ----
    ColourGradient mc (Colour (0xff191816), 0, 58, Colour (0xff151412), 0, 820, false);
    g.setGradientFill (mc); g.fillRect (1110, 58, 170, 762);
    g.setTiledImageFill (grain, 0, 0, 1.0f); g.fillRect (1110, 58, 170, 762);
    g.setColour (Colours::black); g.fillRect (1110, 58, 1, 762);
    g.setColour (Colours::white.withAlpha (0.04f)); g.fillRect (1111, 58, 1, 762);
    drawLabel (g, "LEVEL", { 1110, 82, 170, 24 }, 20.0f, 0.18f, BB::text, Justification::centred, true, true);
    drawLabel (g, String::fromUTF8 ("PEAK dBFS  \xc2\xb7  ") + (meterShowsOut ? "OUTPUT" : "INPUT"), { 1110, 794, 170, 16 }, 12.5f, 0.1f,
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
