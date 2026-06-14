#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "error.h"

#define MAX_FIELDS 32
#define MAX_ITEMS 64
#define MAX_PROGRAMS 16
#define MAX_LINES 64
#define MAX_NAME_LEN 256

typedef struct {
    char key[32];
    char value[MAX_TOKEN_LEN];
} Field;

typedef struct {
    char name[MAX_NAME_LEN];
    char lines[MAX_LINES][MAX_TOKEN_LEN];
    int line_count;
} Project;

typedef struct {
    char name[MAX_NAME_LEN];
    int number;
    int is_sn;
    Field fields[MAX_FIELDS];
    int field_count;
} Item;

typedef struct {
    char name[MAX_NAME_LEN];
    Item items[MAX_ITEMS];
    int item_count;
    Project projects[MAX_ITEMS];
    int project_count;
} Program;

typedef struct {
    char date_format[32];
    char style[16];
    int width;
    Program programs[MAX_PROGRAMS];
    int program_count;
    ErrorList errors;
} LCRFile;

void parse(const char *source, LCRFile *file);
void print_ast(LCRFile *file);

#endif 
