#ifndef MAIN_H
#define MAIN_H
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdio_ext.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>

#define BUILTIN		1
#define EXTERNAL	2
#define NO_COMMAND  3
#define ECHO        4
#define EXIT_SHELL  5

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"

extern int last_status;

typedef struct JobNode {
     int job_id;           // User-friendly ID (1, 2, 3...)
    pid_t pid;
    int status;           // 0: Running, 1: Stopped
    struct JobNode *next;
} JobNode;

extern JobNode *head;
extern pid_t foreground_pid;
extern int next_id;

void tokenize(char *input, char **args);
int find_symbol(char **args, char *symbol);
//void copy_change(char *prompt, char *input_string);
void signal_handler(int sig);

int check_command_type(char *command);
void echo(char **args, int status);
void execute_internal_commands(char **args);
void signal_handler(int sig_num);
void extract_external_commands(char **args);
void show_jobs();
JobNode* find_job_by_id(int id);
void foreground(char **args);
void add_job(pid_t pid, int status);
void remove_job(pid_t pid);
void background(char **args);

#endif