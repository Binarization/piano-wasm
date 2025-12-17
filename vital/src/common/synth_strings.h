// Minimal synth_strings.h to satisfy build (placeholders)
#pragma once

#include <string>
#include <vector>
#include <array>

namespace vital {
  // Define placeholder string constants; real content unused in headless synth.
  namespace strings {
    inline const std::string kEffects[] = {
      "chorus", "flanger", "phaser", "distortion", "eq", "filter_fx", "delay", "reverb", "compressor"
    };
    inline const std::string kEffectOrder[] = {
      "chorus", "compressor", "delay", "distortion", "eq", "filter_fx", "flanger", "phaser", "reverb"
    };
    
    // Binary switch strings
    inline const std::string kOffOnNames[] = { "Off", "On" };
    
    // Delay parameters
    inline const std::string kDelayStyleNames[] = { "Mono", "Stereo", "Ping Pong" };
    inline const std::string kFrequencySyncNames[] = { "Hz", "Tempo" };
    inline const std::string kSyncedFrequencyNames[] = {
      "1/64", "1/32", "1/16", "1/8", "1/4", "1/2", "1", "2", "4", "8", "16", "32"
    };
    
    // Distortion parameters
    inline const std::string kDistortionTypeNames[] = {
      "Soft Clip", "Hard Clip", "Lin Fold", "Sin Fold", "Bit Crush", "Down Sample"
    };
    inline const std::string kDistortionFilterOrderNames[] = {
      "12db", "24db", "36db", "48db"
    };
    
    // Stereo mode
    inline const std::string kStereoModeNames[] = {
      "Stereo", "Mono", "Left", "Right"
    };
    
    // Sample/Oscillator destination
    inline const std::string kDestinationNames[] = {
      "Direct Out", "Filter 1", "Filter 2", "Effects"
    };
    
    // Compressor bands
    inline const std::string kCompressorBandNames[] = {
      "Low", "Band", "High"
    };
    
    // EQ modes
    inline const std::string kEqLowModeNames[] = {
      "Low Shelf", "Low Cut"
    };
    inline const std::string kEqBandModeNames[] = {
      "Peak", "Notch"
    };
    inline const std::string kEqHighModeNames[] = {
      "High Shelf", "High Cut"
    };
    
    // Voice settings
    inline const std::string kVoicePriorityNames[] = {
      "Oldest", "Newest", "Lowest", "Highest"
    };
    inline const std::string kVoiceOverrideNames[] = {
      "Kill", "Steal"
    };
    
    // Oversampling
    inline const std::string kOversamplingNames[] = {
      "None", "2x", "4x", "8x", "16x"
    };
    
    // LFO Sync
    inline const std::string kSyncNames[] = {
      "None", "Trigger", "Tempo"
    };
    
    // Random LFO
    inline const std::string kRandomNames[] = {
      "Perlin", "Simplex"
    };
    
    // Filter parameters
    inline const std::string kFilterStyleNames[] = {
      "Clean", "Dirty", "Ladder", "Diode"
    };
    inline const std::string kFilterModelNames[] = {
      "12 dB", "24 dB"
    };
    
    // Unison
    inline const std::string kUnisonStackNames[] = {
      "None", "Octave", "Chord", "Arp"
    };
    
    // Oscillator phase distortion
    inline const std::string kPhaseDistortionNames[] = {
      "None", "Sync", "Formant", "Quantize", "Bend", "Squeeze", "Pulse Width"
    };
    
    // Spectral morph
    inline const std::string kSpectralMorphNames[] = {
      "None", "Vocode", "Formant Scale", "Harmonic Stretch", "Inharmonic Stretch", 
      "Smear", "Random Amplitudes", "Low Pass", "High Pass", "Phase Disperse"
    };
  }
}
