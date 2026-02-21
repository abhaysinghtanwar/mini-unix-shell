# Mini Unix Shell

A Unix-like command-line shell implemented in C using Linux system calls.

## Features
- Executes Unix commands
- Supports piping (|)
- Supports input/output redirection (<, >)
- Uses fork(), execvp(), wait(), dup2(), pipe()

## Compile
gcc shell.c -o shell

## Run
./shell
