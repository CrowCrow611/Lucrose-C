#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "parser.h"

typedef struct {
    Lexer lexer;
    Token current;
    Token previous;
    ErrorList *errors;
} Parser;

static void advance(Parser *p) {
    p->previous = p->current;
    p->current = lexer_next_token(&p->lexer);
}

static int check(Parser *p, TokenType type) {
    return p->current.type == type;
}

static int match(Parser *p, TokenType type) {
    if (check(p, type)) {
        advance(p);
        return 1;
    }
    return 0;
}

static void expect(Parser *p, TokenType type, const char *msg) {
    if (!check(p, type)) {
        char buf[256];
        snprintf(buf, sizeof(buf), "%s, got '%s'", msg, p->current.value);
        error_add(p->errors, ERR_SYNTAX, p->current.line, buf,
                "check your syntax near this line");
        return;
    }
    advance(p);
}

static void parse_name(Parser *p, char *out, int max) {
    out[0] = '\0';
    int first = 1;
    int start_line = p->current.line;
    while (!check(p, TOKEN_COLON) && 
            !check(p, TOKEN_EOF)) {

        if (p->current.line > start_line) {
            error_add(p->errors, ERR_MISSING_COLON,
                start_line, 
                "missing ':' after item name",
                "add ':' at the end of the item name, e.g. {1} Item name:");
                return;
        }
        if (!first) strncat(out, " ", max - strlen(out) - 1);
        strncat(out, p->current.value, max - strlen(out) - 1);
        first = 0;
        advance(p);
    }
    expect(p, TOKEN_COLON, "expected ':' after the item name");
}

static Field parse_field(Parser *p) {
    Field f;
    f.key[0] = '\0';
    f.value[0] = '\0';

    strncat(f.key, p->previous.value, sizeof(f.key) - 1);

    char val[MAX_TOKEN_LEN] = {0};
    int first = 1;
    while (!check(p, TOKEN_SEMICOLON) &&
          !check(p, TOKEN_EOF)) {
        if (!first) strncat(val, " ", sizeof(val) - strlen(val) - 1);
        strncat(val, p->current.value, sizeof(val) - strlen(val) - 1);
        first = 0;
        advance(p); 
    }
    expect(p, TOKEN_SEMICOLON, "expected ':' after field value");
    strncpy(f.value, val, sizeof(f.value) - 1);

    if (strcmp(f.key, "p") == 0 || strcmp(f.key, "c") == 0) {
        int valid = 1;
        for (int i = 0; i < (int)strlen(f.value); i++) {
            if (!isdigit(f.value[i]) && f.value[i] != '.' && f.value[i] != '-') {
                valid = 0;
                break;
            }
        }
        if (!valid) {
            error_add(p->errors, ERR_INVALID_VALUE, p->previous.line,
                "price or count must be a number",
                "use a numeric value like (p) 1000;");
        }

        if (strcmp(f.key, "p") == 0 && atof(f.value) == 0) {
            error_add(p->errors, ERR_INVALID_VALUE, p->previous.line,
                "price is 0",
                "did you mean to set a price? use (p) 1000;");
        }
        if (strcmp(f.key, "c") == 0 && atoi(f.value) <= 0) {
            error_add(p->errors, ERR_INVALID_VALUE, p->previous.line,
                "count must be greater then 0",
                "use (c) 1; or higher");
        }
    }
    return f;
}

static Item parse_item_sn(Parser *p) {
    Item item;
    memset(&item, 0, sizeof(Item));
    item.is_sn = 1;
    item.number = 0;

    parse_name(p, item.name, MAX_NAME_LEN);

    while (!check(p, TOKEN_SN) &&
           !check(p, TOKEN_LBRACE) &&
           !check(p, TOKEN_PROJECT) &&
            !check(p, TOKEN_PROGRAM) &&
            !check(p, TOKEN_EOF)) {
        if (match(p, TOKEN_FIELD_KEY)) {
            if (item.field_count < MAX_FIELDS) {
                item.fields[item.field_count++] = parse_field(p);
            }
        } else {
            advance(p);
        }
    }
    return item; 
}

static Item parse_item_numbered(Parser *p) {
    Item item;
    memset(&item, 0, sizeof(Item));
    item.is_sn = 0;

    item.number = atoi(p->current.value);
    advance(p);
    expect(p, TOKEN_RBRACE, "expected '}' after item number");

    parse_name(p, item.name, MAX_NAME_LEN);
    if (strlen(item.name) == 0) {
        error_add(p->errors, ERR_MISSING_NAME, p->current.line,
            "item has no name",
            "add a name before the ':'");
    }

    while (!check(p, TOKEN_SN) &&
            !check(p, TOKEN_LBRACE) &&
            !check(p, TOKEN_PROJECT) &&
            !check(p, TOKEN_PROGRAM) && 
            !check(p, TOKEN_EOF)) {
        if (match(p, TOKEN_FIELD_KEY)) {
            if (item.field_count < MAX_FIELDS) {
                item.fields[item.field_count++] = parse_field(p);
            }
        } else {
            advance(p);
        }
    }
    return item;
}

