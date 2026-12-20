#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace cordz;

namespace
{
    const juce::StringArray waveNames { "Off", "Sine", "Triangle", "Saw", "Square", "Pulse", "Organ" };
    const juce::StringArray filterNames { "LP12", "LP24", "BP", "HP" };

    juce::NormalisableRange<float> skewed (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    }

    juce::StringArray chordSoundNames()
    {
        juce::StringArray a; for (auto& s : chordSounds()) a.add (s.name); return a;
    }
    juce::StringArray bassSoundNames()
    {
        juce::StringArray a; for (auto& s : bassSounds()) a.add (s.name); return a;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout CordzProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + "%"; });
    auto secs = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 1.0f ? String (juce::roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; });
    auto hz = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 1000.0f ? String (juce::roundToInt (v)) + " Hz" : String (v / 1000.0f, 1) + " kHz"; });

    // ---- play page ----
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "chord_sound", 1 }, "Chord Sound", chordSoundNames(), 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "bass_sound", 1 }, "Bass Sound", bassSoundNames(), 1));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "chord_vol", 1 }, "Chord Volume", NormalisableRange<float> (0, 1), 0.8f, pct));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "bass_vol", 1 }, "Bass Volume", NormalisableRange<float> (0, 1), 0.7f, pct));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "bass_on", 1 }, "Bass Follow", true));
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "bass_oct", 1 }, "Bass Voicing", -1, 2, 0));
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "voicing", 1 }, "Voicing", 0, numVoicingSteps - 1, 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key",
        StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "key_minor", 1 }, "Minor Key", false));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "key_mode", 1 }, "Key Mode", false));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "latch", 1 }, "Chord Latch", false));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "master", 1 }, "Master", NormalisableRange<float> (0, 1), 0.8f, pct));

    // ---- perform ----
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "perf_mode", 1 }, "Perform Mode", StringArray { "Off", "Strum", "Slop", "Harp", "Arp", "Pattern" }, 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "perf_rate", 1 }, "Perform Rate", StringArray { "1/8", "1/16" }, 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "perf_dir", 1 }, "Perform Direction", StringArray { "Up", "Down", "Up/Down" }, 0));
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "perf_range", 1 }, "Perform Range", 1, 2, 1));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "perf_amount", 1 }, "Perform Amount", NormalisableRange<float> (0, 1), 0.4f, pct));
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "perf_pattern", 1 }, "Pattern", 1, 12, 1));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "perf_pin", 1 }, "Pin Perform", false));

    // ---- effects ----
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "chorus", 1 }, "Chorus", NormalisableRange<float> (0, 1), 0.2f, pct));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "delay", 1 }, "Delay", NormalisableRange<float> (0, 1), 0.15f, pct));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "reverb", 1 }, "Reverb", NormalisableRange<float> (0, 1), 0.3f, pct));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "fx_pin", 1 }, "Pin Effects", false));

    // ---- edit page: chord sound ----
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "c_osc1", 1 }, "Osc 1 Wave", StringArray { "Sine", "Triangle", "Saw", "Square", "Pulse", "Organ" }, 2));
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "c_unison", 1 }, "Unison", 1, 7, 1));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_detune", 1 }, "Detune", NormalisableRange<float> (0, 40), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + " ct"; })));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "c_osc2", 1 }, "Osc 2 Wave", waveNames, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_osc2_level", 1 }, "Osc 2 Level", NormalisableRange<float> (0, 1), 0.0f, pct));
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "c_osc2_semi", 1 }, "Osc 2 Pitch", -24, 24, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_fm", 1 }, "FM Amount", NormalisableRange<float> (0, 1), 0.0f, pct));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_noise", 1 }, "Noise", NormalisableRange<float> (0, 0.2f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v * 500.0f)) + "%"; })));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_drive", 1 }, "Drive", NormalisableRange<float> (0, 1), 0.0f, pct));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "c_ftype", 1 }, "Filter Type", filterNames, 1));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_cutoff", 1 }, "Cutoff", skewed (40, 16000, 1200), 2000, hz));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_reso", 1 }, "Resonance", NormalisableRange<float> (0, 0.95f), 0.15f, pct));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_fenv", 1 }, "Filter Env", NormalisableRange<float> (0, 4), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " oct"; })));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_fdecay", 1 }, "Filter Decay", skewed (0.01f, 3.0f, 0.3f), 0.25f, secs));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_attack", 1 }, "Attack", skewed (0.001f, 3.0f, 0.2f), 0.003f, secs));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_decay", 1 }, "Decay", skewed (0.02f, 5.0f, 0.8f), 0.5f, secs));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_sustain", 1 }, "Sustain", NormalisableRange<float> (0, 1), 0.7f, pct));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_release", 1 }, "Release", skewed (0.01f, 5.0f, 0.6f), 0.3f, secs));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "c_width", 1 }, "Width", NormalisableRange<float> (0, 1), 0.5f, pct));

    // ---- edit page: bass sound ----
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "b_cutoff", 1 }, "Bass Cutoff", skewed (40, 12000, 800), 800, hz));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "b_reso", 1 }, "Bass Resonance", NormalisableRange<float> (0, 0.95f), 0.15f, pct));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "b_decay", 1 }, "Bass Decay", skewed (0.02f, 3.0f, 0.5f), 0.8f, secs));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "b_sustain", 1 }, "Bass Sustain", NormalisableRange<float> (0, 1), 0.8f, pct));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "b_glide", 1 }, "Bass Glide", NormalisableRange<float> (0, 300), 40.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + " ms"; })));

    return { ps.begin(), ps.end() };
}

