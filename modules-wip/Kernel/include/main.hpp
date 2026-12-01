#pragma once
/**
 * @file
 * @brief Main: входные аргументы программы + удобный reader (ArgReader).
 *
 * Main::Arguments заполняется EntryPoint единообразно на всех ОС:
 * [0] = путь к программе, [1..] = реальные аргументы. Main::Folder —
 * каталог программы (с завершающим разделителем). ArgReader даёт удобный
 * доступ из rg_main: флаги (Has), значения (Value, «--flag value» и
 * «--flag=value»), позиционные аргументы (Positional).
 *
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine {
  namespace Kernel {

    struct Main {
      static Kernel::Array<Rinegine::Kernel::String>& Arguments;
      static Rinegine::Kernel::String& Folder;
      static void InitFolder(const Rinegine::Kernel::String& exePath);
    };

    /// Удобный reader аргументов командной строки (из rg_main).
    /// По умолчанию читает Main::Arguments; можно передать свой массив.
    class ArgReader {
      const Kernel::Array<Rinegine::Kernel::String>* args;

    public:
      ArgReader() : args(&Main::Arguments) {}
      explicit ArgReader(const Kernel::Array<Rinegine::Kernel::String>& a) : args(&a) {}

      /// Число аргументов (включая [0] = программу).
      size_t Count() const { return args->size(); }
      /// Аргумент по индексу ([0] = программа).
      const Rinegine::Kernel::String& At(size_t i) const { return (*args)[i]; }

      /// Присутствует ли флаг точно (напр. "-h"/"--help").
      bool Has(const Rinegine::Kernel::String& flag) const {
        for (size_t i = 1; i < args->size(); ++i)
          if ((*args)[i] == flag) return true;
        return false;
      }

      /// Значение флага: «--flag value» или «--flag=value»; def если нет.
      Rinegine::Kernel::String Value(const Rinegine::Kernel::String& flag,
                                     const Rinegine::Kernel::String& def = Rinegine::Kernel::String()) const {
        const Rinegine::Kernel::String eq = flag + "=";
        for (size_t i = 1; i < args->size(); ++i) {
          const Rinegine::Kernel::String& a = (*args)[i];
          if (a == flag) {
            if (i + 1 < args->size()) return (*args)[i + 1];
            return def;
          }
          if (a.starts_with(eq)) return a.substr(eq.size());
        }
        return def;
      }

      /// Позиционные аргументы (не начинаются с '-'), без программы.
      Kernel::Array<Rinegine::Kernel::String> Positional() const {
        Kernel::Array<Rinegine::Kernel::String> out;
        for (size_t i = 1; i < args->size(); ++i) {
          const Rinegine::Kernel::String& a = (*args)[i];
          if (!a.empty() && a[0] != '-') out.push_back(a);
        }
        return out;
      }
    };

  }
}