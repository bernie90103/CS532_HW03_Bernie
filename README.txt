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
process for each matching file. Each child prints the file name, size, and
owner. For files whose names end in ".txt", the child also counts and prints
the number of whitespace-separated words.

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
The program was tested with:

* A directory containing text files, non-text files, and a subdirectory.
* Empty text files and files containing spaces, tabs, and newlines.
* The -u option using the current username and an unknown username.
* A nonexistent directory and missing command-line arguments.
* Compilation with all warnings enabled by the supplied Makefile.

Known Issues
------------
None.
