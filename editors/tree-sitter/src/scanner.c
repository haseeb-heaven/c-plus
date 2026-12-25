#include "tree_sitter/parser.h"
#include <stdbool.h>

// The only external token: the `<` that opens a C+ template argument or
// parameter list. Tree-sitter can't tell `a < b` (comparison) from `Box<int>`
// with a fixed lookahead, so the scanner peeks past `<` and only emits the
// token when the contents look like a template argument list.
enum TokenType {
  CPLUS_MARKER,
  TOKEN_COUNT,
};

static bool is_ident_start(int32_t c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$';
}

static bool is_ident_char(int32_t c) {
  return is_ident_start(c) || (c >= '0' && c <= '9');
}

static void skip_space(TSLexer *lexer) {
  while (lexer->lookahead == ' ' || lexer->lookahead == '\t' ||
         lexer->lookahead == '\n' || lexer->lookahead == '\r')
    lexer->advance(lexer, false);
}

static bool is_inside_char(int32_t c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == '_' || c == '$' || c == ' ' ||
         c == '\t' || c == '\n' || c == '\r' || c == ',' || c == ':' ||
         c == '<' || c == '>' || c == '*' || c == '.' || c == '\\';
}

static bool is_after_char(int32_t c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == '_' || c == '$' || c == '(' ||
         c == '>' || c == ';' || c == '{' || c == ',' || c == ')' ||
         c == '[' || c == '.' || c == ':' || c == '*' || c == '&';
}

void *tree_sitter_cplus_external_scanner_create(void) { return NULL; }
void tree_sitter_cplus_external_scanner_destroy(void *payload) { (void)payload; }
unsigned tree_sitter_cplus_external_scanner_serialize(void *payload, char *buffer) {
  (void)payload;
  (void)buffer;
  return 0;
}
void tree_sitter_cplus_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
  (void)payload;
  (void)buffer;
  (void)length;
}

bool tree_sitter_cplus_external_scanner_scan(void *payload, TSLexer *lexer,
                                             const bool *valid_symbols) {
  (void)payload;
  while (lexer->lookahead == ' ' || lexer->lookahead == '\t' ||
         lexer->lookahead == '\n' || lexer->lookahead == '\r')
    lexer->advance(lexer, true);

  // `region name(size) { ... }` is a C+ block statement, but `region` is also
  // an ordinary identifier (`region = ...`). Only emit the keyword when the
  // full block header follows.
  if (lexer->lookahead == 'r') {
    static const char word[] = "region";
    for (unsigned i = 0; i < sizeof(word) - 1; i++) {
      if (lexer->lookahead != word[i])
        return false;
      lexer->advance(lexer, false);
    }
    if (is_ident_char(lexer->lookahead))
      return false;
    lexer->mark_end(lexer);
    bool space = false;
    while (lexer->lookahead == ' ' || lexer->lookahead == '\t' ||
           lexer->lookahead == '\n' || lexer->lookahead == '\r') {
      lexer->advance(lexer, false);
      space = true;
    }
    if (!space || !is_ident_start(lexer->lookahead))
      return false;
    while (is_ident_char(lexer->lookahead))
      lexer->advance(lexer, false);
    skip_space(lexer);
    if (lexer->lookahead == '(') {
      int depth = 0;
      for (;;) {
        if (lexer->lookahead == 0)
          return false;
        if (lexer->lookahead == '(')
          depth++;
        else if (lexer->lookahead == ')') {
          if (--depth == 0) {
            lexer->advance(lexer, false);
            break;
          }
        }
        lexer->advance(lexer, false);
      }
      skip_space(lexer);
    }
    return lexer->lookahead == '{';
  }

  if (!valid_symbols[CPLUS_MARKER] || lexer->lookahead != '<')
    return false;

  lexer->advance(lexer, false);
  lexer->mark_end(lexer); // the token is only the `<` itself

  int depth = 0;
  bool saw_any = false;
  for (;;) {
    int32_t c = lexer->lookahead;
    if (c == 0)
      return false;
    if (c == '<') {
      depth++;
    } else if (c == '>') {
      if (depth == 0) {
        if (!saw_any && lexer->lookahead != '>')
          return false;
        lexer->advance(lexer, false);
        while (lexer->lookahead == ' ' || lexer->lookahead == '\t' ||
               lexer->lookahead == '\n' || lexer->lookahead == '\r')
          lexer->advance(lexer, false);
        return is_after_char(lexer->lookahead);
      }
      depth--;
    } else if (!is_inside_char(c)) {
      return false;
    }
    saw_any = true;
    lexer->advance(lexer, false);
  }
}
