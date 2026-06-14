#ifndef ERROR_H
#define ERROR_H

typedef enum {
    ERR_NONE,
    ERR_SYNTAX,
    ERR_MISSING_COLON,
    ERR_MISSING_SEMICOLON,
    ERR_MISSING_NAME,
    ERR_INVALID_VALUE,
    ERR_DUPLICATE_NUMBER,
    ERR_UNKNOWN_KEY,
    ERR_EMPTY_PROGRAM,
    ERR_UNEXPECTED_TOKEN,
} ErrorType;

typedef struct {
    ErrorType type;
    int line;
    char message[256];
    char hint[256];
} LCRError;

typedef struct {
    LCRError errors[64];
    int count;
    int has_fatal;
} ErrorList;

void error_add(ErrorList *el, ErrorType type, int line, const char *message, const char *hint);
void error_print(ErrorList *el);
int error_has_fatal(ErrorList *el);

#endif