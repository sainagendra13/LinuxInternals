#include "main.h"

extern char **environ;

char *builtins[] = {
    "cd", "pwd", "set", "help", "jobs",
    "unset", "mkdir", "rmdir",
    "fg", "bg", "exit", NULL};

/* ================= TOKENIZER ================= */

void tokenize(char *input, char **args)
{
    char *token = strtok(input, " \n\t");
    int i = 0;

    while (token != NULL && i < 63)
    {
        args[i++] = token;
        token = strtok(NULL, " \n\t");
    }
    args[i] = NULL;
}

/* ================= SYMBOL FINDER ================= */

int find_symbol(char **args, char *symbol)
{
    for (int i = 0; args[i] != NULL; i++)
    {
        if (strcmp(args[i], symbol) == 0)
            return i;
    }
    return -1;
}

/* ================= ECHO ================= */

void echo(char **args, int status)
{
    for (int i = 1; args[i] != NULL; i++)
    {
        if (strcmp(args[i], "$?") == 0)
            printf("%d", status);
        else if (strcmp(args[i], "$$") == 0)
            printf("%d", getpid());
        else if (strcmp(args[i], "$SHELL") == 0)
            printf("/bin/minishell");
        else
            printf("%s", args[i]);

        if (args[i + 1])
            printf(" ");
    }
    printf("\n");
}

/* ================= WAIT FUNCTION ================= */

void waitfunction(pid_t pid)
{
    int status;

    if (waitpid(pid, &status, WUNTRACED) == -1)
    {
        perror("waitpid");
        return;
    }

    if (WIFEXITED(status))
        last_status = WEXITSTATUS(status);

    else if (WIFSIGNALED(status))
        last_status = 128 + WTERMSIG(status);

    else if (WIFSTOPPED(status))
    {
        printf("\n[%d] %d Stopped\n", next_id, pid);
        add_job(pid, 1); // stopped
    }
}

/* ================= PIPELINE ================= */

void execute_pipeline(char ***cmds, int cmd_count, int background)
{
    int pipefd[2];
    int prev_read = -1;
    pid_t pids[cmd_count];

    for (int i = 0; i < cmd_count; i++)
    {
        if (i < cmd_count - 1)
        {
            if (pipe(pipefd) < 0)
            {
                perror("pipe");
                return;
            }
        }

        pids[i] = fork();

        if (pids[i] == 0)
        {
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);

            setpgid(0, (i == 0) ? 0 : pids[0]);

            if (prev_read != -1)
            {
                dup2(prev_read, STDIN_FILENO);
                close(prev_read);
            }

            if (i < cmd_count - 1)
            {
                close(pipefd[0]);
                dup2(pipefd[1], STDOUT_FILENO);
                close(pipefd[1]);
            }

            execvp(cmds[i][0], cmds[i]);
            perror("minishell");
            exit(127);
        }

        if (i == 0)
            foreground_pid = pids[0];

        setpgid(pids[i], pids[0]);

        if (prev_read != -1)
            close(prev_read);

        if (i < cmd_count - 1)
        {
            close(pipefd[1]);
            prev_read = pipefd[0];
        }
    }

    if (!background)
    {
        for (int i = 0; i < cmd_count; i++)
        {
            waitfunction(pids[i]);
        }
            
    }
    else
    {
        add_job(pids[0], 0);
        printf("[%d] %d running in background\n", next_id - 1, pids[0]);
    }

    foreground_pid = 0;
}

/* ================= EXTERNAL ================= */

