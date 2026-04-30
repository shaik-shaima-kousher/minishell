#include "header.h"                             // Contains declaration of scan_input()

char prompt[25] = "Minishell$:";                // Shell prompt displayed to the user

char input_string[50];                          // Buffer to store user input                          

/*
===========================================================
main() - Entry point of the mini-shell
-----------------------------------------------------------
Purpose:
    Initializes the mini-shell and starts its execution.
    Performs basic startup tasks and then hands full
    control to scan_input(), which runs the shell loop.

    main() itself does not execute commands or manage jobs.
    This separation keeps startup and execution logic clean.
-----------------------------------------------------------
Responsibilities:
    - Initialize the shell prompt and input buffer
    - Clear the terminal screen
    - Invoke scan_input() to start the shell
===========================================================
*/
int main(int argc, char *argv[])
{
    system("clear");                                // Clear terminal for clean startup

    scan_input(prompt, input_string);               // Start the main shell loop (does not return normally)

    return 0;                                       // Reached only if shell exits
}
