#include "PluginEditor.h"

using namespace juce;

Font uiFont (float h, bool bold)
{
    auto o = FontOptions (h);
    return Font (bold ? o.withStyle ("Bold") : o);
}

//==============================================================================
ProRLook::ProRLook()
{
    setColour (PopupMenu::backgroundColourId, Pal::panel);
    setColour (PopupMenu::textColourId, Pal::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Pal::blue.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (ComboBox::textColourId, Pal::text);
    setColour (ComboBox::backgroundColourId, Pal::panel);
    setColour (ComboBox::outlineColourId, Pal::panelEdge);
    setColour (ComboBox::arrowColourId, Pal::dim);
    setColour (TextButton::textColourOffId, Pal::text);
    setColour (ToggleButton::textColourId, Pal::dim);
}

void ProRLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const bool big = (bool) s.getProperties()["big"];
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f * 0.78f;
    const auto c = b.getCentre();
    const float angle = start + pos * (end - start);

    // tick marks
    g.setColour (Pal::faint);
    const int ticks = big ? 21 : 11;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = start + (float) i / (float) (ticks - 1) * (end - start);
        const auto p = c.getPointOnCircumference (r * 1.2f, a);
        g.fillEllipse (p.x - 1.2f * uiScale, p.y - 1.2f * uiScale, 2.4f * uiScale, 2.4f * uiScale);
    }

    // value arc
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, r * 1.08f, r * 1.08f, 0.0f, start, angle, true);
        g.setColour (Pal::blue.withAlpha (s.isMouseOverOrDragging() ? 1.0f : 0.75f));
        g.strokePath (arc, PathStrokeType (2.0f * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // body
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillEllipse (c.x - r, c.y - r + 2.0f * uiScale, r * 2, r * 2);
    ColourGradient grad (Pal::knobTop, c.x, c.y - r, Pal::knobBottom, c.x, c.y + r, false);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawEllipse (c.x - r + 0.5f, c.y - r + 0.5f, r * 2 - 1, r * 2 - 1, 1.0f);
    if (big)
    {
        const float ri = r * 0.82f;
        g.setColour (Colour (0xff131c26));
        g.fillEllipse (c.x - ri, c.y - ri, ri * 2, ri * 2);
        g.setColour (Pal::text);
        g.setFont (uiFont (r * 0.34f, true));
        g.drawText (s.getTextFromValue (s.getValue()), Rectangle<float> (c.x - ri, c.y - r * 0.2f, ri * 2, r * 0.4f), Justification::centred);
    }

    // pointer
    const auto p1 = c.getPointOnCircumference (big ? r * 0.86f : r * 0.3f, angle);
    const auto p2 = c.getPointOnCircumference (r * 0.95f, angle);
    g.setColour (Colours::white);
    g.drawLine ({ p1, p2 }, (big ? 3.0f : 2.4f) * uiScale);
}

void ProRLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? Pal::blue.withAlpha (0.25f) : (over ? Colour (0xff1a2633) : Pal::panel));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (over ? Pal::blue.withAlpha (0.7f) : Pal::panelEdge);
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
}

void ProRLook::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (Pal::text);
    g.setFont (uiFont (13.0f * uiScale, true));
    g.drawText (b.getButtonText(), b.getLocalBounds().reduced ((int) (12 * uiScale), 0), Justification::centred);
}

void ProRLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const float h = 14.0f * uiScale, w = 26.0f * uiScale;
    auto sw = Rectangle<float> (r.getX(), r.getCentreY() - h * 0.5f, w, h);
    const bool on = b.getToggleState();
    g.setColour (on ? Pal::blue.withAlpha (0.85f) : Pal::faint);
    g.fillRoundedRectangle (sw, h * 0.5f);
    const float d = h - 4.0f;
    g.setColour (Colours::white);
    g.fillEllipse (on ? sw.getRight() - d - 2.0f : sw.getX() + 2.0f, sw.getY() + 2.0f, d, d);
    g.setColour (over ? Pal::text : Pal::dim);
    g.setFont (uiFont (12.0f * uiScale, true));
    g.drawText (b.getButtonText().toUpperCase(), r.withTrimmedLeft (w + 8.0f * uiScale), Justification::centredLeft);
}

void ProRLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.isMouseOver (true) ? Colour (0xff1a2633) : Pal::panel);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (box.isMouseOver (true) ? Pal::blue.withAlpha (0.7f) : Pal::panelEdge);
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    Path arrow;
    const float ax = (float) w - 16.0f * uiScale, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4 * uiScale, ay - 2 * uiScale, ax + 4 * uiScale, ay - 2 * uiScale, ax, ay + 3 * uiScale);
    g.setColour (Pal::dim);
    g.fillPath (arrow);
}

Font ProRLook::getComboBoxFont (ComboBox&) { return uiFont (13.0f * uiScale, true); }
Font ProRLook::getPopupMenuFont() { return uiFont (14.0f * uiScale); }
void ProRLook::positionComboBoxText (ComboBox& box, Label& l)
{
    l.setBounds ((int) (12 * uiScale), 0, box.getWidth() - (int) (30 * uiScale), box.getHeight());
    l.setFont (getComboBoxFont (box));
}

//==============================================================================
Knob::Knob (EnvShaperProcessor& p, const String& paramId, const String& t, const String& l, const String& h, bool isBig)
    : title (t), lo (l), hi (h), big (isBig)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    slider.getProperties().set ("big", big);
    slider.setMouseDragSensitivity (big ? 260 : 200);
    addAndMakeVisible (slider);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.apvts, paramId, slider);
    if (auto* param = p.apvts.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.addListener (this);
    slider.addMouseListener (this, false);
}

Knob::~Knob() { slider.removeListener (this); }

void Knob::resized()
{
    auto b = getLocalBounds();
    const int labelH = jmax (14, getHeight() / 6);
    b.removeFromBottom (labelH);
    slider.setBounds (b);
}

void Knob::paint (Graphics& g)
{
    const int labelH = jmax (14, getHeight() / 6);
    auto lab = getLocalBounds().removeFromBottom (labelH).toFloat();
    const bool active = slider.isMouseOverOrDragging();
    const float fh = labelH * 0.72f;

    if (active && ! big)
    {
        g.setColour (Pal::blue);
        g.setFont (uiFont (fh, true));
        g.drawText (slider.getTextFromValue (slider.getValue()), lab, Justification::centred);
    }
    else
    {
        g.setColour (Pal::text);
        g.setFont (uiFont (fh, true));
        g.drawText (title, lab, Justification::centred);
    }

    // range labels at the ends of the knob's travel
    auto sb = slider.getBounds().toFloat();
    const float r = jmin (sb.getWidth(), sb.getHeight()) * 0.5f * 0.78f;
    const auto c = sb.getCentre();
    g.setColour (Pal::dim);
    g.setFont (uiFont (fh * 0.72f, true));
    const float yy = c.y + r * 1.0f;
    g.drawText (lo, Rectangle<float> (c.x - r * 2.2f, yy, r * 1.6f, fh), Justification::centredRight);
    g.drawText (hi, Rectangle<float> (c.x + r * 0.6f, yy, r * 1.6f, fh), Justification::centredLeft);
}

//==============================================================================
EnvGraph::EnvGraph (EnvShaperProcessor& p) : proc (p) {}

void EnvGraph::resized()
{
    auto r = getLocalBounds().toFloat();
    plot = r.withTrimmedLeft (44.0f * uiScale).withTrimmedRight (18.0f * uiScale)
            .withTrimmedTop (16.0f * uiScale).withTrimmedBottom (26.0f * uiScale);
}

