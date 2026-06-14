#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "display.h"

#define RESET "\033[0m"
#define BOLD "\033[1m"
#define CYAN "\033[36m"
#define YELLOW "\033[33m"
#define GREEN "\033[32m"
#define DIM "\033[2m"

#define MIN_WIDTH 58

static const char *field_name(const char *key) {
    if (strcmp(key, "p") == 0) return "Price";
    if (strcmp(key, "c") == 0) return "Count";
    if (strcmp(key, "t") == 0) return "Tier";
    if (strcmp(key, "h") == 0) return "Hours";
    if (strcmp(key, "note") == 0) return "Note";
    if (strcmp(key, "date") == 0) return "Date";
    if (strcmp(key, "pri") == 0) return "Priority";
    return key;
}

static void print_top(int W) {
    printf("+");
    for (int i = 0; i < W - 2; i++) printf("-");
    printf("+\n");
}

static void print_divider(int W) {
    printf("+");
    for (int i = 0; i < W - 2; i++) printf("-");
    printf("+\n");
}

static void print_bottom(int W) {
    printf("+");
    for (int i = 0; i < W -2; i++) printf("-");
    printf("+\n");
}

static void print_row(int W, const char *left, const char *right) {
    int len = printf("|| %s%s%s", BOLD, left, RESET);

    int visible_len = 3 + strlen(left);
    if (right && strlen(right) > 0) {
        printf("    %s%s%s", GREEN, right, RESET);
        visible_len += 4 + strlen(right);
    }
    int pad = W - visible_len - 2;
    for (int i = 0; i < pad; i++) printf(" ");
    printf("|\n");
    (void)len;
}

static void print_header_row(int W) {
    int name_w = W - 38;
    printf("|| ");
    printf("%-*s", name_w, "Item");
    printf("%-8s", "Price");
    printf("%-8s", "Count");
    printf("%-6s", "Tier");
    printf("%-6s", "Hours");
    printf("%-5s ", "Priority");
    printf("|\n");
}

static void print_item_row(int W, Item *item) {
    char price[32] = "-";
    char count[32] = "-";
    char tier[32] = "-";
    char hours[32] = "-";
    char priority[32] = "-";

    for (int i = 0; i < item->field_count; i++) {
        Field *f = &item->fields[i];
        if (strcmp(f->key, "p") ==0) strncpy(price, f->value, 31);
        if (strcmp(f->key, "c") ==0) strncpy(count, f->value, 31);
        if (strcmp(f->key, "t") ==0) strncpy(tier, f->value, 31);
        if (strcmp(f->key, "h") ==0) strncpy(hours, f->value, 31);
        if (strcmp(f->key, "pri") ==0) strncpy(priority, f->value, 31);
    }

    char name[MAX_NAME_LEN + 8];
    if (item->is_sn)
        snprintf(name, sizeof(name), "%s", item->name);
    else
        snprintf(name, sizeof(name), "%d. %s", item->number, item->name);
    
    int name_w = W - 38;
    printf("|| ");
    printf("%-*s", name_w, name);
    printf("%s%-8s%s", GREEN, price, RESET);
    printf("%-8s", count);
    printf("%-6s", tier);
    printf("%-6s", hours);
    printf("%s%-5s%s", YELLOW, priority, RESET);
    printf("|\n");
}

static void print_note_row(int W, const char *note) {
    printf("|| %sNote:%s %-*.*s|\n",
        DIM, RESET,
        W - 10,
        W - 10,
        note);
}

static void print_project(int W, Project *proj) {
    printf("|| %-*s|\n", W - 4, "");
    printf("|| %s✦ %-*s%s|\n", CYAN, W - 7, proj->name, RESET);
    for (int i = 0; i < proj->line_count; i++) {
        printf("|| %s%-*s%s|\n", DIM, W - 5, proj->lines[i], RESET);
    }
}

