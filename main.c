#include "safebox.h"

void show_banner(void) {
    printf(COLOR_CYAN COLOR_BOLD);
    printf("╔════════════════════════════════════════╗\n");
    printf("║                SafeBox                 ║\n");
    printf("║       Encrypted CLI File Vault         ║\n");
    printf("╚════════════════════════════════════════╝\n");
    printf(COLOR_RESET);
}

void show_main_menu(void) {
    printf("\n");
    printf(COLOR_BOLD "┌────────────────────────────────────────┐\n" COLOR_RESET);
    printf(COLOR_BOLD "│              Main Menu                 │\n" COLOR_RESET);
    printf(COLOR_BOLD "├────────────────────────────────────────┤\n" COLOR_RESET);
    printf("│ 1. Add File                            │\n");
    printf("│ 2. List Files                          │\n");
    printf("│ 3. Search File                         │\n");
    printf("│ 4. Show File Info                      │\n");
    printf("│ 5. Move File to Trash                  │\n");
    printf("│ 6. Trash List                          │\n");
    printf("│ 7. Restore File                        │\n");
    printf("│ 8. Permanently Delete File             │\n");
    printf("│ 9. Export / Decrypt File               │\n");
    printf("│ 10. Exit                               │\n");
    printf(COLOR_BOLD "└────────────────────────────────────────┘\n" COLOR_RESET);
    printf(COLOR_CYAN "Select menu: " COLOR_RESET);
}

int main(void) {
    int choice;

    show_banner();

    if (init_safebox() == -1) {
        print_error("SafeBox initialization failed.");
        return 1;
    }

    if (geteuid() == 0) {
        print_warning("SafeBox is running with root privileges.");
        write_log("root_access_warning", "program_start");
    }

    if (!password_exists()) {
        if (setup_password() == -1) {
            print_error("Password setup failed.");
            return 1;
        }
    }

    if (!login()) {
        write_log("login_failed", "SafeBox");
        return 1;
    }

    write_log("login_success", "SafeBox");

    while (1) {
        show_main_menu();

        if (scanf("%d", &choice) != 1) {
            print_error("Invalid input.");
            while (getchar() != '\n');
            press_enter_to_continue();
            continue;
        }

        while (getchar() != '\n');

        switch (choice) {
            case 1: add_file(); press_enter_to_continue(); break;
            case 2: list_files(); press_enter_to_continue(); break;
            case 3: search_file(); press_enter_to_continue(); break;
            case 4: show_file_info(); press_enter_to_continue(); break;
            case 5: move_to_trash(); press_enter_to_continue(); break;
            case 6: list_trash(); press_enter_to_continue(); break;
            case 7: restore_file(); press_enter_to_continue(); break;
            case 8: permanent_delete(); press_enter_to_continue(); break;
            case 9: export_file(); press_enter_to_continue(); break;
            case 10:
                write_log("exit", "SafeBox");
                print_info("Exiting SafeBox.");
                return 0;
            default:
                print_error("Invalid menu number.");
                press_enter_to_continue();
                break;
        }
    }
    return 0;
}