void EnvGraph::refresh()
{
    const int v = proc.hitVersion.load();
    const float ph = proc.playhead.load();
    if (v != lastVersion)
    {
        lastVersion = v;
        for (int i = 0; i < EnvShaperProcessor::numBins; ++i)
            peaks[(size_t) i] = proc.hitPeaks[(size_t) i].load (std::memory_order_relaxed);
        repaint();
    }
    else if (ph >= 0.0f || lastPlayhead >= 0.0f)
        repaint();
    lastPlayhead = ph;
}

Point<float> EnvGraph::pointPos (const Env::Shape& s, int i) const
{
    switch (i)
    {
        case 0:  return { xToPx (0.0f), yToPx (s.y0) };
        case 1:  return { xToPx (s.x1), yToPx (s.y1) };
        case 2:  return { xToPx (s.x2), yToPx (s.y2) };
        default: return { xToPx (s.x3), yToPx (s.y3) };
    }
}

bool EnvGraph::handlePos (const Env::Shape& s, int seg, Point<float>& out) const
{
    const float xa[] = { 0.0f, s.x1, s.x2 }, xb[] = { s.x1, s.x2, s.x3 };
    const float ya[] = { s.y0, s.y1, s.y2 }, yb[] = { s.y1, s.y2, s.y3 };
    const float bend[] = { s.b1, s.b2, s.b3 };
    const int k = seg - 1;
    // hide the handle when the segment is too short or flat (bending would do nothing)
    if (xToPx (xb[k]) - xToPx (xa[k]) < 18.0f * uiScale && std::abs (yToPx (yb[k]) - yToPx (ya[k])) < 18.0f * uiScale) return false;
    if (std::abs (yb[k] - ya[k]) < 0.01f) return false;
    const float y = ya[k] + (yb[k] - ya[k]) * Env::bendCurve (0.5f, bend[k]);
    out = { xToPx (0.5f * (xa[k] + xb[k])), yToPx (y) };
    return true;
}

int EnvGraph::hitTest (Point<float> m) const
{
    const auto s = proc.currentShape().sanitised();
    const float rp = 11.0f * uiScale, rh = 9.0f * uiScale;
    int best = -1; float bestD = 1.0e9f;
    for (int i = 3; i >= 0; --i)   // later points win when stacked (so they can be pulled apart)
    {
        const float d = pointPos (s, i).getDistanceFrom (m);
        if (d < rp && d < bestD - 0.5f) { best = i; bestD = d; }
    }
    if (best >= 0) return best;
    for (int seg = 1; seg <= 3; ++seg)
    {
        Point<float> h;
        if (handlePos (s, seg, h) && h.getDistanceFrom (m) < rh) return 9 + seg;
    }
    return -1;
}

StringArray EnvGraph::paramsFor (int t) const
{
    switch (t)
    {
        case 0:  return { ParamIDs::y0 };
        case 1:  return { ParamIDs::x1, ParamIDs::y1 };
        case 2:  return { ParamIDs::x2, ParamIDs::y2 };
        case 3:  return { ParamIDs::x3, ParamIDs::y3 };
        case 10: return { ParamIDs::b1 };
        case 11: return { ParamIDs::b2 };
        case 12: return { ParamIDs::b3 };
        default: return {};
    }
}

String EnvGraph::timeText (float u) const
{
    const float ms = u * proc.apvts.getRawParameterValue (ParamIDs::time)->load();
    return ms >= 1000.0f ? String (ms / 1000.0f, 2) + " s" : (ms < 10.0f ? String (ms, 1) : String (roundToInt (ms))) + " ms";
}

void EnvGraph::mouseMove (const MouseEvent& e)
{
    const int h = hitTest (e.position);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor (h < 0 ? MouseCursor::NormalCursor : (h >= 10 || h == 0 ? MouseCursor::UpDownResizeCursor : MouseCursor::DraggingHandCursor));
}

void EnvGraph::mouseExit (const MouseEvent&) { if (hover != -1) { hover = -1; repaint(); } }

