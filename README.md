# Mini Linux Shell

A Unix-like command-line shell built in C.

## Features
- Run any system command (ls, pwd, echo, etc.)
- Built-in commands: cd, exit
- Output redirection: ls > file.txt
- Input redirection: cat < file.txt
- Piping: ls | grep txt

## How to compile and run
gcc shell.c -o myshell
./myshell

## System calls used
- fork() — create child process
- execvp() — run a program
- waitpid() — wait for child to finish
- dup2() — redirect input/output
- pipe() — connect two processes

## Example usage
mysh> ls
mysh> ls > out.txt
mysh> cat < out.txt
mysh> ls | grep txt
mysh> cd ..
mysh> exit
