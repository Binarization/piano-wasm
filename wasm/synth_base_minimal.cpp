/* Minimal SynthBase implementation for WASM */
#include "synth_base_minimal.h"
#include "json/json.h"
#include "common/synth_parameters.h"
#include "common/tuning.h"
#include "common/wavetable/wavetable_creator.h"
#include "synthesis/producers/sample_source.h"
#include "synthesis/modules/modulation_connection_processor.h"
#include <algorithm>
#include <emscripten.h>

using json = nlohmann::json;

// Helper macro for console logging from WASM (DISABLED for production)
// #define WASM_LOG(msg) EM_ASM({ console.log(UTF8ToString($0)); }, msg)
#define WASM_LOG(msg) // No-op: logging disabled

SynthBaseMinimal::SynthBaseMinimal() {
  engine_ = std::make_unique<vital::SoundEngine>();
  engine_->setTuning(&tuning_);
  
  // Initialize wavetable creators
  for (int i = 0; i < vital::kNumOscillators; ++i) {
    vital::Wavetable* wavetable = engine_->getWavetable(i);
    if (wavetable) {
      wavetable_creators_[i] = std::make_unique<WavetableCreator>(wavetable);
      wavetable_creators_[i]->init();
    }
  }
  
  controls_ = engine_->getControls();
}

SynthBaseMinimal::~SynthBaseMinimal() {
}

void SynthBaseMinimal::initEngine() {
  WASM_LOG("[initEngine] Initializing engine with default values");
  
  clearModulations();
  
  // Initialize wavetables
  for (int i = 0; i < vital::kNumOscillators; ++i) {
    if (wavetable_creators_[i]) {
      wavetable_creators_[i]->init();
    }
  }
  
  // Initialize sample
  vital::Sample* sample = engine_->getSample();
  if (sample) {
    sample->init();
  }
  
  // Initialize LFOs to triangle wave
  for (int i = 0; i < vital::kNumLfos; ++i) {
    LineGenerator* lfo = engine_->getLfoSource(i);
    if (lfo) {
      lfo->initTriangle();
    }
  }
  
  // Set all controls to default values
  for (auto& control : controls_) {
    vital::ValueDetails details = vital::Parameters::getDetails(control.first);
    control.second->set(details.default_value);
  }
  
  engine_->checkOversampling();
  WASM_LOG("[initEngine] Complete");
}

vital::Wavetable* SynthBaseMinimal::getWavetable(int index) {
  return engine_->getWavetable(index);
}

WavetableCreator* SynthBaseMinimal::getWavetableCreator(int index) {
  if (index >= 0 && index < vital::kNumOscillators)
    return wavetable_creators_[index].get();
  return nullptr;
}

LineGenerator* SynthBaseMinimal::getLfoSource(int index) {
  return engine_->getLfoSource(index);
}

vital::Sample* SynthBaseMinimal::getSample() {
  return engine_->getSample();
}

void SynthBaseMinimal::valueChanged(const std::string& name, vital::mono_float value) {
  if (controls_.count(name))
    controls_[name]->set(value);
}

void SynthBaseMinimal::setAuthor(const std::string& author) {
  save_info_["author"] = author;
}

void SynthBaseMinimal::setPresetName(const std::string& name) {
  save_info_["preset_name"] = name;
}

std::string SynthBaseMinimal::getAuthor() const {
  auto it = save_info_.find("author");
  return it != save_info_.end() ? it->second : "";
}

std::string SynthBaseMinimal::getPresetName() const {
  auto it = save_info_.find("preset_name");
  return it != save_info_.end() ? it->second : "";
}

