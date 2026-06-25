# SafeBox

SafeBox is a CLI-based secure file management system for Linux.
It allows users to store files in an encrypted vault, manage them through metadata, search files by keywords, move files to trash, restore files, permanently delete files, and export encrypted files back to their original form.

## Features

* Password-based authentication
* Password storage using SHA-256 hash
* AES-256-CBC file encryption using OpenSSL
* PBKDF2 key derivation with random salt
* Random IV generation for CBC encryption
* Random internal file names such as `f12ab34cd56ef7890.dat`
* Metadata-based file management
* File search by file name, category, or tag
* Trash-based deletion and restore
* Permanent deletion using `unlink()`
* Access and action logging
* Root execution warning and logging
* Improved terminal UI with color messages and hidden password input

## Dependencies

This project requires the OpenSSL development library.

On Ubuntu or WSL Ubuntu:

```bash
sudo apt update
sudo apt install libssl-dev
```

## Build

Run the following command in the project directory:

```bash
make
```

This builds the executable file:

```bash
./safebox
```

## Run

```bash
./safebox
```

When the program is executed for the first time, it creates the `vault/` directory and asks the user to set a password.

## Reset

This removes the vault directory and build artifacts.

```bash
make reset
```

Use this command only when you want to delete all stored vault data.

## Project Structure

```text
SafeBox/
├── main.c
├── init.c
├── auth.c
├── file_ops.c
├── metadata.c
├── trash.c
├── crypto.c
├── util.c
├── safebox.h
├── Makefile
└── README.md
```

## Runtime Directory Structure

After running the program, SafeBox creates the following vault structure:

```text
vault/
├── files/
├── trash/
├── metadata.txt
├── trash_metadata.txt
├── password.txt
└── log.txt
```

* `vault/files/`: stores encrypted active files
* `vault/trash/`: stores deleted files before permanent deletion
* `metadata.txt`: stores metadata of active files
* `trash_metadata.txt`: stores metadata of deleted files
* `password.txt`: stores the SHA-256 hash of the login password
* `log.txt`: stores access and file operation logs

## Main Menu

```text
1. Add File
2. List Files
3. Search File
4. Show File Info
5. Delete File
6. Trash List
7. Restore File
8. Permanently Delete File
9. Export / Decrypt File
10. Exit
```

## Encryption

SafeBox stores files in encrypted form using AES-256-CBC.

When a file is added:

1. A random internal file name is generated.
2. A random salt and IV are generated using OpenSSL `RAND_bytes()`.
3. The login password and salt are used with PBKDF2 to derive a 256-bit AES key.
4. The file is encrypted using AES-256-CBC.
5. The encrypted file is stored in `vault/files/`.
6. File information is saved in `metadata.txt`.

The encrypted file format is:

```text
[SBOXAES1][salt 16 bytes][IV 16 bytes][ciphertext]
```

The AES key itself is not stored in the file.
It is generated again during export/decryption using the login password and the stored salt.

## Metadata Format

SafeBox manages files using metadata.

```text
id|original_name|stored_name|category|tags|status|saved_time
```

Example:

```text
1|report.pdf|f12ab34cd56ef7890.dat|document|project,final|active|2026-06-25 18:30:00
```

The original file name is stored only in metadata.
The actual encrypted file is saved using a random internal file name.

## System Calls Used

SafeBox uses several Linux system calls:

* `open()`
* `read()`
* `write()`
* `close()`
* `stat()`
* `mkdir()`
* `chmod()`
* `rename()`
* `unlink()`
* `geteuid()`

Examples:

* `open()`, `read()`, `write()`, and `close()` are used for file I/O.
* `mkdir()` and `chmod()` are used to create and protect the vault directory.
* `rename()` is used to move files to trash and restore them.
* `unlink()` is used for permanent deletion.
* `geteuid()` is used to detect root execution.

## UI Improvements

This version improves the terminal user interface with:

* ANSI color messages for success, error, warning, and information output
* Box-style main menu for better readability
* Hidden password input using `termios`, so passwords are not echoed on the terminal
* `Press Enter to continue` pause after each menu action

These UI changes do not require `ncurses`, so the program remains simple to build and run.

## Notes and Limitations

* Root users can still access files at the OS level, but file contents are encrypted.
* SafeBox records login and file operations in `vault/log.txt`.
* Do not directly modify files inside the `vault/` directory.
* Current version supports regular files only, not directories.
* AES-CBC provides confidentiality, but it does not provide strong integrity verification by itself.
* Future improvements may include AES-GCM or HMAC for integrity verification, salted password hashing for login authentication, and directory encryption support.

## Team Members

* Team Member 1: main menu, initialization, authentication
* Team Member 2: file operations, metadata management, search/export
* Team Member 3: encryption, random file names, logging, trash/restore/permanent deletion

