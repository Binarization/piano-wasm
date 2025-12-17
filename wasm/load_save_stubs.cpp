// Minimal LoadSave function stubs for WASM build
// Only includes functions needed by wavetable_creator.cpp

#include "juce_shims.h"
#include "load_save.h"
#include <algorithm>
#include <cctype>

// Helper to check if string contains only specified characters
static bool containsOnly(const String& str, const char* chars) {
  for (char c : str) {
    if (!strchr(chars, c))
      return false;
  }
  return true;
}

static String fromFirstOccurrenceOf(const String& str, const String& delimiter, bool includeDelimiter) {
  size_t pos = str.find(delimiter);
  if (pos == std::string::npos) return "";
  return str.substr(includeDelimiter ? pos : pos + delimiter.length());
}

int LoadSave::compareVersionStrings(String a, String b) {
  a = a.trim();
  b = b.trim();

  if (a.empty() && b.empty())
    return 0;

  String major_version_a = a.upToFirstOccurrenceOf(".", false, true);
  String major_version_b = b.upToFirstOccurrenceOf(".", false, true);

  if (!containsOnly(major_version_a, "0123456789"))
    major_version_a = "0";
  if (!containsOnly(major_version_b, "0123456789"))
    major_version_b = "0";

  int major_value_a = major_version_a.getIntValue();
  int major_value_b = major_version_b.getIntValue();

  if (major_value_a > major_value_b)
    return 1;
  else if (major_value_a < major_value_b)
    return -1;
    
  return compareVersionStrings(fromFirstOccurrenceOf(a, ".", false),
                               fromFirstOccurrenceOf(b, ".", false));
}

void LoadSave::convertBufferToPcm(json& data, const std::string& field) {
  // Stub: In WASM we don't need to convert old preset formats
  // This is only called for presets saved before v0.3.7
}

void LoadSave::convertPcmToFloatBuffer(json& data, const std::string& field) {
  // Stub: In WASM we don't need to convert old preset formats  
  // This is only called for presets saved between v0.3.7 and v0.3.9
}
