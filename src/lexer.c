#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

static char current(Lexer *l) {
    return l->source[l->pos];
}

static char peek(Lexer *l) {
    if (l->pos + 1 >= l->length) return '\0';
    return l->source[l->pos + 1];
}

static char advance(Lexer *l) {
    char c = l->source[l->pos];
    l->pos++;
    if (c == '\n') l->line++;;
    return c;
}

static void skip_space(Lexer *l) {
    while (l->pos < l->length && (current(l) == ' ' || current(l) == '\t')) {
        advance(l);
    }
}

static void skip_all(Lexer *l) {
    while (l->pos < l->length && isspace(current(l))) {
        advance(l);
    }
}

static Token make_tok(TokenType type, const char *value, int line) {
    Token t;
    t.type = type;
    t.line = line;
    strncpy(t.value, value, MAX_TOKEN_LEN - 1);
    t.value[MAX_TOKEN_LEN - 1] = '\0';
    return t;
}

static Token scan_comment(Lexer *l) {
    int line = l->line;
    advance(l); advance(l);
    if (current(l) == ' ') advance(l);

    char buf[MAX_TOKEN_LEN];
    int i = 0;
    while (l->pos < l->length && current(l) != '\n') {
        buf[i++] = advance(l);
        if (i >= MAX_TOKEN_LEN - 1) break;
    }
    buf[i] = '\0';
    return make_tok(TOKEN_COMMENT, buf, line);
}

 static Token scan_number(Lexer *l) {
    int line = l->line;
    char buf[MAX_TOKEN_LEN];
    int i = 0;

    if (current(l) == '-') buf [i++] = advance(l);

    while (l->pos < l->length && (isdigit(current(l)) || current(l) == '.')) {
        buf[i++] = advance(l);
        if (i >= MAX_TOKEN_LEN - 1) break;
    }
    buf[i] = '\0';
    return make_tok(TOKEN_NUMBER, buf, line);
 }

 static Token scan_word(Lexer *l) {
    int line = l->line;
    char buf[MAX_TOKEN_LEN];
    int i = 0;

    while (l->pos < l->length && 
            (isalnum(current(l)) || current(l) == '-')) {
        buf[i++] = advance(l);
        if (i >= MAX_TOKEN_LEN - 1) break;
    }
    buf[i] = '\0';

    if (strcmp(buf, "let") == 0) return make_tok(TOKEN_LET, buf, line);
    if (strcmp(buf, "program") == 0) return make_tok(TOKEN_PROGRAM, buf, line);
    if (strcmp(buf, "project") == 0) return make_tok(TOKEN_PROJECT, buf, line);
    if(strcmp(buf, "SN") == 0 && current(l) == '.') {
        advance(l);
        return make_tok(TOKEN_SN, "SN.", line);
    }

    return make_tok(TOKEN_IDENT, buf, line);
}

static Token scan_name(Lexer *l) {
    int line = l->line;
    skip_space(l);

    char buf[MAX_TOKEN_LEN];
    int i = 0;
    while (l->pos < l->length && 
            current(l) != ':' && current(l) != '\n') {
        buf[i++] = advance(l);
        if (i >= MAX_TOKEN_LEN - 1) break;
    }

    while (i > 0 && buf[i - 1] == ' ') i--;
    buf[i] = '\0';
    return make_tok(TOKEN_NAME, buf, line);
}

static Token scan_key(Lexer *l) {
    int line = l->line;
    advance(l);

    char buf[MAX_TOKEN_LEN];
    int i = 0;
    while (l->pos < l->length && current(l) != ')') {
        buf [i++] = advance(l);
        if (i >= MAX_TOKEN_LEN - 1) break;
    }

    advance(l);
    buf[i] = '\0';
    return make_tok(TOKEN_FIELD_KEY, buf, line);
}

static Token scan_text(Lexer *l) {
    int line = l->line;
    skip_space(l);

    char buf[MAX_TOKEN_LEN];
    int i = 0;
    while (l->pos < l->length && current(l) != '\n') {
        buf[i++] = advance(l);
        if (i >= MAX_TOKEN_LEN - 1) break;
    }

    while (i > 0 && buf[i - 1] == ' ') i--;
    buf[i] = '\0';
    return make_tok(TOKEN_TEXT, buf, line);
}

Lexer lexer_init(const char *source) {
    Lexer l;
    l.source = source;
    l.pos = 0;
    l.line = 1;
    l.length = strlen(source);
    return l;
}

Token lexer_next_token(Lexer *l) {
    skip_all(l);

    if (l->pos >= l->length) {
        return make_tok(TOKEN_EOF, "", l->line);
    }

        char c = current(l);
        int line = l->line;

        if (c == '/' && peek(l) == '/') return scan_comment(l);

        switch (c) {
            case '{': advance(l); return make_tok(TOKEN_LBRACE, "{", line);
            case '}': advance(l); return make_tok(TOKEN_RBRACE, "}", line);
            case ':': advance(l); return make_tok(TOKEN_COLON, ":", line);
            case ';': advance(l); return make_tok(TOKEN_SEMICOLON, ";", line);
            case '(': return scan_key(l);
        }

        if (c == '-' && isdigit(peek(l))) return scan_number(l);
        if (isdigit(c)) return scan_number(l);
        if (isalpha(c) || c == '_') return scan_word(l);

        char unk[2] = {c, '\0'};
        advance(l);
        return make_tok(TOKEN_UNKNOWN, unk, line);
}

const char *token_type_name(TokenType type) {
    switch (type) {
        case TOKEN_LET: return "LET";
        case TOKEN_PROGRAM: return "PROGRAM";
        case TOKEN_PROJECT: return "PROJECT";
        case TOKEN_SN: return "SN";
        case TOKEN_LBRACE: return "LBRACE";
        case TOKEN_RBRACE: return "RBRACE";
        case TOKEN_COLON: return "COLON";
        case TOKEN_SEMICOLON: return "SEMICOLON";
        case TOKEN_LPAREN: return "LPAREN";
        case TOKEN_RPAREN: return "RPAREN";
        case TOKEN_NUMBER: return "NUMBER";
        case TOKEN_FIELD_KEY: return "FIELD_KEY";
        case TOKEN_NAME: return "NAME";
        case TOKEN_TEXT: return "TEXT";
        case TOKEN_IDENT: return "IDENT";
        case TOKEN_COMMENT: return "COMMENT";
        case TOKEN_EOF: return "EOF";
        case TOKEN_UNKNOWN: return "UNKNOWN";
        default: return "???";
    }
}

void lexer_print_token(Token t) {
    printf("line %3d %-12s '%s'\n",
        t.line, token_type_name(t.type), t.value);
}