void EnvGraph::mouseDown (const MouseEvent& e)
{
    dragging = hitTest (e.position);
    for (auto& id : paramsFor (dragging)) proc.beginGesture (id);
    if (dragging >= 0) mouseDrag (e);
}

void EnvGraph::mouseDrag (const MouseEvent& e)
{
    if (dragging < 0) return;
    const auto s = proc.currentShape().sanitised();
    const float x = pxToX (e.position.x), y = pxToY (e.position.y);

    switch (dragging)
    {
        case 0: proc.setParam (ParamIDs::y0, y); break;
        case 1: proc.setParam (ParamIDs::x1, jlimit (0.0f, s.x2, x)); proc.setParam (ParamIDs::y1, y); break;
        case 2: proc.setParam (ParamIDs::x2, jlimit (s.x1, s.x3, x)); proc.setParam (ParamIDs::y2, y); break;
        case 3: proc.setParam (ParamIDs::x3, jlimit (s.x2, 1.0f, x)); proc.setParam (ParamIDs::y3, y); break;
        default:
        {
            const int k = dragging - 10;
            const float ya[] = { s.y0, s.y1, s.y2 }, yb[] = { s.y1, s.y2, s.y3 };
            if (std::abs (yb[k] - ya[k]) > 0.01f)
                proc.setParam (paramsFor (dragging)[0], Env::bendFromMidValue ((y - ya[k]) / (yb[k] - ya[k])));
        }
    }
    repaint();
}

void EnvGraph::mouseUp (const MouseEvent&)
{
    for (auto& id : paramsFor (dragging)) proc.endGesture (id);
    dragging = -1;
    repaint();
}

void EnvGraph::mouseDoubleClick (const MouseEvent& e)
{
    const int t = hitTest (e.position);
    if (t >= 10)
    {
        // straighten the line
        const auto id = paramsFor (t)[0];
        proc.beginGesture (id); proc.setParam (id, 0.0f); proc.endGesture (id);
    }
    else if (t >= 0)
    {
        // back to the default position (kept in time order)
        for (auto& id : paramsFor (t))
            if (auto* prm = proc.apvts.getParameter (id))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->getDefaultValue());
                prm->endChangeGesture();
            }
        auto s = proc.currentShape().sanitised();
        for (auto [id, v] : { std::pair<String, float> { ParamIDs::x1, s.x1 }, { ParamIDs::x2, s.x2 }, { ParamIDs::x3, s.x3 } })
        {
            proc.beginGesture (id); proc.setParam (id, v); proc.endGesture (id);
        }
    }
    repaint();
}

