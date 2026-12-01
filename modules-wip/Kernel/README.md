# Kernel (WIP)

Ядро фреймворка: контейнеры, строки, память, потоки/файлы, логирование,
время, утилиты, алгоритмы, конфиги, моды. Без std в публичном API.

## Инструменты

- **Контейнеры**: `Array`/`RawArray`, `List`, `Map<K,V>` (хеш-таблица),
  `Buffer<N>`, `String`/`Base_String`.
- **Память**: `Allocator` (страницы/пул; compile-time safe-режим
  `RG_ALLOCATOR_SAFE` — head+tail канарейки, `check(ptr)`),
  `SafeAllocator` (всегда-safe per-page head+tail),
  `UniquePtr`/`SharedPtr`/`Raw_Pointer` (умные указатели).
- **Потоки** (без std): `Atomic<T>`/`SpinLock`/`SpinGuard` (compiler-atomics,
  lock-free), `Mutex`/`LockGuard` (pthread / CRITICAL_SECTION),
  `Thread` (pthread / CreateThread; callable через type-erasure на Allocator,
  Join/Detach/move). Sound использует их вместо сырых `__atomic`/pthread.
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
tests/modules-wip/Kernel/build/kernel_tests   # 309 кейсов
tests/modules-wip/Kernel/build_safe.sh        # -DRG_ALLOCATOR_SAFE
tests/modules-wip/Kernel/build-safe/kernel_tests_safe  # 314 кейсов
tests/modules-wip/Kernel/kernel_cross_check.sh  # MinGW + NDK
```

CI (`.github/workflows/ci.yml`, push/wip): Linux native тесты + safe-сборка
+ doxygen + link-check и MinGW/NDK кросс-чеки. См. `docs-html/basics/ci.html`.

## Вход

`#include <Rinegine/WIP/Kernel>` (или `<Rinegine/Kernel>` с `RG_WIP`).
Точка входа — `rg_main()`; `EntryPoint` внедряет `main()` и заполняет
`Main::Arguments`.