void SynthBaseMinimal::loadControls(const json& data) {
  int loaded = 0, defaults = 0;
  for (auto& control : controls_) {
    std::string name = control.first;
    if (data.count(name)) {
      vital::mono_float value = data[name];
      control.second->set(value);
      loaded++;
      
      // Debug critical parameters
      if (name == "volume" || name == "voice_amplitude" || name.find("_level") != std::string::npos) {
        WASM_LOG(("[loadControls] " + name + " = " + std::to_string(value)).c_str());
      }
    } else {
      vital::ValueDetails details = vital::Parameters::getDetails(name);
      control.second->set(details.default_value);
      defaults++;
    }
  }
  
  // Update mod wheel for all channels
  if (controls_.count("mod_wheel")) {
    engine_->setModWheelAllChannels(controls_["mod_wheel"]->value());
  }
  
  WASM_LOG(("[loadControls] " + std::to_string(loaded) + " loaded, " + std::to_string(defaults) + " defaults").c_str());
}

void SynthBaseMinimal::loadModulations(const json& modulations) {
  WASM_LOG(("[loadModulations] Count: " + std::to_string(modulations.size())).c_str());
  
  WASM_LOG("[loadModulations] Step 1: Clearing existing modulations");
  
  // Clear existing modulations using SynthBase's clearModulations approach
  clearModulations();
  
  WASM_LOG("[loadModulations] Step 2: Loading new modulations using ModulationBank");
  
  // Get the pre-allocated modulation bank (all 64 connections already initialized)
  vital::ModulationConnectionBank& modulation_bank = engine_->getModulationBank();
  
  int loaded = 0;
  for (size_t index = 0; index < modulations.size() && index < vital::kMaxModulationConnections; ++index) {
    const json& modulation = modulations[index];
    vital::ModulationConnection* connection = modulation_bank.atIndex(index);
    
    if (!modulation.count("source") || !modulation.count("destination")) {
      WASM_LOG(("[loadModulations] Skip #" + std::to_string(index) + ": missing source/destination").c_str());
      continue;
    }
    
    std::string source = modulation["source"];
    std::string destination = modulation["destination"];
    
    if (source.empty() || destination.empty()) {
      WASM_LOG(("[loadModulations] Skip #" + std::to_string(index) + ": empty source/destination").c_str());
      continue;
    }
    
    // Check if source and destination exist in engine
    if (engine_->getModulationSource(source) == nullptr) {
      WASM_LOG(("[loadModulations] Skip #" + std::to_string(index) + ": source '" + source + "' not found").c_str());
      continue;
    }
    
    if (engine_->getMonoModulationDestination(destination) == nullptr) {
      WASM_LOG(("[loadModulations] Skip #" + std::to_string(index) + ": destination '" + destination + "' not found").c_str());
      continue;
    }
    
    WASM_LOG(("[loadModulations] #" + std::to_string(index) + ": " + source + " -> " + destination).c_str());
    
    // Reset the connection's source and destination (connection already initialized in VoiceHandler::init)
    connection->source_name = source;
    connection->destination_name = destination;
    
    // Set bipolar mode based on source type (critical for LFOs, envelopes, etc.)
    connection->modulation_processor->setBipolar(
      vital::ModulationConnection::isModulationSourceDefaultBipolar(source)
    );
    
    // Connect to engine - this registers with VoiceHandler and wires everything up
    connectModulation(connection);
    
    // Load line mapping from JSON if it exists
    if (modulation.count("line_mapping")) {
      connection->modulation_processor->lineMapGenerator()->jsonToState(modulation["line_mapping"]);
      WASM_LOG(("  [" + std::to_string(index) + "] Loaded custom line_mapping").c_str());
    } else {
      connection->modulation_processor->lineMapGenerator()->initLinear();
    }
    
    loaded++;
  }
  WASM_LOG(("[loadModulations] SUCCESS: " + std::to_string(loaded) + "/" + std::to_string(modulations.size()) + " connected").c_str());
}

void SynthBaseMinimal::loadWavetables(const json& wavetables) {
  int i = 0;
  for (const json& wavetable : wavetables) {
    if (i >= vital::kNumOscillators) break;
    WavetableCreator* creator = getWavetableCreator(i);
    if (creator) {
      creator->jsonToState(wavetable);
      creator->render();
    }
    i++;
  }
  WASM_LOG(("[loadWavetables] Loaded: " + std::to_string(i)).c_str());
}