void EnvGraph::paint (Graphics& g)
{
    const auto s = proc.currentShape().sanitised();
    auto r = getLocalBounds().toFloat();
    g.setColour (Pal::graphBg);
    g.fillRoundedRectangle (r, 6.0f * uiScale);
    g.setColour (Pal::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f * uiScale, 1.0f);

    // ---- grid: level (dB) ----
    g.setFont (uiFont (10.0f * uiScale, true));
    for (int i = 0; i <= 5; ++i)
    {
        const float y = 1.0f - 0.2f * (float) i;
        const float py = yToPx (y);
        g.setColour (Pal::faint.withAlpha (i == 0 || i == 5 ? 0.75f : 0.35f));
        g.drawHorizontalLine (roundToInt (py), plot.getX(), plot.getRight());
        g.setColour (Pal::dim.withAlpha (0.8f));
        const String lab = i == 0 ? "0" : (i == 5 ? "-inf" : String (roundToInt (Env::yToDb (y))));
        g.drawText (lab, Rectangle<float> (r.getX() + 2, py - 7 * uiScale, plot.getX() - r.getX() - 8 * uiScale, 14 * uiScale), Justification::centredRight);
    }

    // ---- grid: time ----
    const float T = proc.apvts.getRawParameterValue (ParamIDs::time)->load();
    float step = 1.0f;
    for (float c : { 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 25.0f, 50.0f, 100.0f, 200.0f, 250.0f, 500.0f, 1000.0f })
        if (T / c <= 8.0f) { step = c; break; }
    for (float t = 0.0f; t <= T + 0.01f; t += step)
    {
        const float px = xToPx (t / T);
        g.setColour (Pal::faint.withAlpha (t == 0.0f ? 0.75f : 0.3f));
        g.drawVerticalLine (roundToInt (px), plot.getY(), plot.getBottom());
        g.setColour (Pal::dim.withAlpha (0.8f));
        const String lab = T >= 1000.0f ? String (t / 1000.0f, step < 100.0f ? 2 : 1) + " s" : String (roundToInt (t)) + " ms";
        g.drawText (lab, Rectangle<float> (px - 30 * uiScale, plot.getBottom() + 5 * uiScale, 60 * uiScale, 14 * uiScale), Justification::centred);
    }
    g.setColour (Pal::faint.withAlpha (0.75f));
    g.drawVerticalLine (roundToInt (plot.getRight()), plot.getY(), plot.getBottom());

    // ---- last hit: input (faint) and result (blue), mirrored around the middle ----
    float maxPeak = 0.0f;
    for (auto v : peaks) maxPeak = jmax (maxPeak, v);
    if (maxPeak > 1.0e-5f)
    {
        const float mid = plot.getCentreY(), half = plot.getHeight() * 0.46f;
        const int N = EnvShaperProcessor::numBins;
        Path inP, outP;
        for (int pass = 0; pass < 2; ++pass)
        {
            Path& path = pass == 0 ? inP : outP;
            for (int i = 0; i < N; ++i)
            {
                const float u = ((float) i + 0.5f) / (float) N;
                float a = peaks[(size_t) i] / maxPeak;
                if (pass == 1) a *= Env::yToGain (Env::evalY (s, u));
                const Point<float> pt (xToPx (u), mid - a * half);
                if (i == 0) path.startNewSubPath (pt); else path.lineTo (pt);
            }
            for (int i = N - 1; i >= 0; --i)
            {
                const float u = ((float) i + 0.5f) / (float) N;
                float a = peaks[(size_t) i] / maxPeak;
                if (pass == 1) a *= Env::yToGain (Env::evalY (s, u));
                path.lineTo (xToPx (u), mid + a * half);
            }
            path.closeSubPath();
        }
        g.setColour (Pal::dim.withAlpha (0.16f));
        g.fillPath (inP);
        g.setColour (Pal::blue.withAlpha (0.22f));
        g.fillPath (outP);
    }

    // ---- the curve ----
    Path curve;
    const int steps = jmax (64, (int) plot.getWidth());
    for (int i = 0; i <= steps; ++i)
    {
        const float u = (float) i / (float) steps;
        const Point<float> pt (xToPx (u), yToPx (Env::evalY (s, u)));
        if (i == 0) curve.startNewSubPath (pt); else curve.lineTo (pt);
    }
    Path fill (curve);
    fill.lineTo (plot.getRight(), plot.getBottom());
    fill.lineTo (plot.getX(), plot.getBottom());
    fill.closeSubPath();
    g.setGradientFill (ColourGradient (Pal::blue.withAlpha (0.20f), 0, plot.getY(), Pal::blue.withAlpha (0.02f), 0, plot.getBottom(), false));
    g.fillPath (fill);
    g.setColour (Pal::blue);
    g.strokePath (curve, PathStrokeType (2.2f * uiScale, PathStrokeType::curved, PathStrokeType::rounded));

    // ---- playhead ----
    const float ph = proc.playhead.load();
    if (ph >= 0.0f && ph <= 1.0f)
    {
        const float px = xToPx (ph);
        g.setColour (Pal::gold.withAlpha (0.35f));
        g.drawVerticalLine (roundToInt (px), plot.getY(), plot.getBottom());
        const float py = yToPx (Env::evalY (s, ph));
        g.setColour (Pal::gold);
        g.fillEllipse (px - 3.5f * uiScale, py - 3.5f * uiScale, 7.0f * uiScale, 7.0f * uiScale);
    }

    // ---- curve handles ----
    for (int seg = 1; seg <= 3; ++seg)
    {
        Point<float> h;
        if (! handlePos (s, seg, h)) continue;
        const bool on = hover == 9 + seg || dragging == 9 + seg;
        const float rr = (on ? 5.0f : 3.8f) * uiScale;
        g.setColour (Pal::graphBg);
        g.fillEllipse (h.x - rr - 1.5f, h.y - rr - 1.5f, (rr + 1.5f) * 2, (rr + 1.5f) * 2);
        g.setColour (on ? Pal::gold : Pal::blue.brighter (0.3f));
        g.fillEllipse (h.x - rr, h.y - rr, rr * 2, rr * 2);
    }

    // ---- points ----
    for (int i = 0; i < 4; ++i)
    {
        const auto pt = pointPos (s, i);
        const bool on = hover == i || dragging == i;
        const float rr = (on ? 7.5f : 6.0f) * uiScale;
        if (on)
        {
            g.setColour (Pal::blue.withAlpha (0.25f));
            g.fillEllipse (pt.x - rr * 1.9f, pt.y - rr * 1.9f, rr * 3.8f, rr * 3.8f);
        }
        g.setColour (on ? Colours::white : Pal::blue.brighter (0.45f));
        g.fillEllipse (pt.x - rr, pt.y - rr, rr * 2, rr * 2);
        g.setColour (Pal::graphBg.withAlpha (0.8f));
        g.drawEllipse (pt.x - rr, pt.y - rr, rr * 2, rr * 2, 1.2f);
    }

    // ---- readout ----
    const int t = dragging >= 0 ? dragging : hover;
    if (t >= 0)
    {
        String txt; Point<float> at;
        if (t < 4)
        {
            const float ys[] = { s.y0, s.y1, s.y2, s.y3 }, xs[] = { 0.0f, s.x1, s.x2, s.x3 };
            const String names[] = { "START", "ATTACK", "HOLD", "END" };
            txt = names[t] + "   " + (ys[t] <= 0.0f ? String ("-inf dB") : String (Env::yToDb (ys[t]), 1) + " dB")
                + (t > 0 ? "   " + timeText (xs[t]) : String());
            at = pointPos (s, t);
        }
        else
        {
            const float b[] = { s.b1, s.b2, s.b3 };
            const int n = roundToInt (b[t - 10] * 100.0f);
            txt = n == 0 ? String ("STRAIGHT") : "CURVE " + String (n);
            handlePos (s, t - 9, at);
        }
        const auto f = uiFont (11.5f * uiScale, true);
        const float w = GlyphArrangement::getStringWidth (f, txt) + 16.0f * uiScale, hgt = 20.0f * uiScale;
        auto box = Rectangle<float> (at.x + 12.0f * uiScale, at.y - hgt - 10.0f * uiScale, w, hgt);
        if (box.getRight() > r.getRight() - 4) box.setX (at.x - w - 12.0f * uiScale);
        if (box.getY() < r.getY() + 4) box.setY (at.y + 12.0f * uiScale);
        g.setColour (Pal::panel.withAlpha (0.95f));
        g.fillRoundedRectangle (box, hgt * 0.5f);
        g.setColour (Pal::blue.withAlpha (0.6f));
        g.drawRoundedRectangle (box, hgt * 0.5f, 1.0f);
        g.setColour (Pal::text);
        g.setFont (f);
        g.drawText (txt, box, Justification::centred);
    }
}

