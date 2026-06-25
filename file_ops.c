#include "safebox.h"

int add_file(void) {
    char src_path[256], original_name[256], stored_name[256], dest_path[512];
    FileMeta meta;

    printf("Enter file path to add: ");
    if (fgets(src_path, sizeof(src_path), stdin) == NULL) return -1;
    trim_newline(src_path);
    if (!file_exists(src_path)) { print_error("File does not exist."); return -1; }
    struct stat st;
    if (stat(src_path, &st) == -1) { perror("stat"); return -1; }
    if (!S_ISREG(st.st_mode)) { print_error("Only regular files can be added."); return -1; }

    get_filename_from_path(src_path, original_name);
    meta.id = get_next_file_id();
    strncpy(meta.original_name, original_name, sizeof(meta.original_name)-1);
    meta.original_name[sizeof(meta.original_name)-1] = '\0';
    if (make_random_stored_filename(stored_name, sizeof(stored_name)) == -1) {
        print_error("Failed to generate random stored filename."); return -1;
    }
    strncpy(meta.stored_name, stored_name, sizeof(meta.stored_name)-1);
    meta.stored_name[sizeof(meta.stored_name)-1] = '\0';

    printf("Enter category: ");
    if (fgets(meta.category, sizeof(meta.category), stdin) == NULL) return -1;
    trim_newline(meta.category);
    printf("Enter tags (comma-separated): ");
    if (fgets(meta.tags, sizeof(meta.tags), stdin) == NULL) return -1;
    trim_newline(meta.tags);
    strncpy(meta.status, "active", sizeof(meta.status)-1);
    meta.status[sizeof(meta.status)-1] = '\0';
    get_current_time_string(meta.saved_time, sizeof(meta.saved_time));

    snprintf(dest_path, sizeof(dest_path), "%s/%s", ACTIVE_DIR, meta.stored_name);
    if (encrypt_file_aes(src_path, dest_path, get_session_password()) == -1) {
        print_error("Failed to encrypt and store file."); return -1;
    }
    if (add_metadata(meta) == -1) {
        print_error("Failed to save metadata."); unlink(dest_path); return -1;
    }
    write_log("add_file", meta.original_name);
    print_success("File added successfully.");
    printf("ID: %d\n", meta.id);
    printf("Stored internally as: %s\n", meta.stored_name);
    char answer[16];

    printf("Do you want to delete the original file? (y/n): ");
    if (fgets(answer, sizeof(answer), stdin) != NULL) {
        trim_newline(answer);

        if (strcmp(answer, "y") == 0 || strcmp(answer, "Y") == 0) {
            if (unlink(src_path) == -1) {
                perror("unlink original file");
                printf("SafeBox storage succeeded, but failed to delete original file.\n");
                write_log("delete_original_failed", meta.original_name);
            } else {
                printf("Original file deleted successfully.\n");
                write_log("delete_original_success", meta.original_name);
            }
        }
    }
    return 0;
}

int list_files(void) {
    FileMeta metas[MAX_META];
    int count = load_metadata(metas, MAX_META);
    if (count < 0) { print_error("Failed to load metadata."); return -1; }
    if (count == 0) { print_info("No files in SafeBox."); return 0; }
    printf("\n========== File List ==========\n");
    for (int i = 0; i < count; i++) {
        printf("[%d] %s\n", metas[i].id, metas[i].original_name);
        printf("    Category : %s\n", metas[i].category);
        printf("    Tags     : %s\n", metas[i].tags);
        printf("    Saved    : %s\n", metas[i].saved_time);
        printf("--------------------------------\n");
    }
    write_log("list_files", "metadata");
    return 0;
}

int search_file(void) {
    FileMeta metas[MAX_META];
    char keyword[256];
    int found = 0;
    printf("Enter keyword to search: ");
    if (fgets(keyword, sizeof(keyword), stdin) == NULL) return -1;
    trim_newline(keyword);
    int count = load_metadata(metas, MAX_META);
    if (count < 0) { print_error("Failed to load metadata."); return -1; }
    printf("\n========== Search Result ==========\n");
    for (int i = 0; i < count; i++) {
        if (strstr(metas[i].original_name, keyword) != NULL ||
            strstr(metas[i].category, keyword) != NULL ||
            strstr(metas[i].tags, keyword) != NULL) {
            printf("[%d] %s\n", metas[i].id, metas[i].original_name);
            printf("    Category : %s\n", metas[i].category);
            printf("    Tags     : %s\n", metas[i].tags);
            printf("    Saved    : %s\n", metas[i].saved_time);
            printf("-----------------------------------\n");
            found = 1;
        }
    }
    if (!found) print_info("No matching files found.");
    write_log("search_file", keyword);
    return 0;
}

int show_file_info(void) {
    int id;
    FileMeta meta;
    char path[512];
    struct stat st;
    printf("Enter file ID: ");
    if (scanf("%d", &id) != 1) { print_error("Invalid input."); while (getchar() != '\n'); return -1; }
    while (getchar() != '\n');
    if (find_metadata_by_id(id, &meta) == -1) { print_error("File metadata not found."); return -1; }
    snprintf(path, sizeof(path), "%s/%s", ACTIVE_DIR, meta.stored_name);
    if (stat(path, &st) == -1) { perror("stat"); return -1; }
    printf("\n========== File Information ==========\n");
    printf("ID            : %d\n", meta.id);
    printf("Original Name : %s\n", meta.original_name);
    printf("Stored Name   : %s\n", meta.stored_name);
    printf("Category      : %s\n", meta.category);
    printf("Tags          : %s\n", meta.tags);
    printf("Status        : %s\n", meta.status);
    printf("Saved Time    : %s\n", meta.saved_time);
    printf("Encrypted Size: %ld bytes\n", (long)st.st_size);
    printf("Stored Path   : %s\n", path);
    printf("======================================\n");
    write_log("show_file_info", meta.original_name);
    return 0;
}

int export_file(void) {
    int id;
    FileMeta meta;
    char encrypted_path[512], output_path[512];
    printf("Enter file ID to export: ");
    if (scanf("%d", &id) != 1) { print_error("Invalid input."); while (getchar() != '\n'); return -1; }
    while (getchar() != '\n');
    if (find_metadata_by_id(id, &meta) == -1) { print_error("File metadata not found."); return -1; }
    snprintf(encrypted_path, sizeof(encrypted_path), "%s/%s", ACTIVE_DIR, meta.stored_name);
    printf("Enter output file path: ");
    if (fgets(output_path, sizeof(output_path), stdin) == NULL) return -1;
    trim_newline(output_path);
    if (strlen(output_path) == 0) { print_error("Output path cannot be empty."); return -1; }
    if (decrypt_file_aes(encrypted_path, output_path, get_session_password()) == -1) {
        print_error("Failed to decrypt and export file."); return -1;
    }
    write_log("export_file", meta.original_name);
    print_success("File exported successfully.");
    printf("Output: %s\n", output_path);
    return 0;
}
