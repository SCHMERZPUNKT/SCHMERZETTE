// Preset storage. A preset is the value of every parameter except Bypass, saved as a small XML file in the
// user's application-data folder (shared by every instance, survives reinstalling the plugin). "Init" is built in:
// every control at its default. Favourites are listed in favourites.txt next to the presets.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

namespace schmerz::presets
{
class PresetStore
{
public:
    using Values = std::map<juce::String, float>;   // raw (denormalised) parameter values by id

    static constexpr const char* kInit = "Init";
    static constexpr const char* extension = ".schmerz";

    explicit PresetStore (juce::File rootDir = defaultRoot()) : root (std::move (rootDir)) {}

    // The user's application-data folder, as SCHMERZFETISCH does it (macOS: ~/Library/SCHMERZETTE).
    static juce::File defaultRoot()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("SCHMERZETTE");
    }

    juce::File folder() const { return root.getChildFile ("Presets"); }
    juce::File fileFor (const juce::String& name) const { return folder().getChildFile (juce::File::createLegalFileName (name.trim()) + extension); }

    // Names in the order the arrows step through them: Init first, then the saved ones alphabetically.
    juce::StringArray names() const
    {
        juce::StringArray n;
        for (auto& f : folder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension))
            n.add (f.getFileNameWithoutExtension());
        n.sortNatural();
        n.insert (0, kInit);
        return n;
    }
    bool exists (const juce::String& name) const { return name == kInit || fileFor (name).existsAsFile(); }

    // A name we will accept: non-empty after trimming, not a hidden file name, not the built-in one.
    static juce::String cleanName (const juce::String& raw)
    {
        const auto n = raw.trim().substring (0, 48);
        return (n.isEmpty() || n.startsWithChar ('.') || n.equalsIgnoreCase (kInit)) ? juce::String() : n;
    }

    static bool inPreset (const juce::String& id) { return id != "Bypass"; }

    // The current raw value of every parameter that belongs in a preset.
    static Values current (juce::AudioProcessor& p)
    {
        Values v;
        for (auto* base : p.getParameters())
            if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (base); q != nullptr && inPreset (q->paramID))
                v[q->paramID] = q->convertFrom0to1 (q->getValue());
        return v;
    }

    bool save (juce::AudioProcessor& p, const juce::String& rawName) const
    {
        const auto name = cleanName (rawName);
        if (name.isEmpty()) return false;
        juce::XmlElement xml ("SCHMERZPRESET");
        xml.setAttribute ("name", name);
        for (auto& kv : current (p))
        {
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", kv.first);
            e->setAttribute ("value", (double) kv.second);
        }
        const auto f = fileFor (name);
        f.getParentDirectory().createDirectory();
        return xml.writeTo (f);
    }

    // The values a preset holds. Anything the file does not mention is the parameter's default.
    bool read (juce::AudioProcessor& p, const juce::String& name, Values& v) const
    {
        std::unique_ptr<juce::XmlElement> xml;
        if (name != kInit)
        {
            xml = juce::XmlDocument::parse (fileFor (name));
            if (xml == nullptr || ! xml->hasTagName ("SCHMERZPRESET")) return false;
        }
        v.clear();
        for (auto* base : p.getParameters())
        {
            auto* q = dynamic_cast<juce::RangedAudioParameter*> (base);
            if (q == nullptr || ! inPreset (q->paramID)) continue;
            float raw = q->convertFrom0to1 (q->getDefaultValue());
            if (xml != nullptr)
                for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
                    if (e->getStringAttribute ("id") == q->paramID) raw = (float) e->getDoubleAttribute ("value");
            v[q->paramID] = raw;
        }
        return true;
    }

    // Sets every parameter to the values in `v`, so the host sees the changes as automation-friendly edits.
    static void apply (juce::AudioProcessor& p, const Values& v)
    {
        for (auto* base : p.getParameters())
            if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (base))
            {
                const auto it = v.find (q->paramID);
                if (it == v.end()) continue;
                q->beginChangeGesture();
                q->setValueNotifyingHost (q->convertTo0to1 (it->second));
                q->endChangeGesture();
            }
    }

    bool load (juce::AudioProcessor& p, const juce::String& name, Values* applied = nullptr) const
    {
        Values v;
        if (! read (p, name, v)) return false;
        apply (p, v);
        if (applied != nullptr) *applied = std::move (v);
        return true;
    }

    // True when any value in `base` differs from the parameter's current value (compared on the normalised scale).
    static bool differs (juce::AudioProcessor& p, const Values& base)
    {
        for (auto* b : p.getParameters())
            if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (b); q != nullptr && inPreset (q->paramID))
            {
                const auto it = base.find (q->paramID);
                if (it != base.end() && std::abs (q->convertTo0to1 (it->second) - q->getValue()) > 1.0e-4f) return true;
            }
        return false;
    }

    // Favourites: one name per line. Init is never a favourite.
    bool isFavourite (const juce::String& name) const { return favourites().contains (name); }
    void setFavourite (const juce::String& name, bool on) const
    {
        auto f = favourites();
        f.removeString (name);
        if (on) f.add (name);
        root.createDirectory();
        root.getChildFile ("favourites.txt").replaceWithText (f.joinIntoString ("\n"));
    }
    juce::StringArray favouriteNames() const
    {
        juce::StringArray out;
        for (auto& n : favourites()) if (n != kInit && exists (n)) out.add (n);
        out.sortNatural();
        return out;
    }

private:
    juce::StringArray favourites() const
    {
        auto f = juce::StringArray::fromLines (root.getChildFile ("favourites.txt").loadFileAsString());
        f.removeEmptyStrings();
        return f;
    }

    juce::File root;
};
} // namespace schmerz::presets
