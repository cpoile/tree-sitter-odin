#include "tree_sitter/parser.h"

enum {
    NEWLINE,
    BACKSLASH,
    NL_COMMA,
    FLOAT,
    BLOCK_COMMENT,
    BODY_NEWLINE,
};

static inline void advance(TSLexer *lexer) { lexer->advance(lexer, false); }

static inline void skip(TSLexer *lexer) { lexer->advance(lexer, true); }

void *tree_sitter_odin_external_scanner_create() { return NULL; }

unsigned tree_sitter_odin_external_scanner_serialize(void *payload, char *buffer) { return 0; }

void tree_sitter_odin_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {}

static bool decimal_digits(TSLexer *lexer) {
    if (lexer->lookahead < '0' || lexer->lookahead > '9') return false;
    do {
        advance(lexer);
    } while ((lexer->lookahead >= '0' && lexer->lookahead <= '9') || lexer->lookahead == '_');
    return true;
}

static inline bool space(int32_t c) {
    return c == ' ' || (c >= '\t' && c <= '\r');
}

static bool scan_float(TSLexer *lexer) {
    // Signs belong to expressions. The first dot of a range stays outside
    // the number even when it follows a digit.
    bool integral = decimal_digits(lexer);
    bool decimal = lexer->lookahead == '.';
    if (decimal) {
        advance(lexer);
        if (lexer->lookahead == '.') return false;
        if (!decimal_digits(lexer) && !integral) return false;
    }
    if (lexer->lookahead == 'e' || lexer->lookahead == 'E') {
        advance(lexer);
        if (lexer->lookahead == '+' || lexer->lookahead == '-') advance(lexer);
        if (!decimal_digits(lexer)) return false;
    } else if (!decimal) {
        return false;
    }
    if (lexer->lookahead == 'i' || lexer->lookahead == 'j' || lexer->lookahead == 'k')
        advance(lexer);
    lexer->result_symbol = FLOAT;
    return true;
}

static bool scan_comment(TSLexer *lexer) {
    advance(lexer);
    if (lexer->lookahead != '*') return false;
    advance(lexer);
    unsigned depth = 1;
    for (;;) {
        int32_t c = lexer->lookahead;
        if (c == 0 && lexer->eof(lexer)) return false;
        advance(lexer);
        if (c == '/' && lexer->lookahead == '*') {
            advance(lexer);
            depth++;
        } else if (c == '*' && lexer->lookahead == '/') {
            advance(lexer);
            if (--depth == 0) {
                lexer->result_symbol = BLOCK_COMMENT;
                return true;
            }
        }
    }
}

static bool scan_newline(TSLexer *lexer, bool body) {
    advance(lexer);
    lexer->mark_end(lexer);
    while (space(lexer->lookahead)) advance(lexer);
    // A brace after an assignment opens a new scope. Only a procedure
    // signature can take this newline as part of its body.
    lexer->result_symbol = body && lexer->lookahead == '{' ? BODY_NEWLINE : NEWLINE;
    const char *word = lexer->lookahead == 'w' ? "where" : "else";
    for (; *word; word++) {
        if (lexer->lookahead != *word) return true;
        advance(lexer);
    }
    return !space(lexer->lookahead);
}

bool tree_sitter_odin_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid) {
    if (valid[NEWLINE]) {
        while (space(lexer->lookahead)) {
            if (lexer->lookahead == '\n')
                return scan_newline(lexer, valid[BODY_NEWLINE]);
            skip(lexer);
        }
    } else {
        while (space(lexer->lookahead)) skip(lexer);
    }

    int32_t c = lexer->lookahead;
    if (((unsigned)(c - '0') <= 9 || c == '.') && valid[FLOAT])
        return scan_float(lexer);
    if (c == '/' && valid[BLOCK_COMMENT]) return scan_comment(lexer);
    if (c == '\\' && valid[BACKSLASH]) {
        advance(lexer);
        if (lexer->lookahead == '\r') advance(lexer);
        if (lexer->lookahead != '\n') return false;
        advance(lexer);
        lexer->result_symbol = BACKSLASH;
        return true;
    }
    if (c == ',' && valid[NL_COMMA]) {
        advance(lexer);
        lexer->mark_end(lexer);
        while (space(lexer->lookahead) && lexer->lookahead != '\n') advance(lexer);
        if (lexer->lookahead != '\n') return false;
        while (space(lexer->lookahead)) advance(lexer);
        lexer->result_symbol = NL_COMMA;
        return lexer->lookahead != '}';
    }
    return false;
}

void tree_sitter_odin_external_scanner_destroy(void *payload) {}
