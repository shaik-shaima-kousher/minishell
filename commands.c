#include "header.h" // include custom shell header with job struct, constants, and function prototypes

// Array of built-in shell commands for quick lookup
char *builtins[] = {
    "echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
    "set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
    "exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help", 
    "jobs", "fg", "bg", NULL
};

// Head of linked list storing background/stopped jobs
job_t *job_head = NULL;

/*============================================
copy_change() - Change the shell prompt
============================================*/
/*
Purpose:
   Updates the shell prompt string when user inputs PS1=<new_prompt>.
Input:
   - prompt: current prompt buffer
   - input_string: user input (expected to start with "PS1=")
Behavior:
   - Validates prompt (non-empty, no spaces)
   - Copies valid new prompt to prompt buffer
Returns: void
*/
void copy_change(char *prompt, char *input_string)
{
    if (strncmp(input_string, "PS1=", 4) != 0) // check if input starts with "PS1="
        return; // if not, do nothing

    if (input_string[4] == '\0' || strchr(input_string + 4, ' ')) // check empty or spaces
    {
        printf("Error: Invalid Prompt\n"); // invalid prompt
        return; // exit function
    }

    strcpy(prompt, input_string + 4); // copy new prompt into buffer
}

/*============================================
get_command() - Extract the command name from input
============================================*/
/*
Purpose:
   Retrieves the first word of the user input.
Input:
   - input_string: full command line
Returns: pointer to command string
*/
char* get_command(char *input_string)
{
    int i = 0; // index for input
    static char cmd[50]; // buffer to store command

    while(input_string[i] != ' ' && input_string[i] != '\0') // loop until space or null
    {
        cmd[i] = input_string[i]; // copy char to buffer
        i++; // increment index
    }
    cmd[i] = '\0'; // terminate string

    return cmd; // return command pointer
}

/*============================================
check_command_type() - Determine if a command is built-in
============================================*/
/*
Purpose:
   Checks whether a command matches any built-in command.
Input:
   - cmd: command string
Returns:
   1 if built-in, 0 if external
*/
int check_command_type(char *cmd)
{
    int i = 0; // index for loop

    while(builtins[i] != NULL) // iterate built-in commands
    {
        if(strcmp(cmd, builtins[i]) == 0) // compare with input
            return 1; // found built-in
        i++; // move to next
    }
    return 0; // not built-in
}

/*============================================
check_external_command() - Determine if a command is external
============================================*/
/*
Purpose:
   Checks if command exists in external_cmd array.
Input:
   - cmd: command string
   - external_cmd: array of external command strings
Returns:
   2 if found, 0 if not
*/
int check_external_command(char *cmd, char **external_cmd)
{
    int i = 0; // index for loop
    while(external_cmd[i] != NULL) // iterate external commands
    {
        if(strcmp(cmd, external_cmd[i]) == 0) // compare command
            return 2; // found external
        i++; // next
    }
    return 0; // not found
}

/*============================================
extract_external_commands() - Load external commands from file
============================================*/
/*
Purpose:
   Reads valid external commands from file and stores in array.
Input:
   - external_cmd: array to store commands
Behavior:
   - Clears old commands
   - Opens file
   - Reads line by line, stores each command
Returns: void
*/
void extract_external_commands(char **external_cmd)
{
    char buf[CMD_LEN]; // buffer for command
    char ch; // character read from file
    int pos = 0; // position in buffer
    int idx = 0; // index in array

    int i = 0; // free old entries
    while (external_cmd[i] != NULL)
    {
        free(external_cmd[i]); // free memory
        external_cmd[i] = NULL;
        i++;
    }

    int fd = open("external_cmd.txt", O_RDONLY); // open file
    if (fd == -1)
    {
        perror("open"); // error if cannot open
        return;
    }

    while (read(fd, &ch, 1) == 1 && idx <= MAX_EXTERNAL) // read char by char
    {
        if (ch == '\n' || ch == '\r' || ch == '\0') // line ends
        {
            if (pos > 0) // avoid empty lines
            {
                buf[pos] = '\0'; // terminate buffer

                external_cmd[idx] = malloc(strlen(buf) + 1); // allocate memory
                strcpy(external_cmd[idx], buf); // copy command
                idx++; // next index
                pos = 0; // reset buffer position
            }
        }
        else
        {
            if (pos < CMD_LEN - 1)
                buf[pos++] = ch; // store char
        }
    }

    if (pos > 0 && idx <= MAX_EXTERNAL) // store last line if not empty
    {
        buf[pos] = '\0';
        external_cmd[idx] = malloc(strlen(buf) + 1);
        strcpy(external_cmd[idx], buf);
        idx++;
    }

    external_cmd[idx] = NULL; // terminate array
    close(fd); // close file
}

