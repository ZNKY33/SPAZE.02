#include "Visualizers.h"
#include "../Parameters.h"
#include <tuple>

namespace spaze
{
using namespace juce;

void drawScreenFrame (Graphics& g, Rectangle<float> r, Colour glow)
{
    // Bisell exterior
    ColourGradient bezel (Colour (0xff7a6a55), r.getX(), r.getY(), Colour (0xfff3ead6), r.getX(), r.getBottom(), false);
    g.setGradientFill (bezel);
    g.fillRoundedRectangle (r.expanded (4.0f), 10.0f);
    g.setColour (Colour (0xff0b0806));
    g.fillRoundedRectangle (r.expanded (1.5f), 8.0f);

    // Vidre
    ColourGradient glass (Colours::screen.brighter (0.15f).interpolatedWith (glow, 0.05f), r.getCentreX(), r.getCentreY(),
                          Colour (0xff050403), r.getX(), r.getY(), true);
    g.setGradientFill (glass);
    g.fillRoundedRectangle (r, 7.0f);
}

void drawScanlines (Graphics& g, Rectangle<float> r)
{
    g.setColour (Colour (0x0affffff));
    for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 3.0f)
        g.drawHorizontalLine ((int) y, r.getX() + 2.0f, r.getRight() - 2.0f);

    // Reflex del vidre
    Path shine;
    shine.addRoundedRectangle (r.getX() + 6, r.getY() + 4, r.getWidth() - 12, r.getHeight() * 0.32f, 6.0f);
    g.setGradientFill (ColourGradient (Colour (0x14ffffff), r.getX(), r.getY(), Colour (0x00ffffff), r.getX(), r.getY() + r.getHeight() * 0.35f, false));
    g.fillPath (shine);
}

// Esfera només de contorn (amb una lleugera lluïssor de fòsfor)
static void drawOutlineSphere (Graphics& g, Point<float> c, float radius, Colour col, float intensity, float dim)
{
    const auto ring = [&] (float width, float alpha)
    {
        g.setColour (col.withAlpha (jlimit (0.0f, 1.0f, alpha * dim)));
        g.drawEllipse (c.x - radius, c.y - radius, radius * 2, radius * 2, width);
    };
    ring (7.0f, 0.06f + 0.10f * intensity);
    ring (4.0f, 0.12f + 0.18f * intensity);
    ring (1.8f, 0.55f + 0.45f * intensity);
}

// ===========================================================================
// DELAY
// ===========================================================================
void DelayScreen::update (const Info& in, float dt)
{
    info = in;
    time += dt;
    sinceSpawnL += dt;
    sinceSpawnR += dt;

    auto follow = [dt] (float& level, float target)
    {
        if (target > level) level = target;                         // atac instantani
        else level += (target - level) * (1.0f - std::exp (-dt / 0.11f));
    };

    const float pl = std::sqrt (jmin (1.0f, info.peakL * 1.6f));
    const float pr = std::sqrt (jmin (1.0f, info.peakR * 1.6f));

    // Detecta l'inici de cada repetició i llança un anell
    const float minGap = jlimit (0.05f, 0.3f, jmin (info.msL, info.msR) * 0.0005f);
    if (pl > 0.08f && pl > prevPeakL * 1.25f && sinceSpawnL > minGap) { rings.push_back ({ 0, 0.0f, pl }); sinceSpawnL = 0; }
    if (pr > 0.08f && pr > prevPeakR * 1.25f && sinceSpawnR > minGap) { rings.push_back ({ 1, 0.0f, pr }); sinceSpawnR = 0; }
    prevPeakL = jmax (pl, prevPeakL * std::exp (-dt / 0.06f));
    prevPeakR = jmax (pr, prevPeakR * std::exp (-dt / 0.06f));

    follow (levelL, pl);
    follow (levelR, pr);

    for (auto& r : rings)
    {
        r.radius += dt * 1.4f;
        r.alpha *= std::exp (-dt / 0.35f);
    }
    rings.erase (std::remove_if (rings.begin(), rings.end(), [] (const Ring& r) { return r.alpha < 0.02f || r.radius > 1.6f; }), rings.end());
    if (rings.size() > 40) rings.erase (rings.begin(), rings.begin() + (long) (rings.size() - 40));
}

