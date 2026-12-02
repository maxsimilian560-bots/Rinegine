#pragma once
/**
 * @file
 * @brief The basic definition of a low-level kernel submodule.
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */



namespace Rinegine {
  /// Собственный type-erased callable void() (замена std-function<void()>),
  /// на Allocator, move-only, без std и без потокобезопасности.
  class Action {
    struct Base { virtual void call() = 0; virtual void destroy() = 0; virtual ~Base() = default; };
    template<class F> struct Impl : Base {
      F f; size_t sz;
      Impl(F&& fn, size_t s) : f(Kernel::Util::move(fn)), sz(s) {}
      void call() override { f(); }
      void destroy() override { this->~Impl(); Kernel::Allocator::GetDefault().deallocate(this, sz); }
    };
    Base* p_ = nullptr;
  public:
    Action() = default;
    template<class F> Action(F fn) {
      using I = Impl<F>;
      void* m = Kernel::Allocator::GetDefault().allocate(sizeof(I));
      p_ = new (m) I(Kernel::Util::move(fn), sizeof(I));
    }
    ~Action() { if (p_) p_->destroy(); }
    Action(Action&& o) noexcept : p_(o.p_) { o.p_ = nullptr; }
    Action& operator=(Action&& o) noexcept {
      if (this != &o) { if (p_) p_->destroy(); p_ = o.p_; o.p_ = nullptr; }
      return *this;
    }
    Action(const Action&) = delete;
    Action& operator=(const Action&) = delete;
    /// Пуст ли callable (после default-ctor или move-from).
    bool Empty() const { return p_ == nullptr; }
    explicit operator bool() const { return p_ != nullptr; }
    void operator()() { p_->call(); }
  };

  int TryCatch(Action func);
  namespace Kernel {
    
    int RG_CMD(Rinegine::Kernel::String, bool = true);
    
#ifdef RG_SYS_WINDOWS
    WString utf8_decode(const Rinegine::Kernel::String& str);
    Rinegine::Kernel::String utf8_encode(const WString& wstr);
#endif //! DECODE ENCODE UNICODE
    namespace Lock {}
    

    int KeyIs(int in, bool sticky);
    int KeyIsPress(int in, bool sticky);
    int TestKeyIs(int in, bool sticky);
    //! Keys
    
    class SysTime {
      struct SysTimeVar;
      static SysTimeVar _vars;

    public:
      static void update();
      static Rinegine::Kernel::String Year();         // [done]
      static Rinegine::Kernel::String Month();        // [done]
      static Rinegine::Kernel::String DayOfWeek();    // [done]
      static Rinegine::Kernel::String Day();          // [done]
      static Rinegine::Kernel::String Hour();         // [done]
      static Rinegine::Kernel::String Minute();       // [done]
      static Rinegine::Kernel::String Second();       // [done]
      static Rinegine::Kernel::String Milliseconds(); // [done]

      // Canonical snake_case aliases (PascalCase names stay supported).
      static Rinegine::Kernel::String year() { return Year(); }
      static Rinegine::Kernel::String month() { return Month(); }
      static Rinegine::Kernel::String day_of_week() { return DayOfWeek(); }
      static Rinegine::Kernel::String day() { return Day(); }
      static Rinegine::Kernel::String hour() { return Hour(); }
      static Rinegine::Kernel::String minute() { return Minute(); }
      static Rinegine::Kernel::String second() { return Second(); }
      static Rinegine::Kernel::String milliseconds() { return Milliseconds(); }
    };
    
    void SetColorConsole(WORD col);
    void SetTrueColorConsole(Kernel::vec3<uint8_t>,
      Rinegine::CONSOLE_COLOR = Rinegine::CONSOLE_COLOR::C_TEXT);      // [done,exp]
    //! SetColorCMD
    
    bool isSubstringAt(const char& a, const Rinegine::Kernel::String& b);
    bool isSubstringAt(const Rinegine::Kernel::String& a, const Rinegine::Kernel::String& b);
    /// Открыть файл/путь (оболочка над системным open).
    void Open(Rinegine::Kernel::String path);
#ifdef RG_SYS_WINDOWS
    void Open(WString path);
#endif
    //! Open
    Rinegine::Kernel::String tolowstr(Rinegine::Kernel::String str);
    //! tolowstr
    struct ConfigRunProgram {
      Rinegine::Kernel::String path = "err";
      bool assinhrone = true;
      bool InItFol = false;
      bool otherCMD = false;
    };
    int RunProgram(ConfigRunProgram conf);
  }
}// namespace Rinegine
