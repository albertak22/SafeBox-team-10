#include "safebox.h"

static int parse_trash_metadata_line(const char *line, FileMeta *meta) {
    char temp[1024];
    char *token;
    char *saveptr = NULL;
    if (line == NULL || meta == NULL) return -1;
    strncpy(temp, line, sizeof(temp)-1);
    temp[sizeof(temp)-1] = '\0';
    token = strtok_r(temp, "|", &saveptr); if (token == NULL) return -1; meta->id = atoi(token);
    token = strtok_r(NULL, "|", &saveptr); if (token == NULL) return -1; strncpy(meta->original_name, token, sizeof(meta->original_name)-1); meta->original_name[sizeof(meta->original_name)-1]='\0';
    token = strtok_r(NULL, "|", &saveptr); if (token == NULL) return -1; strncpy(meta->stored_name, token, sizeof(meta->stored_name)-1); meta->stored_name[sizeof(meta->stored_name)-1]='\0';
    token = strtok_r(NULL, "|", &saveptr); if (token == NULL) return -1; strncpy(meta->category, token, sizeof(meta->category)-1); meta->category[sizeof(meta->category)-1]='\0';
    token = strtok_r(NULL, "|", &saveptr); if (token == NULL) return -1; strncpy(meta->tags, token, sizeof(meta->tags)-1); meta->tags[sizeof(meta->tags)-1]='\0';
    token = strtok_r(NULL, "|", &saveptr); if (token == NULL) return -1; strncpy(meta->status, token, sizeof(meta->status)-1); meta->status[sizeof(meta->status)-1]='\0';
    token = strtok_r(NULL, "\n", &saveptr); if (token == NULL) return -1; strncpy(meta->saved_time, token, sizeof(meta->saved_time)-1); meta->saved_time[sizeof(meta->saved_time)-1]='\0';
    return 0;
}

int add_trash_metadata(FileMeta meta) {
    int fd;
    char line[1024];
    fd = open(TRASH_META_FILE, O_WRONLY | O_APPEND | O_CREAT, 0600);
    if (fd == -1) { perror("open trash metadata"); return -1; }
    snprintf(line, sizeof(line), "%d|%s|%s|%s|%s|%s|%s\n",
             meta.id, meta.original_name, meta.stored_name, meta.category, meta.tags, meta.status, meta.saved_time);
    if (write(fd, line, strlen(line)) == -1) { perror("write trash metadata"); close(fd); return -1; }
    close(fd);
    return 0;
}

int load_trash_metadata(FileMeta metas[], int max_count) {
    int fd;
    char buffer[65536];
    ssize_t n;
    int count = 0;
    fd = open(TRASH_META_FILE, O_RDONLY);
    if (fd == -1) { perror("open trash metadata"); return -1; }
    n = read(fd, buffer, sizeof(buffer)-1);
    close(fd);
    if (n <= 0) return 0;
    buffer[n] = '\0';
    char *saveptr = NULL;
    char *line = strtok_r(buffer, "\n", &saveptr);
    while (line != NULL && count < max_count) {
        FileMeta meta;
        if (parse_trash_metadata_line(line, &meta) == 0) metas[count++] = meta;
        line = strtok_r(NULL, "\n", &saveptr);
    }
    return count;
}

int find_trash_metadata_by_id(int id, FileMeta *result) {
    FileMeta metas[MAX_META];
    int count = load_trash_metadata(metas, MAX_META);
    if (count < 0) return -1;
    for (int i = 0; i < count; i++) {
        if (metas[i].id == id) {
            if (result != NULL) *result = metas[i];
            return 0;
        }
    }
    return -1;
}

int remove_trash_metadata_by_id(int id) {
    FileMeta metas[MAX_META];
    int count = load_trash_metadata(metas, MAX_META);
    if (count < 0) return -1;
    int fd = open(TRASH_META_FILE, O_WRONLY | O_TRUNC);
    if (fd == -1) { perror("open trash metadata"); return -1; }
    for (int i = 0; i < count; i++) {
        char line[1024];
        if (metas[i].id == id) continue;
        snprintf(line, sizeof(line), "%d|%s|%s|%s|%s|%s|%s\n",
                 metas[i].id, metas[i].original_name, metas[i].stored_name, metas[i].category,
                 metas[i].tags, metas[i].status, metas[i].saved_time);
        if (write(fd, line, strlen(line)) == -1) { perror("write trash metadata"); close(fd); return -1; }
    }
    close(fd);
    return 0;
}