void DelayScreen::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    const float act = info.active;
    const auto col = Colours::desaturate (Colours::amber, act);
    drawScreenFrame (g, r, col);

    Graphics::ScopedSaveState ss (g);
    Path clip; clip.addRoundedRectangle (r, 7.0f);
    g.reduceClipRegion (clip);

    // Retícula
    g.setColour (col.withAlpha (0.06f));
    for (float x = r.getX() + 20; x < r.getRight(); x += 20) g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
    for (float y = r.getY() + 20; y < r.getBottom(); y += 20) g.drawHorizontalLine ((int) y, r.getX(), r.getRight());

    // Reserva l'extrem dret per al fader de MIX
    const auto full = r;
    r = r.withTrimmedRight ((float) mixStripWidth);
    g.setColour (col.withAlpha (0.18f));
    g.drawVerticalLine ((int) r.getRight(), r.getY() + 8.0f, r.getBottom() - 8.0f);

    const float dim = 0.3f + 0.7f * act;   // textos
    const float vis = act;                  // esferes: desapareixen quan el mòdul s'apaga
    const float cy = r.getCentreY() + 6.0f;
    const Point<float> cL (r.getX() + r.getWidth() * 0.3f, cy), cR (r.getX() + r.getWidth() * 0.7f, cy);
    const float base = r.getHeight() * 0.13f;

    // Ping-pong: traç entre les dues esferes
    if (info.pingPong && vis > 0.01f)
    {
        Path link;
        link.startNewSubPath (cL);
        link.quadraticTo ({ r.getCentreX(), cy - r.getHeight() * 0.32f }, cR);
        Path dashed;
        const float dashes[] { 4.0f, 5.0f };
        PathStrokeType (1.2f).createDashedStroke (dashed, link, dashes, 2);
        g.setColour (col.withAlpha ((0.35f + 0.4f * jmax (levelL, levelR)) * vis));
        g.fillPath (dashed);
    }

    // Anells d'eco
    for (const auto& ring : rings)
    {
        const auto c = ring.side == 0 ? cL : cR;
        const float rad = base * (1.0f + ring.radius * 2.6f);
        g.setColour (col.withAlpha (ring.alpha * 0.8f * vis));
        g.drawEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2, 1.0f + 2.0f * ring.alpha);
    }

    // Esferes
    const float radL = base * (0.7f + 0.75f * levelL);
    const float radR = base * (0.7f + 0.75f * levelR);
    if (vis > 0.01f)
    {
        drawOutlineSphere (g, cL, radL, col, levelL, vis);
        drawOutlineSphere (g, cR, radR, col, levelR, vis);

        // Difusió: el contorn s'esvaeix en capes concèntriques, com una boira
        if (info.diffusion > 0.01f)
            for (int k = 1; k <= 5; ++k)
                for (auto [c, rad, lev] : { std::tuple<Point<float>, float, float> { cL, radL, levelL },
                                            std::tuple<Point<float>, float, float> { cR, radR, levelR } })
                {
                    const float rr = rad * (1.0f + 0.14f * (float) k * info.diffusion);
                    g.setColour (col.withAlpha ((0.22f + 0.3f * lev) * info.diffusion * vis / (float) k));
                    g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.0f);
                }
    }

    // Textos
    g.setFont (Fonts::mono (13.0f));
    g.setColour (col.withAlpha (0.85f * dim));
    auto timeText = [this] (int side)
    {
        if (info.sync) return side == 0 ? info.divL : info.divR;
        const float ms = side == 0 ? info.msL : info.msR;
        return ms >= 1000.0f ? String (ms / 1000.0f, 2) + " s" : String ((int) std::round (ms)) + " ms";
    };
    const float labelY = r.getBottom() - 22.0f;
    g.drawText ("L  " + timeText (0), Rectangle<float> (cL.x - 60, labelY, 120, 16), Justification::centred);
    g.drawText ("R  " + timeText (1), Rectangle<float> (cR.x - 60, labelY, 120, 16), Justification::centred);

    auto top = r.reduced (12.0f, 8.0f).removeFromTop (16.0f);
    g.drawText (info.sync ? "SYNC" : "FREE", top, Justification::centredLeft);
    g.drawText ("FB " + String ((int) std::round (info.feedback * 100.0f)) + "%", top, Justification::centredRight);
    if (info.pingPong) g.drawText ("PING-PONG", top, Justification::centred);
    if (info.diffusion > 0.01f)
        g.drawText ("DIFF " + String ((int) std::round (info.diffusion * 100.0f)) + "%", r.reduced (12.0f, 8.0f).removeFromBottom (16.0f), Justification::centredLeft);

    if (info.duck < 0.97f && info.on)
    {
        g.setColour (col.withAlpha (0.9f));
        g.drawText ("DUCK", r.reduced (12.0f, 8.0f).removeFromBottom (16.0f), Justification::centredRight);
    }
    if (! info.on)
    {
        g.setColour (col.withAlpha (0.6f));
        g.setFont (Fonts::mono (18.0f));
        g.drawText ("BYPASS", r, Justification::centred);
    }

    drawScanlines (g, full);
}

