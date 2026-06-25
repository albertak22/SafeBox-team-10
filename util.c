#include "safebox.h"

void trim_newline(char *str) {
    if (str == NULL) return;
    str[strcspn(str, "\n")] = '\0';
}

void get_current_time_string(char *buffer, int size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t == NULL) {
        snprintf(buffer, size, "unknown");
        return;
    }
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", t);
}

void get_filename_from_path(const char *path, char *filename) {
    const char *last_slash = strrchr(path, '/');
    if (last_slash == NULL) strncpy(filename, path, 255);
    else strncpy(filename, last_slash + 1, 255);
    filename[255] = '\0';
}

int file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

int make_random_stored_filename(char *stored, int size) {
    unsigned char random_bytes[8];
    char temp[64];
    if (stored == NULL || size < 20) return -1;
    if (RAND_bytes(random_bytes, sizeof(random_bytes)) != 1) return -1;
    snprintf(temp, sizeof(temp),
             "f%02x%02x%02x%02x%02x%02x%02x%02x.dat",
             random_bytes[0], random_bytes[1], random_bytes[2], random_bytes[3],
             random_bytes[4], random_bytes[5], random_bytes[6], random_bytes[7]);
    strncpy(stored, temp, size - 1);
    stored[size - 1] = '\0';
    return 0;
}

void write_log(const char *action, const char *target) {
    int fd;
    char log_line[512];
    char time_str[64];
    uid_t uid = geteuid();
    struct passwd *pw = getpwuid(uid);
    get_current_time_string(time_str, sizeof(time_str));
    fd = open(LOG_FILE, O_WRONLY | O_APPEND | O_CREAT, 0600);
    if (fd == -1) return;
    snprintf(log_line, sizeof(log_line),
             "[%s] user=%s uid=%d action=%s target=%s\n",
             time_str,
             pw ? pw->pw_name : "unknown",
             (int)uid,
             action ? action : "unknown",
             target ? target : "-");
    write(fd, log_line, strlen(log_line));
    close(fd);
}

void print_success(const char *message) {
    printf(COLOR_GREEN "[OK] %s\n" COLOR_RESET, message ? message : "");
}

void print_error(const char *message) {
    printf(COLOR_RED "[ERROR] %s\n" COLOR_RESET, message ? message : "");
}

void print_warning(const char *message) {
    printf(COLOR_YELLOW "[WARNING] %s\n" COLOR_RESET, message ? message : "");
}

void print_info(const char *message) {
    printf(COLOR_BLUE "[INFO] %s\n" COLOR_RESET, message ? message : "");
}

void press_enter_to_continue(void) {
    printf(COLOR_CYAN "\nPress Enter to continue..." COLOR_RESET);
    fflush(stdout);
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        ;
    }
}