//==============================================================================
CordzProcessor::CordzProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CORDZ", createLayout())
{
    scope.assign ((size_t) scopeSize, 0.0f);
    chordKeysHeld.reserve (32);
    pending.reserve (1024);
    info.notes.reserve (16);
    loadUserSounds();
    applyFactoryChordSound (0);
    applyBassSound ((int) p ("bass_sound"));
    lastChordSoundParam = 0;
    lastBassSoundParam = (int) p ("bass_sound");
    stepMask.store (maskFromSteps (patternPreset (0)));
    lastPattern = 1;
    startTimerHz (20);
}

CordzProcessor::~CordzProcessor() { stopTimer(); }

bool CordzProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void CordzProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    chordSynth.prepare (sr);
    bassSynth.prepare (sr);
    performer.prepare (sr);
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    chorus.prepare (spec);
    delay.prepare (sr);
    reverb.prepare (sr);
    bassBuf.setSize (2, juce::jmax (1, samplesPerBlock));
    monoScratch.assign ((size_t) juce::jmax (1, samplesPerBlock), 0.0f);
    chordKeysHeld.clear();
    currentChordKey = -1; bassPlaying = -1; latchedOn = false;
    keyboardState.reset();
}

void CordzProcessor::setParam (const juce::String& id, float value)
{
    if (auto* param = apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

std::array<bool, NumPads> CordzProcessor::padsFromMask (int mask) const
{
    std::array<bool, NumPads> pads {};
    for (int i = 0; i < NumPads; ++i) pads[(size_t) i] = (mask >> i) & 1;
    return pads;
}

std::array<std::string, 12> CordzProcessor::keyLabels() const
{
    return Theory::keyLabels ((int) p ("key"), p ("key_minor") > 0.5f);
}

//==============================================================================
PerformSettings CordzProcessor::readPerform() const
{
    PerformSettings s;
    s.mode = (int) p ("perf_mode");
    s.rate = (int) p ("perf_rate");
    s.direction = (int) p ("perf_dir");
    s.range = (int) p ("perf_range");
    s.amount = p ("perf_amount");
    const int m = stepMask.load();
    for (int i = 0; i < 16; ++i) s.steps[(size_t) i] = (m >> i) & 1;
    return s;
}

Engine CordzProcessor::chordEngine() const
{
    Engine e;
    { const juce::SpinLock::ScopedLockType l (soundLock); e = baseSound.engine; }
    e.osc1 = 1 + (int) p ("c_osc1");
    e.unison = (int) p ("c_unison");
    e.uniDetune = p ("c_detune");
    e.osc2 = (int) p ("c_osc2");
    e.osc2Level = p ("c_osc2_level");
    e.osc2Semi = (float) (int) p ("c_osc2_semi");
    e.fmIndex = p ("c_fm");
    if (e.fmIndex > 0.0f && e.fmRatio <= 0.0f) e.fmRatio = 1.0f;
    e.noise = p ("c_noise");
    e.drive = p ("c_drive");
    e.filterType = (int) p ("c_ftype");
    e.filterEnv = p ("c_fenv");
    e.filterDecay = p ("c_fdecay");
    if (e.osc1 == Organ || e.osc2 == Organ)
        if (e.organ[0] + e.organ[1] + e.organ[2] + e.organ[3] < 0.01f) { e.organ[0] = 1.0f; e.organ[1] = 0.5f; e.organ[2] = 0.3f; e.organ[3] = 0.2f; }
    return e;
}

Controls CordzProcessor::chordControls() const
{
    Controls c;
    c.cutoff = p ("c_cutoff"); c.reso = p ("c_reso");
    { const juce::SpinLock::ScopedLockType l (soundLock); c.contour = baseSound.shape.contour; c.curve = baseSound.shape.curve; }
    c.attack = p ("c_attack"); c.decay = p ("c_decay"); c.sustain = p ("c_sustain"); c.release = p ("c_release");
    c.width = p ("c_width");
    c.mono = false; c.legato = false;
    return c;
}

Engine CordzProcessor::bassEngine() const
{
    const auto& list = bassSounds();
    return list[(size_t) juce::jlimit (0, (int) list.size() - 1, (int) p ("bass_sound"))].engine;
}

Controls CordzProcessor::bassControls() const
{
    const auto& list = bassSounds();
    const auto& sh = list[(size_t) juce::jlimit (0, (int) list.size() - 1, (int) p ("bass_sound"))].shape;
    Controls c;
    c.cutoff = p ("b_cutoff"); c.reso = p ("b_reso"); c.contour = sh.contour;
    c.attack = sh.attack; c.decay = p ("b_decay"); c.sustain = p ("b_sustain"); c.release = sh.release; c.curve = sh.curve;
    c.glideMs = p ("b_glide"); c.width = sh.width;
    c.mono = true; c.legato = true;
    return c;
}

//==============================================================================
void CordzProcessor::applySoundToParams (const Sound& s, bool includePerform, bool includeFx)
{
    const auto& e = s.engine; const auto& sh = s.shape;
    setParam ("c_osc1", (float) juce::jlimit (0, 5, e.osc1 - 1));
    setParam ("c_unison", (float) e.unison);
    setParam ("c_detune", e.uniDetune);
    setParam ("c_osc2", (float) e.osc2);
    setParam ("c_osc2_level", e.osc2Level);
    setParam ("c_osc2_semi", e.osc2Semi);
    setParam ("c_fm", e.fmIndex);
    setParam ("c_noise", e.noise);
    setParam ("c_drive", e.drive);
    setParam ("c_ftype", (float) e.filterType);
    setParam ("c_fenv", e.filterEnv);
    setParam ("c_fdecay", e.filterDecay);
    setParam ("c_cutoff", sh.cutoff);
    setParam ("c_reso", sh.reso);
    setParam ("c_attack", sh.attack);
    setParam ("c_decay", sh.decay);
    setParam ("c_sustain", sh.sustain);
    setParam ("c_release", sh.release);
    setParam ("c_width", sh.width);

    if (includePerform)
    {
        if (s.hasPerform)
        {
            setParam ("perf_mode", (float) s.perform.mode);
            setParam ("perf_rate", (float) s.perform.rate);
            setParam ("perf_dir", (float) s.perform.direction);
            setParam ("perf_range", (float) s.perform.range);
            setParam ("perf_amount", s.perform.amount);
            stepMask.store (maskFromSteps (s.perform.steps));
        }
        else
            setParam ("perf_mode", 0.0f);
    }
    if (includeFx)
    {
        setParam ("chorus", s.fx.chorus);
        setParam ("delay", s.fx.delay);
        setParam ("reverb", s.fx.reverb);
    }
}

void CordzProcessor::applyFactoryChordSound (int index)
{
    const auto& list = chordSounds();
    const auto& s = list[(size_t) juce::jlimit (0, (int) list.size() - 1, index)];
    { const juce::SpinLock::ScopedLockType l (soundLock); baseSound = s; }
    baseName = s.name;
    applySoundToParams (s, p ("perf_pin") < 0.5f, p ("fx_pin") < 0.5f);
}

void CordzProcessor::applyBassSound (int index)
{
    const auto& list = bassSounds();
    const auto& s = list[(size_t) juce::jlimit (0, (int) list.size() - 1, index)];
    setParam ("b_cutoff", s.shape.cutoff);
    setParam ("b_reso", s.shape.reso);
    setParam ("b_decay", s.shape.decay);
    setParam ("b_sustain", s.shape.sustain);
    setParam ("b_glide", s.shape.glide);
}

void CordzProcessor::timerCallback()
{
    if (restoring) return;
    const int cs = (int) p ("chord_sound");
    if (cs != lastChordSoundParam) { lastChordSoundParam = cs; applyFactoryChordSound (cs); }
    const int bs = (int) p ("bass_sound");
    if (bs != lastBassSoundParam) { lastBassSoundParam = bs; applyBassSound (bs); }
    const int pat = (int) p ("perf_pattern");
    if (pat != lastPattern) { lastPattern = pat; stepMask.store (maskFromSteps (patternPreset (pat - 1))); }
}

std::vector<CordzProcessor::SoundRef> CordzProcessor::chordSoundList() const
{
    std::vector<SoundRef> v;
    const auto& f = chordSounds();
    for (int i = 0; i < (int) f.size(); ++i) v.push_back ({ false, i, f[(size_t) i].name });
    for (int i = 0; i < (int) userSounds.size(); ++i) v.push_back ({ true, i, userSounds[(size_t) i].name });
    return v;
}

void CordzProcessor::selectChordSound (const SoundRef& ref)
{
    if (! ref.user)
    {
        lastChordSoundParam = ref.index;
        setParam ("chord_sound", (float) ref.index);
        applyFactoryChordSound (ref.index);
        return;
    }
    if (ref.index < 0 || ref.index >= (int) userSounds.size()) return;
    const auto s = userSounds[(size_t) ref.index];
    { const juce::SpinLock::ScopedLockType l (soundLock); baseSound = s; }
    baseName = s.name;
    applySoundToParams (s, p ("perf_pin") < 0.5f, p ("fx_pin") < 0.5f);
}

//==============================================================================
// User sounds: one XML file each in ~/Library/Application Support/Cordz/User Sounds
juce::File CordzProcessor::userSoundFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Cordz").getChildFile ("User Sounds");
}

#define CORDZ_ENGINE_FIELDS(X) X(osc1Level) X(uniDetune) X(pulseWidth) X(osc2Level) X(osc2Semi) X(osc2Detune) X(sub) X(noise) \
    X(fmRatio) X(fmIndex) X(fmEnv) X(filterEnv) X(filterDecay) X(keytrack) X(drive) X(velToFilter) X(pitchEnv) X(pitchDecay) X(gain)
#define CORDZ_SHAPE_FIELDS(X) X(cutoff) X(reso) X(contour) X(attack) X(decay) X(sustain) X(release) X(curve) X(glide) X(width)

juce::ValueTree CordzProcessor::soundToTree (const Sound& s)
{
    juce::ValueTree t ("CordzSound");
    t.setProperty ("name", juce::String (s.name), nullptr);
    t.setProperty ("osc1", s.engine.osc1, nullptr);
    t.setProperty ("osc2", s.engine.osc2, nullptr);
    t.setProperty ("unison", s.engine.unison, nullptr);
    t.setProperty ("filterType", s.engine.filterType, nullptr);
    for (int i = 0; i < 4; ++i) t.setProperty ("organ" + juce::String (i), s.engine.organ[i], nullptr);
   #define W(f) t.setProperty ("e_" #f, s.engine.f, nullptr);
    CORDZ_ENGINE_FIELDS (W)
   #undef W
   #define W(f) t.setProperty ("s_" #f, s.shape.f, nullptr);
    CORDZ_SHAPE_FIELDS (W)
   #undef W
    t.setProperty ("hasPerform", s.hasPerform, nullptr);
    t.setProperty ("pMode", s.perform.mode, nullptr);
    t.setProperty ("pRate", s.perform.rate, nullptr);
    t.setProperty ("pDir", s.perform.direction, nullptr);
    t.setProperty ("pRange", s.perform.range, nullptr);
    t.setProperty ("pAmount", s.perform.amount, nullptr);
    t.setProperty ("pSteps", maskFromSteps (s.perform.steps), nullptr);
    t.setProperty ("fxChorus", s.fx.chorus, nullptr);
    t.setProperty ("fxDelay", s.fx.delay, nullptr);
    t.setProperty ("fxReverb", s.fx.reverb, nullptr);
    return t;
}

bool CordzProcessor::treeToSound (const juce::ValueTree& t, Sound& s)
{
    if (! t.hasType ("CordzSound")) return false;
    s = Sound {};
    s.name = t.getProperty ("name", "User Sound").toString().toStdString();
    s.engine.osc1 = t.getProperty ("osc1", (int) Saw);
    s.engine.osc2 = t.getProperty ("osc2", 0);
    s.engine.unison = t.getProperty ("unison", 1);
    s.engine.filterType = t.getProperty ("filterType", (int) LP24);
    for (int i = 0; i < 4; ++i) s.engine.organ[i] = t.getProperty ("organ" + juce::String (i), 0.0f);
   #define R(f) s.engine.f = (float) t.getProperty ("e_" #f, s.engine.f);
    CORDZ_ENGINE_FIELDS (R)
   #undef R
   #define R(f) s.shape.f = (float) t.getProperty ("s_" #f, s.shape.f);
    CORDZ_SHAPE_FIELDS (R)
   #undef R
    s.hasPerform = t.getProperty ("hasPerform", false);
    s.perform.mode = t.getProperty ("pMode", 0);
    s.perform.rate = t.getProperty ("pRate", 0);
    s.perform.direction = t.getProperty ("pDir", 0);
    s.perform.range = t.getProperty ("pRange", 1);
    s.perform.amount = t.getProperty ("pAmount", 0.4f);
    s.perform.steps = stepsFromMask ((int) t.getProperty ("pSteps", 0xffff));
    s.fx.chorus = t.getProperty ("fxChorus", 0.2f);
    s.fx.delay = t.getProperty ("fxDelay", 0.15f);
    s.fx.reverb = t.getProperty ("fxReverb", 0.3f);
    s.user = true;
    return true;
}

void CordzProcessor::loadUserSounds()
{
    userSounds.clear();
    auto dir = userSoundFolder();
    if (! dir.isDirectory()) return;
    auto files = dir.findChildFiles (juce::File::findFiles, false, "*.cordz");
    files.sort();
    for (auto& f : files)
        if (auto xml = juce::parseXML (f))
        {
            Sound s;
            if (treeToSound (juce::ValueTree::fromXml (*xml), s)) userSounds.push_back (s);
        }
}

bool CordzProcessor::saveUserSound (const juce::String& rawName)
{
    auto name = rawName.trim().retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -_");
    if (name.isEmpty()) name = "User Sound";
    Sound s;
    { const juce::SpinLock::ScopedLockType l (soundLock); s = baseSound; }
    s.name = name.toStdString();
    s.engine = chordEngine();
    const auto c = chordControls();
    s.shape.cutoff = c.cutoff; s.shape.reso = c.reso; s.shape.attack = c.attack; s.shape.decay = c.decay;
    s.shape.sustain = c.sustain; s.shape.release = c.release; s.shape.width = c.width;
    s.hasPerform = true;
    s.perform = readPerform();
    s.fx = { p ("chorus"), p ("delay"), p ("reverb") };
    auto dir = userSoundFolder();
    dir.createDirectory();
    auto xml = soundToTree (s).createXml();
    if (xml == nullptr || ! xml->writeTo (dir.getChildFile (name + ".cordz"))) return false;
    loadUserSounds();
    { const juce::SpinLock::ScopedLockType l (soundLock); baseSound = s; }
    baseName = name;
    return true;
}

void CordzProcessor::deleteUserSound (int userIndex)
{
    if (userIndex < 0 || userIndex >= (int) userSounds.size()) return;
    userSoundFolder().getChildFile (juce::String (userSounds[(size_t) userIndex].name) + ".cordz").moveToTrash();
    loadUserSounds();
}

//==============================================================================
ChordInfo CordzProcessor::getChordInfo() const
{
    const juce::SpinLock::ScopedLockType l (infoLock);
    return info;
}

void CordzProcessor::copyScope (std::vector<float>& out) const
{
    out.resize ((size_t) scopeSize);
    const int pos = scopePos.load();
    for (int i = 0; i < scopeSize; ++i) out[(size_t) i] = scope[(size_t) ((pos + i) % scopeSize)];
}

void CordzProcessor::triggerChord (int key, float velocity, int offset)
{
    const int mask = padMask();
    const auto chord = Theory::build (padsFromMask (mask), ((key % 12) + 12) % 12, p ("key_mode") > 0.5f, (int) p ("key"), p ("key_minor") > 0.5f);
    const auto v = Theory::voice (chord, (int) p ("voicing"), (int) p ("bass_oct"));
    performer.chordOn (v.notes, velocity, offset, readPerform());
    lastPadMaskUsed = mask; lastVoicing = (int) p ("voicing"); lastBassOct = (int) p ("bass_oct");
    lastKeyRoot = (int) p ("key"); lastKeyMinor = p ("key_minor") > 0.5f; lastKeyMode = p ("key_mode") > 0.5f;
    lastChordVel = velocity;

    const bool bassOn = p ("bass_on") > 0.5f;
    const auto bc = bassControls();
    if (bassPlaying >= 0 && (! bassOn || bassPlaying != v.bassNote))
    {
        pending.push_back ({ offset, false, bassPlaying, 0.0f, true });
        bassPlaying = -1;
    }
    if (bassOn && bassPlaying != v.bassNote)
    {
        pending.push_back ({ offset, true, v.bassNote, velocity, true });
        bassPlaying = v.bassNote;
    }
    juce::ignoreUnused (bc);

    const juce::SpinLock::ScopedLockType l (infoLock);
    info.name = chord.name; info.roman = chord.roman;
    info.notes = v.notes; info.inversion = v.inversion; info.spread = v.spread; info.voicing = v.voicing;
    info.bassNote = bassOn ? v.bassNote : -1;
    info.bassName = bassOn ? std::string (noteName (v.bassNote % 12)) + std::to_string (v.bassNote / 12 - 1) : std::string();
    info.playing = true;
}

void CordzProcessor::releaseChord (int offset)
{
    performer.chordOff (offset);
    if (bassPlaying >= 0) { pending.push_back ({ offset, false, bassPlaying, 0.0f, true }); bassPlaying = -1; }
    currentChordKey = -1;
    latchedOn = false;
    const juce::SpinLock::ScopedLockType l (infoLock);
    info.playing = false;
}

//==============================================================================
void CordzProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (bassBuf.getNumSamples() < n) bassBuf.setSize (2, n, false, false, true);
    bassBuf.clear();

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    pending.clear();

    const bool latch = p ("latch") > 0.5f;
    const bool usePadNotes = padsOnMidi.load();

    // re-voice when pads / voicing / key change while a chord is sounding
    auto chordSounding = [this] { return currentChordKey >= 0; };
    if (chordSounding())
    {
        const bool changed = padMask() != lastPadMaskUsed || (int) p ("voicing") != lastVoicing || (int) p ("bass_oct") != lastBassOct
                          || (int) p ("key") != lastKeyRoot || (int) (p ("key_minor") > 0.5f) != lastKeyMinor || (int) (p ("key_mode") > 0.5f) != lastKeyMode;
        if (changed) triggerChord (currentChordKey, lastChordVel, 0);
    }
    if (! latch && latchedOn && chordKeysHeld.empty()) releaseChord (0);

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int at = juce::jlimit (0, n - 1, meta.samplePosition);
        if (m.isNoteOn() || m.isNoteOff() || m.isAllNotesOff() || m.isAllSoundOff()) midiActivity.store (true);
        if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            chordKeysHeld.clear();
            releaseChord (at);
            pending.push_back ({ at, false, -1, 0.0f, false }); // all off marker
            midiPadMask.store (0);
            continue;
        }
        if (! (m.isNoteOn() || m.isNoteOff())) continue;
        const int note = m.getNoteNumber();
        const bool on = m.isNoteOn();
        const float vel = on ? m.getFloatVelocity() : 0.0f;

        if (usePadNotes && note >= padNoteLow && note < padNoteLow + NumPads)
        {
            const int bit = 1 << (note - padNoteLow);
            midiPadMask.store (on ? (midiPadMask.load() | bit) : (midiPadMask.load() & ~bit));
            if (chordSounding()) triggerChord (currentChordKey, lastChordVel, at);
            continue;
        }
        if (note >= chordLow && note <= chordHigh)
        {
            if (on)
            {
                chordKeysHeld.erase (std::remove (chordKeysHeld.begin(), chordKeysHeld.end(), note), chordKeysHeld.end());
                chordKeysHeld.push_back (note);
                currentChordKey = note;
                triggerChord (note, vel, at);
            }
            else
            {
                chordKeysHeld.erase (std::remove (chordKeysHeld.begin(), chordKeysHeld.end(), note), chordKeysHeld.end());
                if (note == currentChordKey)
                {
                    if (! chordKeysHeld.empty())
                    {
                        currentChordKey = chordKeysHeld.back();
                        triggerChord (currentChordKey, lastChordVel, at);
                    }
                    else if (latch) latchedOn = true;
                    else releaseChord (at);
                }
            }
            continue;
        }
        if (note > chordHigh)
            pending.push_back ({ at, on, note, vel, false });    // melody: chord sound, single notes
        else
            pending.push_back ({ at, on, note, vel, true });     // bass zone: bass sound
    }

    // musical position for Arp / Pattern
    double bpm = 120.0, ppq = fallbackPpq; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
            if (playing) if (auto q = pos->getPpqPosition()) ppq = *q;
        }
    const double ppqPerSample = bpm / 60.0 / sr;
    fallbackPpq = ppq + ppqPerSample * n;

    const auto perf = readPerform();
    performer.process (n, ppq, ppqPerSample, perf, [this] (int off, bool on, int note, float vel)
    {
        pending.push_back ({ off, on, note, vel, false });
    });
    perfStep.store (performer.isActive() && (perf.mode == ModeArp || perf.mode == ModePattern) ? performer.currentStep() : -1);

    std::stable_sort (pending.begin(), pending.end(), [] (const Ev& a, const Ev& b) { return a.at < b.at; });

    // render in segments between events
    const auto ce = chordEngine(); const auto cc = chordControls();
    const auto be = bassEngine();  const auto bc = bassControls();
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : bassBuf.getWritePointer (1); // mono: dummy right
    float* bL = bassBuf.getWritePointer (0);
    std::vector<float>& bR = monoScratch;
    if ((int) bR.size() < n) bR.resize ((size_t) n);
    std::fill (bR.begin(), bR.begin() + n, 0.0f);
    int pos = 0;
    auto renderTo = [&] (int end)
    {
        if (end <= pos) return;
        chordSynth.render (L + pos, R + pos, end - pos, ce, cc);
        bassSynth.render (bL + pos, bR.data() + pos, end - pos, be, bc);
        pos = end;
    };
    for (const auto& e : pending)
    {
        renderTo (e.at);
        if (e.note < 0) { chordSynth.allNotesOff(); bassSynth.allNotesOff(); continue; }
        auto& syn = e.bass ? bassSynth : chordSynth;
        if (e.on) syn.noteOn (e.note, e.vel, e.bass ? bc : cc);
        else      syn.noteOff (e.note, e.bass ? bc : cc);
    }
    renderTo (n);

    // chord bus: volume then effects; the bass joins after the effects so it stays tight
    const float cv = p ("chord_vol"), bv = p ("bass_vol"), master = p ("master");
    buffer.applyGain (cv);
    const float cho = p ("chorus"), del = p ("delay"), rev = p ("reverb");
    if (buffer.getNumChannels() > 1)
    {
        if (cho > 0.001f) chorus.process (buffer, { true, 0.25f, 0.45f, cho * 0.6f });
        if (del > 0.001f) delay.process (buffer, { true, 0.5f, 0.25f + del * 0.4f, del * 0.6f }, bpm);
        if (rev > 0.001f) reverb.process (buffer, { true, 0.35f + rev * 0.6f, 0.45f, rev * 0.8f });
    }
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const float* src = ch == 0 ? bL : bR.data();
        auto* d = buffer.getWritePointer (ch);
        for (int i = 0; i < n; ++i) d[i] = std::tanh ((d[i] + src[i] * bv) * master);
    }

    // scope
    int sp = scopePos.load();
    const float* o0 = buffer.getReadPointer (0);
    const float* o1 = buffer.getReadPointer (buffer.getNumChannels() > 1 ? 1 : 0);
    for (int i = 0; i < n; ++i) { scope[(size_t) sp] = 0.5f * (o0[i] + o1[i]); sp = (sp + 1) % scopeSize; }
    scopePos.store (sp);
}