// ===========================================================================
// REVERB
// ===========================================================================
ReverbScreen::ReverbScreen()
{
    Random rng (77);
    for (size_t k = 0; k < amp.size(); ++k)
    {
        amp[k] = (0.4f + 0.6f * rng.nextFloat()) / (float) (k + 2);
        freq[k] = 0.2f + 0.9f * rng.nextFloat();
        phase[k] = rng.nextFloat() * MathConstants<float>::twoPi;
    }
    for (int i = 0; i < 90; ++i)
        particles.push_back ({ rng.nextFloat() * MathConstants<float>::twoPi, rng.nextFloat(),
                               0.15f + 0.35f * rng.nextFloat(), 0.8f + 1.6f * rng.nextFloat() });
}

void ReverbScreen::update (const Info& in, float dt)
{
    info = in;
    const float tL = std::sqrt (jmin (1.0f, info.levelL * 3.0f));
    const float tR = std::sqrt (jmin (1.0f, info.levelR * 3.0f));
    const float release = jlimit (0.15f, 2.5f, info.decay * 0.2f);
    auto follow = [dt, release] (float& level, float target)
    {
        const float tau = target > level ? 0.06f : release;
        level += (target - level) * (1.0f - std::exp (-dt / tau));
    };
    follow (levelL, tL);
    follow (levelR, tR);

    // En "freeze" les esferes es queden quietes
    const float speed = info.freeze ? 0.0f : (0.35f + 1.2f * jmax (levelL, levelR));
    motion += dt * speed;
    time += dt;
}

Path ReverbScreen::makeBlob (Point<float> c, float radius, float irregularity, int seedOffset, float t) const
{
    Path p;
    const int pts = 80;
    for (int i = 0; i <= pts; ++i)
    {
        const float th = (float) i / (float) pts * MathConstants<float>::twoPi;
        float d = 0.0f;
        for (size_t k = 0; k < amp.size(); ++k)
            d += amp[k] * std::sin ((float) (k + 2) * th + phase[(k + (size_t) seedOffset) % amp.size()] * (1.0f + 0.3f * (float) seedOffset)
                                    + t * freq[k] * (k % 2 ? 1.0f : -1.0f));
        const float rr = radius * (1.0f + irregularity * d);
        const Point<float> q (c.x + rr * std::cos (th), c.y + rr * std::sin (th));
        if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
    }
    p.closeSubPath();
    return p;
}

