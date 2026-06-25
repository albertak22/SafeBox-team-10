#include "safebox.h"

static int parse_metadata_line(const char *line, FileMeta *meta) {
    char temp[1024];
    char *token;
    char *saveptr = NULL;

    if (line == NULL || meta == NULL) return -1;

    strncpy(temp, line, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';

    token = strtok_r(temp, "|", &saveptr);
    if (token == NULL) return -1;
    meta->id = atoi(token);

    token = strtok_r(NULL, "|", &saveptr);
    if (token == NULL) return -1;
    strncpy(meta->original_name, token, sizeof(meta->original_name) - 1);
    meta->original_name[sizeof(meta->original_name) - 1] = '\0';

    token = strtok_r(NULL, "|", &saveptr);
    if (token == NULL) return -1;
    strncpy(meta->stored_name, token, sizeof(meta->stored_name) - 1);
    meta->stored_name[sizeof(meta->stored_name) - 1] = '\0';

    token = strtok_r(NULL, "|", &saveptr);
    if (token == NULL) return -1;
    strncpy(meta->category, token, sizeof(meta->category) - 1);
    meta->category[sizeof(meta->category) - 1] = '\0';

    token = strtok_r(NULL, "|", &saveptr);
    if (token == NULL) return -1;
    strncpy(meta->tags, token, sizeof(meta->tags) - 1);
    meta->tags[sizeof(meta->tags) - 1] = '\0';

    token = strtok_r(NULL, "|", &saveptr);
    if (token == NULL) return -1;
    strncpy(meta->status, token, sizeof(meta->status) - 1);
    meta->status[sizeof(meta->status) - 1] = '\0';

    token = strtok_r(NULL, "\n", &saveptr);
    if (token == NULL) return -1;
    strncpy(meta->saved_time, token, sizeof(meta->saved_time) - 1);
    meta->saved_time[sizeof(meta->saved_time) - 1] = '\0';

    return 0;
}

static int get_max_id_from_file(const char *path) {
    int fd;
    char buffer[32768];
    ssize_t n;
    int max_id = 0;
    char *line;
    char *saveptr = NULL;

    fd = open(path, O_RDONLY);
    if (fd == -1) return 0;

    n = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);

    if (n <= 0) return 0;

    buffer[n] = '\0';

    line = strtok_r(buffer, "\n", &saveptr);
    while (line != NULL) {
        int id = atoi(line);
        if (id > max_id) max_id = id;
        line = strtok_r(NULL, "\n", &saveptr);
    }

    return max_id;
}

int get_next_file_id(void) {
    int active_max = get_max_id_from_file(META_FILE);
    int trash_max = get_max_id_from_file(TRASH_META_FILE);
    return (active_max > trash_max ? active_max : trash_max) + 1;
}

int add_metadata(FileMeta meta) {
    int fd;
    char line[1024];

    fd = open(META_FILE, O_WRONLY | O_APPEND | O_CREAT, 0600);
    if (fd == -1) { perror("open metadata"); return -1; }

    snprintf(line, sizeof(line), "%d|%s|%s|%s|%s|%s|%s\n",
             meta.id, meta.original_name, meta.stored_name, meta.category,
             meta.tags, meta.status, meta.saved_time);

    if (write(fd, line, strlen(line)) == -1) {
        perror("write metadata");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

int load_metadata(FileMeta metas[], int max_count) {
    int fd;
    char buffer[65536];
    ssize_t n;
    int count = 0;
    char *line;
    char *saveptr = NULL;

    fd = open(META_FILE, O_RDONLY);
    if (fd == -1) { perror("open metadata"); return -1; }

    n = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);

    if (n <= 0) return 0;

    buffer[n] = '\0';

    line = strtok_r(buffer, "\n", &saveptr);
    while (line != NULL && count < max_count) {
        FileMeta meta;
        if (parse_metadata_line(line, &meta) == 0) {
            metas[count++] = meta;
        }
        line = strtok_r(NULL, "\n", &saveptr);
    }

    return count;
}

int find_metadata_by_id(int id, FileMeta *result) {
    FileMeta metas[MAX_META];
    int count = load_metadata(metas, MAX_META);

    if (count < 0) return -1;

    for (int i = 0; i < count; i++) {
        if (metas[i].id == id) {
            if (result != NULL) *result = metas[i];
            return 0;
        }
    }

    return -1;
}

int remove_metadata_by_id(int id) {
    FileMeta metas[MAX_META];
    int count = load_metadata(metas, MAX_META);

    if (count < 0) return -1;

    int fd = open(META_FILE, O_WRONLY | O_TRUNC);
    if (fd == -1) { perror("open metadata"); return -1; }

    for (int i = 0; i < count; i++) {
        char line[1024];
        if (metas[i].id == id) continue;

        snprintf(line, sizeof(line), "%d|%s|%s|%s|%s|%s|%s\n",
                 metas[i].id, metas[i].original_name, metas[i].stored_name,
                 metas[i].category, metas[i].tags, metas[i].status, metas[i].saved_time);

        if (write(fd, line, strlen(line)) == -1) {
            perror("write metadata");
            close(fd);
            return -1;
        }
    }

    close(fd);
    return 0;
}
