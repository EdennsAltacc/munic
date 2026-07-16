#include "stdio.h"

void kernel_main() __attribute__((section(".text.kernel_main")));

void kernel_main() {
    init_screen();
    init_interrupts();
    
    set_text_color(255, 255, 255, 255);
    set_bg_color(0, 0, 0);

    print_color_format(" .___  __ %.  __    __  .__   __.  __    ______ \n");
    print_color_format(" |   \\/   | |  |  |  | |  \\ |  | |  |  /      |\n");
    print_color_format(" |  \\  /  | |  |  |  | |   \\|  | |  | |  ,----'\n");
    print_color_format(" |  |\\/|  | |  |  |  | |  . `  | |  | |  |     \n");
    print_color_format(" |  |  |  | |  `--'  | |  |\\   | |  | |  `----.\n");
    print_color_format(" |__|  |__|  \\______/  |__| \\__| |__|  \\______|\n");
    print_color_format("\n");
    print_color_format("\\wMunic Unix v1.0.0\\W\n");

    while (1) {
        char command[124];
        input(command, "munic$ ");

        if (strcmp(command, "clear") == 0) {
            init_screen();
        } else if (strcmp(command, "help") == 0) {
            print("Commands: help, clear, uname\n");
        } else if (strcmp(command, "uname") == 0) {
            print("Munic Kernel 1.0.0 x86_64\n");
        } else if (strcmp(command, "") == 0) {
            continue;
        } else {
            print_color_format("munic: command not found: %s\n", command);
        }
    }
}