/*============================================
execute_external_commands() - Run external commands
============================================*/
/*
Purpose:
   Executes commands not built-in.
Input:
   - input_string: full command line
Behavior:
   - Tokenizes input
   - Checks for pipes
   - Executes directly or with pipes
Returns: void
*/
void execute_external_commands(char *input_string)
{
    char *argv[20]; // argument array
    int i = 0; // index

    // Tokenize input string into argv
    char *token = strtok(input_string, " ");
    while (token != NULL)
    {
        argv[i++] = token; // store token
        token = strtok(NULL, " ");
    }
    argv[i] = NULL; // terminate argv

    // Count pipes
    int pipe_count = 0;
    for (i = 0; argv[i] != NULL; i++)
        if (strcmp(argv[i], "|") == 0)
            pipe_count++; // increment pipe count

    // No pipes, simple exec
    if (pipe_count == 0)
    {
        execvp(argv[0], argv); // execute
    }
    else
    {
        int cmd_index[10]; // start index of each command
        int cmd_count = 0;

        cmd_index[cmd_count++] = 0; // first command starts at 0

        // Identify start index of each piped command
        for (i = 0; argv[i] != NULL; i++)
        {
            if (strcmp(argv[i], "|") == 0)
            {
                argv[i] = NULL; // replace pipe with NULL
                cmd_index[cmd_count++] = i + 1; // next command start
            }
        }

        int prev_fd = -1; // previous pipe read end
        pid_t pids[10]; // store child PIDs

        for (i = 0; i < cmd_count; i++)
        {
            int fd[2]; // pipe file descriptors

            if (i < cmd_count - 1)
                pipe(fd); // create pipe for all but last

            pid_t pid = fork(); // create child
            pids[i] = pid; // store PID

            if (pid == 0) // child
            {
                if (prev_fd != -1) // not first command
                {
                    dup2(prev_fd, 0); // redirect stdin
                    close(prev_fd); // close old fd
                }

                if (i < cmd_count - 1) // not last command
                {
                    dup2(fd[1], 1); // redirect stdout
                    close(fd[0]); // close read end
                    close(fd[1]); // close write end after dup2
                }

                execvp(argv[cmd_index[i]], &argv[cmd_index[i]]); // execute command
                perror("execvp"); // error if fails
                exit(1);
            }

            // parent
            if (prev_fd != -1)
                close(prev_fd); // close previous read end

            if (i < cmd_count - 1)
            {
                close(fd[1]); // close write end
                prev_fd = fd[0]; // save read end for next
            }
        }

        // wait for all children
        for (i = 0; i < cmd_count; i++)
            waitpid(pids[i], NULL, 0);
    }
}
/*============================================
execute_internal_commands() - Execute built-in shell commands
============================================*/
/*
Purpose:
   Handles commands built into the shell without creating new process.
Input:
   - input_string: full user input
Behavior:
   - Compares input_string to known built-in commands:
       "exit" -> terminate shell
       "pwd" -> print current working directory
       "cd <dir>" -> change directory
       "echo ..." -> print text or variables ($$, $?, $SHELL)
       "jobs" -> list jobs
       "fg" -> bring stopped job to foreground
       "bg" -> resume stopped job in background
Returns: void
*/
void execute_internal_commands(char *input_string)
{
    if (strcmp(input_string, "exit") == 0) // check exit
    {
        printf("Exiting Shell....\n"); // message
        exit(0); // terminate
    }
    else if (strcmp(input_string, "pwd") == 0) // check pwd
    {
        char buf[PATH_MAX]; // buffer for path
        if (getcwd(buf, PATH_MAX) != NULL) // get current directory
        {
            printf("%s\n", buf); // print path
        }
        else
        {
            perror("getcwd"); // error
        }
    }
    else if (strncmp(input_string, "cd", 2) == 0) // check cd
    {
        char *dir = input_string + 2; // pointer after "cd"
        while (*dir == ' ') dir++; // skip leading spaces

        if (*dir == '\0') // no directory provided
        {
            printf("cd: missing argument\n"); // error message
        }
        else
        {
            if (chdir(dir) != 0) // attempt directory change
            {
                perror("cd"); // print error
            }
        }
    }
    else if (strncmp(input_string, "echo", 4) == 0) // check echo
    {
        echo(input_string, status); // call echo function
    }
    else if (strcmp(input_string, "jobs") == 0) // check jobs
    {
        print_jobs(); // list jobs
    }
    else if (strcmp(input_string, "fg") == 0) // check fg
    {
        fg_command(); // bring job to foreground
    }
    else if (strcmp(input_string, "bg") == 0) // check bg
    {
        bg_command(); // resume job in background
    }
}