int move_to_trash(void) {
    int id;
    FileMeta meta;
    char active_path[512], trash_path[512];
    printf("Enter file ID to delete: ");
    if (scanf("%d", &id) != 1) { print_error("Invalid input."); while (getchar() != '\n'); return -1; }
    while (getchar() != '\n');
    if (find_metadata_by_id(id, &meta) == -1) { print_error("File not found."); return -1; }
    snprintf(active_path, sizeof(active_path), "%s/%s", ACTIVE_DIR, meta.stored_name);
    snprintf(trash_path, sizeof(trash_path), "%s/%s", TRASH_DIR, meta.stored_name);
    if (rename(active_path, trash_path) == -1) { perror("rename to trash"); return -1; }
    strncpy(meta.status, "trash", sizeof(meta.status)-1);
    meta.status[sizeof(meta.status)-1] = '\0';
    if (add_trash_metadata(meta) == -1) { print_error("Failed to add trash metadata."); return -1; }
    if (remove_metadata_by_id(id) == -1) { print_error("Failed to remove active metadata."); return -1; }
    write_log("move_to_trash", meta.original_name);
    print_success("File moved to trash successfully.");
    return 0;
}

int list_trash(void) {
    FileMeta metas[MAX_META];
    int count = load_trash_metadata(metas, MAX_META);
    if (count < 0) { print_error("Failed to load trash metadata."); return -1; }
    if (count == 0) { print_info("Trash is empty."); return 0; }
    printf("\n========== Trash List ==========\n");
    for (int i = 0; i < count; i++) {
        printf("[%d] %s\n", metas[i].id, metas[i].original_name);
        printf("    Category : %s\n", metas[i].category);
        printf("    Tags     : %s\n", metas[i].tags);
        printf("    Status   : %s\n", metas[i].status);
        printf("    Saved    : %s\n", metas[i].saved_time);
        printf("--------------------------------\n");
    }
    write_log("list_trash", "trash_metadata");
    return 0;
}

int restore_file(void) {
    int id;
    FileMeta meta;
    char active_path[512], trash_path[512];
    list_trash();
    printf("Enter file ID to restore: ");
    if (scanf("%d", &id) != 1) { print_error("Invalid input."); while (getchar() != '\n'); return -1; }
    while (getchar() != '\n');
    if (find_trash_metadata_by_id(id, &meta) == -1) { print_error("File not found in trash."); return -1; }
    snprintf(trash_path, sizeof(trash_path), "%s/%s", TRASH_DIR, meta.stored_name);
    snprintf(active_path, sizeof(active_path), "%s/%s", ACTIVE_DIR, meta.stored_name);
    if (rename(trash_path, active_path) == -1) { perror("restore rename"); return -1; }
    strncpy(meta.status, "active", sizeof(meta.status)-1);
    meta.status[sizeof(meta.status)-1] = '\0';
    if (add_metadata(meta) == -1) { print_error("Failed to restore metadata."); return -1; }
    if (remove_trash_metadata_by_id(id) == -1) { print_error("Failed to remove trash metadata."); return -1; }
    write_log("restore_file", meta.original_name);
    print_success("File restored successfully.");
    return 0;
}

int permanent_delete(void) {
    int id;
    FileMeta meta;
    char trash_path[512], answer[16];
    list_trash();
    printf("Enter file ID to permanently delete: ");
    if (scanf("%d", &id) != 1) { print_error("Invalid input."); while (getchar() != '\n'); return -1; }
    while (getchar() != '\n');
    if (find_trash_metadata_by_id(id, &meta) == -1) { print_error("File not found in trash."); return -1; }
    printf("This action cannot be undone. Continue? (y/n): ");
    if (fgets(answer, sizeof(answer), stdin) == NULL) return -1;
    trim_newline(answer);
    if (strcmp(answer, "y") != 0 && strcmp(answer, "Y") != 0) {
        print_info("Permanent delete canceled."); return 0;
    }
    snprintf(trash_path, sizeof(trash_path), "%s/%s", TRASH_DIR, meta.stored_name);
    if (unlink(trash_path) == -1) { perror("unlink"); return -1; }
    if (remove_trash_metadata_by_id(id) == -1) { print_error("Failed to remove trash metadata."); return -1; }
    write_log("permanent_delete", meta.original_name);
    print_success("File permanently deleted.");
    return 0;
}