void ReverbScreen::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    const float act = info.active;
    const auto col = Colours::desaturate (info.freeze ? Colour (0xffbfe9ff) : Colours::phosphor, act);
    drawScreenFrame (g, r, col);

    Graphics::ScopedSaveState ss (g);
    Path clip; clip.addRoundedRectangle (r, 7.0f);
    g.reduceClipRegion (clip);

    // Cercles concèntrics de fons
    g.setColour (col.withAlpha (0.05f));
    for (float rr = 20; rr < r.getWidth(); rr += 22)
        g.drawEllipse (r.getCentreX() - rr, r.getCentreY() - rr, rr * 2, rr * 2, 1.0f);

    // Reserva l'extrem dret per al fader de MIX
    const auto full = r;
    r = r.withTrimmedRight ((float) mixStripWidth);
    g.setColour (col.withAlpha (0.18f));
    g.drawVerticalLine ((int) r.getRight(), r.getY() + 8.0f, r.getBottom() - 8.0f);

    const float dim = 0.3f + 0.7f * act;
    const float vis = act;
    const float cy = r.getCentreY() + 4.0f;
    const float sep = r.getWidth() * (0.06f + 0.16f * info.width);
    const Point<float> cL (r.getCentreX() - sep, cy), cR (r.getCentreX() + sep, cy);
    const float base = r.getHeight() * (0.14f + 0.08f * info.size);

    auto drawCloud = [&] (Point<float> c, float level, int seed)
    {
        const float rad = base * (0.65f + 0.85f * level);
        const float irr = 0.05f + 0.22f * level + 0.08f * info.size;
        const float tt = motion + (float) seed * 3.1f;

        // Partícules (difusió de la cua)
        for (size_t i = (size_t) seed; i < particles.size(); i += 2)
        {
            const auto& pt = particles[i];
            const float life = std::fmod (pt.seed + (info.freeze ? 0.0f : motion) * pt.speed * 0.5f, 1.0f);
            const float dist = rad * (0.9f + 1.4f * life * (0.6f + info.size));
            const float a = pt.angle + life * 0.6f * (seed ? 1.0f : -1.0f);
            const float alpha = (1.0f - life) * level * 0.8f * vis;
            if (alpha < 0.02f) continue;
            g.setColour (col.withAlpha (alpha));
            g.fillEllipse (c.x + dist * std::cos (a) - pt.size * 0.5f, c.y + dist * std::sin (a) - pt.size * 0.5f, pt.size, pt.size);
        }

        // Halo
        const float halo = rad * 2.4f;
        g.setGradientFill (ColourGradient (col.withAlpha (0.22f * (0.3f + level) * vis), c.x, c.y, col.withAlpha (0.0f), c.x + halo, c.y, true));
        g.fillEllipse (c.x - halo, c.y - halo, halo * 2, halo * 2);

        // Capes irregulars superposades (de fora cap a dins)
        const float scales[] { 1.15f, 0.95f, 0.75f, 0.52f, 0.3f };
        const float alphas[] { 0.10f, 0.16f, 0.24f, 0.36f, 0.6f };
        for (int l = 0; l < 5; ++l)
        {
            auto blob = makeBlob (c, rad * scales[l], irr * (1.2f - 0.15f * (float) l), seed * 5 + l, tt * (1.0f + 0.2f * (float) l));
            g.setColour (col.withAlpha (alphas[l] * (0.45f + 0.55f * level) * vis));
            g.fillPath (blob);
            if (l == 1)
            {
                g.setColour (col.withAlpha (0.35f * (0.3f + level) * vis));
                g.strokePath (blob, PathStrokeType (1.0f));
            }
        }
        g.setColour (Colour (0xffffffff).withAlpha ((0.2f + 0.5f * level) * vis));
        const float core = rad * 0.16f;
        g.fillEllipse (c.x - core, c.y - core, core * 2, core * 2);
    };

    if (vis > 0.01f)
    {
        drawCloud (cL, levelL, 0);
        drawCloud (cR, levelR, 1);
    }

    // Textos
    g.setFont (Fonts::mono (13.0f));
    g.setColour (col.withAlpha (0.85f * dim));
    auto inner = r.reduced (12.0f, 8.0f);
    auto top = inner.removeFromTop (16.0f);
    static const char* typeNames[] { "ROOM", "HALL", "PLATE" };
    g.drawText (String (typeNames[jlimit (0, 2, info.type)]) + "  " + String (info.decay, 1) + " s", top, Justification::centredLeft);
    g.drawText ("PRE " + String ((int) std::round (info.preDelay)) + " ms", top, Justification::centredRight);

    auto bottom = inner.removeFromBottom (16.0f);
    g.drawText ("L", Rectangle<float> (cL.x - 10, bottom.getY(), 20, 16), Justification::centred);
    g.drawText ("R", Rectangle<float> (cR.x - 10, bottom.getY(), 20, 16), Justification::centred);
    if (info.tremDepth > 0.001f)
        g.drawText ("TREM " + info.tremDiv, bottom, Justification::centredLeft);
    if (info.shimmer > 0.001f)
        g.drawText ("SHIMMER", bottom, Justification::centredRight);
    if (info.freeze)
    {
        g.setFont (Fonts::mono (15.0f));
        g.setColour (col);
        g.drawText ("* FREEZE *", top, Justification::centred);
    }
    if (! info.on)
    {
        g.setColour (col.withAlpha (0.6f));
        g.setFont (Fonts::mono (18.0f));
        g.drawText ("BYPASS", r, Justification::centred);
    }

    drawScanlines (g, full);
}

