#ifndef LEXER_H
#define LEXER_H

#define MAX_TOKEN_LEN 512

typedef enum {

    TOKEN_LET,
    TOKEN_PROGRAM,
    TOKEN_PROJECT,
    TOKEN_SN,

    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_COLON,
    TOKEN_SEMICOLON,
    TOKEN_LPAREN,
    TOKEN_RPAREN,

    TOKEN_NUMBER,
    TOKEN_FIELD_KEY,
    TOKEN_NAME,
    TOKEN_TEXT,
    TOKEN_IDENT,

    TOKEN_COMMENT,
    TOKEN_EOF,
    TOKEN_UNKNOWN
} TokenType;

typedef struct {
    TokenType type;
    char value[MAX_TOKEN_LEN];
    int line;
} Token;

typedef struct {
    const char *source;
    int pos;
    int line;
    int length;
} Lexer;

// public api
Lexer lexer_init(const char *source);
Token lexer_next_token(Lexer *lexer);
void lexer_print_token(Token token);
const char *token_type_name(TokenType type);

#endif
