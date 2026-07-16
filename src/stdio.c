#include "stdio.h"
#include "io.h"

int vga_index = 0;
Uint8 current_color = 0x0F;
static Uint8 color_stack[16];
static int color_stack_ptr = 0;

static volatile char last_key_char = 0;
static volatile int key_pressed = 0;

struct idt_entry {
    unsigned short low_offset;
    unsigned short selector;
    unsigned char ist;
    unsigned char attributes;
    unsigned short mid_offset;
    unsigned int high_offset;
    unsigned int reserved;
} __attribute__((packed));

struct idt_ptr {
    unsigned short limit;
    unsigned long base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr idtp;

extern void idt_load(unsigned long ptr);
extern void irq1_handler();

static void push_color() {
    if (color_stack_ptr < 16) {
        color_stack[color_stack_ptr++] = current_color;
    }
}

static void pop_color() {
    if (color_stack_ptr > 0) {
        current_color = color_stack[--color_stack_ptr];
    }
}

static void scroll() {
    char *video_memory = (char *)0xb8000;
    if (vga_index >= 80 * 25 * 2) {
        for (int i = 0; i < 80 * 24 * 2; i++) {
            video_memory[i] = video_memory[i + 160];
        }
        for (int i = 80 * 24 * 2; i < 80 * 25 * 2; i += 2) {
            video_memory[i] = ' ';
            video_memory[i + 1] = 0x07;
        }
        vga_index -= 160;
    }
}

void init_screen() {
    char *video_memory = (char *)0xb8000;
    for (int j = 0; j < 80 * 25 * 2; j += 2) {
        video_memory[j] = ' ';
        video_memory[j+1] = 0x07;
    }
    vga_index = 0;
    toggle_cursor(1);
    update_cursor();
}

static void idt_set_gate(unsigned char num, unsigned long base, unsigned short sel, unsigned char flags) {
    idt[num].low_offset = (unsigned short)(base & 0xFFFF);
    idt[num].mid_offset = (unsigned short)((base >> 16) & 0xFFFF);
    idt[num].high_offset = (unsigned int)((base >> 32) & 0xFFFFFFFF);
    idt[num].selector = sel;
    idt[num].ist = 0;
    idt[num].attributes = flags;
    idt[num].reserved = 0;
}

void init_interrupts() {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20);
    outb(0xA1, 0x28);
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    outb(0x21, 0xFD);
    outb(0xA1, 0xFF);

    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base = (unsigned long)&idt;

    for(int i = 0; i < 256; i++) {
        idt_set_gate(i, 0, 0, 0);
    }

    idt_set_gate(33, (unsigned long)irq1_handler, 0x08, 0x8E);
    idt_load((unsigned long)&idtp);
}

void keyboard_handler() {
    static const char scancode_table[128] = {
        0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
        '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
        0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
        '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
    };

    unsigned char scancode = inb(0x60);
    outb(0x20, 0x20);

    if (!(scancode & 0x80)) {
        char c = scancode_table[scancode];
        if (c != 0) {
            last_key_char = c;
            key_pressed = 1;
        }
    }
}

void toggle_cursor(int enable) {
    if (enable) {
        outb(0x3D4, 0x0A);
        outb(0x3D5, 0x00);
        outb(0x3D4, 0x0B);
        outb(0x3D5, 0x0F);
    } else {
        outb(0x3D4, 0x0A);
        outb(0x3D5, 0x20);
    }
}

void update_cursor() {
    int cursor_pos = vga_index / 2;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (unsigned char) (cursor_pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (unsigned char) ((cursor_pos >> 8) & 0xFF));
}

void set_text_color(Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    if (a < 128) {
        current_color = 0x00;
        return;
    }
    Uint8 target_r = (r > 128) ? 1 : 0;
    Uint8 target_g = (g > 128) ? 1 : 0;
    Uint8 target_b = (b > 128) ? 1 : 0;
    Uint8 intensity = ((r > 192) || (g > 192) || (b > 192)) ? 1 : 0;

    Uint8 vga_fg = (target_r << 2) | (target_g << 1) | target_b;
    if (intensity && vga_fg != 0) vga_fg |= 0x08;
    else if (intensity && vga_fg == 0) vga_fg = 0x08;

    current_color = (current_color & 0xF0) | vga_fg;
}

void set_bg_color(Uint8 r, Uint8 g, Uint8 b) {
    Uint8 target_r = (r > 128) ? 1 : 0;
    Uint8 target_g = (g > 128) ? 1 : 0;
    Uint8 target_b = (b > 128) ? 1 : 0;
    Uint8 vga_bg = (target_r << 2) | (target_g << 1) | target_b;
    current_color = (current_color & 0x0F) | (vga_bg << 4);
}

