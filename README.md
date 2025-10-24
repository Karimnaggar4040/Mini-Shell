[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/J7xkl66X)

# C++ Mini Shell Project

This project is my implementation of a mini-shell in C++ for my operating systems course. Starting from a basic tokenizer and command structure, I built out the complete parsing and execution logic required for a functional shell.

The core of the project involves parsing user input into a command structure and then executing that command, managing processes, pipes, and file I/O.

## Core Features

- **Command Parsing:** The shell can parse complex command lines, including multiple arguments.
- **Pipes (`|`):** Supports chaining multiple commands together, piping the output of one command to the input of the next.
- **File Redirection:** Full support for I/O redirection:
  - `>`: Redirect standard output (overwrite).
  - `>>`: Redirect standard output (append).
  - `<`: Redirect standard input.
  - `2>`: Redirect standard error (overwrite).
  - `>>&`: Redirect both standard output and error (append).
- **Background Processes (`&`):** Commands can be run in the background, allowing the shell to accept new input immediately.
- **Built-in Commands:**
  - `exit`: Terminates the shell.
  - `cd [dir]`: Changes the current working directory. If no `dir` is provided, it changes to the `$HOME` directory.
- **Signal Handling:** The shell ignores `SIGINT` (`Ctrl-C`) in the main prompt to prevent it from being terminated accidentally.
- **Execution Logging:** The shell creates and appends to `log.txt`, recording a message every time a child process successfully terminates.

---

## How it Works

The shell's lifecycle is straightforward:

1.  **Prompt:** The shell displays `myshell>` and waits for user input. It ignores `Ctrl-C` signals at this stage.

2.  **Tokenize:** The raw input string is broken into a list of individual tokens (e.g., `ls`, `-al`, `|`, `grep`, `file`).

3.  **Parse:** The shell analyzes this list of tokens to build an internal representation of the command.

    - It identifies separate simple commands based on the pipe (`|`) operator.
    - It detects any redirection operators (`>`, `<`, `2>`, etc.) and stores the target file paths.
    - It checks for the background operator (`&`) to see if the command should run in the background.

4.  **Execute:** The shell then processes the internal command representation.

    - **Built-ins:** It first checks for internal commands like `exit` or `cd`. If found, the shell handles them directly without creating a new process.
    - **Pipes:** It creates the necessary communication channels (pipes) to link the commands together.
    - **Process Creation:** It creates a new child process for _each_ simple command in the chain.
    - **Child Process:**
      - Each child process sets up its input and output. It connects its input to the previous command's output (if part of a pipe) and its output to the next command's input.
      - File redirection is handled by re-routing the standard input, output, or error streams to the specified files. This only applies to the first command (for input) or the last command (for output/error).
      - After setup, the child process executes the external command.
    - **Parent Process:**
      - The main shell closes its ends of the pipes.
      - If the command is _not_ set to run in the background, the shell waits for all child processes to finish.
      - It also logs a message to `log.txt` when a child process completes.

5.  **Clean Up:** All memory used to store the command structure is freed.

6.  **Loop:** The shell returns to step 1 to display the prompt again.

---

## How to Build

A `Makefile` is included. You can build the project by simply running:

```bash
make
```

This will compile the source files and create the executable `myshell`.

---

## How to Run

```bash
./myshell
```

---

## Supported Command Examples

Here are some of the commands this shell can successfully parse and execute:

**Simple Command**

```sh
ls -al
```

**Output Redirection (Overwrite)**

```sh
ls -al > output.txt
```

**Output Redirection (Append)**

```sh
echo "another line" >> output.txt
```

**Input Redirection**

```sh
cat < output.txt
```

**Pipes**

```sh
echo "Hello, World!" | grep "Hello"
```

**Complex Pipes & Redirection**

```sh
ls -1 | wc -l > line_count.txt
```

**Error Redirection**

```sh
cat non_existent_file 2> errors.txt
```

**Combined Output/Error Redirection**

```sh
ls / /no_such_dir >>& combined_log.txt
```

**Background Process**

```sh
sleep 5 &
```

**Built-in Commands**

```sh
cd ..
exit
```