static void print_summary(int W, Program *prog) {
    double total_price = 0;
    int total_count = 0;
    int item_count = 0;
    char most_expensive[MAX_NAME_LEN] = "-";
    double most_expensive_price = -1;
    char top_priority[MAX_NAME_LEN] = "-";
    int top_priority_val = 999;

    for (int i = 0; i < prog->item_count; i++) {
        Item *item = &prog->items[i];
        double price = 0;
        int count = 1;
        int pri = 0;

        for (int j = 0; j < item->field_count; j++) {
            Field *f = &item->fields[j];
            if (strcmp(f->key, "p") == 0) price = atof(f->value);
            if (strcmp(f->key, "c") == 0) count = atof(f->value);
            if (strcmp(f->key, "pri") == 0) pri = atof(f->value);
        }

        total_price += price * count;
        total_count += count;
        item_count++;

        if (price > most_expensive_price) {
            most_expensive_price = price;
            strncpy(most_expensive, item->name, MAX_NAME_LEN - 1);
        }
        if (pri > 0 && pri < top_priority_val) {
            top_priority_val = pri;
            strncpy(top_priority, item->name, MAX_NAME_LEN - 1);
        }
    }

    print_divider(W);

    //total
    char buf[64];
    snprintf(buf, sizeof(buf), "%.0f", total_price);
    int total_len = strlen(buf);
    int count_digits = total_count > 99 ? 3 : total_count > 9 ? 2 : 1;
    int total_used = 3 + 24 + total_len + 10 + count_digits;
    printf("|| %-24s%s%s%s (count: %d)%-*s|\n",
        "Total",
        GREEN, buf, RESET,
        total_count,
        W - 3 - 24 - total_len - 10 - count_digits - 1, "");

    // avg
    if (item_count > 0) {
        snprintf(buf, sizeof(buf), "%.0f", total_price / item_count);
        int avg_len = strlen(buf);
        int avg_used = 3 + 24 + avg_len;
        printf("|| %-24s%s%s%s%-*s|\n",
            "Average price",
            GREEN, buf, RESET,
            W - 3 - 24 - avg_len - 1, "");
    }

    // most expensive 
    printf("|| %-24s%-*.*s|\n",
        "Most expensive",
        W - 3 - 24 - 1, W - 3 - 24 - 1, most_expensive);

    // top priority
    if (top_priority_val < 999) {
        printf("|| %-24s%-*.*s|\n",
            "Top priority",
            W - 3 - 24 - 1, W - 3 - 24 - 1, top_priority);
    } 
}

void display(LCRFile *file) {
    printf("\n");

    for (int i = 0; i < file->program_count; i++) {
        Program *prog = &file->programs[i];

        int W = file->width;
        if (W == 0) {
            W = MIN_WIDTH;
            for (int j = 0; j < prog->item_count; j++) {
                char name[MAX_NAME_LEN + 8];
                if (prog->items[j].is_sn)
                    snprintf(name, sizeof(name), "%s", prog->items[j].name);
                else
                    snprintf(name, sizeof(name), "%d. %s",
                        prog->items[j].number, prog->items[j].name);
                int needed = (int)strlen(name) + 37;
                if (needed > W) W = needed;
            }
            int pname = (int)strlen(prog->name) + 4;
            if (pname > W) W = pname;
        }

        print_top(W);
        print_row(W, prog->name, "");
        print_divider(W);

        print_header_row(W);
        print_divider(W);

        for (int j = 0; j < prog->item_count; j++) {
            Item *item = &prog->items[j];
            print_item_row(W, item);

            for (int k = 0; k < item->field_count; k++) {
                if (strcmp(item->fields[k].key, "note") == 0) {
                    print_note_row(W, item->fields[k].value);
                }
            }
        }

        for (int j = 0; j < prog->project_count; j++) {
            print_project(W, &prog->projects[j]);
        }

        if (prog->item_count > 0) {
            print_summary(W, prog);
        }

        print_bottom(W);
        printf("\n");
    }

    printf("%sDate format: %s%s\n\n", DIM, file->date_format, RESET);
}

