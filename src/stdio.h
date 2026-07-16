#ifndef STDIO_H
#define STDIO_H

typedef unsigned char Uint8;

void init_screen();
void init_interrupts();
void toggle_cursor(int enable);
void update_cursor();
void set_text_color(Uint8 r, Uint8 g, Uint8 b, Uint8 a);
void set_bg_color(Uint8 r, Uint8 g, Uint8 b);
void print(const char *str);
void print_color_format(const char *format, ...);
void input(char *dest, const char *format, ...);
int strcmp(const char *s1, const char *s2);

#endif