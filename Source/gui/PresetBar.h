// The bar across the top: the name, then a pill with the preset library, a heart (favourite), the current name, reset, save and
// previous / next arrows. A preset that has been changed since it was loaded or saved shows its name in italics.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include "Skin.h"
#include "presets/PresetStore.h"

namespace schmerz::gui
{
class PresetBar final : public juce::Component, private juce::Timer
{
public:
    using Store = presets::PresetStore;

    PresetBar (const Skin& s, juce::AudioProcessor& processor, juce::AudioProcessorValueTreeState& state, Store& presetStore)
        : skin (s), proc (processor), apvts (state), store (presetStore)
    {
        look.setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0c0c0e));
        look.setColour (juce::PopupMenu::textColourId, juce::Colour (0xfff1f2f4));
        look.setColour (juce::PopupMenu::headerTextColourId, juce::Colour (0xff9a9ca3));
        look.setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff26272b));
        look.setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        look.font = skin.barMedium (15.0f);
        setLookAndFeel (&look);

        name = apvts.state.getProperty ("presetName", Store::kInit).toString();
        if (! store.exists (name)) name.clear();   // the preset was deleted: the session keeps its sound but has no saved preset behind it
        if (name.isNotEmpty()) store.read (proc, name, base);
        refresh();
        startTimerHz (8);
    }

    ~PresetBar() override { setLookAndFeel (nullptr); }

    std::function<void (const juce::String&)> onNameChanged;

    juce::String displayName() const { return name.isEmpty() ? juce::String ("Unsaved preset") : name; }

    // Public so the editor (and tests) can drive the bar.
    void apply (const juce::String& preset)
    {
        Store::Values v;
        if (! store.load (proc, preset, &v)) { flash ("Could not read that preset."); return; }
        name = preset;
        base = std::move (v);
        remember();
        refresh();
        repaint();
    }
    void step (int delta)
    {
        const auto all = store.names();
        const int i = all.indexOf (name);
        apply (all[(i < 0 ? (delta > 0 ? 0 : all.size() - 1) : (i + delta + all.size()) % all.size())]);
    }
    void saveCurrent()
    {
        if (name.isEmpty() || name == Store::kInit) { askName(); return; }
        if (store.save (proc, name)) { base = Store::current (proc); savedUntil = now() + 1200.0; refresh(); }
        else flash ("Could not save the preset.");
        repaint();
    }
    void resetToSaved() { if (changed && name.isNotEmpty()) apply (name); }
    void toggleFavourite()
    {
        if (name.isEmpty() || name == Store::kInit || ! store.exists (name)) { flash ("Save it first, then it can be a favourite."); return; }
        store.setFavourite (name, ! store.isFavourite (name));
        repaint();
    }
    bool isChanged() const { return changed; }
    const juce::String& currentName() const { return name; }

    void paint (juce::Graphics& g) override
    {
        const auto bar = getLocalBounds().toFloat();
        g.setColour (col::panel);
        g.fillRect (bar);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.05f), 0, 0, juce::Colours::transparentWhite, 0, bar.getHeight(), false));
        g.fillRect (bar);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (bar.getX(), bar.getBottom() - 1.0f, bar.getWidth(), 1.0f);

        g.setColour (juce::Colour (0xfff1f2f4));
        g.setFont (skin.barSemi (15.0f, 0.16f));
        g.drawText ("SCHMERZETTE", juce::Rectangle<float> (44.0f, 0.0f, 400.0f, bar.getHeight()), juce::Justification::centredLeft, false);

        const auto pill = pillBounds();
        g.setColour (juce::Colour (0xff0c0c0e));
        g.fillRoundedRectangle (pill, 9.0f);
        g.setColour (juce::Colours::white.withAlpha (0.09f));
        g.drawRoundedRectangle (pill.reduced (0.5f), 9.0f, 1.0f);
        g.addTransform (juce::AffineTransform::translation (pill.getX(), pill.getY()));

        g.setColour (juce::Colour (0xff9a9ca3));
        g.setFont (skin.barSemi (10.0f, 0.2f));
        g.drawText ("PRESET", juce::Rectangle<float> (13.0f, 0.0f, 60.0f, 38.0f), juce::Justification::centredLeft, false);

        const auto icon = juce::Colour (0xffc9cbd0), dim = juce::Colour (0xff4a4c52);
        for (int h : { hLib, hHeart, hReset, hPrev, hNext })
            if (hover == h)
            {
                g.setColour (juce::Colours::white.withAlpha (0.06f));
                g.fillRoundedRectangle (rect (h), 5.0f);
            }

        // library: three books and a leaning one
        {
            const auto o = rect (hLib).getPosition();
            g.setColour (icon);
            for (float x : { 4.0f, 8.0f, 12.0f }) g.fillRect (o.x + x, o.y + 3.0f, 1.8f, 16.0f);
            juce::Path lean;
            lean.startNewSubPath (14.5f, 19.0f);
            lean.lineTo (19.5f, 3.0f);
            g.strokePath (lean, juce::PathStrokeType (1.8f), juce::AffineTransform::translation (o.x, o.y));
        }
        // heart
        {
            const bool saved = name.isNotEmpty() && name != Store::kInit && store.exists (name);
            const bool fav = saved && store.isFavourite (name);
            const auto o = rect (hHeart).getPosition();
            const auto heart = svgPath ("M13 17.4 C8.2 13.8 6.8 11.6 6.8 9.3 C6.8 7.2 8.3 5.8 10 5.8 C11.4 5.8 12.4 6.6 13 7.8 C13.6 6.6 14.6 5.8 16 5.8 C17.7 5.8 19.2 7.2 19.2 9.3 C19.2 11.6 17.8 13.8 13 17.4 Z");
            const auto t = juce::AffineTransform::translation (o.x, o.y);
            if (fav) { g.setColour (col::orange); g.fillPath (heart, t); }
            g.setColour (fav ? col::orange : saved ? juce::Colour (0xff8d8f96) : dim);
            g.strokePath (heart, juce::PathStrokeType (1.3f, juce::PathStrokeType::mitered), t);
        }
        // name
        {
            const bool flashing = now() < flashUntil;
            g.setColour (juce::Colour (0xfff1f2f4));
            g.setFont (skin.barMedium (15.0f, 0.02f));
            const auto tr = rect (hTitle);
            juce::Graphics::ScopedSaveState ss (g);
            if (changed && ! flashing) g.addTransform (juce::AffineTransform::shear (-0.2f, 0.0f).translated (0.2f * tr.getCentreY(), 0.0f));
            g.drawText (flashing ? flashText : displayName(), tr, juce::Justification::centred, true);
        }
        // reset: a circular arrow, lit only when there is something to go back to
        {
            const auto o = rect (hReset).getPosition();
            const auto c = (changed && name.isNotEmpty()) ? icon : dim;
            const auto t = juce::AffineTransform::translation (o.x, o.y);
            g.setColour (c);
            g.strokePath (svgPath ("M17.9 14.3 A6.2 6.2 0 1 1 18.8 9.4"), juce::PathStrokeType (1.6f), t);
            g.fillPath (svgPath ("M15.4 8.9 L22.2 8.9 L18.8 13.4 Z"), t);
        }
        // save
        {
            const auto r = rect (hSave);
            g.setColour (hover == hSave ? juce::Colour (0xff303136) : juce::Colour (0xff26272b));
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (juce::Colours::white.withAlpha (0.1f));
            g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
            g.setColour (juce::Colour (0xffe3e4e6));
            g.setFont (skin.barSemi (10.5f, 0.12f));
            g.drawText (now() < savedUntil ? "SAVED" : "SAVE", r, juce::Justification::centred, false);
        }
        // arrows
        g.setColour (icon);
        g.fillPath (svgPath ("M4 17 L14 17 L9 9.5 Z"), juce::AffineTransform::translation (rect (hPrev).getX(), rect (hPrev).getY()));
        g.fillPath (svgPath ("M4 11 L14 11 L9 18.5 Z"), juce::AffineTransform::translation (rect (hNext).getX(), rect (hNext).getY()));
    }

    void mouseMove (const juce::MouseEvent& e) override { setHover (hit (e.position)); }
    void mouseExit (const juce::MouseEvent&) override { setHover (-1); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        switch (hit (e.position))
        {
            case hLib: case hTitle: showLibrary(); break;
            case hHeart: toggleFavourite(); break;
            case hReset: resetToSaved(); break;
            case hSave:  saveCurrent(); break;
            case hPrev:  step (-1); break;
            case hNext:  step (+1); break;
            default: break;
        }
    }

