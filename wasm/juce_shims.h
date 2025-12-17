#pragma once

// Minimal JUCE-like shims for building Vital DSP without full JUCE.
// Add missing pieces as linker errors arise.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>
#include <cmath>
#include <sstream>

#define JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TypeName)
#define JUCE_LEAK_DETECTOR(TypeName)
#define JUCE_PUBLIC_IN_DLL_BUILD

// Assertions
#ifndef jassert
#include <assert.h>
#define jassert(x) assert(x)
#endif

// Forward declare String for File class
class String;

// Simplified Array/HeapBlock/OwnedArray replacements.
template <typename T>
using Array = std::vector<T>;

template <typename T>
class HeapBlock {
public:
  HeapBlock() : data_(nullptr), size_(0) {}
  explicit HeapBlock(size_t count) : data_(nullptr), size_(0) { allocate(count); }
  ~HeapBlock() { reset(); }
  void allocate(size_t count) {
    reset();
    size_ = count;
    data_ = static_cast<T*>(std::malloc(sizeof(T) * count));
  }
  void reset() {
    if (data_) std::free(data_);
    data_ = nullptr;
    size_ = 0;
  }
  T* get() { return data_; }
  const T* get() const { return data_; }
  operator T*() { return data_; }
  operator const T*() const { return data_; }
private:
  T* data_;
  size_t size_;
};

template <typename T>
class OwnedArray {
public:
  ~OwnedArray() { clear(); }
  void add(T* ptr) { data_.emplace_back(ptr); }
  void clear() { data_.clear(); }
  int size() const { return static_cast<int>(data_.size()); }
  T* operator[](int i) { return data_[i].get(); }
  const T* operator[](int i) const { return data_[i].get(); }
private:
  std::vector<std::unique_ptr<T>> data_;
};

// Minimal MemoryBlock
class MemoryOutputStream;

class MemoryBlock {
public:
  MemoryBlock() = default;
  explicit MemoryBlock(size_t size) : data_(size) {}
  void setSize(size_t size, bool preserve = true) {
    if (preserve) data_.resize(size);
    else data_ = std::vector<uint8_t>(size);
  }
  void append(const void* src, size_t size) {
    const auto* bytes = static_cast<const uint8_t*>(src);
    data_.insert(data_.end(), bytes, bytes + size);
  }
  void* getData() { return data_.data(); }
  const void* getData() const { return data_.data(); }
  size_t getSize() const { return data_.size(); }
private:
  std::vector<uint8_t> data_;
};

// Minimal AudioSampleBuffer used by some components.
class AudioSampleBuffer {
public:
  AudioSampleBuffer() : channels_(0), samples_(0) {}
  AudioSampleBuffer(int channels, int samples) { setSize(channels, samples); }
  void setSize(int channels, int samples, bool keepExisting = false, bool /*clearExtra*/ = true, bool /*avoidRealloc*/ = false) {
    channels_ = channels;
    samples_ = samples;
    data_.resize(static_cast<size_t>(channels * samples));
    channelPtrs_.resize(static_cast<size_t>(channels));
    for (int c = 0; c < channels; ++c)
      channelPtrs_[c] = data_.data() + c * samples_;
    if (!keepExisting)
      std::fill(data_.begin(), data_.end(), 0.0f);
  }
  int getNumSamples() const { return samples_; }
  int getNumChannels() const { return channels_; }
  float* getWritePointer(int channel) { return channelPtrs_[channel]; }
  const float* getReadPointer(int channel) const { return channelPtrs_[channel]; }
  void clear() { std::fill(data_.begin(), data_.end(), 0.0f); }
private:
  int channels_;
  int samples_;
  std::vector<float> data_;
  std::vector<float*> channelPtrs_;
};

// FloatVectorOperations subset.
namespace FloatVectorOperations {
  inline void clear(float* dst, int num) { std::fill(dst, dst + num, 0.0f); }
  inline void copy(float* dst, const float* src, int num) { std::copy(src, src + num, dst); }
  inline void multiply(float* dst, const float* src, float gain, int num) {
    for (int i = 0; i < num; ++i) dst[i] = src[i] * gain;
  }
  inline void add(float* dst, const float* src, int num) {
    for (int i = 0; i < num; ++i) dst[i] += src[i];
  }
  inline void addWithMultiply(float* dst, const float* src, float gain, int num) {
    for (int i = 0; i < num; ++i) dst[i] += src[i] * gain;
  }
  inline void disableDenormalisedNumberSupport() {}
}

// Timers/Threads/logging are unused in wasm build.
class CriticalSection { public: void enter() {} void exit() {} };

// Minimal String aliases and extensions
class String : public std::string {
public:
  using std::string::string;
  String() : std::string() {}
  String(const std::string& s) : std::string(s) {}
  String(const char* s) : std::string(s ? s : "") {}
  
  // JUCE String methods needed by tuning.cpp
  String toLowerCase() const {
    String result = *this;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
  }
  
  String toUpperCase() const {
    String result = *this;
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
  }
  
  String trim() const {
    if (empty()) return *this;
    size_t start = find_first_not_of(" \t\n\r");
    size_t end = find_last_not_of(" \t\n\r");
    if (start == std::string::npos) return String();
    return String(substr(start, end - start + 1));
  }
  
  String removeCharacters(const String& chars) const {
    String result = *this;
    for (char c : chars) {
      result.erase(std::remove(result.begin(), result.end(), c), result.end());
    }
    return result;
  }
  
