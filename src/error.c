#include <stdio.h>
#include <string.h>
#include "error.h"

#define RESET "\033[0m"
#define BOLD "\033[1m"
#define RED "\033[31m"
#define YELLOW "\033[33m"
#define CYAN "\033[36m"
#define DIM "\033[2m"

void error_add(ErrorList *el, ErrorType type, int line, const char *message, const char *hint) {
    if (el->count >= 64) return;
    LCRError *e = &el->errors[el->count++];
    e->type = type;
    e->line = line;
    strncpy(e->message, message, 255);
    strncpy(e->hint, hint, 255);

    if (type == ERR_SYNTAX || 
        type == ERR_MISSING_COLON ||
        type == ERR_UNEXPECTED_TOKEN) {
            el->has_fatal = 1;
        }
}

void error_print(ErrorList *el) {
    if (el->count == 0) return;

    for (int i = 0; i < el->count; i++) {
        LCRError *e = &el->errors[i];

        int is_fatal = (e->type == ERR_SYNTAX ||
                        e ->type == ERR_MISSING_COLON ||
                        e->type == ERR_UNEXPECTED_TOKEN);
        
        if (is_fatal) {
            printf("%s%serror%s", BOLD, RED, RESET);
        } else {
            printf("%s%swarning%s", BOLD, YELLOW, RESET);
        }

        printf("%s[line %d]%s %s%s%s\n",
            DIM, e->line, RESET,
            BOLD, e->message, RESET);

        if (strlen(e->hint) > 0) {
            printf(" %s--> hint:%s %s\n",
                CYAN, RESET, e->hint);
        }
        printf("\n");
    }

    int errors = 0, warnings = 0;
    for (int i = 0; i < el->count; i++) {
        LCRError *e = &el->errors[i];
        if (e->type == ERR_SYNTAX ||
            e->type == ERR_MISSING_COLON ||
            e->type == ERR_UNEXPECTED_TOKEN)
            errors++;
        else
            warnings++;
    }

    if (errors > 0)
        printf("%s%s%d error(s)%s", BOLD, RED, errors, RESET);
    if (errors > 0 && warnings > 0)
        printf(", ");
    if (warnings > 0)
        printf("%s%s%d warning(s)%s", BOLD, YELLOW, warnings, RESET);
    if (errors > 0 || warnings > 0)
        printf( "found\n\n");
}

int error_has_fatal(ErrorList *el) {
    return el->has_fatal;
}