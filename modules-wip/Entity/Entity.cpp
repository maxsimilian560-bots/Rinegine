/**
 * @file
 * @brief Единственная единица трансляции библиотеки WIP-Entity: определяет
 * RinegineLib/RinegineWEntity и собирает заголовки модуля.
 *
 * Entity — интегратор Graphics+Sound (header-only). Чтобы не дублировать
 * реализации stb (stb_image из Graphics, stb_vorbis из Sound) и не внедрять
 * main() из interPoint, Kernel подключается первым с RinegineLib (interPoint
 * пропускает main), затем Graphics/Sound — в header-only режиме (без
 * RinegineLib → без STB_*_IMPLEMENTATION), после чего RinegineLib
 * восстанавливается для src модуля.
 */
#define RinegineLib
#define RinegineWEntity
#include "../Kernel/Kernel.hpp"
#undef RinegineLib

#include "include/set.hpp"

#define RinegineLib
#include "src/set.hpp"