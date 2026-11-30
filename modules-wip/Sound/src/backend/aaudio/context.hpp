#pragma once
/**
 * @file
 * @brief Реализация бэкенда AAudio (Android, API 26+): поток вывода
 * LOW_LATENCY с data-callback (float32 стерео). Callback AAudio сам
 * вызывает из своего потока — отдельный поток не нужен.
 *
 * Сборка: NDK (compile-тест); линковка -laaudio. Рантайм требует
 * устройства/эмулятора Android.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

#include <aaudio/AAudio.h>

namespace Rinegine::Sound::AAudio {

  namespace detail {

    /// Состояние потока (один экземпляр на процесс).
    struct AAudioState {
      AAudioStream* stream = nullptr;
      DeviceInitParams params;
      DeviceInfo info;
      bool init = false;
      bool running = false;
    };

    inline AAudioState& State() {
      static AAudioState s;
      return s;
    }

    /// Data-callback AAudio: заполнить буфер устройства через pull.
    inline aaudio_data_callback_result_t DataCallback(AAudioStream*,
        void* user, void* audio, int32_t frames) {
      AAudioState& s = *static_cast<AAudioState*>(user);
      if (frames > 0)
        s.params.pull(static_cast<float*>(audio),
          static_cast<uint32_t>(frames), s.params.user);
      return AAUDIO_CALLBACK_RESULT_CONTINUE;
    }

  } // namespace detail

  bool Init(const DeviceInitParams& params) {
    detail::AAudioState& s = detail::State();
    if (s.init) Shutdown();
    if (!params.pull) return false;

    AAudioStreamBuilder* builder = nullptr;
    if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK) return false;
    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(builder, 2);
    AAudioStreamBuilder_setSampleRate(builder, static_cast<int32_t>(params.sample_rate));
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setFramesPerDataCallback(builder,
      static_cast<int32_t>(params.period_frames));
    AAudioStreamBuilder_setDataCallback(builder, detail::DataCallback, &s);

    const aaudio_result_t res = AAudioStreamBuilder_openStream(builder, &s.stream);
    AAudioStreamBuilder_delete(builder);
    if (res != AAUDIO_OK || !s.stream) {
      RG_LOGPOST_ERROR_SILENT((Kernel::String("AAudio: openStream failed: ")
        + AAudio_convertResultToText(res)).c_str());
      s.stream = nullptr;
      return false;
    }

    s.params = params;
    s.info.name = "AAudio output";
    s.info.backend = "AAudio";
    s.info.sample_rate = static_cast<uint32_t>(AAudioStream_getSampleRate(s.stream));
    s.info.channels = static_cast<uint32_t>(AAudioStream_getChannelCount(s.stream));
    s.info.period_frames = static_cast<uint32_t>(
      AAudioStream_getFramesPerDataCallback(s.stream));
    s.info.buffer_frames = static_cast<uint32_t>(
      AAudioStream_getBufferCapacityInFrames(s.stream));
    if (s.info.period_frames == 0) s.info.period_frames = params.period_frames;
    s.init = true;
    return true;
  }

  void Shutdown() {
    detail::AAudioState& s = detail::State();
    if (!s.init) return;
    Stop();
    if (s.stream) { AAudioStream_close(s.stream); s.stream = nullptr; }
    s.init = false;
    s.info = DeviceInfo();
  }

  bool IsInit() { return detail::State().init; }

  DeviceInfo GetInfo() { return detail::State().info; }

  bool Start() {
    detail::AAudioState& s = detail::State();
    if (!s.init || !s.stream) return false;
    if (s.running) return true;
    if (AAudioStream_requestStart(s.stream) != AAUDIO_OK) return false;
    s.running = true;
    return true;
  }

  void Stop() {
    detail::AAudioState& s = detail::State();
    if (!s.running || !s.stream) return;
    AAudioStream_requestStop(s.stream);
    s.running = false;
  }

  bool Available() { return true; }

} // namespace Rinegine::Sound::AAudio