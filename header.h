#ifndef MAIN_H
#define MAIN_H

/* =======================
   Standard Header Files
   ======================= */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <stddef.h>

/* =======================
   Macro Definitions
   ======================= */
#define BUILTIN        1
#define EXTERNAL       2
#define NO_COMMAND     3

#define MAX_EXTERNAL   152   
#define CMD_LEN        50    
#define PATH_MAX       4096

/* =======================
   Global Variables
   ======================= */
extern char prompt[25];
extern int status;
extern pid_t shell_pid;
extern char *external_cmd[MAX_EXTERNAL];
extern char input_string[50];

/* =======================
   Job Tracking (Stopped Processes)
   ======================= */
typedef struct job
{
    pid_t pid;
    char command[100];
    int stopped;
    int done;
    struct job *next;
} job_t;

extern job_t *job_head;

/* =======================
   ANSI Color Codes
   ======================= */
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"

/* =======================
   Function Prototypes
   ======================= */

/* input + prompt */
void scan_input(char *prompt, char *input_string);
void copy_change(char *prompt, char *input_string);

/* command parsing */
char *get_command(char *input_string);

/* command type checks */
int check_command_type(char *command);
int check_external_command(char *cmd, char **ext_cmd);

/* external command handling */
void extract_external_commands(char **external_commands);
void execute_external_commands(char *input_string);

/* internal commands */
void echo(char *input_string, int status);
void fg_command(void);
void bg_command(void);
void execute_internal_commands(char *input_string);

/* job list functions */
void add_job(pid_t pid, char *cmd);
void print_jobs(void);
job_t *find_job_by_pid(pid_t pid);
void delete_job_by_pid(pid_t pid);

/* signals */
void signal_handler(int sig_num);

#endif /* MAIN_H */
