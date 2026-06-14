#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "parser.h"
#include "display.h"
#include <string.h>
#include "display_sdl.h"

static char *read_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "error: cannot open '%s'\n", path);
        exit(1);
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char *buf = malloc(size + 1);
    if (!buf) {
        fprintf(stderr, "error: out of memory\n");
        exit(1);
    } 
    fread(buf, 1, size, f);
    buf[size] = '\0';
    fclose(f);
    return buf;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "usage: lcr <file.lcr>\n");
        return 1;
    }

    char *source = read_file(argv[1]);
    LCRFile *file = malloc(sizeof(LCRFile));
    if (!file) {
        fprintf(stderr, "error: out of memory\n");
        return 1;
    }
    parse(source, file);
    error_print(&file->errors);
    if (error_has_fatal(&file->errors)) {
        free(file);
        free(source);
        return 1;
    }
    if (strcmp(file->style, "fancy") == 0) {
        display_sdl(file);
    } else {
        display(file);
    }
    
    free(file);
    free(source);
    return 0;
}