private:
    enum { hLib, hHeart, hTitle, hReset, hSave, hPrev, hNext };

    struct BarLook : juce::LookAndFeel_V4
    {
        juce::Font font { 15.0f };
        juce::Font getPopupMenuFont() override { return font; }
    };

    static double now() { return juce::Time::getMillisecondCounterHiRes(); }
    static juce::Rectangle<float> pillBounds() { return { 516.0f, 8.0f, 560.0f, 40.0f }; }
    // Control rectangles, relative to the pill.
    static juce::Rectangle<float> rect (int h)
    {
        switch (h)
        {
            case hLib:   return { 76.0f, 8.0f, 26.0f, 22.0f };
            case hHeart: return { 106.0f, 8.0f, 26.0f, 22.0f };
            case hTitle: return { 138.0f, 0.0f, 276.0f, 38.0f };
            case hReset: return { 418.0f, 8.0f, 26.0f, 22.0f };
            case hSave:  return { 447.0f, 6.0f, 58.0f, 26.0f };
            case hPrev:  return { 509.0f, 5.0f, 22.0f, 28.0f };
            default:     return { 532.0f, 5.0f, 22.0f, 28.0f };
        }
    }
    int hit (juce::Point<float> p) const
    {
        const auto rel = p - pillBounds().getPosition();
        for (int h : { hLib, hHeart, hTitle, hReset, hSave, hPrev, hNext })
            if (rect (h).contains (rel)) return h;
        return -1;
    }
    void setHover (int h) { if (h != hover) { hover = h; repaint(); } }

    void remember()
    {
        apvts.state.setProperty ("presetName", name, nullptr);
        if (onNameChanged) onNameChanged (displayName());
    }
    void flash (const juce::String& text) { flashText = text; flashUntil = now() + 2500.0; repaint(); }

    void refresh()
    {
        changed = name.isEmpty() || Store::differs (proc, base);
    }
    void timerCallback() override
    {
        const bool before = changed, flashing = now() < flashUntil, saving = now() < savedUntil;
        refresh();
        if (before != changed || flashing != wasFlashing || saving != wasSaving) repaint();
        wasFlashing = flashing;
        wasSaving = saving;
    }

    void showLibrary()
    {
        juce::PopupMenu m;
        const auto favs = store.favouriteNames();
        const auto all = store.names();
        if (favs.size() > 0)
        {
            m.addSectionHeader ("Favourites");
            for (int i = 0; i < favs.size(); ++i) m.addItem (1000 + all.indexOf (favs[i]), favs[i], true, favs[i] == name);
            m.addSeparator();
        }
        m.addSectionHeader ("All presets");
        for (int i = 0; i < all.size(); ++i) m.addItem (1000 + i, all[i], true, all[i] == name);
        m.addSeparator();
        m.addItem (1, "Show presets folder");
        const auto target = localAreaToGlobal (pillBounds().toNearestInt());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (target.withTrimmedLeft (130).withWidth (300).withTrimmedTop (30)).withMinimumWidth (260),
                         [safe = SafePointer<PresetBar> (this), all] (int id)
                         {
                             if (safe == nullptr || id == 0) return;
                             if (id == 1) { safe->store.folder().createDirectory(); safe->store.folder().revealToUser(); }
                             else if (id >= 1000 && id - 1000 < all.size()) safe->apply (all[id - 1000]);
                         });
    }

    void askName()
    {
        auto* w = new juce::AlertWindow ("Save preset", "Name this preset:", juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor ("name", "", "");
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe = SafePointer<PresetBar> (this), w] (int result)
        {
            const auto typed = w->getTextEditorContents ("name");
            delete w;
            if (safe == nullptr || result != 1) return;
            const auto clean = Store::cleanName (typed);
            if (clean.isEmpty()) { safe->flash ("That name is not allowed."); return; }
            if (! safe->store.exists (clean)) { safe->saveAs (clean); return; }
            juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Replace preset?", "A preset called \"" + clean + "\" already exists.", "Replace", "Cancel", safe.getComponent(),
                                                 juce::ModalCallbackFunction::create ([safe, clean] (int ok) { if (ok != 0 && safe != nullptr) safe->saveAs (clean); }));
        }), false);
    }

    void saveAs (const juce::String& newName)
    {
        if (! store.save (proc, newName)) { flash ("Could not save the preset."); return; }
        name = newName;
        base = Store::current (proc);
        savedUntil = now() + 1200.0;
        remember();
        refresh();
        repaint();
    }

    const Skin& skin;
    juce::AudioProcessor& proc;
    juce::AudioProcessorValueTreeState& apvts;
    Store& store;
    BarLook look;
    juce::String name, flashText;
    Store::Values base;
    bool changed = false, wasFlashing = false, wasSaving = false;
    int hover = -1;
    double flashUntil = 0.0, savedUntil = 0.0;
};
} // namespace schmerz::gui