//==============================================================================
EnvShaperEditor::EnvShaperEditor (EnvShaperProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      sensitivity (p, ParamIDs::sens, "SENSITIVITY", "LOW", "HIGH"),
      time (p, ParamIDs::time, "TIME", "10ms", "2s", true),
      mix (p, ParamIDs::mix, "MIX", "0%", "100%"),
      output (p, ParamIDs::output, "OUTPUT", "-24", "+12"),
      graph (p)
{
    setLookAndFeel (&look);
    for (auto* k : { &sensitivity, &time, &mix, &output })
        addAndMakeVisible (k);
    addAndMakeVisible (graph);

    lookAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ParamIDs::lookahead, lookahead);
    lookahead.setTooltip ("Reads 2 ms ahead so the envelope catches the very start of each hit. REAPER compensates the delay.");
    addAndMakeVisible (lookahead);

    shapes.setTextWhenNothingSelected ("SHAPES");
    int id = 1;
    for (auto& sp : builtInShapes()) shapes.addItem (sp.name, id++);
    shapes.onChange = [this]
    {
        const int i = shapes.getSelectedItemIndex();
        if (i >= 0) proc.applyShape (builtInShapes()[(size_t) i]);
        shapes.setSelectedId (0, dontSendNotification);
    };
    addAndMakeVisible (shapes);

    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };
    addAndMakeVisible (saveButton);
    addAndMakeVisible (loadButton);

    // read the remembered size first: setResizeLimits() triggers resized(), which stores the size
    const int savedW = jlimit (680, 2400, proc.editorWidth), savedH = jlimit (430, 1500, proc.editorHeight);
    setResizable (true, true);
    setResizeLimits (680, 430, 2400, 1500);
    setSize (savedW, savedH);
    lastTrigger = proc.triggerCount.load();
    startTimerHz (30);
}

