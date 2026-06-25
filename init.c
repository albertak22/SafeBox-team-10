#include "safebox.h"

int create_directory_if_not_exists(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            chmod(path, 0700);
            return 0;
        }
        fprintf(stderr, "%s exists but is not a directory.\n", path);
        return -1;
    }
    if (mkdir(path, 0700) == -1) {
        perror("mkdir");
        return -1;
    }
    chmod(path, 0700);
    return 0;
}

int create_file_if_not_exists(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        chmod(path, 0600);
        return 0;
    }
    int fd = open(path, O_CREAT | O_WRONLY, 0600);
    if (fd == -1) {
        perror("open");
        return -1;
    }
    close(fd);
    chmod(path, 0600);
    return 0;
}

int init_safebox(void) {
    if (create_directory_if_not_exists(VAULT_DIR) == -1) return -1;
    if (create_directory_if_not_exists(ACTIVE_DIR) == -1) return -1;
    if (create_directory_if_not_exists(TRASH_DIR) == -1) return -1;
    if (create_file_if_not_exists(META_FILE) == -1) return -1;
    if (create_file_if_not_exists(TRASH_META_FILE) == -1) return -1;
    if (create_file_if_not_exists(PASS_FILE) == -1) return -1;
    if (create_file_if_not_exists(LOG_FILE) == -1) return -1;
    return 0;
}