void print(const char *str) {
    char *video_memory = (char *)0xb8000;
    int i = 0;
    while (str[i] != '\0') {
        scroll();
        if (str[i] == '\n') {
            vga_index = ((vga_index / 160) + 1) * 160;
        } else {
            video_memory[vga_index] = str[i];
            video_memory[vga_index + 1] = current_color;
            vga_index += 2;
        }
        i++;
    }
    scroll();
    update_cursor();
}

static void parse_format_tags(const char *format, int *i, __builtin_va_list *args) {
    char *video_memory = (char *)0xb8000;
    scroll();
    if (format[*i] == '%') {
        (*i)++;
        if (format[*i] == '\0') return;
        if (format[*i] == 's') {
            print(__builtin_va_arg(*args, const char *));
        } else if (format[*i] == 'c') {
            char buf[2] = {(char)__builtin_va_arg(*args, int), '\0'};
            print(buf);
        } else if (format[*i] == 'd' || format[*i] == 'i') {
            int n = __builtin_va_arg(*args, int);
            char buf[32];
            int idx = 0;
            if (n == 0) buf[idx++] = '0';
            else {
                if (n < 0) { print("-"); n = -n; }
                char temp[32];
                int t_idx = 0;
                while (n > 0) { temp[t_idx++] = (n % 10) + '0'; n /= 10; }
                while (t_idx > 0) buf[idx++] = temp[--t_idx];
            }
            buf[idx] = '\0';
            print(buf);
        } else if (format[*i] == '%') {
            print("%");
        }
    } else if (format[*i] == '\\') {
        (*i)++;
        if (format[*i] == '\0') return;
        if (format[*i] == 'r') { push_color(); set_text_color(255, 0, 0, 255); }
        else if (format[*i] == 'g') { push_color(); set_text_color(0, 255, 0, 255); }
        else if (format[*i] == 'b') { push_color(); set_text_color(0, 0, 255, 255); }
        else if (format[*i] == 'y') { push_color(); set_text_color(255, 255, 0, 255); }
        else if (format[*i] == 'c') { push_color(); set_text_color(0, 255, 255, 255); }
        else if (format[*i] == 'p') { push_color(); set_text_color(255, 0, 255, 255); }
        else if (format[*i] == 'w') { push_color(); set_text_color(255, 255, 255, 255); }
        else if (format[*i] == 'k') { push_color(); set_text_color(0, 0, 0, 255); }
        else if (format[*i] == 'R' || format[*i] == 'G' || format[*i] == 'B' || 
                 format[*i] == 'Y' || format[*i] == 'C' || format[*i] == 'P' || 
                 format[*i] == 'W' || format[*i] == 'K') { pop_color(); }
        else {
            video_memory[vga_index] = format[*i];
            video_memory[vga_index + 1] = current_color;
            vga_index += 2;
        }
    } else if (format[*i] == '\n') {
        vga_index = ((vga_index / 160) + 1) * 160;
    } else {
        video_memory[vga_index] = format[*i];
        video_memory[vga_index + 1] = current_color;
        vga_index += 2;
    }
    scroll();
}

void print_color_format(const char *format, ...) {
    __builtin_va_list args;
    __builtin_va_start(args, format);
    int i = 0;
    while (format[i] != '\0') {
        parse_format_tags(format, &i, &args);
        i++;
    }
    __builtin_va_end(args);
    update_cursor();
}

void input(char *dest, const char *format, ...) {
    __builtin_va_list args;
    __builtin_va_start(args, format);
    int i = 0;
    while (format[i] != '\0') {
        parse_format_tags(format, &i, &args);
        i++;
    }
    __builtin_va_end(args);
    update_cursor();

    char *video_memory = (char *)0xb8000;
    int dest_idx = 0;
    int start_vga_index = vga_index;

    while (1) {
        __asm__ volatile("hlt"); // Halts execution to save host CPU until interrupt triggers!

        if (key_pressed) {
            char c = last_key_char;
            key_pressed = 0;

            if (c == '\n') {
                dest[dest_idx] = '\0';
                print("\n");
                break;
            } else if (c == '\b') {
                if (vga_index > start_vga_index) {
                    vga_index -= 2;
                    video_memory[vga_index] = ' ';
                    video_memory[vga_index + 1] = current_color;
                    dest_idx--;
                    update_cursor();
                }
            } else {
                if (dest_idx < 123) {
                    char str_buf[2] = {c, '\0'};
                    print(str_buf);
                    dest[dest_idx++] = c;
                }
            }
        }
    }
}

int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}