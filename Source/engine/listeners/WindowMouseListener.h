// engine::listeners::WindowMouseListener: a juce::MouseListener installed on the whole window.
// All overrides are empty.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace engine::listeners
{

class WindowMouseListener : public juce::MouseListener
{
public:
    void mouseMove (const juce::MouseEvent&) override {}
    void mouseEnter (const juce::MouseEvent&) override {}
    void mouseExit (const juce::MouseEvent&) override {}
    void mouseDown (const juce::MouseEvent&) override {}
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseUp (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
    void mouseMagnify (const juce::MouseEvent&, float) override {}
};

} // namespace engine::listeners
