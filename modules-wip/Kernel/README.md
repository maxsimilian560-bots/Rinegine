# Kernel (WIP)

Ядро фреймворка: контейнеры, строки, память, потоки/файлы, логирование,
время, утилиты, алгоритмы, конфиги, моды. Без std в публичном API.

## Инструменты

- **Контейнеры**: `Array`/`RawArray`, `List`, `Map<K,V>` (хеш-таблица),
  `Buffer<N>`, `String`/`Base_String`.
- **Память**: `Allocator` (страницы/пул), `SafeAllocator` (head+tail),
  `UniquePtr`/`SharedPtr`/`Raw_Pointer` (умные указатели).
- **Математика**: `vec2/3/4`, `Matrix`/`Matrix3D`.
- **I/O**: `Stream`/`File`, `Console` (`rg_cout`/`rg_cin`), `FileLoad`.
- **Логирование**: `LogPost` (`RG_LOGPOST_*`), `Debug`.
- **Аргументы**: `Main::Arguments` (единая индексация Win/Linux),
  `Main::Folder`, `ArgReader` (Has/Value/Positional).
- **Прочее**: `SysTime`, `Converter`, `Util::Hash`, `TryCatch`, моды.

## Сборка

```
rgctl -f linux-wkernel.rgset      # librg-wip-kernel.a
```

## Тесты

```
tests/modules-wip/Kernel/build.sh
tests/modules-wip/Kernel/build/kernel_tests   # 293 кейса
tests/modules-wip/Kernel/kernel_cross_check.sh  # MinGW + NDK
```

## Вход

`#include <Rinegine/WIP/Kernel>` (или `<Rinegine/Kernel>` с `RG_WIP`).
Точка входа — `rg_main()`; `EntryPoint` внедряет `main()` и заполняет
`Main::Arguments`.