void SynthBaseMinimal::loadLfos(const json& lfos) {
  int i = 0;
  for (const json& lfo : lfos) {
    if (i >= vital::kNumLfos) break;
    LineGenerator* lfo_source = getLfoSource(i);
    if (lfo_source) {
      lfo_source->jsonToState(lfo);
      lfo_source->render();
    }
    i++;
  }
  WASM_LOG(("[loadLfos] Loaded: " + std::to_string(i)).c_str());
}

// Simple Base64 decoder for WASM (avoiding JUCE dependency)
namespace {
  std::vector<uint8_t> base64_decode(const std::string& encoded) {
    static const std::string base64_chars = 
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    
    std::vector<uint8_t> decoded;
    std::vector<int> T(256, -1);
    for (int i = 0; i < 64; i++) T[base64_chars[i]] = i;
    
    int val = 0, valb = -8;
    for (unsigned char c : encoded) {
      if (T[c] == -1) break;
      val = (val << 6) + T[c];
      valb += 6;
      if (valb >= 0) {
        decoded.push_back(char((val >> valb) & 0xFF));
        valb -= 8;
      }
    }
    return decoded;
  }
}

void SynthBaseMinimal::loadSample(const json& sample) {
  vital::Sample* sample_ptr = engine_->getSample();
  if (!sample_ptr) {
    return;
  }
  
  if (sample.is_null()) {
    return;
  }
  
  // Extract metadata
  if (!sample.count("length") || !sample.count("sample_rate") || !sample.count("samples")) {
    return;
  }
  
  int length = sample["length"];
  int sample_rate = sample["sample_rate"];
  std::string name = sample.count("name") ? sample["name"].get<std::string>() : "";
  
  // Validate length - use same limit as vital-main (1764000 samples ~= 40 seconds @ 44.1kHz)
  if (length <= 0 || length > 1764000) {
    return;
  }
  
  // Decode mono samples
  std::string wave_data = sample["samples"];
  std::vector<uint8_t> decoded = base64_decode(wave_data);
  
  // Validate decoded size
  size_t expected_bytes = length * sizeof(int16_t);
  if (decoded.size() < expected_bytes) {
    return;
  }
  
  // Convert PCM int16 to float
  std::unique_ptr<int16_t[]> pcm_data = std::make_unique<int16_t[]>(length);
  memcpy(pcm_data.get(), decoded.data(), expected_bytes);
  
  std::unique_ptr<vital::mono_float[]> buffer = std::make_unique<vital::mono_float[]>(length);
  for (int i = 0; i < length; i++) {
    buffer[i] = pcm_data[i] * (1.0f / 32767.0f); // Use vital's kPcmScale constant
  }
  
  // Check for stereo samples
  if (sample.count("samples_stereo")) {
    std::string wave_data_stereo = sample["samples_stereo"];
    std::vector<uint8_t> decoded_stereo = base64_decode(wave_data_stereo);
    
    if (decoded_stereo.size() >= expected_bytes) {
      std::unique_ptr<int16_t[]> pcm_data_stereo = std::make_unique<int16_t[]>(length);
      memcpy(pcm_data_stereo.get(), decoded_stereo.data(), expected_bytes);
      
      std::unique_ptr<vital::mono_float[]> buffer_stereo = std::make_unique<vital::mono_float[]>(length);
      for (int i = 0; i < length; i++) {
        buffer_stereo[i] = pcm_data_stereo[i] * (1.0f / 32767.0f); // Use vital's kPcmScale constant
      }
      
      sample_ptr->loadSample(buffer.get(), buffer_stereo.get(), length, sample_rate);
    } else {
      sample_ptr->loadSample(buffer.get(), length, sample_rate);
    }
  } else {
    sample_ptr->loadSample(buffer.get(), length, sample_rate);
  }
  
  sample_ptr->setName(name);
}

