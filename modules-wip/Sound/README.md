# Sound (WIP)

Звук без OpenAL: системные бэкенды ALSA (Linux), WASAPI (Windows),
AAudio (Android); микшер с realtime-конверсией, DSP и 3D-эффекты,
иерархия звуковых сущностей, MIDI/SoundFont-синтез. Форматы
WAV/OGG/MP3/FLAC (без ffmpeg) + MIDI (SMF) и SoundFont 2.

## Слои

- `format/` — AudioClip/Decoder, конвертеры сэмплов, WAV (свой парсер),
  OGG (stb_vorbis), MP3/FLAC (dr_libs), MIDI (SMF 0/1, tempo map,
  running status), SoundFont 2 (пресеты/зоны/ADSR/лупы).
- `dsp/` — математика (затухание/панорама/Доплер), фильтры, эхо/хорус
  (delay.hpp), компрессор (compressor.hpp), реверб Шрёдера,
  параметрический HRTF + внешние HRIR-датасеты (hrtf_dataset.hpp,
  формат RGHR), база Effect/EffectChain.
- `backend/` — универсальный контракт устройств; Alsa/Wasapi/AAudio.
- `med/` — Mixer (голоса, ресемплинг), SoundDevice.
- `high/` — SoundEntity → GameSound/Music/Ambient/ProSound,
  AudioScene/Listener, Synth/MidiSequence (MIDI/SF2, пул 32 голоса,
  живая подача через ProSound).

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
tests/modules-wip/Sound/run_tests.sh      # 139 кейсов
tests/modules-wip/Sound/mingw_check.sh    # Win32
tests/modules-wip/Sound/android_check.sh  # Android
```

## Вход

`#include <Rinegine/WIP/Sound>`.