#include "safebox.h"

static char session_password[MAX_PASSWORD];

static void sha256_hex(const char *input, char *output_hex, int size) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((const unsigned char *)input, strlen(input), hash);
    if (size < SHA256_DIGEST_LENGTH * 2 + 1) {
        output_hex[0] = '\0';
        return;
    }
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        snprintf(output_hex + (i * 2), 3, "%02x", hash[i]);
    }
    output_hex[SHA256_DIGEST_LENGTH * 2] = '\0';
}

static void read_password_hidden(const char *prompt, char *buffer, int size) {
    struct termios oldt;
    struct termios newt;

    printf("%s", prompt);
    fflush(stdout);

    if (tcgetattr(STDIN_FILENO, &oldt) == -1) {
        if (fgets(buffer, size, stdin) == NULL) buffer[0] = '\0';
        trim_newline(buffer);
        return;
    }

    newt = oldt;
    newt.c_lflag &= ~(ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    printf("\n");
    trim_newline(buffer);
}

const char *get_session_password(void) {
    return session_password;
}

void get_password_input(char *buffer, int size) {
    read_password_hidden("Enter password: ", buffer, size);
}

int password_exists(void) {
    struct stat st;
    if (stat(PASS_FILE, &st) == -1) return 0;
    return st.st_size > 0;
}

int setup_password(void) {
    char password[MAX_PASSWORD];
    char confirm[MAX_PASSWORD];
    char hash_string[SHA256_DIGEST_LENGTH * 2 + 2];

    print_info("First execution detected.");
    print_info("Set SafeBox password.");
    read_password_hidden("New password: ", password, sizeof(password));
    read_password_hidden("Confirm password: ", confirm, sizeof(confirm));

    if (strlen(password) == 0) {
        print_error("Password cannot be empty.");
        return -1;
    }
    if (strcmp(password, confirm) != 0) {
        print_error("Passwords do not match.");
        return -1;
    }

    sha256_hex(password, hash_string, sizeof(hash_string));
    strcat(hash_string, "\n");

    int fd = open(PASS_FILE, O_WRONLY | O_TRUNC);
    if (fd == -1) {
        perror("open password file");
        return -1;
    }
    if (write(fd, hash_string, strlen(hash_string)) == -1) {
        perror("write password file");
        close(fd);
        return -1;
    }
    close(fd);
    write_log("password_setup", "password.txt");
    print_success("Password has been set successfully.");
    return 0;
}

int login(void) {
    char input[MAX_PASSWORD];
    char stored_hash[SHA256_DIGEST_LENGTH * 2 + 2];
    char input_hash[SHA256_DIGEST_LENGTH * 2 + 1];

    int fd = open(PASS_FILE, O_RDONLY);
    if (fd == -1) {
        perror("open password file");
        return 0;
    }
    ssize_t n = read(fd, stored_hash, sizeof(stored_hash) - 1);
    close(fd);
    if (n <= 0) {
        print_error("Password file is empty.");
        return 0;
    }
    stored_hash[n] = '\0';
    trim_newline(stored_hash);

    for (int attempt = 1; attempt <= 3; attempt++) {
        get_password_input(input, sizeof(input));
        sha256_hex(input, input_hash, sizeof(input_hash));
        if (strcmp(stored_hash, input_hash) == 0) {
            strncpy(session_password, input, sizeof(session_password) - 1);
            session_password[sizeof(session_password) - 1] = '\0';
            print_success("Login success.");
            return 1;
        }
        printf(COLOR_RED "[ERROR] Wrong password. (%d/3)\n" COLOR_RESET, attempt);
    }
    print_error("Too many failed attempts. Program terminated.");
    return 0;
}