// ===========================================================================
// TREMOLO
// ===========================================================================
void TremoloScreen::update (const Info& in, float dt)
{
    info = in;
    // Avança al ritme del tempo i es corregeix suaument cap a la fase real de l'àudio
    uiPhase += dt * info.hz;
    if (first) { uiPhase = info.phase; first = false; }
    float err = info.phase - uiPhase;
    err -= std::round (err);
    uiPhase += err * 0.25f;
    uiPhase -= std::floor (uiPhase);
}

void TremoloScreen::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (4.0f);
    const float act = info.active;
    const auto col = Colours::desaturate (Colours::phosphor, act);
    drawScreenFrame (g, r, col);

    Graphics::ScopedSaveState ss (g);
    Path clip; clip.addRoundedRectangle (r, 7.0f);
    g.reduceClipRegion (clip);

    auto plot = r.reduced (8.0f, 9.0f).withTrimmedTop (6.0f);
    // Línies de referència (guany màxim i mínim)
    g.setColour (col.withAlpha (0.12f));
    g.drawHorizontalLine ((int) plot.getY(), plot.getX(), plot.getRight());
    g.drawHorizontalLine ((int) plot.getBottom(), plot.getX(), plot.getRight());
    g.drawVerticalLine ((int) plot.getCentreX(), plot.getY(), plot.getBottom());

    // Amb profunditat 0 l'ona queda plana: es veu la forma, però a mitja força
    const float depth = jmax (0.15f, info.depth);
    auto yFor = [&] (float ph)
    {
        const float gain = 1.0f - depth * tremShapeValue (info.shape, ph);
        return plot.getBottom() - gain * plot.getHeight();
    };

    Path wave;
    const int steps = 120;
    for (int i = 0; i <= steps; ++i)
    {
        const float ph = (float) i / (float) steps;
        const Point<float> p (plot.getX() + ph * plot.getWidth(), yFor (ph));
        if (i == 0) wave.startNewSubPath (p); else wave.lineTo (p);
    }
    const float strength = info.depth > 0.001f ? 1.0f : 0.4f;
    g.setColour (col.withAlpha (0.18f * strength * (0.3f + 0.7f * act)));
    g.strokePath (wave, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (col.withAlpha (0.85f * strength * (0.3f + 0.7f * act)));
    g.strokePath (wave, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));

    // Punt que segueix l'ona
    if (act > 0.01f)
    {
        const Point<float> dot (plot.getX() + uiPhase * plot.getWidth(), yFor (uiPhase));
        g.setColour (col.withAlpha (0.25f * act));
        g.fillEllipse (dot.x - 7.0f, dot.y - 7.0f, 14.0f, 14.0f);
        g.setColour (col.withAlpha (act));
        g.drawEllipse (dot.x - 4.0f, dot.y - 4.0f, 8.0f, 8.0f, 1.6f);
        g.setColour (Colour (0xffffffff).withAlpha (0.8f * act));
        g.fillEllipse (dot.x - 1.5f, dot.y - 1.5f, 3.0f, 3.0f);
    }

    g.setFont (Fonts::mono (11.0f));
    g.setColour (col.withAlpha (0.85f * (0.3f + 0.7f * act)));
    g.drawText (info.rate, r.reduced (7.0f, 3.0f).removeFromTop (12.0f), Justification::centredRight);

    drawScanlines (g, r);
}

