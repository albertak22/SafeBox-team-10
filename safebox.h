#ifndef SAFEBOX_H
#define SAFEBOX_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <pwd.h>
#include <time.h>
#include <errno.h>
#include <termios.h>

#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

#define VAULT_DIR "vault"
#define ACTIVE_DIR "vault/files"
#define TRASH_DIR "vault/trash"
#define META_FILE "vault/metadata.txt"
#define TRASH_META_FILE "vault/trash_metadata.txt"
#define PASS_FILE "vault/password.txt"
#define LOG_FILE "vault/log.txt"

#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

#define MAX_PASSWORD 128
#define MAX_META 1000
#define AES_SALT_SIZE 16
#define AES_IV_SIZE 16
#define AES_KEY_SIZE 32
#define AES_PBKDF2_ITER 10000
#define AES_MAGIC "SBOXAES1"
#define AES_MAGIC_SIZE 8

typedef struct {
    int id;
    char original_name[256];
    char stored_name[256];
    char category[100];
    char tags[256];
    char status[20];
    char saved_time[64];
} FileMeta;

int init_safebox(void);
int create_directory_if_not_exists(const char *path);
int create_file_if_not_exists(const char *path);
int password_exists(void);
int setup_password(void);
int login(void);
void get_password_input(char *buffer, int size);
const char *get_session_password(void);
int add_file(void);
int list_files(void);
int search_file(void);
int show_file_info(void);
int export_file(void);
int get_next_file_id(void);
int add_metadata(FileMeta meta);
int load_metadata(FileMeta metas[], int max_count);
int find_metadata_by_id(int id, FileMeta *result);
int remove_metadata_by_id(int id);
int move_to_trash(void);
int list_trash(void);
int restore_file(void);
int permanent_delete(void);
int add_trash_metadata(FileMeta meta);
int load_trash_metadata(FileMeta metas[], int max_count);
int find_trash_metadata_by_id(int id, FileMeta *result);
int remove_trash_metadata_by_id(int id);
int encrypt_file_aes(const char *src, const char *dest, const char *password);
int decrypt_file_aes(const char *src, const char *dest, const char *password);
void trim_newline(char *str);
void get_current_time_string(char *buffer, int size);
void get_filename_from_path(const char *path, char *filename);
int file_exists(const char *path);
int make_random_stored_filename(char *stored, int size);
void write_log(const char *action, const char *target);
void print_success(const char *message);
void print_error(const char *message);
void print_warning(const char *message);
void print_info(const char *message);
void press_enter_to_continue(void);
void show_banner(void);
void show_main_menu(void);

#endif
