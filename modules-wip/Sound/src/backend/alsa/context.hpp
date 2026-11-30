#pragma once
/**
 * @file
 * @brief Реализация бэкенда ALSA: snd_pcm (RW_INTERLEAVED, FLOAT),
 * собственный поток вывода на pthread, восстановление после xrun.
 *
 * Headless: device_name = "null" (ALSA null-плагин) — callback работает,
 * звук уходит в никуда; используется тестами и примерами без звуковой карты.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

#include <alsa/asoundlib.h>
#include <pthread.h>
#include <cerrno>

namespace Rinegine::Sound::Alsa {

  namespace detail {

    /// Состояние устройства (один экземпляр на процесс).
    struct AlsaState {
      snd_pcm_t* pcm = nullptr;
      pthread_t thread{};
      volatile int running = 0;
      volatile int thread_live = 0;
      DeviceInitParams params;
      DeviceInfo info;
      Kernel::Array<float> buffer;
      bool init = false;
    };

    inline AlsaState& State() {
      static AlsaState s;
      return s;
    }

    /// Восстановление после xrun/suspend.
    inline void Recover(AlsaState& s, int err) {
      if (err == -EPIPE) {
        snd_pcm_prepare(s.pcm);
      }
      else if (err == -ESTRPIPE) {
        int r;
        while ((r = snd_pcm_resume(s.pcm)) == -EAGAIN)
          snd_pcm_wait(s.pcm, 100);
        if (r < 0) snd_pcm_prepare(s.pcm);
      }
      else if (err < 0) {
        snd_pcm_prepare(s.pcm);
      }
    }

    /// Поток вывода: ждёт период, тянет pull, пишет в snd_pcm.
    inline void* ThreadMain(void*) {
      AlsaState& s = State();
      const snd_pcm_uframes_t period = s.info.period_frames;
      while (__atomic_load_n(&s.running, __ATOMIC_ACQUIRE)) {
        int err = snd_pcm_wait(s.pcm, 100);
        if (err == 0) continue;
        if (err < 0) { Recover(s, err); continue; }
        snd_pcm_sframes_t avail = snd_pcm_avail_update(s.pcm);
        if (avail < 0) { Recover(s, static_cast<int>(avail)); continue; }
        while (avail >= static_cast<snd_pcm_sframes_t>(period) &&
               __atomic_load_n(&s.running, __ATOMIC_ACQUIRE)) {
          s.params.pull(s.buffer.data(), s.info.period_frames, s.params.user);
          snd_pcm_sframes_t written = snd_pcm_writei(s.pcm, s.buffer.data(), period);
          if (written < 0) { Recover(s, static_cast<int>(written)); break; }
          avail -= written;
        }
      }
      return nullptr;
    }

  } // namespace detail

  bool Init(const DeviceInitParams& params) {
    detail::AlsaState& s = detail::State();
    if (s.init) Shutdown();
    if (!params.pull) return false;

    const char* name = params.device_name.size() > 0
      ? params.device_name.c_str() : "default";
    int err = snd_pcm_open(&s.pcm, name, SND_PCM_STREAM_PLAYBACK, 0);
    if (err < 0) {
      RG_LOGPOST_ERROR_SILENT((Kernel::String("ALSA: open failed: ")
        + snd_strerror(err)).c_str());
      s.pcm = nullptr;
      return false;
    }

    snd_pcm_hw_params_t* hw;
    snd_pcm_hw_params_alloca(&hw);
    snd_pcm_hw_params_any(s.pcm, hw);
    bool ok = true;
    ok = ok && snd_pcm_hw_params_set_access(s.pcm, hw, SND_PCM_ACCESS_RW_INTERLEAVED) >= 0;
    ok = ok && snd_pcm_hw_params_set_format(s.pcm, hw, SND_PCM_FORMAT_FLOAT) >= 0;
    ok = ok && snd_pcm_hw_params_set_channels(s.pcm, hw, 2) >= 0;
    unsigned rate = params.sample_rate;
    ok = ok && snd_pcm_hw_params_set_rate_near(s.pcm, hw, &rate, nullptr) >= 0;
    snd_pcm_uframes_t period = params.period_frames;
    ok = ok && snd_pcm_hw_params_set_period_size_near(s.pcm, hw, &period, nullptr) >= 0;
    snd_pcm_uframes_t buffer = period * params.periods;
    ok = ok && snd_pcm_hw_params_set_buffer_size_near(s.pcm, hw, &buffer) >= 0;
    if (!ok || snd_pcm_hw_params(s.pcm, hw) < 0) {
      RG_LOGPOST_ERROR_SILENT("ALSA: hw_params failed");
      snd_pcm_close(s.pcm);
      s.pcm = nullptr;
      return false;
    }

    snd_pcm_sw_params_t* sw;
    snd_pcm_sw_params_alloca(&sw);
    snd_pcm_sw_params_current(s.pcm, sw);
    snd_pcm_sw_params_set_avail_min(s.pcm, sw, period);
    snd_pcm_sw_params_set_start_threshold(s.pcm, sw, buffer);
    snd_pcm_sw_params(s.pcm, sw);

    s.params = params;
    s.info.name = name;
    s.info.backend = "ALSA";
    s.info.sample_rate = rate;
    s.info.channels = 2;
    s.info.period_frames = static_cast<uint32_t>(period);
    s.info.buffer_frames = static_cast<uint32_t>(buffer);
    s.buffer.resize(static_cast<size_t>(period) * 2);
    s.init = true;
    return true;
  }

  void Shutdown() {
    detail::AlsaState& s = detail::State();
    if (!s.init) return;
    Stop();
    if (s.pcm) { snd_pcm_close(s.pcm); s.pcm = nullptr; }
    s.buffer.clear();
    s.init = false;
    s.info = DeviceInfo();
  }

  bool IsInit() { return detail::State().init; }

  DeviceInfo GetInfo() { return detail::State().info; }

  bool Start() {
    detail::AlsaState& s = detail::State();
    if (!s.init) return false;
    if (__atomic_load_n(&s.running, __ATOMIC_ACQUIRE)) return true;
    __atomic_store_n(&s.running, 1, __ATOMIC_RELEASE);
    if (pthread_create(&s.thread, nullptr, detail::ThreadMain, nullptr) != 0) {
      __atomic_store_n(&s.running, 0, __ATOMIC_RELEASE);
      RG_LOGPOST_ERROR_SILENT("ALSA: pthread_create failed");
      return false;
    }
    __atomic_store_n(&s.thread_live, 1, __ATOMIC_RELEASE);
    return true;
  }

  void Stop() {
    detail::AlsaState& s = detail::State();
    if (!__atomic_load_n(&s.running, __ATOMIC_ACQUIRE)) return;
    __atomic_store_n(&s.running, 0, __ATOMIC_RELEASE);
    if (__atomic_load_n(&s.thread_live, __ATOMIC_ACQUIRE)) {
      pthread_join(s.thread, nullptr);
      __atomic_store_n(&s.thread_live, 0, __ATOMIC_RELEASE);
    }
    if (s.pcm) snd_pcm_drop(s.pcm);
  }

  bool Available() { return true; }

} // namespace Rinegine::Sound::Alsa