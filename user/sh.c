#include "user.h"

#define MAXCMDS 16  // commands per line (separated by ';')
#define MAXARGS 16  // words per command, including the command name
#define MAXBUF 256  // bytes per line, including the '\n'

#define EXEC_FAILED 127 // child's exit status when exec fails (as in Unix shells)
#define LINE_TOO_LONG -2 // read_command: line was discarded, prompt again

int read_command(char *buf, int nbuf) {
    printf("$ ");
    memset(buf, 0, nbuf);
    int total = 0;
    while (total < nbuf) {
        int m = read(0, buf + total, nbuf - total);
        if (m < 0) return -1;
        if (m == 0) return total;           // EOF (Ctrl-D): run what we have
        total += m;
        if (buf[total-1] == '\n') return total;
    }
    
    char rest[32];
    int m;
    do {
        m = read(0, rest, sizeof(rest));
    } while (m > 0 && rest[m-1] != '\n');
    printf("sh: line too long, max %d characters\n", nbuf - 1);
    return LINE_TOO_LONG;
}

int run_command(char *cmd) {
    char *argv[MAXARGS];
    int argc = 0;

    for (char *tok = strtok(cmd, " \t"); tok != NULL; tok = strtok(NULL, " \t")) {
        if (argc == MAXARGS - 1) {
            printf("sh: too many arguments, max %d\n", MAXARGS - 2);
            return -1;
        }
        argv[argc++] = tok;
    }
    argv[argc] = 0;            // exec needs a null-terminated argv
    if (argc == 0) return -1;  // empty piece, e.g. "a ;; b" or a trailing ';'

    // Background: a trailing "&" word, or '&' stuck to the last word ("loop&")
    int background = 0;
    char *last = argv[argc-1];
    int len = strlen(last);
    if (last[len-1] == '&') {
        background = 1;
        if (len == 1) {
            argv[--argc] = 0;  // "&" on its own: drop the word
            if (argc == 0) return -1;
        } else {
            last[len-1] = '\0'; // "loop&" -> "loop"
        }
    }

    // Built-ins: run inside the shell itself, no fork
    if (strcmp(argv[0], "getpid") == 0) {
        printf("sh: pid %d\n", usergetpid());
        return 0;
    }
    else if (strcmp(argv[0], "exit") == 0) {
        printf("sh: pid %d exiting\n", usergetpid());
        exit(0);
    }

    int pid = fork();
    if (pid < 0) {
        printf("sh: fork failed\n");
        return -1;
    }
    if (pid == 0) {
        exec(argv[0], argv); // only returns on failure
        printf("sh: %s: command not found\n", argv[0]);
        exit(EXEC_FAILED);   // or the child would carry on as a second shell
    }

    if (background) {
        printf("[%d]\n", pid);
        return 0;
    }

    // Foreground: wait for it. Other pids that turn up are background jobs
    // that finished in the meantime.
    int status = -1;
    int w;
    while ((w = wait(&status)) != pid && w >= 0) {
        printf("[%d] done, status %d\n", w, status);
    }
    // Report failures. EXEC_FAILED already printed "command not found".
    if (status != 0 && status != EXEC_FAILED)
        printf("sh: %s exited with status %d\n", argv[0], status);
    return status;
}

int main(void) {
    printf("Welcome to shell: type a line, Ctrl-D to quit\n");
    char buf[MAXBUF];
    while (1) {
        int n = read_command(buf, sizeof(buf) - 1); // keep one byte for the '\0'
        if (n == LINE_TOO_LONG) continue;
        if (n < 0) {
            printf("sh: read error\n");
            exit(1);
        }
        if (n == 0) {
            printf("\nsh: EOF\n");
            break;
        }

        // Get rid of the newline
        buf[n] = '\0';
        while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r'))
            buf[--n] = '\0';

        char *cmds[MAXCMDS];
        int ncmds = 0;
        int too_many = 0;
        char *start = buf;
        for (char *c = buf; ; c++) {
            if (*c == ';' || *c == '\0') {
                int end_of_line = (*c == '\0');
                *c = '\0';
                if (ncmds == MAXCMDS) { too_many = 1; break; }
                cmds[ncmds++] = start;
                if (end_of_line) break;
                start = c + 1;
            }
        }
        if (too_many) {
            printf("sh: too many commands, max %d\n", MAXCMDS);
            continue;
        }

        for (int i = 0; i < ncmds; i++)
            run_command(cmds[i]);
    }
    exit(0);
}
