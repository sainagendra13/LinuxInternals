#include "main.h"
/*
1) Prompt (Customisable prompt)
2) External Commands
3) Internal Commands
4) Special variables in echo echo: $?, $$, $SHELL
5) Signal handling
- On pressing ctrl+C, if a program running in foreground, send SIGINT to the program, else if no foreground exits,
re-dsiplay the minishell prompt.
*/
int last_status = 0;
JobNode *head = NULL;
pid_t foreground_pid = 0;
int next_id = 1;

void reap_zombies()
{
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        if (WIFEXITED(status) || WIFSIGNALED(status))
        {
            remove_job(pid);
        }
    }
}

int main()
{

    char input[100], prompt[100] = "minishell$";
    char *args[64];
    // Make shell its own process group leader
    pid_t shell_pid = getpid();

    setpgid(shell_pid, shell_pid);
    tcsetpgrp(STDIN_FILENO, shell_pid);

    // Ignore job control signals
    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTSTP, signal_handler);
    signal(SIGINT, signal_handler);

    while (1)
    {
        reap_zombies();
        int type;
        printf("%s", prompt);
        if (fgets(input, 100, stdin) == NULL)
        {
            if (errno == EINTR)
            {
                clearerr(stdin);
                continue; // just re-display prompt
            }
            else
            {
                break; // EOF (Ctrl+D)
            }
        }
        input[strcspn(input, "\n")] = '\0';

        char *temp_input = strdup(input);
        tokenize(temp_input, args);

        if (args[0] == NULL)
        {
            free(temp_input);
            continue;
        }

        // 2.1 Search for PS=
        if (strncmp(args[0], "PS1=", 4) == 0)
        {
            // 2.2 change the default prompt into new prompt
            if (strchr(input, ' ') != NULL)
            {
                printf("PS1: Command not found\n");
                printf("Please make sure no spaces present\n");
                printf("Usage: PS1=<new_prompt_name>\n");
            }
            else
            { // 2.3 Update prompt with new input
                strcpy(prompt, args[0] + 4);
            }
        }
        else
        {
            int type = check_command_type(args[0]);

            if (type == EXIT_SHELL)
            {
                free(temp_input);
                break;
            }
            else if (type == BUILTIN)
            {
                execute_internal_commands(args);
            }
            else if (type == EXTERNAL)
            {
                extract_external_commands(args);
            }
            else if (type == ECHO)
            {

                echo(args, last_status);
            }
            else
            {
                printf("Incorrect Command: or command not found %s\n", args[0]);
                free(temp_input);
                break;
            }
        }
        free(temp_input);
    }
    return 0;
}