#pragma once
/**
 * @file
 * @brief Внешние зависимости модуля WIP Sound.
 *
 * Системный звук без OpenAL: бэкенды ходят напрямую в ALSA (Linux),
 * WASAPI (Windows), AAudio (Android). Микшер и DSP — собственные, на
 * WIP-ядре (без std в публичном API).
 *
 * Зависимости:
 *  - WIP-ядро (типы/контейнеры/String/FileLoad) — прямой путь, идемпотентно;
 *  - stb_vorbis — вендор vendor/include/stb (сабмодуль), флаг -Ivendor/include;
 *    декодирование OGG. Реализация компилируется только в TU библиотеки
 *    (RinegineLib); пользовательские TU получают декларации
 *    (STB_VORBIS_HEADER_ONLY).
 *  - ALSA: системный пакет alsa-lib (Arch: pacman -S alsa-lib); при отсутствии
 *    заголовков бэкенд собирается заглушкой (__has_include), модуль остаётся
 *    работоспособным (микшер/DSP/offline-рендер).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Sound
 */

// WIP-ядро: vec/Array/String/FileLoad/LogPost и т.д.
#include "../../Kernel/Kernel.hpp"

// stb_vorbis (вендор): в библиотеке — с реализацией, у пользователя — декларации
#if !defined(RinegineLib)
  #define STB_VORBIS_HEADER_ONLY
#endif
#include "stb/stb_vorbis.c"