/*============================================
echo() - Handle the shell's echo command
============================================*/
/*
Purpose:
   Prints text or special shell variables.
Input:
   - input_string: full user input
   - status: last foreground process exit status
Behavior:
   - Skips "echo" keyword
   - Prints special variables $$, $?, $SHELL or text
Returns: void
*/
void echo(char *input_string, int status)
{
    char *ptr = input_string + 4; // skip "echo"
    while (*ptr == ' ') ptr++; // skip leading spaces

    if (strcmp(ptr, "$$") == 0) // print shell PID
    {
        printf("%d\n", getpid());
        return;
    }
    if (strcmp(ptr, "$?") == 0) // print last exit status
    {
        if (WIFEXITED(status))
        {
            printf("%d\n", WEXITSTATUS(status));
        }
        else if (WIFSIGNALED(status))
        {
            printf("%d\n", 128 + WTERMSIG(status));
        }
        return;
    }
    if (strcmp(ptr, "$SHELL") == 0) // print SHELL environment
    {
        printf("%s\n", getenv("SHELL"));
    }
    else
    {
        printf("%s\n", ptr); // print regular text
    }
}

/*============================================
signal_handler() - Handle shell signals
============================================*/
/*
Purpose:
   Handles signals for job control: SIGINT, SIGTSTP, SIGCHLD.
Input:
   - signum: signal number
Behavior:
   - SIGINT/SIGTSTP: print prompt without exiting shell
   - SIGCHLD: update job list statuses for stopped, continued, or exited child processes
Returns: void
*/
void signal_handler(int signum)
{
    pid_t pid;

    if (signum == SIGINT || signum == SIGTSTP) // Ctrl+C or Ctrl+Z
    {
        if (getpid() == shell_pid) // only shell itself
        {
            printf("\n%s ", prompt); // print prompt
            fflush(stdout); // flush output
        }
        return;
    }
    if (signum != SIGCHLD) return; // ignore other signals

    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0)
    {
        job_t *job = find_job_by_pid(pid); // find job by PID
        if (!job) continue;

        if (WIFSTOPPED(status)) job->stopped = 1; // mark stopped
        else if (WIFCONTINUED(status)) job->stopped = 0; // mark continued
        else if (WIFEXITED(status) || WIFSIGNALED(status)) job->done = 1; // mark done
    }
}

/*============================================
add_job() - Add a job to the linked list
============================================*/
/*
Purpose:
   Adds a new job to the shell's job list.
Input:
   - pid: process ID
   - cmd: command string
Behavior:
   - Allocates memory for new job
   - Sets PID, command, next pointer
   - Appends to end of job list
Returns: void
*/
void add_job(pid_t pid, char *cmd)
{
    if (pid <= 0) return; // invalid PID

    job_t *new = malloc(sizeof(job_t)); // allocate memory
    if (!new) return; // allocation failed

    new->pid = pid; // set PID
    strncpy(new->command, cmd, sizeof(new->command) - 1); // copy command
    new->command[sizeof(new->command) - 1] = '\0'; // ensure null-termination
    new->next = NULL; // last node

    if (!job_head) // if list empty
    {
        job_head = new; // new head
        return;
    }

    job_t *temp = job_head; // traverse to end
    while (temp->next) temp = temp->next;
    temp->next = new; // append
}

