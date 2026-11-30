#pragma once
/**
 * @file
 * @brief Meta_Parser — config parser built on the Meta lexer (no std).
 *
 * Config format (the role of the historical 0.2.x Meta_Parser, which is
 * not present in the cleaned wip history — fresh implementation):
 *
 *   # comment (; also works)
 *   key = value              # root section (name "")
 *   [section]
 *   path = mods/libhello.so  # bare words and paths need no quotes
 *   name = "Hello mod"       # quoted strings support escapes
 *   enabled = true           # true/false/yes/no/on/off (any case)
 *   count = 42               # integers and decimals, optional exponent
 *   args = [a, "b c", 3]     # lists of scalar values
 *
 * Entries are separated by newlines; duplicate sections/keys are errors.
 * On failure parse() returns false and error() holds "line N: reason".
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

#include "lexer.hpp"

namespace Rinegine::Kernel::Meta {

  /// A parsed config value.
  struct Value {
    enum class Kind { String, Number, Bool, List };
    Kind kind = Kind::String;
    String text;          ///< string content / raw number spelling
    double number = 0;    ///< Kind::Number
    bool flag = false;    ///< Kind::Bool
    Array<String> items;  ///< Kind::List (scalar items as text)
  };

  /// One `key = value` entry.
  struct Entry {
    String key;
    Value value;
  };

  /// A `[name]` section; the root section has an empty name.
  struct Section {
    String name;
    Array<Entry> entries;

    const Value* find(const String& key) const {
      for (size_t i = 0; i < entries.size(); ++i)
        if (entries[i].key == key)
          return &entries[i].value;
      return nullptr;
    }
  };

  /// Parsed config: root section plus named sections.
  struct Config {
    Array<Section> sections;

    const Section* section(const String& name) const {
      for (size_t i = 0; i < sections.size(); ++i)
        if (sections[i].name == name)
          return &sections[i];
      return nullptr;
    }

    const Value* find(const String& section_name, const String& key) const {
      const Section* s = section(section_name);
      return s ? s->find(key) : nullptr;
    }

    String get_string(const String& section_name, const String& key,
                      const String& def = String()) const {
      const Value* v = find(section_name, key);
      return (v && v->kind == Value::Kind::String) ? v->text : def;
    }

    bool get_bool(const String& section_name, const String& key,
                  bool def = false) const {
      const Value* v = find(section_name, key);
      return (v && v->kind == Value::Kind::Bool) ? v->flag : def;
    }

    double get_number(const String& section_name, const String& key,
                      double def = 0) const {
      const Value* v = find(section_name, key);
      return (v && v->kind == Value::Kind::Number) ? v->number : def;
    }
  };

  namespace detail {
    /// Manual decimal parser (the kernel has no strtod): sign, integer
    /// part, fraction, optional exponent. Returns false on malformed text.
    inline bool parse_number(const String& text, double& out) {
      size_t i = 0;
      const size_t n = text.size();
      if (n == 0) return false;
      bool neg = false;
      if (text[i] == '+' || text[i] == '-') {
        neg = text[i] == '-';
        ++i;
      }
      double value = 0;
      size_t digits = 0;
      while (i < n && text[i] >= '0' && text[i] <= '9') {
        value = value * 10 + (text[i] - '0');
        ++i;
        ++digits;
      }
      if (i < n && text[i] == '.') {
        ++i;
        double scale = 0.1;
        while (i < n && text[i] >= '0' && text[i] <= '9') {
          value += (text[i] - '0') * scale;
          scale *= 0.1;
          ++i;
          ++digits;
        }
      }
      if (digits == 0) return false;
      if (i < n && (text[i] == 'e' || text[i] == 'E')) {
        ++i;
        bool eneg = false;
        if (i < n && (text[i] == '+' || text[i] == '-')) {
          eneg = text[i] == '-';
          ++i;
        }
        int exp = 0;
        size_t edigits = 0;
        while (i < n && text[i] >= '0' && text[i] <= '9') {
          exp = exp * 10 + (text[i] - '0');
          ++i;
          ++edigits;
        }
        if (edigits == 0) return false;
        for (int e = 0; e < exp; ++e)
          value = eneg ? value / 10 : value * 10;
      }
      if (i != n) return false;
      out = neg ? -value : value;
      return true;
    }

    inline char lower_ascii(char c) {
      return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    }

    inline bool parse_bool_word(const String& word, bool& out) {
      String low;
      for (size_t i = 0; i < word.size(); ++i)
        low += lower_ascii(word[i]);
      if (low == "true" || low == "yes" || low == "on") { out = true; return true; }
      if (low == "false" || low == "no" || low == "off") { out = false; return true; }
      return false;
    }
  } // namespace detail

  /**
   * @brief Parser for the Meta config format.
   *
   * Usage:
   *   Meta_Parser p;
   *   if (p.parse(source)) use(p.config());
   *   else report(p.error());
   */
  class Meta_Parser {
  public:
    /// Parses config text; false + error() on the first problem.
    bool parse(const String& source) {
      m_config = Config();
      m_error = "";
      m_ok = false;
      m_config.sections.push_back(Section()); // root section ""

      Lexer lex(source);
      Token t = lex.next();
      while (t.type != TokenType::End) {
        if (t.type == TokenType::Newline) {
          t = lex.next();
          continue;
        }
        if (t.type == TokenType::Invalid)
          return fail(t);
        if (t.type == TokenType::LBracket) {
          Token name = lex.next();
          if (name.type != TokenType::Identifier)
            return fail(name, "expected section name after '['");
          Token close = lex.next();
          if (close.type != TokenType::RBracket)
            return fail(close, "expected ']' after section name");
          if (m_config.section(name.text) != nullptr)
            return fail(name, "duplicate section '" + name.text + "'");
          m_config.sections.push_back(Section{ name.text, Array<Entry>() });
          t = lex.next();
          if (t.type != TokenType::Newline && t.type != TokenType::End)
            return fail(t, "expected newline after section header");
          continue;
        }
        if (t.type == TokenType::Identifier) {
          Section& cur = m_config.sections[m_config.sections.size() - 1];
          if (cur.find(t.text) != nullptr)
            return fail(t, "duplicate key '" + t.text + "'");
          Token eq = lex.next();
          if (eq.type != TokenType::Equal)
            return fail(eq, "expected '=' after key");
          Value v;
          Token after;
          if (!parse_value(lex, v, after))
            return false;
          cur.entries.push_back(Entry{ t.text, v });
          t = after;
          if (t.type != TokenType::Newline && t.type != TokenType::End)
            return fail(t, "expected newline after value");
          continue;
        }
        return fail(t, "expected section header or key");
      }
      m_ok = true;
      return true;
    }

    /// Loads a file with FileLoad and parses it.
    bool parse_file(const String& path) {
      if (!RG_IsFile(path)) {
        m_error = "file not found: " + path;
        m_ok = false;
        return false;
      }
      return parse(FileLoad(path));
    }

    const Config& config() const { return m_config; }
    const String& error() const { return m_error; }
    bool ok() const { return m_ok; }

  private:
    Config m_config;
    String m_error;
    bool m_ok = false;

    bool fail(const Token& t, const String& reason) {
      m_error = "line " + to_string(t.line) + ": " + reason;
      m_ok = false;
      return false;
    }
    bool fail(const Token& t) { return fail(t, t.text); }

    /// Parses one value; `after` receives the first token past it.
    bool parse_value(Lexer& lex, Value& v, Token& after) {
      Token t = lex.next();
      if (t.type == TokenType::String) {
        v.kind = Value::Kind::String;
        v.text = t.text;
      }
      else if (t.type == TokenType::Number) {
        v.kind = Value::Kind::Number;
        v.text = t.text;
        if (!detail::parse_number(t.text, v.number))
          return fail(t, "malformed number '" + t.text + "'");
      }
      else if (t.type == TokenType::Identifier) {
        bool flag = false;
        if (detail::parse_bool_word(t.text, flag)) {
          v.kind = Value::Kind::Bool;
          v.flag = flag;
          v.text = t.text;
        }
        else {
          v.kind = Value::Kind::String;
          v.text = t.text;
        }
      }
      else if (t.type == TokenType::LBracket) {
        v.kind = Value::Kind::List;
        Token item = lex.next();
        if (item.type == TokenType::RBracket) {
          after = lex.next();
          return true;
        }
        for (;;) {
          if (item.type != TokenType::String && item.type != TokenType::Number &&
              item.type != TokenType::Identifier)
            return fail(item, "expected scalar list item");
          v.items.push_back(item.text);
          Token sep = lex.next();
          if (sep.type == TokenType::RBracket) {
            after = lex.next();
            return true;
          }
          if (sep.type != TokenType::Comma)
            return fail(sep, "expected ',' or ']' in list");
          item = lex.next();
        }
      }
      else {
        return fail(t, "expected value");
      }
      after = lex.next();
      return true;
    }
  };

} // namespace Rinegine::Kernel::Meta