EnvShaperEditor::~EnvShaperEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

static File& lastPresetDir()
{
    static File dir = File::getSpecialLocation (File::userDocumentsDirectory);
    return dir;
}

void EnvShaperEditor::savePreset()
{
    chooser = std::make_unique<FileChooser> ("Save EnvShaper preset", lastPresetDir().getChildFile ("EnvShaper preset.envshaper"), "*.envshaper");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
        [safe = Component::SafePointer<EnvShaperEditor> (this)] (const FileChooser& fc)
        {
            if (safe == nullptr) return;
            auto f = fc.getResult();
            if (f == File()) return;
            f = f.withFileExtension ("envshaper");
            lastPresetDir() = f.getParentDirectory();
            if (auto xml = safe->proc.presetState().createXml())
                xml->writeTo (f);
        });
}

void EnvShaperEditor::loadPreset()
{
    chooser = std::make_unique<FileChooser> ("Load EnvShaper preset", lastPresetDir(), "*.envshaper");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
        [safe = Component::SafePointer<EnvShaperEditor> (this)] (const FileChooser& fc)
        {
            if (safe == nullptr) return;
            const auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            lastPresetDir() = f.getParentDirectory();
            if (auto xml = XmlDocument::parse (f))
                safe->proc.loadPresetState (ValueTree::fromXml (*xml));
            safe->graph.repaint();
        });
}

void EnvShaperEditor::timerCallback()
{
    graph.refresh();
    const int tc = proc.triggerCount.load();
    if (tc != lastTrigger) { lastTrigger = tc; flash = 1.0f; repaint (led.expanded (4).getSmallestIntegerContainer()); }
    else if (flash > 0.0f) { flash = jmax (0.0f, flash - 0.12f); repaint (led.expanded (4).getSmallestIntegerContainer()); }
}

void EnvShaperEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Pal::bgTop, 0, 0, Pal::bgBottom, 0, (float) getHeight(), false));
    g.fillAll();

    auto h = headerArea.toFloat().reduced (16 * sc, 0);
    const auto titleFont = uiFont (22.0f * sc, true);
    const String a = "Env", b = "Shaper";
    const float aw = GlyphArrangement::getStringWidth (titleFont, a);
    g.setFont (titleFont);
    g.setColour (Pal::text);
    g.drawText (a, h, Justification::centredLeft);
    g.setColour (Pal::blue);
    g.drawText (b, h.withTrimmedLeft (aw), Justification::centredLeft);
    const float tx = aw + GlyphArrangement::getStringWidth (titleFont, b) + 14 * sc;
    g.setColour (Pal::dim);
    g.setFont (uiFont (11.0f * sc, true));
    g.drawText ("ENVELOPE SHAPER", h.withTrimmedLeft (tx), Justification::centredLeft);

    // hit light
    g.setColour (Pal::faint);
    g.fillEllipse (led);
    if (flash > 0.0f)
    {
        g.setColour (Pal::gold.withAlpha (flash));
        g.fillEllipse (led);
        g.setColour (Pal::gold.withAlpha (flash * 0.3f));
        g.fillEllipse (led.expanded (3 * sc));
    }
    g.setColour (Pal::dim);
    g.setFont (uiFont (10.0f * sc, true));
    g.drawText ("HIT", Rectangle<float> (led.getRight() + 5 * sc, led.getCentreY() - 7 * sc, 30 * sc, 14 * sc), Justification::centredLeft);

    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawHorizontalLine (headerArea.getBottom(), 0.0f, (float) getWidth());

    g.setColour (Pal::dim.withAlpha (0.7f));
    g.setFont (uiFont (10.0f * sc));
    g.drawText ("Drag points  |  drag the small dots to bend lines  |  double-click to reset",
                Rectangle<float> (0, (float) getHeight() - 18 * sc, (float) getWidth() - 14 * sc, 14 * sc), Justification::centredRight);
}

void EnvShaperEditor::resized()
{
    proc.editorWidth = getWidth();
    proc.editorHeight = getHeight();
    sc = jmin (getWidth() / 900.0f, getHeight() / 560.0f);
    look.uiScale = sc;
    graph.uiScale = sc;

    auto r = getLocalBounds();
    headerArea = r.removeFromTop ((int) (46 * sc));
    r.removeFromBottom ((int) (18 * sc));
    knobArea = r.removeFromBottom ((int) (128 * sc));
    graph.setBounds (r.reduced ((int) (14 * sc), (int) (10 * sc)));

    auto hd = headerArea.reduced ((int) (14 * sc), (int) (9 * sc));
    loadButton.setBounds (hd.removeFromRight ((int) (80 * sc)));
    hd.removeFromRight ((int) (8 * sc));
    saveButton.setBounds (hd.removeFromRight ((int) (96 * sc)));
    hd.removeFromRight ((int) (8 * sc));
    shapes.setBounds (hd.removeFromRight ((int) (210 * sc)));
    hd.removeFromRight ((int) (16 * sc));
    const float ld = 9.0f * sc;
    led = Rectangle<float> ((float) hd.getRight() - 40 * sc, (float) hd.getCentreY() - ld * 0.5f, ld, ld);

    auto k = knobArea.reduced ((int) (24 * sc), (int) (6 * sc));
    const int bigW = (int) (150 * sc);
    const int toggleW = (int) (170 * sc);
    const int small = (k.getWidth() - bigW - toggleW) / 3;
    sensitivity.setBounds (k.removeFromLeft (small).reduced ((int) (6 * sc), (int) (8 * sc)));
    time.setBounds (k.removeFromLeft (bigW).withSizeKeepingCentre (bigW, k.getHeight() + (int) (6 * sc)));
    mix.setBounds (k.removeFromLeft (small).reduced ((int) (6 * sc), (int) (8 * sc)));
    output.setBounds (k.removeFromLeft (small).reduced ((int) (6 * sc), (int) (8 * sc)));
    lookahead.setBounds (k.removeFromLeft (toggleW).withSizeKeepingCentre (toggleW, (int) (26 * sc)).withTrimmedLeft ((int) (14 * sc)));
}