bool SynthBaseMinimal::loadFromJson(const std::string& json_str) {
  WASM_LOG("[loadFromJson] Starting JSON parse...");
  
  // Test: Try parsing just first 1000 chars to see if it's a size issue
  std::string test_snippet = json_str.substr(0, std::min<size_t>(1000, json_str.length()));
  json test_data = json::parse(test_snippet, nullptr, false);
  if (test_data.is_discarded()) {
    WASM_LOG("[loadFromJson] WARNING: Even small snippet fails to parse!");
  } else {
    WASM_LOG("[loadFromJson] Small snippet parsed OK");
  }
  
  // Try full parse
  json data = json::parse(json_str, nullptr, false);
  
  if (data.is_discarded()) {
    WASM_LOG("[loadFromJson] ERROR: JSON parse failed!");
    WASM_LOG("[loadFromJson] Hint: Remove non-ASCII characters (like Chinese) from preset");
    
    // Check if string contains null bytes
    if (json_str.find('\0') != std::string::npos) {
      WASM_LOG("[loadFromJson] ERROR: String contains null bytes!");
    }
    
    return false;
  }
  
  if (data.is_null() || data.empty()) {
    WASM_LOG("[loadFromJson] ERROR: JSON is null or empty!");
    return false;
  }
  
  WASM_LOG("[loadFromJson] JSON parsed successfully");
  
  if (data.is_discarded()) {
    WASM_LOG("[loadFromJson] ERROR: JSON parse failed!");
    WASM_LOG("[loadFromJson] This may be due to invalid UTF-8 or malformed JSON");
    return false;
  }
  
  if (data.is_null() || data.empty()) {
    WASM_LOG("[loadFromJson] ERROR: JSON is null or empty!");
    return false;
  }
  
  WASM_LOG("[loadFromJson] JSON parsed OK");
  
  // Load save info
  if (data.count("preset_name")) {
      save_info_["preset_name"] = data["preset_name"].get<std::string>();
      WASM_LOG(("[loadFromJson] Preset: " + save_info_["preset_name"]).c_str());
  }
  if (data.count("author"))
      save_info_["author"] = data["author"].get<std::string>();
  if (data.count("comments"))
      save_info_["comments"] = data["comments"].get<std::string>();
  if (data.count("preset_style"))
      save_info_["style"] = data["preset_style"].get<std::string>();

  for (int i = 0; i < vital::kNumMacros; ++i) {
      std::string key = "macro" + std::to_string(i + 1);
      if (data.count(key))
      save_info_[key] = data[key].get<std::string>();
  }

  // Stop all sounds before loading to prevent clicks/pops
  engine_->allSoundsOff();
  
  // Load settings
  if (!data.count("settings")) {
      WASM_LOG("[loadFromJson] ERROR: No 'settings' key!");
      return false;
  }
      
  json settings = data["settings"];
  WASM_LOG("[loadFromJson] Loading controls...");
  loadControls(settings);

  if (settings.count("modulations")) {
      WASM_LOG("[loadFromJson] Loading modulations...");
      loadModulations(settings["modulations"]);
  }

  if (settings.count("sample")) {
      WASM_LOG("[loadFromJson] Loading sample...");
      loadSample(settings["sample"]);
  }

  if (settings.count("wavetables")) {
      WASM_LOG("[loadFromJson] Loading wavetables...");
      loadWavetables(settings["wavetables"]);
  }

  if (settings.count("lfos")) {
      WASM_LOG("[loadFromJson] Loading LFOs...");
      loadLfos(settings["lfos"]);
  }

  engine_->correctToTime(0.0);
  
  // Check and apply oversampling settings
  engine_->checkOversampling();
  
  WASM_LOG("[loadFromJson] SUCCESS!");
  return true;
}

