
/*
 *
 *
 * Template file.
 * You will need to add more code here to execute the command table.
 *
 * NOTE: You are responsible for fixing any bugs this code may have!
 *
 */

#include "command.h"
#include "tokenizer.h"
#include <cctype>
#include <fcntl.h>
#include <glob.h>
#include <iostream>
#include <signal.h>
#include <sstream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <vector>
#include <wordexp.h>

void parse(std::vector<Token> &tokens) // "&" to pass by reference
{
    // Debug: print all tokens
    // // remove this later
    // for (size_t i = 0; i < tokens.size(); ++i) {
    //     // Example if Token has 'type' and 'text' members:
    //     std::cout << "token[" << i << "] ";
    //     std::cout << "type=" << tokens[i].type << " ";
    //     std::cout << "text=\"" << tokens[i].value << "\"" << std::endl;
    // }

    Command currentCommand;
    SimpleCommand *currentSimpleCommand = new SimpleCommand();

    // populate the command object with the tokens before executing
    for (int i = 0; i < tokens.size() - 1; i++) {
        if (tokens[i].value == "|") {
            // created one more command
            currentCommand.insertSimpleCommand(currentSimpleCommand);
            currentSimpleCommand = new SimpleCommand();

        } else if (tokens[i].value == ">") {
            currentCommand._outFile = strdup(tokens[++i].value.c_str());
            // i++; // to prevent that the file name be taken as an argument in the next loop.
        } else if (tokens[i].value == ">>") {
            currentCommand._outFile = strdup(tokens[++i].value.c_str());
            // i++;
            currentCommand._append = 1;
        } else if (tokens[i].value == "<") {
            currentCommand._inputFile = strdup(tokens[++i].value.c_str());
            // i++;
        } else if (tokens[i].value == "&") {
            currentCommand._background = 1;
        } else if (tokens[i].value == "2>") {
            currentCommand._errFile = strdup(tokens[++i].value.c_str());
            currentCommand._out_error = 1;
        } else if (tokens[i].value == ">>&") {
            currentCommand._outFile = strdup(tokens[++i].value.c_str());
            currentCommand._append = 1;
            currentCommand._out_error = 1;
            // add i++; ?
        } else {
            // Just add the command as a simpleCommand argument
            currentSimpleCommand->insertArgument(strdup(tokens[i].value.c_str()));
        }
    }
    // Insert the simple command (if piping is used then this is the last one, all the previous were inserted in the for loop)
    currentCommand.insertSimpleCommand(currentSimpleCommand);

    currentCommand.execute();
    /*
      Implement this function
      you must parse for all possible tokens scenario
      right now command.execute only print the format , you will inject it in your logic.

    */
}

SimpleCommand::SimpleCommand() {
    _numberOfAvailableArguments = 5;
    _numberOfArguments = 0;
    // Reserve memory for command
    _arguments = (char **)malloc(_numberOfAvailableArguments * sizeof(char *));
}

void SimpleCommand::insertArgument(char *argument) {
    if (_numberOfAvailableArguments == _numberOfArguments + 1) {
        _numberOfAvailableArguments *= 2;
        _arguments = (char **)realloc(_arguments,
                                      _numberOfAvailableArguments * sizeof(char *));
    }

    _arguments[_numberOfArguments] = argument;
    _arguments[_numberOfArguments + 1] = NULL;

    _numberOfArguments++;
}

Command::Command() {
    _numberOfAvailableSimpleCommands = 1;
    _simpleCommands = (SimpleCommand **)
        malloc(_numberOfSimpleCommands * sizeof(SimpleCommand *));

    _numberOfSimpleCommands = 0;
    _outFile = 0;
    _inputFile = 0;
    _errFile = 0;
    _background = 0;
}

void Command::insertSimpleCommand(SimpleCommand *simpleCommand) {
    if (_numberOfAvailableSimpleCommands == _numberOfSimpleCommands) {
        _numberOfAvailableSimpleCommands *= 2;
        _simpleCommands = (SimpleCommand **)realloc(_simpleCommands,
                                                    _numberOfAvailableSimpleCommands * sizeof(SimpleCommand *));
    }

    _simpleCommands[_numberOfSimpleCommands] = simpleCommand;
    _numberOfSimpleCommands++;
}

void Command::clear() {
    for (int i = 0; i < _numberOfSimpleCommands; i++) {
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++) {
            free(_simpleCommands[i]->_arguments[j]);
        }

        free(_simpleCommands[i]->_arguments);
        free(_simpleCommands[i]);
    }

    if (_outFile) {
        free(_outFile);
    }

    if (_inputFile) {
        free(_inputFile);
    }

    if (_errFile) {
        free(_errFile);
    }

    _numberOfSimpleCommands = 0;
    _outFile = 0;
    _inputFile = 0;
    _errFile = 0;
    _background = 0;
}

