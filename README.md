# Minishell

A minimalist, Bash-like command-line interpreter written in C. This project explores core operating system concepts, including process management, inter-process communication, and file descriptor manipulation.

## Features

* **Built-in Commands:** Support for `cd`, `pwd`, `exit`, and `quit`.
* **External Execution:** Runs system executables using `fork()` and `execvp()`.
* **Environment Variables:** Inherits and manages custom variables (e.g., `NAME="John"`, `echo $NAME`).
* **Command Chaining & Operators:**
  * Pipe: `|` (redirects stdout to stdin)
  * Conditional: `&&` and `||`
  * Parallel: `&`
  * Sequential: `;`
* **I/O Redirection:** Routes standard input, output, and error streams (`<`, `>`, `>>`, `2>`, `2>>`, `&>`).

## Build and Run

[cite_start]To compile and start the shell, use the provided `Makefile`[cite: 2]:

```bash
cd src/
make
./mini-shell