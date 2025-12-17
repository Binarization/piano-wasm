#include <stdint.h>
#include <string.h>
#include <string>
#include <memory>
#include <cmath>
#include <emscripten.h>

#include "juce_shims.h"
#include "synth_base_minimal.h"
#include "synthesis/synth_engine/sound_engine.h"
#include "synth_types.h"
#include "framework/poly_utils.h"

namespace {
std::unique_ptr<SynthBaseMinimal> g_synth;
int g_block = 128;

// Smooth output state to prevent clicks/pops
struct SmoothOutputState {
  float volume_l = 0.8f;
  float volume_r = 0.8f;
  float target_volume = 0.8f;
} g_smooth;

vital::Output* getStereoOut() {
  return g_synth && g_synth->getEngine() ? g_synth->getEngine()->output() : nullptr;
}
}  // namespace

// Internal block size for DSP processing (Control Rate)
const int kInternalBlockSize = 128;

extern "C" {

int init(double sample_rate, int frames_per_block) {
  // We ignore frames_per_block for the internal block size logic
  // but we can update g_block just in case strict getters use it
  g_block = frames_per_block > 0 ? frames_per_block : 128;
  g_synth = std::make_unique<SynthBaseMinimal>();
  g_synth->getEngine()->setSampleRate(sample_rate > 0 ? sample_rate : 48000);
  g_synth->getEngine()->correctToTime(0.0);
  return 1;
}

int load_preset(const char* json_utf8, int length) {
  if (!g_synth || !json_utf8 || length <= 0) return -1;
  
  // Explicitly construct string with length to handle UTF-8 properly
  // Do NOT rely on null termination as UTF-8 may contain embedded nulls
  std::string json_str(json_utf8, static_cast<size_t>(length));
  
  bool success = g_synth->loadFromJson(json_str);
  
  return success ? 0 : -1;
}

EMSCRIPTEN_KEEPALIVE
int init_with_preset(double sample_rate, int frames_per_block, const char* json_utf8, int length) {
  int result = init(sample_rate, frames_per_block);
  
  if (result == 1 && json_utf8 && length > 0) {
     return load_preset(json_utf8, length);
  }
  return result;
}

void note_on(int midi_note, float velocity) {
  if (!g_synth) return;
  g_synth->getEngine()->noteOn(midi_note, velocity, 0, 0);
}

void note_off(int midi_note) {
  if (!g_synth) return;
  g_synth->getEngine()->noteOff(midi_note, 0.0f, 0, 0);
}

int render(float* out_l, float* out_r, int frames) {
  if (!g_synth || !out_l || !out_r || frames <= 0) return 0;
  
  // Process the entire buffer in chunks of kInternalBlockSize
  int samples_processed = 0;
  
  while (samples_processed < frames) {
    // Determine size of this chunk (usually 128, unless at end of buffer)
    const int chunk_size = std::min(kInternalBlockSize, frames - samples_processed);
    
    // 1. Process Audio Chunk in Engine
    g_synth->getEngine()->process(chunk_size);
    
    // 2. Retrieve Output
    vital::Output* out = getStereoOut();
    if (!out || !out->buffer) {
        // Should not happen, but safeguard
        // Zero out remaining buffer? Or just break.
        // For safety, fill silence for this chunk
        memset(out_l + samples_processed, 0, chunk_size * sizeof(float));
        memset(out_r + samples_processed, 0, chunk_size * sizeof(float));
        samples_processed += chunk_size;
        continue;
    }
    
    // Verify buffer overflow safety
    if (out->buffer_size < chunk_size) {
        samples_processed += chunk_size;
        continue;
    }

    const vital::mono_float* engine_output = (const vital::mono_float*)out->buffer;
    
    // 3. Copy & Apply Volume Smoothing
    const float volume_target = g_smooth.target_volume;
    const float volume_l_start = g_smooth.volume_l;
    const float volume_r_start = g_smooth.volume_r;
    
    // Pointer to current write position
    float* dest_l = out_l + samples_processed;
    float* dest_r = out_r + samples_processed;

    // Fast path: volume is already at target
    if (volume_l_start == volume_target && volume_r_start == volume_target) {
        for (int i = 0; i < chunk_size; ++i) {
            dest_l[i] = engine_output[vital::poly_float::kSize * i + 0] * volume_target;
            dest_r[i] = engine_output[vital::poly_float::kSize * i + 1] * volume_target;
        }
    } else {
        // Slow path: smooth volume transition over this chunk
        const float delta_l = (volume_target - volume_l_start) / chunk_size;
        const float delta_r = (volume_target - volume_r_start) / chunk_size;
        
        for (int i = 0; i < chunk_size; ++i) {
            float volume_l = volume_l_start + delta_l * i;
            float volume_r = volume_r_start + delta_r * i;
            
            dest_l[i] = engine_output[vital::poly_float::kSize * i + 0] * volume_l;
            dest_r[i] = engine_output[vital::poly_float::kSize * i + 1] * volume_r;
        }
        
        // Update smooth state to target
        g_smooth.volume_l = volume_target;
        g_smooth.volume_r = volume_target;
    }
    // Check for NaN / Inf in this chunk removed for optimization
    
    samples_processed += chunk_size;
  }
  
  return samples_processed;
}

EMSCRIPTEN_KEEPALIVE
void set_volume(float volume) {
  g_smooth.target_volume = std::clamp(volume, 0.0f, 2.0f);
}

}  // extern "C"
