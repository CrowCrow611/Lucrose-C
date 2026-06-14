#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "display_sdl.h"

#define FONT_PATH "/usr/share/fonts/noto/NotoSansMono-Light.ttf"
#define FONT_SIZE 16
#define PAD 24
#define LINE_H 24

typedef struct {
    const char *name;
    const char *key;
    int width;
    int colored;
} Column;

static Column cols[] = {
    {"Item", NULL, 220, 0},
    {"Price", "p", 80, 1},
    {"Count", "c", 70, 0},
    {"Tier", "t", 60, 0},
    {"Hours", "h", 60, 0},
    {"Priority", "pri", 70, 2},
};
static int col_count = sizeof(cols) / sizeof(cols[0]);

static int total_col_width(void) {
    int total = PAD * 2;
    for (int i = 0; i < col_count; i++)
        total += cols[i].width;
    return total;
}

static void draw_text(SDL_Renderer *r, TTF_Font *font, const char *text, int x, int y, SDL_Color color) {
    if (!text || strlen(text)==0) return;
    SDL_Surface *surf = TTF_RenderText_Blended(font, text, color);
    if (!surf) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(r, surf);
    SDL_Rect dst = {x,y, surf->w, surf->h};
    SDL_RenderCopy(r, tex, NULL, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

static void draw_hline(SDL_Renderer *r, int x, int y, int w) {
    SDL_SetRenderDrawColor(r, 60, 60, 80, 255);
    SDL_RenderDrawLine(r, x, y, x + w, y);
}

static void draw_rect_filled(SDL_Renderer *r, int x, int y, int w, int h, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_Rect rect = {x, y, w, h};
    SDL_RenderFillRect(r, &rect);
}

static int draw_program(SDL_Renderer *r, TTF_Font *font, Program *prog, int x, int y) {
    SDL_Color fg     = {220, 220, 220, 255};
    SDL_Color green  = {80,  200, 120, 255};
    SDL_Color yellow = {240, 200, 80,  255};
    SDL_Color cyan   = {80,  200, 220, 255};
    SDL_Color dim    = {120, 120, 140, 255};
    SDL_Color header = {30,  30,  45,  255};
    int W = total_col_width();

    //program name bar
    draw_rect_filled(r, x, y, W, LINE_H, header);
    int cx = x + PAD;
    for (int i = 0; i < col_count; i++) {
        draw_text(r, font, cols[i].name, cx, y + 4, dim);
        cx += cols[i].width;
    }
    y += LINE_H;
    draw_hline(r, x, y, W);
    y += 1;

    for (int i = 0; i < prog->item_count; i++) {
        Item *item = &prog->items[i];

        if (i % 2 == 1) {
            SDL_Color alt = {24, 24, 36, 255};
            draw_rect_filled(r, x, y, W, LINE_H, alt);
        }

        cx = x + PAD;
        for (int j = 0; j < col_count; j++) {
            char val[64] = "-";

            if (cols[j].key == NULL) {
                if (item->is_sn)
                    snprintf(val, sizeof(val), "%s", item->name);
                    else
                        snprintf(val, sizeof(val), "%d. %s", item->number, item->name);
            } else {
                for (int k = 0; k < item->field_count; k++) {
                    if (strcmp(item->fields[k].key, cols[j].key) == 0) {
                        strncpy(val, item->fields[k].value, sizeof(val) - 1);
                        break;
                    }
                }
            }

            SDL_Color color = cols[j].colored == 1 ? green : cols[j].colored == 2 ? yellow : fg;
            draw_text(r, font, val, cx, y + 4, color);
            cx += cols[j].width;
        }
        y += LINE_H;
    }

    draw_hline(r, x, y, W);
    y += 1;

    double total_price = 0;
    int total_count = 0;
    int item_count = prog->item_count;
    char most_expensive[MAX_NAME_LEN] = "-";
    double most_expensive_price = -1;
    char top_priority[MAX_NAME_LEN] = "-";
    int top_priority_val = 999;

    for (int i = 0; i < prog->item_count; i++) {
        Item *item = &prog->items[i];
        double price = 0; int count = 1; int pri = 0;
        for (int k = 0; k < item->field_count; k++) {
            Field *f = &item->fields[k];
            if (strcmp(f->key, "p") == 0) price = atof(f->value);
            if (strcmp(f->key, "c") == 0) count = atof(f->value);
            if (strcmp(f->key, "pri") == 0) pri = atof(f->value);
        }
        total_price += price * count;
        total_count += count;
        if (price > most_expensive_price) {
            most_expensive_price = price;
            strncpy(most_expensive, item->name, MAX_NAME_LEN - 1);
        }
        if (pri > 0 && pri < top_priority_val) {
            top_priority_val = pri;
            strncpy(top_priority, item->name, MAX_NAME_LEN - 1);
        }
    }

    char buf[64];
    cx = x + PAD;

    snprintf(buf, sizeof(buf), "%.0f (count: %d)", total_price, total_count);
    draw_text(r, font, "Total", cx, y + 4, dim);
    draw_text(r, font, buf, cx + cols[0].width, y + 4, green);
    y += LINE_H;

    if (item_count > 0) {
        snprintf(buf, sizeof(buf), "%.0f", total_price / total_count);
        draw_text(r, font, "Average price", cx, y + 4, dim);
        draw_text(r, font, buf, cx + cols[0]. width, y + 4, green);
        y += LINE_H;
    }

    draw_text(r, font, "Most expensive", cx, y + 4, dim);
    draw_text(r, font, most_expensive, cx + cols[0].width, y + 4, fg);
    y += LINE_H;

    if (top_priority_val < 999) {
        draw_text(r, font, "Top priority", cx, y + 4, dim);
        draw_text(r, font, top_priority, cx + cols[0].width, y + 4, fg);
        y += LINE_H;
    }

    y += PAD;
    return y;
} 
void display_sdl(LCRFile *file) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        return;
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init error: %s\n", TTF_GetError());
        SDL_Quit();
        return;
    }
    TTF_Font *font = TTF_OpenFont(FONT_PATH, FONT_SIZE);
    if (!font) {
        fprintf(stderr, "TTF_OpenFont error: %s\n", TTF_GetError());
        TTF_Quit(); SDL_Quit();
        return;
    }
    int W = total_col_width();
    int H = 600;

    SDL_Window *win = SDL_CreateWindow("LCR Viewer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        W, H, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    
    SDL_Color dim = {120, 120, 140, 255};
    int running = 1;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = 0;
        }

        SDL_SetRenderDrawColor(ren, 18, 18, 24, 255);
        SDL_RenderClear(ren);

        int y = PAD;
        for (int i = 0; i < file->program_count; i++)
            y = draw_program(ren, font, &file->programs[i], PAD, y);

        char datefmt[64];
        snprintf(datefmt, sizeof(datefmt),
            "Date format: %s", file->date_format);
        draw_text(ren, font, datefmt, PAD, y, dim);

        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    TTF_CloseFont(font);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    TTF_Quit();
    SDL_Quit();
}