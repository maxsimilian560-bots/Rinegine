#pragma once
/**
 * @file
 * @brief LogPost — per-class logging post with a raw C-string buffer.
 *
 * Adapted from the maintainer's reference. Each class that needs logging
 * declares its own static post via RG_LOGPOST_CREATE_STATIC(); the
 * RG_LOGPOST_* macros then log through it. The post keeps the last
 * formatted message in a raw NUL-terminated buffer (data()/c_str()/size()).
 *
 * Memory: the buffer is allocated with SYS_GET_RAW_MEM (system pages) and
 * freed in the destructor / clear(). System pages are used deliberately:
 * static posts are destroyed after the kernel Allocator singleton at exit,
 * so Allocator-based storage would be freed too late.
 *
 * Unlike Debug::add, a CRITICAL post does not terminate the process; the
 * existing RG_LOG_* macros keep their Debug-based behavior.
 * @ingroup Kernel
 */

#undef RG_HERE_FILE_NAME
#define RG_HERE_FILE_NAME "kernel/logpost"

namespace Rinegine {
  namespace Kernel {

    class LogPost {
      char* m_data = nullptr;   // raw NUL-terminated message buffer
      size_t m_size = 0;        // message length without the terminator
      size_t m_capacity = 0;    // allocated bytes (page multiple)

      static void write_uint(char* out, size_t& pen, uint32_t value) {
        char digits[10];
        uint32_t count = 0;
        do {
          digits[count++] = static_cast<char>('0' + (value % 10));
          value /= 10;
        } while (value > 0);
        while (count > 0) {
          out[pen++] = digits[--count];
        }
      }

      void reserve(size_t need) {
        if (need <= m_capacity) return;
        size_t page = Allocator::page_size();
        size_t alloc = ((need + page - 1) / page) * page;
        BYTE* fresh = SYS_GET_RAW_MEM(alloc);
        if (fresh == nullptr) [[unlikely]] return; // keep the old buffer
        if (m_data != nullptr) {
          CharTraits<char>::copy(reinterpret_cast<char*>(fresh), m_data, m_size);
          BYTE* old = reinterpret_cast<BYTE*>(m_data);
          SYS_DEL_RAW_MEM(old, m_capacity);
        }
        m_data = reinterpret_cast<char*>(fresh);
        m_capacity = alloc;
      }

    public:
      LogPost() = default;
      ~LogPost() { clear(); }
      LogPost(const LogPost&) = delete;
      LogPost& operator=(const LogPost&) = delete;

      const char* c_str() const { return m_data != nullptr ? m_data : ""; }
      const char* data() const { return m_data; }
      size_t size() const { return m_size; }
      size_t capacity() const { return m_capacity; }
      bool empty() const { return m_size == 0; }

      void clear() {
        if (m_data != nullptr) {
          BYTE* old = reinterpret_cast<BYTE*>(m_data);
          SYS_DEL_RAW_MEM(old, m_capacity);
          m_data = nullptr;
        }
        m_size = 0;
        m_capacity = 0;
      }

      /**
       * @brief Format "[TAG / label] text\n" into the internal buffer and
       * optionally print it. An empty label is built from SourceLocation as
       * "file:line:column [function]". Records above Debug::Log_Level are
       * dropped, mirroring Debug::add filtering.
       */
      void log(Log::Types type, const char* text, bool print = true,
        const char* label = "", SourceLocation loc = SourceLocation::current()) {
        if (type > Debug::Log_Level) return;
        if (text == nullptr) text = "";

        const char* tag = "INFO";
        switch (type) {
          case Log::CRITICAL: tag = "FATAL"; break;
          case Log::ERR:      tag = "ERROR"; break;
          case Log::WARNING:  tag = "WARN"; break;
          case Log::INFO:     tag = "INFO"; break;
          case Log::DEBUG:    tag = "DEBUG"; break;
          case Log::MEM:      tag = "MEM"; break;
        }

        const bool emptyLabel = (label == nullptr || label[0] == '\0');
        if (emptyLabel) {
          const char* file = loc.file != nullptr ? loc.file : "";
          const char* func = loc.function != nullptr ? loc.function : "";
          size_t fileLen = CharTraits<char>::length(file);
          size_t funcLen = CharTraits<char>::length(func);
          char* built = static_cast<char*>(__builtin_alloca(fileLen + funcLen + 64));
          size_t pen = 0;
          CharTraits<char>::copy(built + pen, file, fileLen); pen += fileLen;
          built[pen++] = ':';
          write_uint(built, pen, loc.line);
          built[pen++] = ':';
          write_uint(built, pen, loc.column);
          built[pen++] = ' ';
          built[pen++] = '[';
          CharTraits<char>::copy(built + pen, func, funcLen); pen += funcLen;
          built[pen++] = ']';
          built[pen] = '\0';
          label = built;
        }

        size_t tagLen = CharTraits<char>::length(tag);
        size_t labelLen = CharTraits<char>::length(label);
        size_t textLen = CharTraits<char>::length(text);
        // "[TAG / label] text\n"
        size_t total = 1 + tagLen + 3 + labelLen + 2 + textLen + 1;
        reserve(total + 1);
        if (m_data == nullptr) [[unlikely]] return;

        size_t pen = 0;
        m_data[pen++] = '[';
        CharTraits<char>::copy(m_data + pen, tag, tagLen); pen += tagLen;
        CharTraits<char>::copy(m_data + pen, " / ", 3); pen += 3;
        CharTraits<char>::copy(m_data + pen, label, labelLen); pen += labelLen;
        CharTraits<char>::copy(m_data + pen, "] ", 2); pen += 2;
        CharTraits<char>::copy(m_data + pen, text, textLen); pen += textLen;
        m_data[pen++] = '\n';
        m_data[pen] = '\0';
        m_size = pen;

        if (print) {
          rg_cout << m_data;
        }
      }
    };

  } // namespace Kernel
} // namespace Rinegine

