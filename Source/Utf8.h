#pragma once
#include <JuceHeader.h>

// JUCE reads a plain "const char*" as ASCII, so accents / enye must go through UTF-8 explicitly.
inline juce::String U8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::StringArray SA (std::initializer_list<juce::String> l) { juce::StringArray a; for (auto& s : l) a.add (s); return a; }
