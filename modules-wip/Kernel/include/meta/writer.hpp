#pragma once
/**
 * @file
 * @brief Meta config serializer (no std): Config -> text round-trip.
 *
 * write_config() produces text that Meta_Parser parses back into an
 * equivalent config: string values are quoted whenever a bare spelling
 * would change their kind (bool words, numbers) or break lexing
 * (whitespace, punctuation, escapes); numbers keep their raw spelling;
 * lists are written as [a, "b c", 3].
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

#include "parser.hpp"

namespace Rinegine::Kernel::Meta {

  namespace detail {
    /// Whether a bare word would lex/parse as something other than a
    /// plain string (bool word or number).
    inline bool ambiguous_bare(const String& text) {
      bool flag = false;
      if (parse_bool_word(text, flag))
        return true;
      double num = 0;
      return parse_number(text, num);
    }

    inline bool needs_quotes(const String& text) {
      if (text.empty())
        return true;
      if (String::is_space(text[0]) || String::is_space(text[text.size() - 1]))
        return true;
      for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '"' || c == '\\' || c == '\n' || c == '\t' || c == '\r' ||
            c == ' ' || c == '#' || c == ';' || c == '=' || c == '[' ||
            c == ']' || c == ',')
          return true;
      }
      return ambiguous_bare(text);
    }

    inline String quote(const String& text) {
      String out = "\"";
      for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        switch (c) {
          case '"': out += "\\\""; break;
          case '\\': out += "\\\\"; break;
          case '\n': out += "\\n"; break;
          case '\t': out += "\\t"; break;
          case '\r': out += "\\r"; break;
          default: out += c; break;
        }
      }
      out += '"';
      return out;
    }

    inline String scalar_text(const String& text) {
      return needs_quotes(text) ? quote(text) : text;
    }
  } // namespace detail

  /**
   * @brief Serializes a Config back to Meta text (root entries first,
   * then [sections] in order). Keys/section names are written as-is —
   * they came from the lexer and are identifier-safe.
   */
  inline String write_config(const Config& cfg) {
    String out;
    for (size_t s = 0; s < cfg.sections.size(); ++s) {
      const Section& sec = cfg.sections[s];
      if (!sec.name.empty()) {
        out += "[";
        out += sec.name;
        out += "]\n";
      }
      for (size_t e = 0; e < sec.entries.size(); ++e) {
        const Entry& entry = sec.entries[e];
        const Value& v = entry.value;
        out += entry.key;
        out += " = ";
        switch (v.kind) {
          case Value::Kind::String:
            out += detail::scalar_text(v.text);
            break;
          case Value::Kind::Number:
            out += v.text; // raw spelling preserved
            break;
          case Value::Kind::Bool:
            out += v.flag ? "true" : "false";
            break;
          case Value::Kind::List:
            out += '[';
            for (size_t i = 0; i < v.items.size(); ++i) {
              if (i != 0) out += ", ";
              out += detail::scalar_text(v.items[i]);
            }
            out += ']';
            break;
        }
        out += '\n';
      }
    }
    return out;
  }

} // namespace Rinegine::Kernel::Meta