  String substring(size_t start) const {
    if (start >= length()) return String();
    return String(substr(start));
  }
  
  String substring(size_t start, size_t end) const {
    if (start >= length()) return String();
    if (end > length()) end = length();
    return String(substr(start, end - start));
  }
  
  String upToFirstOccurrenceOf(const String& sub, bool includeMatch, bool /*ignoreCase*/) const {
    size_t pos = find(sub);
    if (pos == std::string::npos) return *this;
    return String(substr(0, includeMatch ? pos + sub.length() : pos));
  }
  
  String fromLastOccurrenceOf(const String& sub, bool includeMatch, bool /*ignoreCase*/) const {
    size_t pos = rfind(sub);
    if (pos == std::string::npos) return *this;
    return String(substr(includeMatch ? pos : pos + sub.length()));
  }
  
  float getFloatValue() const {
    if (empty()) return 0.0f;
    char* end;
    float value = std::strtof(c_str(), &end);
    return (end == c_str()) ? 0.0f : value;
  }
  
  int getIntValue() const {
    if (empty()) return 0;
    char* end;
    long value = std::strtol(c_str(), &end, 10);
    return (end == c_str()) ? 0 : static_cast<int>(value);
  }
  
  bool contains(const String& sub) const {
    return find(sub) != std::string::npos;
  }
  
  int compareNatural(const String& other) const {
    // Simple natural comparison (not full JUCE implementation)
    return compare(other);
  }
  
  std::string toStdString() const {
    return *this;
  }
};

// StringArray with JUCE-like methods
class StringArray : public std::vector<String> {
public:
  using std::vector<String>::vector;
  
  void addTokens(const String& text, const String& delimiters, const String& /*quoteChars*/) {
    clear();
    size_t start = 0;
    while (start < text.length()) {
      size_t end = text.find_first_of(delimiters, start);
      if (end == std::string::npos) {
        if (start < text.length()) {
          push_back(text.substr(start));
        }
        break;
      }
      if (end > start) {
        push_back(text.substr(start, end - start));
      }
      start = end + 1;
    }
  }
  
  void addTokens(const String& text, bool /*preserveQuotes*/) {
    clear();
    std::istringstream stream(text);
    String token;
    while (stream >> token) {
      push_back(token);
    }
  }
};

// Basic File shim (defined after String)
class File {
public:
  File() = default;
  explicit File(const std::string& p) : path_(p) {}
  explicit File(const char* p) : path_(p) {}
  
  String getFullPathName() const { return String(path_); }
  bool existsAsFile() const { return false; }
  
  String getFileExtension() const {
    size_t pos = path_.rfind('.');
    if (pos == std::string::npos || pos == path_.length() - 1) {
      return String();
    }
    return String(path_.substr(pos));
  }
  
  String getFileNameWithoutExtension() const {
    // Get just the filename from path
    size_t slash_pos = path_.rfind('/');
    if (slash_pos == std::string::npos) {
      slash_pos = path_.rfind('\\');
    }
    size_t start = (slash_pos == std::string::npos) ? 0 : slash_pos + 1;
    
    // Remove extension
    size_t dot_pos = path_.rfind('.');
    size_t end = (dot_pos == std::string::npos || dot_pos < start) ? path_.length() : dot_pos;
    
    return String(path_.substr(start, end - start));
  }
  
  void readLines(StringArray& lines) const {
    // In WASM build, files aren't actually read from disk
    // This is a stub that returns empty - actual file loading
    // will be handled by JavaScript passing data
    lines.clear();
  }
  
private:
  std::string path_;
};

// MemoryOutputStream shim (defined before Base64 that uses it)
class MemoryOutputStream {
public:
  MemoryOutputStream() = default;
  explicit MemoryOutputStream(size_t initial) { data_.reserve(initial); }
  void write(const void* d, size_t len) {
    const auto* bytes = static_cast<const uint8_t*>(d);
    data_.insert(data_.end(), bytes, bytes + len);
  }
  const void* getData() const { return data_.data(); }
  size_t getDataSize() const { return data_.size(); }
private:
  std::vector<uint8_t> data_;
};

// Base64 shim
namespace Base64 {
  inline String toBase64(const void* /*data*/, size_t /*numBytes*/) { return {}; }
  inline void convertFromBase64(MemoryBlock& /*dest*/, const String& /*src*/) {}
  
  // Real base64 decoder implementation
  inline void convertFromBase64(class MemoryOutputStream& dest, const String& src) {
    static const char base64_chars[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    
    std::string input = src.toStdString();
    std::vector<uint8_t> output;
    output.reserve((input.length() * 3) / 4);
    
    uint32_t val = 0;
    int valb = -8;
    
    for (char c : input) {
      if (c == '=' || c == '\n' || c == '\r' || c == ' ') continue;
      
      const char* pos = strchr(base64_chars, c);
      if (!pos) continue;
      
      val = (val << 6) | (pos - base64_chars);
      valb += 6;
      
      if (valb >= 0) {
        output.push_back((val >> valb) & 0xFF);
        valb -= 8;
      }
    }
    
    if (!output.empty()) {
      dest.write(output.data(), output.size());
    }
  }
}

// Time shim (only compilation guards)
class Time {
public:
  static Time getCompilationDate() { return Time(); }
};

// ProjectInfo namespace for version string
namespace ProjectInfo {
  static const char* versionString = "1.0.0";
}
