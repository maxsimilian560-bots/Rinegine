#pragma once
/**
 * @file
 * @brief Minimal test harness for the WIP Sound module tests.
 *
 * Same pattern as tests/modules-wip/Graphics/harness.hpp (POD registry, no
 * allocator at static init); namespace Rinegine::Sound::Tests. std is
 * used only for stdout capture, which the kernel does not provide.
 *
 * RST_CASE(suite, name) { ... } declares and registers a case.
 * RST_CHECK(expr) records a failure and keeps going; RST_REQUIRE(expr)
 * aborts the current case on failure.
 */

#include <cstdio>

namespace Rinegine::Sound::Tests {

  struct Abort {};

  struct Entry {
    const char* suite;
    const char* name;
    void (*fn)();
  };

  inline constexpr size_t MaxCases = 512;

  inline Entry* CaseStorage() {
    static Entry storage[MaxCases];
    return storage;
  }

  inline size_t& CaseCount() {
    static size_t count = 0;
    return count;
  }

  inline bool Add(const char* suite, const char* name, void (*fn)()) {
    if (CaseCount() < MaxCases)
      CaseStorage()[CaseCount()++] = Entry{ suite, name, fn };
    return true;
  }

  inline int& CurrentFailures() {
    static int failures = 0;
    return failures;
  }

  inline Kernel::String& CurrentFailLog() {
    static Kernel::String* log = new Kernel::String();
    return *log;
  }

  inline bool Check(bool ok, const char* expr, const char* file, int line) {
    if (!ok) {
      ++CurrentFailures();
      CurrentFailLog() += Kernel::String("    ") + file + ":" +
        Kernel::to_string(line) + ": check failed: " + expr + "\n";
    }
    return ok;
  }

  /// Сравнение float с допуском.
  inline bool Near(float a, float b, float eps = 1e-4f) {
    const float d = a - b;
    return (d < 0 ? -d : d) <= eps;
  }

  /// Сравнение vec3 с допуском.
  inline bool Near3(Kernel::vec3<float> a, Kernel::vec3<float> b, float eps = 1e-4f) {
    return Near(a.x, b.x, eps) && Near(a.y, b.y, eps) && Near(a.z, b.z, eps);
  }

  /// RMS буфера (interleaved, канал channel).
  inline float Rms(const float* buf, uint32_t frames, uint32_t channels,
                   uint32_t channel) {
    double acc = 0;
    for (uint32_t i = 0; i < frames; ++i) {
      const float v = buf[i * channels + channel];
      acc += static_cast<double>(v) * v;
    }
    return frames ? static_cast<float>(__builtin_sqrt(acc / frames)) : 0.0f;
  }

  /// Запись тестового файла (бинарно); true = записан целиком.
  inline bool WriteTestFile(const char* path, const Kernel::Array<uint8_t>& bytes) {
    Kernel::Stream w = Kernel::File::open(path,
      Kernel::File::FLAG::WRITE | Kernel::File::FLAG::CREATE
      | Kernel::File::FLAG::TRUNC | Kernel::File::FLAG::BINARY);
    if (Kernel::Flags::has(w.flags, Kernel::STREAM_ERROR)) return false;
    Kernel::StreamResult wr = w.write(bytes.data(), bytes.size());
    w.close_stream();
    return wr.ok() && wr.bytes == bytes.size();
  }

  /// Аппендеры байтов для сборки тестовых бинарных ассетов (LE/BE).
  inline void PutU16(Kernel::Array<uint8_t>& v, uint16_t x) {
    v.push_back(static_cast<uint8_t>(x & 0xFF));
    v.push_back(static_cast<uint8_t>(x >> 8));
  }
  inline void PutU32(Kernel::Array<uint8_t>& v, uint32_t x) {
    for (int i = 0; i < 4; ++i) v.push_back(static_cast<uint8_t>((x >> (8 * i)) & 0xFF));
  }
  inline void PutBeU16(Kernel::Array<uint8_t>& v, uint16_t x) {
    v.push_back(static_cast<uint8_t>(x >> 8));
    v.push_back(static_cast<uint8_t>(x & 0xFF));
  }
  inline void PutBeU32(Kernel::Array<uint8_t>& v, uint32_t x) {
    for (int i = 3; i >= 0; --i) v.push_back(static_cast<uint8_t>((x >> (8 * i)) & 0xFF));
  }
  inline void PutF32(Kernel::Array<uint8_t>& v, float f) {
    uint32_t bits;
    __builtin_memcpy(&bits, &f, 4);
    PutU32(v, bits);
  }
  inline void PutTag(Kernel::Array<uint8_t>& v, const char* tag) {
    for (int i = 0; i < 4; ++i) v.push_back(static_cast<uint8_t>(tag[i]));
  }
  /// RIFF-чанк: tag + size + body (+выравнивание на нечётной длине).
  inline void PutChunk(Kernel::Array<uint8_t>& v, const char* tag,
                       const Kernel::Array<uint8_t>& body) {
    PutTag(v, tag);
    PutU32(v, static_cast<uint32_t>(body.size()));
    for (size_t i = 0; i < body.size(); ++i) v.push_back(body[i]);
    if (body.size() & 1) v.push_back(0);
  }

  /// Энергия Гёрцеля на частоте freq (Гц) в канале channel.
  inline float Goertzel(const float* buf, uint32_t frames, uint32_t channels,
                        uint32_t channel, float freq, float rate) {
    const float w = 2.0f * Sound::Pi * freq / rate;
    const float coeff = 2.0f * __builtin_cosf(w);
    float s0 = 0, s1 = 0, s2 = 0;
    for (uint32_t i = 0; i < frames; ++i) {
      s0 = buf[i * channels + channel] + coeff * s1 - s2;
      s2 = s1;
      s1 = s0;
    }
    return __builtin_sqrtf(s1 * s1 + s2 * s2 - coeff * s1 * s2) / frames;
  }

} // namespace Rinegine::Sound::Tests

#define RST_CHECK(expr) \
  ::Rinegine::Sound::Tests::Check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

#define RST_REQUIRE(expr) \
  do { \
    if (!RST_CHECK(expr)) [[unlikely]] \
      throw ::Rinegine::Sound::Tests::Abort{}; \
  } while (0)

#define RST_CASE(suite_name, case_name) \
  static void suite_name##_##case_name(); \
  static const bool rst_reg_##suite_name##_##case_name = \
    ::Rinegine::Sound::Tests::Add(#suite_name, #case_name, &suite_name##_##case_name); \
  static void suite_name##_##case_name()