void Command::print() {
    printf("\n\n");
    printf("              COMMAND TABLE                \n");
    printf("\n");
    printf("  #   Simple Commands\n");
    printf("  --- ----------------------------------------------------------\n");

    for (int i = 0; i < _numberOfSimpleCommands; i++) {
        printf("  %-3d ", i);
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++) {
            printf("\"%s\" \t", _simpleCommands[i]->_arguments[j]);
        }
    }

    printf("\n\n");
    printf("  Output       Input        Error        Err&Out       Background\n");
    printf("  ------------ ------------ ------------ ------------ ------------\n");
    printf("  %-12s %-12s %-12s %-12s %-12s\n", _outFile ? _outFile : "default",
           _inputFile ? _inputFile : "default", _errFile ? _errFile : "default", _out_error == 1 ? _errFile : "default", _background ? "YES" : "NO");
    printf("\n\n");
}

void Command::execute() {
    print();
    int PATH_MAX = 400;
    int fd;
    pid_t pid;

    // First of all check if the command is (exit) to exit the shell if it is
    pid_t pid_shell = getpid();
    if (strcmp(this->_simpleCommands[0]->_arguments[0], "exit") == 0) {
        // std::cout << "Good bye!!";
        // kill(pid_shell, SIGINT);
        exit(0);
    }

    // The cd [dir] implementation
    if (strcmp(this->_simpleCommands[0]->_arguments[0], "cd") == 0) {
        const char *path;
        if (this->_simpleCommands[0]->_arguments[1] != NULL) {
            path = this->_simpleCommands[0]->_arguments[1];

        } else {
            path = getenv("HOME");
        }

        // For test cases
        std::cout << "Changing to directory '" << path << "'" << std::endl;
        if (chdir(path) == 0) {
            char cwd[PATH_MAX];
            if (getcwd(cwd, sizeof(cwd)) != NULL) {
                std::cout << "You are now in " << cwd << std::endl;
            } else {
                perror("getcwd() error");
            }
        }
    }

    // create pipes that are equal to the number of commands - 1 (equal to the max number of pipes possible)
    int pipes[this->_numberOfSimpleCommands - 1][2];

    // create the piping connections first
    for (int i = 0; i < this->_numberOfSimpleCommands - 1; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe");
            exit(1);
        }
    }

    for (int i = 0; i < this->_numberOfSimpleCommands; i++) {

        pid = fork();

        int redirection_flag = 0;
        // child's code
        if (pid == 0) {

            // If not the first command, redirect it to take the input from the previous command
            if (i > 0) {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }

            // If not the last command, redirect stdout to next pipe
            if (i < this->_numberOfSimpleCommands - 1) {
                dup2(pipes[i][1], STDOUT_FILENO);
            }

            // Close all the pipes to prevent deadlocks.
            for (int j = 0; j < this->_numberOfSimpleCommands - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            // To handle redirection:
            if (this->_inputFile != 0 && i == 0) {
                fd = open(this->_inputFile, O_RDONLY);
                dup2(fd, 0);
                redirection_flag = 1;
            }

            if (this->_outFile != 0 && i == this->_numberOfSimpleCommands - 1) {
                if (this->_append != 0) {
                    fd = open(this->_outFile, O_WRONLY | O_CREAT | O_APPEND, 0644);
                } else {
                    fd = open(this->_outFile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                }
                dup2(fd, 1);
                redirection_flag = 1;
            }
            if (this->_errFile != 0 && i == this->_numberOfSimpleCommands - 1 && this->_append == 0) {
                fd = open(this->_errFile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                dup2(fd, 2);
                redirection_flag = 1;
            }
            if (this->_errFile != 0 && i == this->_numberOfSimpleCommands - 1 && this->_append != 0) {
                fd = open(_errFile, O_WRONLY | O_CREAT | O_APPEND, 0644);
                dup2(fd, 1);
                dup2(fd, 2);
                redirection_flag = 1;
            }

            // If it is just a really simple command
            execvp(this->_simpleCommands[i]->_arguments[0], this->_simpleCommands[i]->_arguments);

            perror("The command's execution failed");

            // if (redirection_flag == 1) {
            //     close(fd);
            // }

            // Parent's code
        }
        // {
        //     waitpid(pid, NULL, 0);
        // }

        if (pid < 0) {
            // If the fork returned a -ve number, meaning it failed
            perror("Forking failed");
        }
    }

    // parent closes all pipe fds
    if (pid > 0) {
        for (int i = 0; i < this->_numberOfSimpleCommands - 1; i++) {
            close(pipes[i][0]);
            close(pipes[i][1]);
        }
        for (int i = 0; i < this->_numberOfSimpleCommands; i++) {
            // signal(SIGCHLD, handler_function);
            wait(NULL);
            // Log without using SIGCHLD, manual simple
            int fd = open("log.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
            char msg[64];
            snprintf(msg, sizeof(msg), "Child %d terminated\n", pid);
            write(fd, msg, strlen(msg));
            close(fd);
        }
    }

    clear();
    prompt();
}

void Command::prompt() {
    printf("myshell>");
    fflush(stdout);
    std::string input;

    // Prevent terminal from exiting when ctrl-c is typed
    signal(SIGINT, SIG_IGN);
    while (true) {
        std::getline(std::cin, input);
        std::vector<Token> tokens = tokenize(input);
        parse(tokens);
    }
}

Command Command::_currentCommand;
SimpleCommand *Command::_currentSimpleCommand;

int main() {
    Command::_currentCommand.prompt();
    return 0;
}
