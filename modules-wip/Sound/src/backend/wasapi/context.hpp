#pragma once
/**
 * @file
 * @brief Реализация бэкенда WASAPI (Windows): shared-mode, event-driven
 * поток вывода, float32 стерео. Устройство по умолчанию (eRender/eConsole).
 *
 * Сборка: MinGW (compile-тест) / MSVC; линковка -lole32. Рантайм-проверка
 * требует Windows — на Linux только compile-тест (как D3D11 в Graphics).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup SoundBackend
 */

#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>

namespace Rinegine::Sound::Wasapi {

  namespace detail {

    /// Состояние устройства (один экземпляр на процесс).
    struct WasapiState {
      IMMDeviceEnumerator* enumerator = nullptr;
      IMMDevice* device = nullptr;
      IAudioClient* client = nullptr;
      IAudioRenderClient* render = nullptr;
      HANDLE event = nullptr;
      HANDLE thread = nullptr;
      volatile int running = 0;
      DeviceInitParams params;
      DeviceInfo info;
      UINT32 buffer_frames = 0;
      bool init = false;
    };

    inline WasapiState& State() {
      static WasapiState s;
      return s;
    }

    /// Поток вывода: ждёт событие буфера, тянет pull, отдаёт render-клиенту.
    inline DWORD WINAPI ThreadMain(LPVOID) {
      WasapiState& s = State();
      CoInitializeEx(nullptr, COINIT_MULTITHREADED);
      const UINT32 period = s.info.period_frames;
      while (__atomic_load_n(&s.running, __ATOMIC_ACQUIRE)) {
        const DWORD wait = WaitForSingleObject(s.event, 200);
        if (wait != WAIT_OBJECT_0) continue;
        UINT32 padding = 0;
        if (FAILED(s.client->GetCurrentPadding(&padding))) continue;
        UINT32 avail = s.buffer_frames - padding;
        while (avail >= period && __atomic_load_n(&s.running, __ATOMIC_ACQUIRE)) {
          BYTE* data = nullptr;
          if (FAILED(s.render->GetBuffer(period, &data))) break;
          s.params.pull(reinterpret_cast<float*>(data), period, s.params.user);
          s.render->ReleaseBuffer(period, 0);
          avail -= period;
        }
      }
      CoUninitialize();
      return 0;
    }

    /// Освободить COM-интерфейсы и хэндлы.
    inline void ReleaseAll(WasapiState& s) {
      if (s.render) { s.render->Release(); s.render = nullptr; }
      if (s.client) { s.client->Release(); s.client = nullptr; }
      if (s.device) { s.device->Release(); s.device = nullptr; }
      if (s.enumerator) { s.enumerator->Release(); s.enumerator = nullptr; }
      if (s.event) { CloseHandle(s.event); s.event = nullptr; }
    }

  } // namespace detail

  bool Init(const DeviceInitParams& params) {
    detail::WasapiState& s = detail::State();
    if (s.init) Shutdown();
    if (!params.pull) return false;

    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
      RG_LOGPOST_ERROR_SILENT("WASAPI: CoInitializeEx failed");
      return false;
    }
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr,
      CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
      reinterpret_cast<void**>(&s.enumerator));
    if (FAILED(hr)) {
      RG_LOGPOST_ERROR_SILENT("WASAPI: MMDeviceEnumerator failed");
      CoUninitialize();
      return false;
    }
    hr = s.enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &s.device);
    if (FAILED(hr)) {
      RG_LOGPOST_ERROR_SILENT("WASAPI: no default render endpoint");
      detail::ReleaseAll(s);
      CoUninitialize();
      return false;
    }
    hr = s.device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
      reinterpret_cast<void**>(&s.client));
    if (FAILED(hr)) {
      detail::ReleaseAll(s);
      CoUninitialize();
      return false;
    }

    // Собственный формат float32 стерео (shared-mode движок сам
    // ресемплит/конвертит к формату микшера Windows).
    WAVEFORMATEXTENSIBLE wfx = {};
    wfx.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    wfx.Format.nChannels = 2;
    wfx.Format.nSamplesPerSec = params.sample_rate;
    wfx.Format.wBitsPerSample = 32;
    wfx.Format.nBlockAlign = 8;
    wfx.Format.nAvgBytesPerSec = params.sample_rate * 8;
    wfx.Format.cbSize = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
    wfx.Samples.wValidBitsPerSample = 32;
    wfx.dwChannelMask = SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
    wfx.SubFormat = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;

    const REFERENCE_TIME dur = static_cast<REFERENCE_TIME>(
      10000000LL * params.period_frames * params.periods / params.sample_rate);
    hr = s.client->Initialize(AUDCLNT_SHAREMODE_SHARED,
      AUDCLNT_STREAMFLAGS_EVENTCALLBACK, dur, 0, &wfx.Format, nullptr);
    if (FAILED(hr)) {
      RG_LOGPOST_ERROR_SILENT("WASAPI: Initialize failed");
      detail::ReleaseAll(s);
      CoUninitialize();
      return false;
    }
    s.event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!s.event || FAILED(s.client->SetEventHandle(s.event))) {
      detail::ReleaseAll(s);
      CoUninitialize();
      return false;
    }
    UINT32 actual_rate = params.sample_rate;
    s.client->GetBufferSize(&s.buffer_frames);
    hr = s.client->GetService(__uuidof(IAudioRenderClient),
      reinterpret_cast<void**>(&s.render));
    if (FAILED(hr)) {
      detail::ReleaseAll(s);
      CoUninitialize();
      return false;
    }

    s.params = params;
    s.info.name = "default render";
    s.info.backend = "WASAPI";
    s.info.sample_rate = actual_rate;
    s.info.channels = 2;
    s.info.period_frames = params.period_frames;
    s.info.buffer_frames = s.buffer_frames;
    s.init = true;
    return true;
  }

  void Shutdown() {
    detail::WasapiState& s = detail::State();
    if (!s.init) return;
    Stop();
    detail::ReleaseAll(s);
    CoUninitialize();
    s.init = false;
    s.info = DeviceInfo();
  }

  bool IsInit() { return detail::State().init; }

  DeviceInfo GetInfo() { return detail::State().info; }

  bool Start() {
    detail::WasapiState& s = detail::State();
    if (!s.init) return false;
    if (__atomic_load_n(&s.running, __ATOMIC_ACQUIRE)) return true;
    if (FAILED(s.client->Start())) return false;
    __atomic_store_n(&s.running, 1, __ATOMIC_RELEASE);
    s.thread = CreateThread(nullptr, 0, detail::ThreadMain, nullptr, 0, nullptr);
    if (!s.thread) {
      __atomic_store_n(&s.running, 0, __ATOMIC_RELEASE);
      s.client->Stop();
      return false;
    }
    return true;
  }

  void Stop() {
    detail::WasapiState& s = detail::State();
    if (!__atomic_load_n(&s.running, __ATOMIC_ACQUIRE)) return;
    __atomic_store_n(&s.running, 0, __ATOMIC_RELEASE);
    if (s.thread) {
      WaitForSingleObject(s.thread, 2000);
      CloseHandle(s.thread);
      s.thread = nullptr;
    }
    if (s.client) s.client->Stop();
  }

  bool Available() { return true; }

} // namespace Rinegine::Sound::Wasapi