//==============================================================================
void CordzProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("stepMask", stepMask.load(), nullptr);
    state.setProperty ("padsOnMidi", padsOnMidi.load(), nullptr);
    state.removeChild (state.getChildWithName ("CordzSound"), nullptr);
    Sound s; { const juce::SpinLock::ScopedLockType l (soundLock); s = baseSound; }
    s.name = baseName.toStdString();
    state.appendChild (soundToTree (s), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void CordzProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    restoring = true;
    auto tree = juce::ValueTree::fromXml (*xml);
    Sound s;
    if (treeToSound (tree.getChildWithName ("CordzSound"), s))
    {
        s.user = false;
        { const juce::SpinLock::ScopedLockType l (soundLock); baseSound = s; }
        baseName = s.name;
    }
    stepMask.store ((int) tree.getProperty ("stepMask", 0xffff));
    padsOnMidi.store ((bool) tree.getProperty ("padsOnMidi", true));
    tree.removeChild (tree.getChildWithName ("CordzSound"), nullptr);
    apvts.replaceState (tree);
    lastChordSoundParam = (int) p ("chord_sound");
    lastBassSoundParam = (int) p ("bass_sound");
    lastPattern = (int) p ("perf_pattern");
    restoring = false;
}

juce::AudioProcessorEditor* CordzProcessor::createEditor() { return new CordzEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CordzProcessor(); }