void SynthBaseMinimal::connectModulation(vital::ModulationConnection* connection) {
  vital::modulation_change change = createModulationChange(connection);
  if (change.modulation_processor != nullptr) {
    engine_->connectModulation(change);
    WASM_LOG(("[connectModulation] Connected: " + connection->source_name + " -> " + connection->destination_name).c_str());
  }
}

void SynthBaseMinimal::clearModulations() {
  vital::ModulationConnectionBank& modulation_bank = engine_->getModulationBank();
  for (int i = 0; i < vital::kMaxModulationConnections; ++i) {
    vital::ModulationConnection* connection = modulation_bank.atIndex(i);
    if (!connection->source_name.empty() && !connection->destination_name.empty()) {
      vital::modulation_change change = createModulationChange(connection);
      if (change.modulation_processor != nullptr) {
        engine_->disconnectModulation(change);
      }
      connection->source_name = "";
      connection->destination_name = "";
    }
  }
  
  // Reset all line mappings to linear
  for (int i = 0; i < vital::kMaxModulationConnections; ++i) {
    modulation_bank.atIndex(i)->modulation_processor->lineMapGenerator()->initLinear();
  }
  
  // Disable unused modulation sources for better performance
  engine_->disableUnnecessaryModSources();
}



vital::modulation_change SynthBaseMinimal::createModulationChange(vital::ModulationConnection* connection) {
  if (!connection) {
    WASM_LOG("[createModulationChange] ERROR: null connection");
    vital::modulation_change empty = {};
    return empty;
  }
  
  std::string source = connection->source_name;
  std::string destination = connection->destination_name;
  
  WASM_LOG(("[createModulationChange] Creating for: " + source + " -> " + destination).c_str());
  
  vital::modulation_change change = {};  // Zero-initialize
  
  change.source = engine_->getModulationSource(source);
  if (!change.source) {
    WASM_LOG("[createModulationChange] ERROR: null source - this will crash!");
    vital::modulation_change empty = {};
    return empty;
  }
  
  change.mono_destination = engine_->getMonoModulationDestination(destination);
  if (!change.mono_destination) {
    WASM_LOG("[createModulationChange] ERROR: null mono_destination - this will crash!");
    vital::modulation_change empty = {};
    return empty;
  }
  
  change.poly_destination = engine_->getPolyModulationDestination(destination);
  
  change.mono_modulation_switch = engine_->getMonoModulationSwitch(destination);
  if (!change.mono_modulation_switch) {
    WASM_LOG("[createModulationChange] ERROR: null mono_modulation_switch - this will crash!");
    vital::modulation_change empty = {};
    return empty;
  }
  
  change.poly_modulation_switch = engine_->getPolyModulationSwitch(destination);
  
  change.modulation_processor = connection->modulation_processor.get();
  if (!change.modulation_processor) {
    WASM_LOG("[createModulationChange] ERROR: null modulation_processor - this will crash!");
    vital::modulation_change empty = {};
    return empty;
  }
  
  // Get parameter range for destination scale
  change.destination_scale = vital::Parameters::getParameterRange(destination);
  
  // Count number of audio-rate modulations from the same source
  int num_audio_rate = 0;
  vital::ModulationConnectionBank& modulation_bank = engine_->getModulationBank();
  for (int i = 0; i < vital::kMaxModulationConnections; ++i) {
    vital::ModulationConnection* conn = modulation_bank.atIndex(i);
    if (conn->source_name == source && 
        conn->destination_name != destination &&
        !conn->modulation_processor->isControlRate()) {
      num_audio_rate++;
    }
  }
  change.num_audio_rate = num_audio_rate;
  
  change.disconnecting = false;
  
  WASM_LOG(("[createModulationChange] Created successfully (scale=" + 
            std::to_string(change.destination_scale) + ", audio_rate=" + 
            std::to_string(num_audio_rate) + ")").c_str());
  
  return change;
}
