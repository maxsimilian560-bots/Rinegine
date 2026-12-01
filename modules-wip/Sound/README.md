# Sound (WIP)

Звук без OpenAL: системные бэкенды ALSA (Linux), WASAPI (Windows),
AAudio (Android); микшер с realtime-конверсией, DSP и 3D-эффекты,
иерархия звуковых сущностей. Форматы WAV/OGG/MP3/FLAC (без ffmpeg).

## Слои

- `format/` — AudioClip/Decoder, конвертеры сэмплов, WAV (свой парсер),
  OGG (stb_vorbis), MP3/FLAC (dr_libs).
- `dsp/` — математика (затухание/панорама/Доплер), фильтры, реверб
  Шрёдера, параметрический HRTF, база Effect/EffectChain.
- `backend/` — универсальный контракт устройств; Alsa/Wasapi/AAudio.
- `med/` — Mixer (голоса, ресемплинг), SoundDevice.
- `high/` — SoundEntity → GameSound/Music/Ambient/ProSound,
  AudioScene/Listener.

3D-звук — цепочки эффектов над сущностями: окклюзия → HRTF → панорама →
пользовательские эффекты.

## Сборка

```
rgctl -f linux-wsound.rgset       # librg-wip-sound.a
```

Зависимости: alsa-lib (Linux); stb_vorbis + dr_mp3/dr_flac (vendor,
`vendor/include/{stb,dr_libs}`, управление — `vendor-build.py`). Без
alsa-lib бэкенд — заглушка (микшер/DSP/offline работают). MP3/FLAC —
single-header dr_libs, системный ffmpeg не нужен.

## Тесты

```
tests/modules-wip/Sound/build.sh
tests/modules-wip/Sound/run_tests.sh      # 83 кейса
tests/modules-wip/Sound/mingw_check.sh    # Win32
tests/modules-wip/Sound/android_check.sh  # Android
```

## Вход

`#include <Rinegine/WIP/Sound>`.