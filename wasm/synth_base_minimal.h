/* Minimal SynthBase for WASM - stripped down version without JUCE/GUI */
#pragma once

#include <memory>
#include <map>
#include <string>
#include <vector>
#include "juce_shims.h"
#include "synthesis/synth_engine/sound_engine.h"
#include "common/synth_types.h"
#include "common/synth_constants.h"
#include "common/line_generator.h"
#include "common/tuning.h"

// Forward declarations
class WavetableCreator;

class SynthBaseMinimal {
public:
  SynthBaseMinimal();
  ~SynthBaseMinimal();

  // Core engine access
  vital::SoundEngine* getEngine() { return engine_.get(); }
  vital::control_map& getControls() { return controls_; }
  vital::Wavetable* getWavetable(int index);
  WavetableCreator* getWavetableCreator(int index);
  LineGenerator* getLfoSource(int index);
  vital::Sample* getSample();
  
  // Preset loading
  bool loadFromJson(const std::string& json_str);
  
  // Value changes
  void valueChanged(const std::string& name, vital::mono_float value);
  
  // Modulation
  bool connectModulation(const std::string& source, const std::string& destination);
  void disconnectModulation(const std::string& source, const std::string& destination);
  vital::ModulationConnection* getConnection(const std::string& source, const std::string& destination);
  
  // Tuning
  Tuning* getTuning() { return &tuning_; }
  
  // Save info (author, preset name, etc)
  void setAuthor(const std::string& author);
  void setPresetName(const std::string& name);
  std::string getAuthor() const;
  std::string getPresetName() const;

private:
  void initEngine();
  void loadControls(const nlohmann::json& settings);
  void loadModulations(const nlohmann::json& modulations);
  void loadWavetables(const nlohmann::json& wavetables);
  void loadLfos(const nlohmann::json& lfos);
  void loadSample(const nlohmann::json& sample);
  
  void connectModulation(vital::ModulationConnection* connection);
  void clearModulations();
  vital::modulation_change createModulationChange(vital::ModulationConnection* connection);
  
  std::unique_ptr<vital::SoundEngine> engine_;
  std::unique_ptr<WavetableCreator> wavetable_creators_[vital::kNumOscillators];
  
  vital::control_map controls_;
  std::map<std::string, std::string> save_info_;
  Tuning tuning_;
};