/*============================================
print_jobs() - List all jobs
============================================*/
/*
Purpose:
   Prints all current jobs with status.
Behavior:
   - Iterates job list
   - Prints Running, Stopped, or Done with PID
Returns: void
*/
void print_jobs(void)
{
    job_t *job = job_head;
    int has_active = 0;
    int i = 1;

    while (job) // first pass: check for active jobs
    {
        if (!job->done) { has_active = 1; break; }
        job = job->next;
    }

    if (!has_active) 
    { 
        printf("jobs: current: no such jobs\n"); 
        return; 
    }

    job = job_head; // second pass: print jobs
    while (job)
    {
        if (job->done)
            printf("[%d] Done %s [%d]\n", i, job->command, job->pid);
        else if (job->stopped)
            printf("[%d] Stopped %s [%d]\n", i, job->command, job->pid);
        else
            printf("[%d] Running %s [%d]\n", i, job->command, job->pid);

        job = job->next; i++;
    }
}


/*============================================
fg_command() - Bring a stopped job to foreground
============================================*/
/*
Purpose:
   Resumes first stopped job in foreground.
Behavior:
   - Finds stopped job
   - Prints job info
   - Sends SIGCONT
   - Waits for completion or stop
Returns: void
*/
void fg_command(void)
{
    job_t *job = job_head;

    while (job && job->stopped == 0) 
    job = job->next; // find first stopped

    if (!job)
    { 
        printf("fg: current: no such stopped jobs\n"); 
        return; 
    }

    printf("[%d] %s\n", job->pid, job->command); // print job info

    if (kill(job->pid, SIGCONT) < 0)
    { 
        perror("fg"); 
        return; 
    } // resume job
    job->stopped = 0;

    waitpid(job->pid, &status, WUNTRACED); // wait for stop or exit

    if (WIFSTOPPED(status)) job->stopped = 1; // mark stopped
    else job->done = 1; // mark done
}

/*============================================
bg_command() - Resume a stopped job in background
============================================*/
/*
Purpose:
   Resumes first stopped job in background.
Behavior:
   - Finds stopped job
   - Prints job info with &
   - Sends SIGCONT
   - Updates stopped status
Returns: void
*/
void bg_command(void)
{
    job_t *job = job_head;

    while (job && job->stopped == 0) 
    job = job->next; // find stopped job

    if (!job) 
    {
        printf("bg: current: no such stopped jobs\n"); 
        return; 
    }

    printf("[%d]+ %s &\n", job->pid, job->command); // print job

    if (kill(job->pid, SIGCONT) < 0)// resume
    { 
        perror("bg"); 
        return; 
    } 
    job->stopped = 0; // mark running
}

/*============================================
find_job_by_pid() - Locate job by PID
============================================*/
/*
Purpose:
   Returns pointer to job with given PID.
Behavior:
   - Iterates job list
   - Returns job or NULL if not found
Returns: pointer to job_t or NULL
*/
job_t *find_job_by_pid(pid_t pid)
{
    job_t *job = job_head;
    while (job)
    {
        if (job->pid == pid) 
        return job; // match found
        job = job->next; // next node
    }
    return NULL; // not found
}

/*============================================
delete_job_by_pid() - Remove a job from list
============================================*/
/*
Purpose:
   Deletes a job from job list using PID.
Behavior:
   - Traverses list
   - Updates links and frees memory
Returns: void
*/
void delete_job_by_pid(pid_t pid)
{
    job_t *curr = job_head;
    job_t *prev = NULL;

    while (curr)
    {
        if (curr->pid == pid) // found job
        {
            if (prev) prev->next = curr->next; // skip current
            else job_head = curr->next; // head removal

            free(curr); // free memory
            return;
        }
        prev = curr; // move forward
        curr = curr->next;
    }
}