// ===========================================================================
// MESURADOR LCD
// ===========================================================================
namespace
{
constexpr float meterMinDb = -48.0f, meterMaxDb = 3.0f;
constexpr float highDb = -6.0f, clipDb = -0.1f;

Colour levelColour (float db)
{
    if (db >= clipDb) return Colours::lcdRed;
    if (db >= highDb) return Colours::lcdYellow;
    return Colours::lcdInk;
}
}

void LcdMeter::update (float peakL, float peakR, float dt)
{
    const float pk[2] { peakL, peakR };
    float maxDb = -100.0f;
    for (int c = 0; c < 2; ++c)
    {
        const float db = Decibels::gainToDecibels (pk[c], -100.0f);
        barDb[c] = db > barDb[c] ? db : jmax (db, barDb[c] - 24.0f * dt);   // caiguda de 24 dB/s
        maxDb = jmax (maxDb, db);
    }
    holdTime += dt;
    if (maxDb >= holdDb || holdTime > 1.2f) { holdDb = maxDb; holdTime = 0.0f; }
    if (maxDb >= clipDb) clipTime = 2.0f; else clipTime = jmax (0.0f, clipTime - dt);
}

void LcdMeter::paint (Graphics& g)
{
    auto glass = drawLcdGlass (g, getLocalBounds().toFloat());
    auto r = glass.reduced (7.0f, 4.0f);

    // Etiqueta (IN / OUT)
    auto labelArea = r.removeFromLeft (44.0f);
    g.setFont (Fonts::lcd (12.0f));
    g.setColour (Colours::lcdInk.withAlpha (0.07f));
    g.drawText ("~~~", labelArea, Justification::centredLeft, false);
    g.setColour (Colours::lcdInk);
    g.drawText (label.paddedRight ('!', 3), labelArea, Justification::centredLeft, false);

    // Valor numèric del pic (o CLIP)
    auto numArea = r.removeFromRight (66.0f);
    const bool clipping = clipTime > 0.0f;
    String num = holdDb <= -60.0f ? String ("-INF") : String (holdDb, 1);
    if (holdDb > -60.0f && holdDb >= 0.0f) num = "+" + num;
    if (clipping) num = "CLIP";
    g.setFont (Fonts::lcd (13.0f));
    g.setColour (Colours::lcdInk.withAlpha (0.07f));
    g.drawText ("~~~~~", numArea, Justification::centredRight, false);
    g.setColour (clipping ? Colours::lcdRed : Colours::lcdInk);   // xifres: només negre o vermell
    g.drawText (num, numArea, Justification::centredRight, false);

    // Barres L i R en segments
    r.removeFromRight (8.0f);
    const int segs = 34;
    const float segW = r.getWidth() / (float) segs;
    const float rowH = (r.getHeight() - 4.0f) * 0.5f;
    for (int c = 0; c < 2; ++c)
    {
        const float y = r.getY() + (float) c * (rowH + 4.0f);
        for (int i = 0; i < segs; ++i)
        {
            const float segDb = meterMinDb + (meterMaxDb - meterMinDb) * ((float) i + 0.5f) / (float) segs;
            const bool lit = barDb[c] >= segDb;
            auto seg = Rectangle<float> (r.getX() + segW * (float) i, y, segW - 1.6f, rowH);
            g.setColour (lit ? levelColour (segDb) : Colours::lcdInk.withAlpha (0.07f));
            g.fillRect (seg);
        }
    }

    // Marques d'escala petites (−24, −12, −6, 0 dB)
    g.setColour (Colours::lcdInk.withAlpha (0.45f));
    for (float m : { -24.0f, -12.0f, -6.0f, 0.0f })
    {
        const float x = r.getX() + r.getWidth() * (m - meterMinDb) / (meterMaxDb - meterMinDb);
        g.fillRect (x - 0.5f, r.getY() + rowH + 1.0f, 1.0f, 2.0f);
    }
}