// Per-class static post (member declaration) and local post.
#define RG_LOGPOST_CREATE_STATIC() inline static Rinegine::Kernel::LogPost RG_HIDDEN_LOGPOST
#define RG_LOGPOST_CREATE() Rinegine::Kernel::LogPost RG_HIDDEN_LOGPOST

// Plain variants: RG_LOGPOST_<LEVEL>(text)
#define RG_LOGPOST_MEM(text)       RG_HIDDEN_LOGPOST.log(Rinegine::Log::MEM, text)
#define RG_LOGPOST_DEBUG(text)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::DEBUG, text)
#define RG_LOGPOST_INFO(text)      RG_HIDDEN_LOGPOST.log(Rinegine::Log::INFO, text)
#define RG_LOGPOST_WARN(text)      RG_HIDDEN_LOGPOST.log(Rinegine::Log::WARNING, text)
#define RG_LOGPOST_WARNING(text)   RG_HIDDEN_LOGPOST.log(Rinegine::Log::WARNING, text)
#define RG_LOGPOST_ERROR(text)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::ERR, text)
#define RG_LOGPOST_CRITICAL(text)  RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text)
#define RG_LOGPOST_CRITIACL(text)  RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text)
#define RG_LOGPOST_FATAL(text)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text)

// With explicit label: RG_LOGPOST_<LEVEL>2(text, label)
#define RG_LOGPOST_MEM2(text, label)       RG_HIDDEN_LOGPOST.log(Rinegine::Log::MEM, text, true, label)
#define RG_LOGPOST_DEBUG2(text, label)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::DEBUG, text, true, label)
#define RG_LOGPOST_INFO2(text, label)      RG_HIDDEN_LOGPOST.log(Rinegine::Log::INFO, text, true, label)
#define RG_LOGPOST_WARN2(text, label)      RG_HIDDEN_LOGPOST.log(Rinegine::Log::WARNING, text, true, label)
#define RG_LOGPOST_WARNING2(text, label)   RG_HIDDEN_LOGPOST.log(Rinegine::Log::WARNING, text, true, label)
#define RG_LOGPOST_ERROR2(text, label)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::ERR, text, true, label)
#define RG_LOGPOST_CRITICAL2(text, label)  RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, true, label)
#define RG_LOGPOST_CRITIACL2(text, label)  RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, true, label)
#define RG_LOGPOST_FATAL2(text, label)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, true, label)

// Silent variants (buffer only, no console output)
#define RG_LOGPOST_MEM_SILENT(text)       RG_HIDDEN_LOGPOST.log(Rinegine::Log::MEM, text, false)
#define RG_LOGPOST_DEBUG_SILENT(text)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::DEBUG, text, false)
#define RG_LOGPOST_INFO_SILENT(text)      RG_HIDDEN_LOGPOST.log(Rinegine::Log::INFO, text, false)
#define RG_LOGPOST_WARN_SILENT(text)      RG_HIDDEN_LOGPOST.log(Rinegine::Log::WARNING, text, false)
#define RG_LOGPOST_WARNING_SILENT(text)   RG_HIDDEN_LOGPOST.log(Rinegine::Log::WARNING, text, false)
#define RG_LOGPOST_ERROR_SILENT(text)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::ERR, text, false)
#define RG_LOGPOST_CRITICAL_SILENT(text)  RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, false)
#define RG_LOGPOST_CRITIACL_SILENT(text)  RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, false)
#define RG_LOGPOST_FATAL_SILENT(text)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, false)

// Silent with explicit label
#define RG_LOGPOST_MEM_SILENT2(text, label)       RG_HIDDEN_LOGPOST.log(Rinegine::Log::MEM, text, false, label)
#define RG_LOGPOST_DEBUG_SILENT2(text, label)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::DEBUG, text, false, label)
#define RG_LOGPOST_INFO_SILENT2(text, label)      RG_HIDDEN_LOGPOST.log(Rinegine::Log::INFO, text, false, label)
#define RG_LOGPOST_WARN_SILENT2(text, label)      RG_HIDDEN_LOGPOST.log(Rinegine::Log::WARNING, text, false, label)
#define RG_LOGPOST_WARNING_SILENT2(text, label)   RG_HIDDEN_LOGPOST.log(Rinegine::Log::WARNING, text, false, label)
#define RG_LOGPOST_ERROR_SILENT2(text, label)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::ERR, text, false, label)
#define RG_LOGPOST_CRITICAL_SILENT2(text, label)  RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, false, label)
#define RG_LOGPOST_CRITIACL_SILENT2(text, label)  RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, false, label)
#define RG_LOGPOST_FATAL_SILENT2(text, label)     RG_HIDDEN_LOGPOST.log(Rinegine::Log::CRITICAL, text, false, label)
