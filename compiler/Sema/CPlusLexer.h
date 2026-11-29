//===- CPlusLexer.h - C+ source lexer ---------------------------*- C++ -*-===//
//
// A small, dependency-free lexer used by the C+ source rewriter.
//
// It is deliberately *not* a C lexer: it only needs to find C+ keywords
// outside of comments and string/char literals, while tracking line numbers
// so that the rewritten text keeps the original line/column layout and
// Clang's diagnostics remain accurate.
//
//===----------------------------------------------------------------------===//

#ifndef CPLUS_CPLUSLEXER_H
#define CPLUS_CPLUSLEXER_H

#include <string>
#include <vector>

namespace cplus {

/// A token kind produced by the lexer.
enum class TokKind {
  Identifier,
  Number,
  StringLit,
  CharLit,
  Punct,
  Comment,
  Whitespace,
  EndOfFile
};

struct Token {
  TokKind kind = TokKind::EndOfFile;
  std::string text;   ///< raw spelling
  size_t offset = 0;  ///< byte offset in the source
  unsigned line = 1;  ///< 1-based line
  unsigned column = 1;///< 1-based column
};

/// Split `source` into tokens.  Comments are returned as tokens so that the
/// rewriter can preserve them verbatim.
std::vector<Token> lexCPlus(const std::string &source);

/// C+ accepts the C++ spelling `nullptr` for the null pointer constant.
/// Like every other C+ keyword it is lexed as an identifier so the lexical
/// passes can match it by spelling; the rewriter lowers it to plain C.
inline constexpr const char *kNullPtrKeyword = "nullptr";
/// Header-free C null pointer constant.  Using the cast instead of `NULL`
/// means generated C compiles even when the source did not include
/// <stddef.h>; `NULL` itself is an ordinary identifier and is never changed.
inline constexpr const char *kNullPtrCSpell = "((void*)0)";

/// True when `t` is the C+ null-pointer keyword.
bool isNullPtrKeyword(const Token &t);

/// Text to emit for `t` in generated C.  `nullptr` becomes the C null
/// pointer constant; every other token (including `NULL` from <stddef.h>)
/// keeps its exact spelling.
std::string tokenCText(const Token &t);

} // namespace cplus

#endif // CPLUS_CPLUSLEXER_H
