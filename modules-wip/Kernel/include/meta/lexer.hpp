#pragma once
/**
 * @file
 * @brief Lexer for the Meta config format (no std).
 *
 * Tokenizes the config text consumed by Meta_Parser:
 *   - comments: '#' or ';' to end of line
 *   - punctuation: '[' ']' '=' ','
 *   - newlines are significant tokens (entry separators)
 *   - quoted strings with escapes \" \\ \n \t \r
 *   - numbers: [-+]digits[.digits][eE[-+]digits]
 *   - identifiers / bare words: letters, digits and _ . / \ - + : @
 *     (so unquoted filesystem paths lex as one token)
 *
 * The historical Meta_Parser of 0.2.x is not present in the cleaned wip
 * history; this lexer is a fresh implementation of the same role.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine::Kernel::Meta {

  /// Token classes produced by Lexer.
  enum class TokenType {
    End,        ///< end of source
    Invalid,    ///< lexical error (text holds the reason)
    Newline,    ///< '\n' — separates entries
    LBracket,   ///< '['
    RBracket,   ///< ']'
    Equal,      ///< '='
    Comma,      ///< ','
    Identifier, ///< bare word / unquoted path
    String,     ///< quoted string (text holds the unescaped content)
    Number      ///< numeric literal (text holds the raw spelling)
  };

  /// One lexed token with its source position (1-based line/column).
  struct Token {
    TokenType type = TokenType::End;
    String text;
    size_t line = 1;
    size_t column = 1;
  };

  /**
   * @brief Streaming lexer over a config source string.
   *
   * Call next() until TokenType::End. Whitespace (space/tab/CR) and
   * comments are skipped between tokens.
   */
  class Lexer {
  public:
    Lexer() = default;
    explicit Lexer(const String& source) : m_source(source) {}

    /// Resets the lexer to a new source.
    void reset(const String& source) {
      m_source = source;
      m_pos = 0;
      m_line = 1;
      m_column = 1;
    }

    /// Produces the next token.
    Token next() {
      skip_space_and_comments();
      Token t;
      t.line = m_line;
      t.column = m_column;
      if (m_pos >= m_source.size()) {
        t.type = TokenType::End;
        return t;
      }
      char c = peek();
      if (c == '\n') {
        advance();
        t.type = TokenType::Newline;
        t.text = "\n";
        return t;
      }
      if (c == '[' || c == ']' || c == '=' || c == ',') {
        advance();
        t.type = c == '[' ? TokenType::LBracket
               : c == ']' ? TokenType::RBracket
               : c == '=' ? TokenType::Equal
               :            TokenType::Comma;
        t.text = "";
        t.text += c;
        return t;
      }
      if (c == '"')
        return lex_string(t);
      if (is_digit(c) || ((c == '+' || c == '-') && m_pos + 1 < m_source.size() &&
                          is_digit(m_source[m_pos + 1])))
        return lex_number(t);
      if (is_ident_start(c))
        return lex_identifier(t);
      advance();
      t.type = TokenType::Invalid;
      t.text = "unexpected character '";
      t.text += c;
      t.text += "'";
      return t;
    }

  private:
    String m_source;
    size_t m_pos = 0;
    size_t m_line = 1;
    size_t m_column = 1;

    char peek() const { return m_source[m_pos]; }
    char advance() {
      char c = m_source[m_pos++];
      if (c == '\n') { ++m_line; m_column = 1; }
      else { ++m_column; }
      return c;
    }

    static bool is_digit(char c) { return c >= '0' && c <= '9'; }
    static bool is_alpha(char c) {
      return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }
    static bool is_ident_start(char c) {
      return is_alpha(c) || c == '_' || c == '.' || c == '/';
    }
    static bool is_ident_char(char c) {
      return is_alpha(c) || is_digit(c) || c == '_' || c == '.' ||
             c == '/' || c == '\\' || c == '-' || c == '+' || c == ':' ||
             c == '@';
    }

    void skip_space_and_comments() {
      while (m_pos < m_source.size()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r') {
          advance();
        }
        else if (c == '#' || c == ';') {
          while (m_pos < m_source.size() && peek() != '\n')
            advance();
        }
        else {
          break;
        }
      }
    }

    Token lex_string(Token t) {
      advance(); // opening quote
      String content;
      while (m_pos < m_source.size() && peek() != '"') {
        char c = advance();
        if (c == '\n') {
          t.type = TokenType::Invalid;
          t.text = "newline inside quoted string";
          return t;
        }
        if (c == '\\') {
          if (m_pos >= m_source.size())
            break;
          char e = advance();
          switch (e) {
            case '"': content += '"'; break;
            case '\\': content += '\\'; break;
            case 'n': content += '\n'; break;
            case 't': content += '\t'; break;
            case 'r': content += '\r'; break;
            default:
              t.type = TokenType::Invalid;
              t.text = "unknown escape '\\";
              t.text += e;
              t.text += "'";
              return t;
          }
        }
        else {
          content += c;
        }
      }
      if (m_pos >= m_source.size()) {
        t.type = TokenType::Invalid;
        t.text = "unterminated quoted string";
        return t;
      }
      advance(); // closing quote
      t.type = TokenType::String;
      t.text = content;
      return t;
    }

    Token lex_number(Token t) {
      size_t start = m_pos;
      if (peek() == '+' || peek() == '-')
        advance();
      while (m_pos < m_source.size() && is_digit(peek()))
        advance();
      if (m_pos < m_source.size() && peek() == '.') {
        advance();
        while (m_pos < m_source.size() && is_digit(peek()))
          advance();
      }
      if (m_pos < m_source.size() && (peek() == 'e' || peek() == 'E')) {
        advance();
        if (m_pos < m_source.size() && (peek() == '+' || peek() == '-'))
          advance();
        while (m_pos < m_source.size() && is_digit(peek()))
          advance();
      }
      t.type = TokenType::Number;
      t.text = m_source.substr(start, m_pos - start);
      return t;
    }

    Token lex_identifier(Token t) {
      size_t start = m_pos;
      while (m_pos < m_source.size() && is_ident_char(peek()))
        advance();
      t.type = TokenType::Identifier;
      t.text = m_source.substr(start, m_pos - start);
      return t;
    }
  };

} // namespace Rinegine::Kernel::Meta