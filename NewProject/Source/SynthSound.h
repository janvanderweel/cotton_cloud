/*
  ==============================================================================

    SynthSound.h
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class SynthSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};
