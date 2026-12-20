#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Theory.h"
#include "Perform.h"
#include "Sounds.h"
#include "Synth.h"
#include "FX.h"

// What the display shows about the chord that is playing
struct ChordInfo
{
    std::string name = "-", roman, bassName;
    std::vector<int> notes;
    int inversion = 0, spread = 0, voicing = 0, bassNote = -1;
    bool playing = false;
};

class CordzProcessor : public juce::AudioProcessor,
                       private juce::Timer
{
public:
    CordzProcessor();
    ~CordzProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // ---- zones (MIDI notes) ----
    static constexpr int padNoteLow = 24;          // C0..G0 = pads 1..8
    static constexpr int bassLow = 36, chordLow = 60, chordHigh = 71;

    // ---- pads: held from the UI / QWERTY (bits 0..7) ----
    std::atomic<int> uiPadMask { 0 };
    int padMask() const { return uiPadMask.load() | midiPadMask.load(); }
    std::atomic<bool> padsOnMidi { true };

    // ---- display ----
    ChordInfo getChordInfo() const;
    int currentStep() const { return perfStep.load(); }
    std::atomic<bool> midiActivity { false };
    void copyScope (std::vector<float>& out) const; // last scopeSize samples, oldest first
    static constexpr int scopeSize = 2048;

    // ---- sounds ----
    struct SoundRef { bool user; int index; juce::String name; };
    std::vector<SoundRef> chordSoundList() const;    // factory then user
    int numUserSounds() const { return (int) userSounds.size(); }
    void selectChordSound (const SoundRef& ref);
    juce::String currentChordSoundName() const { return baseName; }
    bool saveUserSound (const juce::String& name);   // EDIT page: save current sound
    void deleteUserSound (int userIndex);
    static juce::File userSoundFolder();

    // ---- pattern steps (Pattern mode; clickable in the UI) ----
    std::atomic<int> stepMask { 0xffff };
    void toggleStep (int i) { stepMask.store (stepMask.load() ^ (1 << i)); }
    static int maskFromSteps (const std::array<bool, 16>& s) { int m = 0; for (int i = 0; i < 16; ++i) if (s[(size_t) i]) m |= 1 << i; return m; }
    static std::array<bool, 16> stepsFromMask (int m) { std::array<bool, 16> s {}; for (int i = 0; i < 16; ++i) s[(size_t) i] = (m >> i) & 1; return s; }

    // ---- key labels for the keyboard ----
    std::array<std::string, 12> keyLabels() const;
    std::array<bool, cordz::NumPads> padsFromMask (int mask) const;

private:
    void timerCallback() override;
    void applyFactoryChordSound (int index);
    void applyBassSound (int index);
    void applySoundToParams (const cordz::Sound& s, bool includePerform, bool includeFx);
    cordz::PerformSettings readPerform() const;
    cordz::Engine chordEngine() const;
    cordz::Controls chordControls() const;
    cordz::Engine bassEngine() const;
    cordz::Controls bassControls() const;
    void triggerChord (int key, float velocity, int offset);
    void releaseChord (int offset);
    void loadUserSounds();
    static juce::ValueTree soundToTree (const cordz::Sound& s);
    static bool treeToSound (const juce::ValueTree& t, cordz::Sound& s);
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const juce::String& id, float value);

    struct Ev { int at; bool on; int note; float vel; bool bass; };
    std::vector<Ev> pending;
    std::vector<float> monoScratch;
    int lastPattern = 1;

    // audio-thread state
    cordz::Synth chordSynth, bassSynth;
    cordz::Performer performer;
    cordz::ChorusFx chorus; cordz::DelayFx delay; cordz::ReverbFx reverb;
    juce::AudioBuffer<float> bassBuf;
    double sr = 44100.0;
    std::vector<int> chordKeysHeld;          // chord-zone keys held, in press order
    int currentChordKey = -1;
    int lastPadMaskUsed = -1, lastVoicing = -1, lastBassOct = -100, lastKeyRoot = -1, lastKeyMinor = -1, lastKeyMode = -1;
    float lastChordVel = 0.8f;
    int bassPlaying = -1;
    std::atomic<int> midiPadMask { 0 };
    std::atomic<int> perfStep { -1 };
    bool latchedOn = false;
    double fallbackPpq = 0.0;

    // shared with the UI
    mutable juce::SpinLock infoLock;
    ChordInfo info;
    std::vector<float> scope;
    std::atomic<int> scopePos { 0 };

    // the base sound the edit parameters sit on (factory or user)
    mutable juce::SpinLock soundLock;
    cordz::Sound baseSound;
    juce::String baseName;
    std::vector<cordz::Sound> userSounds;
    int lastChordSoundParam = -1, lastBassSoundParam = -1;
    bool restoring = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CordzProcessor)
};
