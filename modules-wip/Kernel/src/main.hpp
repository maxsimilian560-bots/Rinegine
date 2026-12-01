#pragma once
/**
 * @file
 * @brief Реализация Main::Arguments/Folder/init.
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */



namespace Rinegine {
  namespace Kernel {


    alignas(Rinegine::Kernel::String)  static char storage_Folder[sizeof(Rinegine::Kernel::String)];
    alignas(Kernel::Array<Rinegine::Kernel::String>)  static char storage_Arguments[sizeof(Kernel::Array<Rinegine::Kernel::String>)];

    static bool folders_initialized = false;

    Rinegine::Kernel::String& Main::Folder = *reinterpret_cast<Rinegine::Kernel::String*>(storage_Folder);

    Kernel::Array<Rinegine::Kernel::String>& Main::Arguments = *reinterpret_cast<Kernel::Array<Rinegine::Kernel::String>  *>(storage_Arguments);

    void Main::InitFolder(const Rinegine::Kernel::String& exePath) {
      if (folders_initialized) return;
      // Folder — каталог программы с завершающим разделителем (не полный
      // путь к exe): Debug::init делает Folder + "Logs". Без разделителя
      // в пути — текущий каталог "./".
      size_t last = 0;
      bool found = false;
      for (size_t i = 0; i < exePath.size(); ++i) {
        if (exePath[i] == '/' || exePath[i] == '\\') { last = i + 1; found = true; }
      }
      Rinegine::Kernel::String folder =
        found ? exePath.substr(0, last) : Rinegine::Kernel::String("./");
      new (storage_Folder) Rinegine::Kernel::String(folder);
      folders_initialized = true;
    }

    /// Ручная инициализация ядра (аллокатор). EntryPoint вызывает её сам;
    /// доступна пользователю для явного init до rg_main. Идемпотентна.
    void init() {
      Allocator::GetDefault().init();
    }

  }
}