// ===========================================================================
// DUCKING
// ===========================================================================
namespace
{
constexpr float duckMinDb = -60.0f;
float dbToY01 (float db) { return jlimit (0.0f, 1.0f, (db - duckMinDb) / -duckMinDb); }
}

DuckScreen::DuckScreen()
{
    dlyHist.fill (1.0f);
    revHist.fill (1.0f);
}

void DuckScreen::update (const Info& in, float dt)
{
    info = in;
    // Envolupant visual de l'entrada: atac ràpid, caiguda suau
    const float lvl = dbToY01 (Decibels::gainToDecibels (info.inputPeak, -100.0f));
    inLevel = lvl > inLevel ? lvl : inLevel + (lvl - inLevel) * (1.0f - std::exp (-dt / 0.12f));

    inHist[(size_t) writeIndex] = inLevel;
    dlyHist[(size_t) writeIndex] = info.dlyGain;
    revHist[(size_t) writeIndex] = info.revGain;
    writeIndex = (writeIndex + 1) % historySize;
}

void DuckScreen::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    const auto inkCol = Colour (0xffe8dcc0);
    drawScreenFrame (g, r, inkCol);

    Graphics::ScopedSaveState ss (g);
    Path clip; clip.addRoundedRectangle (r, 7.0f);
    g.reduceClipRegion (clip);

    auto plot = r.reduced (8.0f, 6.0f).withTrimmedTop (14.0f);
    auto xAt = [&] (int i) { return plot.getX() + plot.getWidth() * (float) i / (float) (historySize - 1); };
    auto at = [this] (const std::array<float, historySize>& h, int i) { return h[(size_t) ((writeIndex + i) % historySize)]; };

    // Retícula
    g.setColour (inkCol.withAlpha (0.06f));
    for (int k = 1; k < 4; ++k)
        g.drawHorizontalLine ((int) (plot.getY() + plot.getHeight() * (float) k / 4.0f), plot.getX(), plot.getRight());

    // Nivell d'entrada (àrea des de baix)
    Path inArea;
    inArea.startNewSubPath (plot.getX(), plot.getBottom());
    for (int i = 0; i < historySize; ++i)
        inArea.lineTo (xAt (i), plot.getBottom() - at (inHist, i) * plot.getHeight());
    inArea.lineTo (plot.getRight(), plot.getBottom());
    inArea.closeSubPath();
    g.setColour (inkCol.withAlpha (0.16f));
    g.fillPath (inArea);

    // Llindar
    const float ty = plot.getBottom() - dbToY01 (info.threshDb) * plot.getHeight();
    {
        Path line; line.startNewSubPath (plot.getX(), ty); line.lineTo (plot.getRight(), ty);
        Path dashed; const float dashes[] { 3.0f, 4.0f };
        PathStrokeType (1.0f).createDashedStroke (dashed, line, dashes, 2);
        g.setColour (inkCol.withAlpha (0.55f));
        g.fillPath (dashed);
    }

    // Corbes de guany: baixen des de dalt quan el mòdul s'atenua (escala fins a −24 dB)
    auto trace = [&] (const std::array<float, historySize>& h, Colour c, bool active)
    {
        Path p;
        for (int i = 0; i < historySize; ++i)
        {
            const float grDb = jmax (-24.0f, Decibels::gainToDecibels (at (h, i), -100.0f));
            const Point<float> pt (xAt (i), plot.getY() + (-grDb / 24.0f) * plot.getHeight());
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        const float a = active ? 1.0f : 0.25f;
        g.setColour (c.withAlpha (0.2f * a));
        g.strokePath (p, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (c.withAlpha (0.95f * a));
        g.strokePath (p, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));
    };
    trace (revHist, Colours::phosphor, info.revActive);
    trace (dlyHist, Colours::amber, info.dlyActive);

    // Llegenda amb la reducció actual
    auto top = r.reduced (9.0f, 4.0f).removeFromTop (12.0f);
    g.setFont (Fonts::mono (11.0f));
    auto grText = [] (float gain) { const float db = Decibels::gainToDecibels (gain, -100.0f); return db > -0.05f ? String ("0.0") : String (db, 1); };
    g.setColour (Colours::amber.withAlpha (info.dlyActive ? 0.95f : 0.35f));
    g.drawText ("DLY " + grText (info.dlyGain), top, Justification::centredLeft);
    g.setColour (Colours::phosphor.withAlpha (info.revActive ? 0.95f : 0.35f));
    g.drawText ("REV " + grText (info.revGain), top.withTrimmedLeft (86.0f), Justification::centredLeft);
    g.setColour (inkCol.withAlpha (0.6f));
    g.drawText ("THR", top, Justification::centredRight);

    drawScanlines (g, r);
}