void extract_external_commands(char **args)
{
    int background = 0;
    int i = 0;

    while (args[i] != NULL)
        i++;

    if (i > 0 && strcmp(args[i - 1], "&") == 0)
    {
        background = 1;
        args[i - 1] = NULL;
    }
    //  printf("Debug: background=  %d\n",background);
    int pipe_pos = find_symbol(args, "|");

    /* ===== PIPELINE ===== */

    if (pipe_pos != -1)
    {
        char **cmds[20];
        int cmd_count = 0;

        cmds[cmd_count++] = &args[0];

        for (int i = 0; args[i] != NULL; i++)
        {
            if (strcmp(args[i], "|") == 0)
            {
                args[i] = NULL;
                cmds[cmd_count++] = &args[i + 1];
            }
        }

        execute_pipeline(cmds, cmd_count, background);
        return;
    }

    /* ===== NORMAL EXTERNAL ===== */

    pid_t pid = fork();

    if (pid == 0)
    {
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);

        setpgid(0, 0);
        if (!background)
        tcsetpgrp(STDIN_FILENO, getpid());
        /* Redirection support (multiple allowed) */
        for (int j = 0; args[j] != NULL; j++)
        {
            if (strcmp(args[j], "<") == 0)
            {
                int fd = open(args[j + 1], O_RDONLY);
                if (fd < 0)
                {
                    perror("minishell");
                    exit(1);
                }
                dup2(fd, STDIN_FILENO);
                close(fd);
                args[j] = NULL;
            }
            else if (strcmp(args[j], ">") == 0)
            {
                int fd = open(args[j + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0)
                {
                    perror("minishell");
                    exit(1);
                }
                dup2(fd, STDOUT_FILENO);
                close(fd);
                args[j] = NULL;
            }
            else if (strcmp(args[j], ">>") == 0)
            {
                int fd = open(args[j + 1], O_WRONLY | O_CREAT | O_APPEND, 0644);
                if (fd < 0)
                {
                    perror("minishell");
                    exit(1);
                }
                dup2(fd, STDOUT_FILENO);
                close(fd);
                args[j] = NULL;
            }
        }

        execvp(args[0], args);
        perror("minishell");
        exit(127);
    }

    setpgid(pid, pid);

    if (!background)
    {
        foreground_pid = pid;
        tcsetpgrp(STDIN_FILENO, pid);
        waitfunction(pid);
        tcsetpgrp(STDIN_FILENO, getpid());
        foreground_pid = 0;
    }
    else
    {
        // setpgid(pid, pid);
        add_job(pid, 0);
        printf("[%d] %d running in background\n", next_id - 1, pid);
    }
}

/* ================= INTERNAL ================= */

void execute_internal_commands(char **args)
{
    if (strcmp(args[0], "cd") == 0)
    {
        if (!args[1])
            chdir(getenv("HOME"));
        else if (chdir(args[1]) != 0)
            perror("minishell: cd");
    }

    else if (strcmp(args[0], "pwd") == 0)
    {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)))
            printf("%s\n", cwd);
        else
            perror("minishell: pwd");
    }

    else if (strcmp(args[0], "set") == 0)
    {
        for (char **env = environ; *env; env++)
            printf("%s\n", *env);
    }

    else if (strcmp(args[0], "help") == 0)
    {
        printf("Builtins: cd pwd set help unset exit sleep mkdir rmdir jobs fg bg echo\n");
    }

    else if (strcmp(args[0], "unset") == 0)
    {
        if (args[1])
            unsetenv(args[1]);
    }

    else if (strcmp(args[0], "sleep") == 0)
    {
        if (args[1])
            sleep(atoi(args[1]));
    }

    else if (strcmp(args[0], "mkdir") == 0)
    {
        if (args[1] && mkdir(args[1], 0777) != 0)
            perror("minishell: mkdir");
    }

    else if (strcmp(args[0], "rmdir") == 0)
    {
        if (args[1] && rmdir(args[1]) != 0)
            perror("minishell: rmdir");
    }

    else if (strcmp(args[0], "jobs") == 0)
        show_jobs();

    else if (strcmp(args[0], "fg") == 0)
        foreground(args);

    else if (strcmp(args[0], "bg") == 0)
        background(args);
}

/* ================= CHECK COMMAND TYPE ================= */

int check_command_type(char *command)
{
    if (!command)
        return -1;

    if (strcmp(command, "exit") == 0)
        return EXIT_SHELL;

    if (strcmp(command, "echo") == 0)
        return ECHO;

    for (int i = 0; builtins[i] != NULL; i++)
    {
        if (strcmp(builtins[i], command) == 0)
            return BUILTIN;
    }

    return EXTERNAL;
}