#include "tree_sitter/alloc.h"
#include "tree_sitter/parser.h"

#include <string.h>
#include <wctype.h>

typedef enum {
    EXTERNAL_ASTERISK,
    MULTILINE_STRING_CONTENT,
    NULLABLE_LINE_END,
    INTERPOLATED_STRING_START,
    INTERPOLATED_STRING_CONTENT,
    INTERPOLATED_INTERPOLATION_START,
    INTERPOLATED_STRING_END,
    ERROR_SENTINEL,
} TokenType;

/* Nesting of `$'''` strings inside each other's interpolations that is tracked. ~keep */
#define MAX_DEPTH 32

typedef struct {
    uint8_t depth;
    uint8_t dollars[MAX_DEPTH];
} Scanner;

static inline void advance(TSLexer *lexer) { lexer->advance(lexer, false); }

static inline void skip(TSLexer *lexer) { lexer->advance(lexer, true); }

static unsigned run_length(TSLexer *lexer, int32_t c, unsigned limit) {
    unsigned length = 0;
    while (lexer->lookahead == c && length < limit) {
        advance(lexer);
        length++;
    }
    return length;
}

/*
 * The content of a multiline string ends before its closing `'''`. Any quotes before the last three belong to the
 * content, so a longer run is consumed one quote per token.
 */
static bool scan_multiline_content(TSLexer *lexer) {
    bool has_content = false;
    lexer->result_symbol = MULTILINE_STRING_CONTENT;
    while (!lexer->eof(lexer)) {
        if (lexer->lookahead != '\'') {
            advance(lexer);
            lexer->mark_end(lexer);
            has_content = true;
            continue;
        }
        advance(lexer);
        if (!has_content) {
            lexer->mark_end(lexer);
        }
        unsigned quotes = 1 + run_length(lexer, '\'', 3);
        if (quotes >= 3) {
            return has_content || quotes > 3;
        }
        lexer->mark_end(lexer);
        has_content = true;
    }
    return false;
}

static bool scan_interpolated_body(Scanner *scanner, TSLexer *lexer) {
    unsigned dollars = scanner->dollars[scanner->depth - 1];
    bool has_content = false;
    while (!lexer->eof(lexer)) {
        int32_t c = lexer->lookahead;
        if (c != '\'' && c != '$') {
            advance(lexer);
            lexer->mark_end(lexer);
            has_content = true;
            continue;
        }
        advance(lexer);
        if (!has_content) {
            lexer->mark_end(lexer);
        }
        if (c == '\'') {
            unsigned quotes = 1 + run_length(lexer, '\'', 3);
            if (quotes >= 3) {
                if (!has_content && quotes == 3) {
                    lexer->mark_end(lexer);
                    lexer->result_symbol = INTERPOLATED_STRING_END;
                    scanner->depth--;
                    return true;
                }
                lexer->result_symbol = INTERPOLATED_STRING_CONTENT;
                return true;
            }
        } else {
            unsigned count = 1 + run_length(lexer, '$', UINT8_MAX);
            if (count >= dollars && lexer->lookahead == '{') {
                if (!has_content && count == dollars) {
                    advance(lexer);
                    lexer->mark_end(lexer);
                    lexer->result_symbol = INTERPOLATED_INTERPOLATION_START;
                    return true;
                }
                lexer->result_symbol = INTERPOLATED_STRING_CONTENT;
                return true;
            }
        }
        lexer->mark_end(lexer);
        has_content = true;
    }
    return false;
}

static bool scan_interpolated_start(Scanner *scanner, TSLexer *lexer) {
    unsigned dollars = run_length(lexer, '$', UINT8_MAX);
    if (dollars == 0 || scanner->depth == MAX_DEPTH || run_length(lexer, '\'', 3) != 3) {
        return false;
    }
    scanner->dollars[scanner->depth++] = (uint8_t)dollars;
    lexer->mark_end(lexer);
    lexer->result_symbol = INTERPOLATED_STRING_START;
    return true;
}

/* A `?` that ends its line marks a nullable type; it cannot start a ternary there. */
static bool scan_nullable_line_end(TSLexer *lexer) {
    advance(lexer);
    lexer->mark_end(lexer);
    while (lexer->lookahead == ' ' || lexer->lookahead == '\t' || lexer->lookahead == '\r') {
        advance(lexer);
    }
    if (lexer->lookahead == '/') {
        advance(lexer);
        if (lexer->lookahead != '/') {
            return false;
        }
    } else if (lexer->lookahead != '\n') {
        return false;
    }
    lexer->result_symbol = NULLABLE_LINE_END;
    return true;
}

void *tree_sitter_bicep_external_scanner_create(void) { return ts_calloc(1, sizeof(Scanner)); }

void tree_sitter_bicep_external_scanner_destroy(void *payload) { ts_free(payload); }

unsigned tree_sitter_bicep_external_scanner_serialize(void *payload, char *buffer) {
    Scanner *scanner = (Scanner *)payload;
    memcpy(buffer, scanner->dollars, scanner->depth);
    return scanner->depth;
}

void tree_sitter_bicep_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
    Scanner *scanner = (Scanner *)payload;
    scanner->depth = length <= MAX_DEPTH ? (uint8_t)length : 0;
    if (scanner->depth > 0) {
        memcpy(scanner->dollars, buffer, scanner->depth);
    }
}

bool tree_sitter_bicep_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    Scanner *scanner = (Scanner *)payload;

    /* Every symbol is valid during error recovery; leave that to the internal lexer. */
    if (valid_symbols[ERROR_SENTINEL]) {
        return false;
    }

    if (valid_symbols[INTERPOLATED_STRING_CONTENT] && scanner->depth > 0) {
        return scan_interpolated_body(scanner, lexer);
    }

    if (valid_symbols[MULTILINE_STRING_CONTENT]) {
        return scan_multiline_content(lexer);
    }

    if (valid_symbols[NULLABLE_LINE_END] && lexer->lookahead == '?') {
        return scan_nullable_line_end(lexer);
    }

    while (iswspace(lexer->lookahead)) {
        skip(lexer);
    }

    if (valid_symbols[EXTERNAL_ASTERISK] && lexer->lookahead == '*') {
        advance(lexer);
        lexer->mark_end(lexer);
        lexer->result_symbol = EXTERNAL_ASTERISK;
        return lexer->lookahead == ':';
    }

    if (valid_symbols[INTERPOLATED_STRING_START] && lexer->lookahead == '$') {
        return scan_interpolated_start(scanner, lexer);
    }

    return false;
}