static Project parse_project(Parser *p) {
    Project proj;
    memset(&proj, 0, sizeof(Project));

    parse_name(p, proj.name, MAX_NAME_LEN);

    while (!check(p, TOKEN_PROJECT) &&
            !check(p, TOKEN_PROGRAM) &&
            !check(p, TOKEN_SN) &&
            !check(p, TOKEN_LBRACE) &&
            !check(p, TOKEN_EOF)) {
        if (proj.line_count < MAX_LINES) {

            char line[MAX_TOKEN_LEN] = {0};
            int first = 1;
            int cur_line = p->current.line;
            while (p->current.line == cur_line &&
                    !check(p, TOKEN_EOF)) {
                if (!first) strncat(line, " ",
                    sizeof(line) - strlen(line) - 1);
                strncat(line, p->current.value,
                    sizeof(line) - strlen(line) - 1);
                first = 0;
                advance(p);
            }
            if (strlen(line) > 0) {
                strncpy(proj.lines[proj.line_count++],
                    line, MAX_TOKEN_LEN - 1);
            }
        } else {
            advance(p);
        }
    }
    return proj;
}

static Program parse_program(Parser *p) {
    Program prog;
    memset(&prog, 0, sizeof(Program));
    strncpy(prog.name, p->current.value, MAX_NAME_LEN - 1);
    advance(p);
    while (!check(p, TOKEN_PROGRAM) && !check(p, TOKEN_EOF)) {
        if (match(p, TOKEN_SN)) {
            if (prog.item_count < MAX_ITEMS)
                prog.items[prog.item_count++] = parse_item_sn(p);
        } else if (check(p, TOKEN_LBRACE)) {
            advance(p);
            int item_line = p->current.line;
            if (prog.item_count < MAX_ITEMS) {
                prog.items[prog.item_count++] = parse_item_numbered(p);
                Item *new_item = &prog.items[prog.item_count - 1];
                for (int i = 0; i < prog.item_count - 1; i++) {
                    if (!prog.items[i].is_sn && 
                        prog.items[i].number == new_item->number) {
                            char buf[256];
                            snprintf(buf, sizeof(buf), 
                                "duplicate item number {%d} in program '%s'",
                                new_item->number, prog.name);
                            error_add(p->errors, ERR_DUPLICATE_NUMBER, item_line, buf,
                                      "each item must have a unique number");
                            break;
                        }
                    }
                }
        } else if (match(p, TOKEN_PROJECT)) {
            if (prog.project_count < MAX_ITEMS)
                prog.projects[prog.project_count++] = parse_project(p);
        } else {
            advance(p);
        }
    }
    if (prog.item_count == 0 && prog.project_count == 0) {
        error_add(p->errors, ERR_EMPTY_PROGRAM, p->current.line,
            "program has no items or projects",
            "add at least one item to the program");
    }


    return prog;
}

void parse(const char *source, LCRFile *file) {
    memset(file, 0, sizeof(LCRFile));
    strncpy(file->date_format, "YYYY-MM-DD", sizeof(file->date_format) - 1);
    file->width = 0;
    strncpy(file->style, "minimal", sizeof(file->style) - 1);

    Parser p;
    p.lexer = lexer_init(source);
    p.current = lexer_next_token(&p.lexer);
    p.errors = &file->errors;

while (!check(&p, TOKEN_EOF)) {
        if (match(&p, TOKEN_LET)) {
            if (strcmp(p.current.value, "width") == 0) {
                advance(&p);
                file->width = atoi(p.current.value);
                advance(&p);
                match(&p, TOKEN_SEMICOLON);
            } else if (strcmp(p.current.value, "date") == 0) {
                advance(&p);
                char val[32] = {0};
                while (!check(&p, TOKEN_SEMICOLON) && !check(&p, TOKEN_EOF)) {
                    strncat(val, p.current.value, sizeof(val) - strlen(val) - 1);
                    advance(&p);
                }
                strncpy(file->date_format, val, sizeof(file->date_format) - 1);
                match(&p, TOKEN_SEMICOLON);
            } else if (strcmp(p.current.value, "style") == 0) {
                advance(&p);
                strncpy(file->style, p.current.value, sizeof(file->style) - 1);
                advance(&p);
                match(&p, TOKEN_SEMICOLON);
            } else {
                advance(&p);
            }
        } else if (match(&p, TOKEN_PROGRAM)) {
            if (file->program_count < MAX_PROGRAMS)
                file->programs[file->program_count++] = parse_program(&p);
        } else {
            advance(&p);
        }
    }
}



void print_ast(LCRFile *file) {
    printf("\n── Parsed AST ──────────────────────────────────\n");
    printf("date fomrat: %s\n\n", file->date_format);

    for (int i = 0; i < file->program_count; i++) {
        Program *prog = &file->programs[i];
        printf("program: %s\n", prog->name);

        for (int j = 0; j < prog->item_count; j++) {
            Item *item = &prog->items[j];
            if (item->is_sn)
                printf( "   SN. %s\n", item->name);
            else 
                printf("    {%d} %s\n", item->number, item->name);
            for (int k = 0; k < item->field_count; k++)
                printf("    (%s) %s\n",
                    item->fields[k].key,
                    item->fields[k].value);
        }
        for (int j = 0; j < prog->project_count; j++) {
            Project *proj = &prog->projects[j];
            printf(" project: %s\n", proj->name);
            for (int k = 0; k < proj->line_count; k++)
                printf("    %s\n", proj->lines[k]);
        }

        printf("\n");
    }
}
