#pragma once
#include "PluginProcessor.h"
#include "CordzLook.h"
#include <set>

class CordzCanvas;

class CordzEditor : public juce::AudioProcessorEditor,
                    private juce::Timer
{
public:
    explicit CordzEditor (CordzProcessor&);
    ~CordzEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    void focusLost (FocusChangeType) override { releaseQwerty(); }

    void setUiScale (float s);
    juce::PropertiesFile& settings() { return *props; }
    bool qwertyEnabled = true;

    static constexpr int designW = 1656, designH = 1102;

private:
    void timerCallback() override;
    void releaseQwerty();

    CordzProcessor& proc;
    CordzLook look;
    std::unique_ptr<juce::PropertiesFile> props;
    std::unique_ptr<CordzCanvas> canvas;
    float uiScale = 0.7f;

    std::array<bool, 8> qwertyPads {};
    std::set<int> qwertyNotes;
    int qwertyBase = 60;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CordzEditor)
};
