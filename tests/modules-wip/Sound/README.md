# WIP Sound tests

Тесты модуля `modules-wip/Sound` (системный звук без OpenAL).

## Запуск

```sh
tests/modules-wip/Sound/build.sh       # clang по умолчанию (CXX=g++ — GCC)
tests/modules-wip/Sound/run_tests.sh   # все тесты
tests/modules-wip/Sound/run_tests.sh dsp_math mixer   # подмножество
```

Дисплей и звуковая карта не нужны: DSP/микшер/сущности тестируются
offline-рендером (`Mixer.Mix`), ALSA-интеграция — через `null`-устройство
(headless). Без `alsa-lib` (`pacman -S alsa-lib`) ALSA собирается заглушкой,
интеграционные кейсы сообщают SKIP.

## Сюиты

- `dsp_math` — затухание, equal-power панорама, Доплер, направления;
- `dsp_filter` — биквад LP/HP, однополюсный, линия задержки;
- `dsp_reverb` — реверб Шрёдера (хвост, стабильность, dry/wet, стерео);
- `dsp_hrtf` — параметрический HRTF (ITD, head-shadow, симметрия);
- `dsp_delay` — Echo (тайминг/feedback/wet-dry), Chorus (LFO, стерео-фаза),
  обёртки DelayEffect/ChorusEffect, цепочка с компрессором;
- `dsp_compressor` — порог/степень, makeup, attack/release, связанный
  стерео-детектор, CompressorEffect;
- `hrtf_dataset` — формат RGHR (parse/load), свёртка, интерполяция
  направлений, ресемплинг, fallback на модель, HrtfDatasetEffect;
- `formats` — WAV (8/16/24/32/float/extensible), OGG (stb_vorbis), конвертеры;
- `midi` — SMF формат 0/1, running status, tempo map, SMPTE, VLQ;
- `soundfont` — SF2 (минимальный ассет собирается в тесте): пресеты/зоны,
  генераторы, key/vel-диапазоны, относительные пресетные генераторы, лупы;
- `synth` — Synth/MidiSequence: тон/высота, ADSR-release, лупы, voice
  stealing, sustain, pitch bend, program change, подача через ProSound;
- `mixer` — голоса, ресемплинг, луп, стриминг, raw-кольцо, пул, расписание;
- `effects` — Gain/Panner/LowPass/Reverb/Hrtf, цепочки;
- `entities` — GameSound/Music/Ambient/ProSound, сцена, мастер-реверб;
- `backend` — диспетчер, устройство, ALSA null-интеграция.

## Кросс-проверки

```sh
tests/modules-wip/Sound/mingw_check.sh    # WASAPI path (MinGW)
tests/modules-wip/Sound/android_check.sh  # AAudio path (NDK, API 26)
```

Ассет `assets/test_tone.ogg` (440/880 Гц, 0.5 с, 44100, стерео) сгенерирован
libsndfile и используется тестами декодера.