// ===========================================================================
// FADER DE MIX DINS DE LA PANTALLA
// ===========================================================================
ScreenSlider::ScreenSlider (const String& labelText) : label (labelText)
{
    setSliderStyle (LinearVertical);
    setTextBoxStyle (NoTextBox, false, 0, 0);
    setSliderSnapsToMousePosition (false);
    setMouseDragSensitivity (180);
    setMouseCursor (MouseCursor::UpDownResizeCursor);
}

void ScreenSlider::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const auto col = accent;

    g.setFont (Fonts::mono (10.5f));
    g.setColour (col.withAlpha (0.85f));
    g.drawText (label, b.removeFromTop (14.0f), Justification::centred, false);
    const String value = String ((int) std::round (getValue())) + "%";
    g.drawText (value, b.removeFromBottom (14.0f), Justification::centred, false);

    auto track = b.reduced (0.0f, 6.0f);
    const float x = track.getCentreX();
    const float prop = (float) valueToProportionOfLength (getValue());
    const float y = track.getBottom() - prop * track.getHeight();

    // Marques cada 10 %
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = track.getBottom() - (float) i / 10.0f * track.getHeight();
        const float w = (i % 5 == 0) ? 6.0f : 3.0f;
        g.setColour (col.withAlpha (i % 5 == 0 ? 0.35f : 0.2f));
        g.drawHorizontalLine ((int) ty, x + 6.0f, x + 6.0f + w);
    }

    // Guia i part plena (amb lluïssor)
    g.setColour (col.withAlpha (0.18f));
    g.fillRoundedRectangle (x - 1.0f, track.getY(), 2.0f, track.getHeight(), 1.0f);
    g.setColour (col.withAlpha (0.15f));
    g.fillRoundedRectangle (x - 4.0f, y, 8.0f, track.getBottom() - y, 3.0f);
    g.setColour (col.withAlpha (0.85f));
    g.fillRoundedRectangle (x - 1.5f, y, 3.0f, track.getBottom() - y, 1.5f);

    // Cursor
    auto thumb = Rectangle<float> (18.0f, 5.0f).withCentre ({ x, y });
    g.setColour (col.withAlpha (isMouseOverOrDragging() ? 0.4f : 0.25f));
    g.fillRoundedRectangle (thumb.expanded (3.0f), 3.0f);
    g.setColour (col);
    g.fillRoundedRectangle (thumb, 1.5f);
}

} // namespace spaze
