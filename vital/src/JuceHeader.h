#pragma once
// Shim JuceHeader for Vital WASM build.
#include "../../wasm/juce_shims.h"
#ifdef __EMSCRIPTEN__
#ifndef __SSE2__
#define __SSE2__ 1
#endif
#endif
