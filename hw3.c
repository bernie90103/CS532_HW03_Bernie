/*
 * Name: Bernie Chen
 * BlazerId: pchen2
 * Project #: Homework 03
 * To compile: make
 * To run: ./hw3 [-u username] <directory_name>
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* Print the accepted command-line syntax. */
static void print_usage(const char *program_name)
{
    fprintf(stderr, "Usage: %s [-u username] <directory_name>\n",
            program_name);
}

/* Return true when a file name has the required .txt suffix. */
static bool is_text_file(const char *file_name)
{
    size_t length = strlen(file_name);

    return length >= 4 && strcmp(file_name + length - 4, ".txt") == 0;
}

/*
 * Build a complete path without relying on a fixed PATH_MAX-sized buffer.
 * The caller is responsible for freeing the returned string.
 */
static char *join_path(const char *directory, const char *file_name)
{
    size_t directory_length = strlen(directory);
    size_t file_length = strlen(file_name);
    bool needs_slash = directory_length == 0 ||
                       directory[directory_length - 1] != '/';
    size_t total_length = directory_length + (needs_slash ? 1U : 0U) +
                          file_length + 1U;
    char *path = malloc(total_length);

    if (path == NULL) {
        return NULL;
    }

    snprintf(path, total_length, "%s%s%s", directory,
             needs_slash ? "/" : "", file_name);
    return path;
}

/*
 * Count whitespace-separated words with read(). A word begins whenever a
 * non-whitespace byte follows whitespace (or the beginning of the file).
 */
static int count_words(const char *path, unsigned long long *word_count)
{
    unsigned char buffer[8192];
    bool inside_word = false;
    unsigned long long count = 0;
    int file_descriptor = open(path, O_RDONLY);

    if (file_descriptor == -1) {
        return -1;
    }

    for (;;) {
        ssize_t bytes_read = read(file_descriptor, buffer, sizeof(buffer));

        if (bytes_read == 0) {
            break;
        }
        if (bytes_read == -1) {
            int saved_errno = errno;
            close(file_descriptor);
            errno = saved_errno;
            return -1;
        }

        for (ssize_t index = 0; index < bytes_read; ++index) {
            if (isspace(buffer[index])) {
                inside_word = false;
            } else if (!inside_word) {
                ++count;
                inside_word = true;
            }
        }
    }

    if (close(file_descriptor) == -1) {
        return -1;
    }

    *word_count = count;
    return 0;
}

/* Perform and print all work assigned to one child process. */
static int process_file(const char *path, const char *file_name,
                        bool display_owner)
{
    struct stat file_status;
    struct passwd *owner = NULL;

    if (stat(path, &file_status) == -1) {
        fprintf(stderr, "Error: Cannot access '%s': %s\n", path,
                strerror(errno));
        return EXIT_FAILURE;
    }

    if (display_owner) {
        owner = getpwuid(file_status.st_uid);
        if (owner == NULL) {
            fprintf(stderr, "Error: Cannot determine the owner of '%s'.\n",
                    path);
            return EXIT_FAILURE;
        }
    }

    if (is_text_file(file_name)) {
        unsigned long long words;

        if (count_words(path, &words) == -1) {
            fprintf(stderr, "Error: Cannot read '%s': %s\n", path,
                    strerror(errno));
            return EXIT_FAILURE;
        }

        if (display_owner) {
            printf("File: %s | Size: %lld bytes | Words: %llu | Owner: %s\n",
                   file_name, (long long)file_status.st_size, words,
                   owner->pw_name);
        } else {
            printf("File: %s | Size: %lld bytes | Words: %llu\n", file_name,
                   (long long)file_status.st_size, words);
        }
    } else if (display_owner) {
        printf("File: %s | Size: %lld bytes | Owner: %s\n", file_name,
               (long long)file_status.st_size, owner->pw_name);
    } else {
        printf("File: %s | Size: %lld bytes\n", file_name,
               (long long)file_status.st_size);
    }

    return EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    const char *requested_user = NULL;
    const char *directory_name;
    uid_t requested_uid = 0;
    DIR *directory;
    struct dirent *entry;
    size_t child_count = 0;
    int option;
    int result = EXIT_SUCCESS;

    /* Parse the optional CS 532 ownership filter. */
    while ((option = getopt(argc, argv, "u:")) != -1) {
        switch (option) {
        case 'u':
            requested_user = optarg;
            break;
        default:
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (optind != argc - 1) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    directory_name = argv[optind];

    if (requested_user != NULL) {
        struct passwd *user_information = getpwnam(requested_user);

        if (user_information == NULL) {
            fprintf(stderr, "Error: User '%s' was not found.\n",
                    requested_user);
            return EXIT_FAILURE;
        }
        requested_uid = user_information->pw_uid;
    }

    directory = opendir(directory_name);
    if (directory == NULL) {
        fprintf(stderr, "Error: Cannot open directory '%s': %s\n",
                directory_name, strerror(errno));
        return EXIT_FAILURE;
    }

    errno = 0;
    while ((entry = readdir(directory)) != NULL) {
        char *path;
        struct stat file_status;
        pid_t child_pid;

        /* The special entries are directories and must not be processed. */
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        path = join_path(directory_name, entry->d_name);
        if (path == NULL) {
            fprintf(stderr, "Error: Not enough memory to build a file path.\n");
            result = EXIT_FAILURE;
            break;
        }

        /* stat() follows symbolic links; only targets that are files qualify. */
        if (stat(path, &file_status) == -1) {
            fprintf(stderr, "Error: Cannot access '%s': %s\n", path,
                    strerror(errno));
            free(path);
            result = EXIT_FAILURE;
            errno = 0;
            continue;
        }
        if (!S_ISREG(file_status.st_mode) ||
            (requested_user != NULL && file_status.st_uid != requested_uid)) {
            free(path);
            errno = 0;
            continue;
        }

        /* Avoid duplicating any buffered parent output across fork(). */
        fflush(NULL);
        child_pid = fork();
        if (child_pid == -1) {
            fprintf(stderr, "Error: fork() failed for '%s': %s\n", path,
                    strerror(errno));
            free(path);
            result = EXIT_FAILURE;
            break;
        }

        if (child_pid == 0) {
            int child_result;

            child_result = process_file(path, entry->d_name,
                                        requested_user != NULL);
            /* Keep entry->d_name valid until the child finishes using it. */
            closedir(directory);
            free(path);
            fflush(NULL);
            _exit(child_result);
        }

        ++child_count;
        free(path);
        errno = 0;
    }

    if (entry == NULL && errno != 0) {
        fprintf(stderr, "Error: Cannot finish reading directory '%s': %s\n",
                directory_name, strerror(errno));
        result = EXIT_FAILURE;
    }

    if (closedir(directory) == -1) {
        fprintf(stderr, "Error: Cannot close directory '%s': %s\n",
                directory_name, strerror(errno));
        result = EXIT_FAILURE;
    }

    /* Reap every child, including children created before a possible error. */
    while (child_count > 0) {
        int child_status;
        pid_t waited_pid = wait(&child_status);

        if (waited_pid == -1) {
            if (errno == EINTR) {
                continue;
            }
            fprintf(stderr, "Error: wait() failed: %s\n", strerror(errno));
            result = EXIT_FAILURE;
            break;
        }

        --child_count;
        if (!WIFEXITED(child_status) ||
            WEXITSTATUS(child_status) != EXIT_SUCCESS) {
            result = EXIT_FAILURE;
        }
    }

    return result;
}
