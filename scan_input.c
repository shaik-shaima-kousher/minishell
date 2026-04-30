#include "header.h"  // Custom header file with function prototypes

// Global variables used across the shell
int status;                         // Stores child process status for waitpid()
pid_t shell_pid;                    // PID of the shell process itself
char *external_cmd[MAX_EXTERNAL];   // List of valid external commands

/*
===========================================================
scan_input() - Core execution loop of the mini-shell
-----------------------------------------------------------
Purpose:
    Runs the shell continuously by displaying the prompt,
    reading user commands, classifying them as built-in or
    external, executing them, and managing job control.

Responsibilities:
    - Handle user input and prompt updates
    - Execute built-in commands in the shell process
    - Fork and execute external commands
    - Track stopped jobs (Ctrl+Z)
    - Handle signals for proper job control
===========================================================
*/
void scan_input(char *prompt, char *input_string)
{
    /* ---------- Shell Initialization ---------- */

    shell_pid = getpid();  
    // Save shell PID so signal handler can distinguish
    // between shell and child processes

    signal(SIGINT,  signal_handler);   // Handle Ctrl+C
    signal(SIGTSTP, signal_handler);   // Handle Ctrl+Z
    signal(SIGCHLD, signal_handler);   // Handle child state changes

    extract_external_commands(external_cmd);  
    // Load valid external commands from file into memory


    /* ---------- Main Shell Loop ---------- */

    while (1)
    {
        /* Display prompt */
        printf("%s ", prompt);
        fflush(stdout);

        /* Read user input */
        if (fgets(input_string, 50, stdin) == NULL)
        {
            clearerr(stdin);   // Handle Ctrl+D or input error
            continue;
        }

        /* Clean input */
        input_string[strcspn(input_string, "\n")] = '\0';

        if (input_string[0] == '\0')
            continue;          // Ignore empty input


        /* Handle prompt change */
        if (strncmp(input_string, "PS1=", 4) == 0)
        {
            copy_change(prompt, input_string);
            continue;
        }


        /* Command classification */
        char *cmd = get_command(input_string);
        int type = check_command_type(cmd);


        /* ---------- Built-in Commands ---------- */

        if (type == BUILTIN)
        {
            execute_internal_commands(input_string);
            // Built-ins execute inside the shell itself
            continue;
        }


        /* ---------- External Commands ---------- */

        if (check_external_command(cmd, external_cmd) == EXTERNAL)
        {
            int pid = fork();

            if (pid > 0)  /* Parent (shell) */
            {
                pid_t ret = waitpid(pid, &status, WUNTRACED);
                // Wait for child to exit or stop (Ctrl+Z)

                if (ret > 0 && WIFSTOPPED(status))
                {
                    add_job(ret, input_string);     // Track stopped job

                    job_t *job = find_job_by_pid(ret);
                    if (job)
                        job->stopped = 1;

                    printf("\n[%d] Stopped %s\n", ret, input_string);
                }
            }
            else if (pid == 0)  /* Child */
            {
                signal(SIGINT,  SIG_DFL);
                signal(SIGTSTP, SIG_DFL);
                // Child must respond normally to signals

                execute_external_commands(input_string);
                exit(1);        // Exit if exec fails
            }
            else
            {
                perror("fork failed");
            }
        }
        else
        {
            printf("command not found\n");
        }
    }
}
