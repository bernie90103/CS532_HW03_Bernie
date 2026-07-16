HOMEWORK 03 - DIRECTORY FILE PROCESSING
=======================================

Student Information
-------------------
Name: Bernie Chen
BlazerID: pchen2
Course: CS 532

Description
-----------
This program examines the regular files in a directory. It creates one child
process for each matching file. Each child prints the file name and size. For
files whose names end in ".txt", the child also counts and prints the number
of whitespace-separated words. When the -u option is used, the owner is also
displayed.

The CS 532 ownership option filters the files by username:

    -u <username>

Compilation
-----------
Run:

    make

The Makefile creates an executable named "hw3".

Execution
---------
Process every regular file in a directory:

    ./hw3 <directory_name>

Process only files owned by a specified user:

    ./hw3 -u <username> <directory_name>

Examples:

    ./hw3 ./test_directory
    ./hw3 -u jdoe ./test_directory

To remove the compiled executable, run:

    make clean

Implementation Notes
--------------------
* Subdirectories are ignored.
* Symbolic links are followed by stat(); a link is processed only when its
  target is a regular file.
* Word counting is performed only for file names ending in lowercase ".txt".
* A word is a sequence of one or more non-whitespace bytes.
* The parent waits for all children before it exits.
* Output order is not guaranteed because the child processes run concurrently.
* Invalid directories, unknown usernames, failed forks, inaccessible files,
  directory read errors, and child failures produce English error messages.
* Empty files contain zero words, and an empty directory produces no file
  output and exits successfully.

Testing
-------
The following tests were actually run on July 15, 2026. The test directory was
"/tmp/hw3_test_pchen2" and contained:

    sample.txt   2068 bytes, 298 words
    empty.txt       0 bytes,   0 words
    data.bin      183 bytes
    nested/                 (subdirectory)

All three files were owned by user "bernie". The nested subdirectory was
included to verify that directories are ignored.

Test 1 - Compilation with warnings enabled

Command:

    make clean all

Actual result:

    rm -f hw3
    gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -o hw3 hw3.c

The program compiled successfully with no warnings.

Test 2 - Normal directory processing

Command:

    ./hw3 /tmp/hw3_test_pchen2

Actual output (line order may vary because children run concurrently):

    File: empty.txt | Size: 0 bytes | Words: 0
    File: sample.txt | Size: 2068 bytes | Words: 298
    File: data.bin | Size: 183 bytes

The subdirectory did not appear, the empty file contained zero words, and the
non-.txt file did not include a word count. Exit status: 0.

Test 3 - CS 532 owner filtering

Command:

    ./hw3 -u bernie /tmp/hw3_test_pchen2

Actual output:

    File: empty.txt | Size: 0 bytes | Words: 0 | Owner: bernie
    File: sample.txt | Size: 2068 bytes | Words: 298 | Owner: bernie
    File: data.bin | Size: 183 bytes | Owner: bernie

Only files owned by "bernie" were displayed. Exit status: 0.

Test 4 - Missing command-line argument

Command:

    ./hw3

Actual error output:

    Usage: ./hw3 [-u username] <directory_name>

Exit status: 1.

Test 5 - Unknown username

Command:

    ./hw3 -u __no_such_hw3_user__ .

Actual error output:

    Error: User '__no_such_hw3_user__' was not found.

Exit status: 1.

Test 6 - Nonexistent directory

Command:

    ./hw3 /path/does/not/exist

Actual error output:

    Error: Cannot open directory '/path/does/not/exist': No such file or directory

Exit status: 1.

Known Issues
------------
None.
