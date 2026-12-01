#pragma once

#include <JuceHeader.h>

//==============================================================================
namespace Theme
{
    inline const juce::Colour bg         { 0xff0e0f12 };
    inline const juce::Colour bgTop      { 0xff16181c };
    inline const juce::Colour card       { 0xff181a1f };
    inline const juce::Colour cardEdge   { 0xff2a2d34 };
    inline const juce::Colour text       { 0xffe9eaee };
    inline const juce::Colour dim        { 0xff8b8f99 };
    inline const juce::Colour accent     { 0xffffb020 };
    inline const juce::Colour track      { 0xff2b2e35 };
    inline const juce::Colour knobTop    { 0xff33363e };
    inline const juce::Colour knobBottom { 0xff1a1c21 };
    inline const juce::Colour ledGreen   { 0xff3ddc84 };
    inline const juce::Colour ledRed     { 0xffff4d3d };
}

// Retro amp palette (Marshall plexi style): black tolex, brushed gold faceplate, black ink
namespace Retro
{
    inline const juce::Colour ink       { 0xff1b1408 };
    inline const juce::Colour goldLight { 0xffe8c987 };
    inline const juce::Colour goldDark  { 0xffb9893f };
    inline const juce::Colour cream     { 0xffefe3c2 };
    inline const juce::Colour black     { 0xff0b0b0b };
}
