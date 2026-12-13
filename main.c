#include <ctype.h>
#include <linux/limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    char **tokens;
    size_t size;
    size_t capacity;
} TokenArray;

ssize_t read_line(char **line, size_t *cap);
void evaluate(char *line, TokenArray *tokenArray);
char *trim(char str[]);
char *normalizeWhitespaces(char *str);
TokenArray split(char *str);
void printTokenArray(TokenArray args);
TokenArray getPaths(char *line);
char *searchInPaths(TokenArray paths, char *arg);
bool checkMalloc(char *var);
char *isExec(char *arg);
void checkMemoryTokens(TokenArray args);

int main() {
    setbuf(stdout, NULL);

    char *line = NULL;
    size_t cap = 0;

    TokenArray tokenArray;

    while (true) {
        printf("$ ");
        ssize_t len = read_line(&line, &cap);
        if (len == -1)
            break;
        line = normalizeWhitespaces(line);
        evaluate(line, &tokenArray);
        free(tokenArray.tokens);
    }

    free(line);
    return 0;
}

ssize_t read_line(char **line, size_t *cap) {
    ssize_t len = getline(line, cap, stdin);
    if (len != -1)
        *line = trim(*line);
    return len;
}

void evaluate(char *line, TokenArray *tokenArray) {
    char quit[] = "exit";
    char echo[] = "echo";
    char type[] = "type";
    char pwd[] = "pwd";
    char cd[] = "cd";

    *tokenArray = split(line);

    if (tokenArray->size == 0)
        return;

    char *arg = tokenArray->tokens[0];

    if (strcmp(arg, quit) == 0)
        exit(0);

    else if (strcmp(arg, pwd) == 0) {
        char cwd[PATH_MAX];

        if (getcwd(cwd, sizeof(cwd)))
            printf("%s\n", cwd);
        else
            perror("getcwd");
        return;

    } else if (tokenArray->size == 2 && strcmp(arg, cd) == 0) {
        char *arg1 = tokenArray->tokens[1];

        if (strcmp(arg1, "~") == 0) {
            char *home = getenv("HOME");

            if (home != NULL) {
                if (chdir(home) != 0)
                    perror("cd");
            } else {
                fprintf(stderr, "cd: HOME not set\n");
            }
        } else if (chdir(arg1) != 0)
            perror("cd");
        return;
    } else if (tokenArray->size == 2 && strcmp(arg, type) == 0) {
        char *arg1 = tokenArray->tokens[1];

        if (strcmp(arg1, quit) == 0 || strcmp(arg1, echo) == 0 ||
            strcmp(arg1, type) == 0 || strcmp(arg1, pwd) == 0 ||
            strcmp(arg1, cd) == 0) {
            printf("%s is a shell builtin\n", arg1);
            return;
        }

        char *execPath = isExec(arg1);

        if (execPath != NULL) {
            printf("%s is %s\n", arg1, execPath);
        } else {
            printf("%s: not found\n", arg1);
        }

        free(execPath);
        return;
    } else if (strcmp(arg, echo) == 0) {
        for (size_t i = 1; i < tokenArray->size; i++) {
            if (i > 1)
                printf(" ");
            printf("%s", tokenArray->tokens[i]);
        }
        printf("\n");

        return;
    } else {
        pid_t pid = fork();

        if (pid == 0) {
            int exec = execvp(arg, tokenArray->tokens);
            if (exec == -1) {
                printf("command not found\n");
                _exit(1);
            }
        } else if (pid > 0) {
            waitpid(pid, NULL, 0);
        } else {
            exit(1);
        }

        return;
    }

    printf("command not found\n");
}

char *isExec(char *arg) {
    char *path = getenv("PATH");
    if (path == NULL) {
        printf("%s: not found\n", arg);
        return false;
    }
    char *copyPath = strdup(path);

    TokenArray paths = getPaths(copyPath);
    char *searchPath = searchInPaths(paths, arg);

    free(copyPath);
    free(paths.tokens);
    if (searchPath == NULL)
        return NULL;

    return searchPath;
}

char *searchInPaths(TokenArray paths, char *arg) {
    size_t idx = 0;
    size_t len = paths.size;
    char *searchPath;

    while (idx < len) {
        char *token = *(paths.tokens + idx);

        size_t lenTarget = strlen(token) + strlen(arg) + 2;
        searchPath = malloc(lenTarget);
        checkMalloc(searchPath);

        searchPath[0] = '\0';
        strcat(searchPath, token);
        strcat(searchPath, "/");
        strcat(searchPath, arg);

        if (access(searchPath, X_OK) == 0) {
            return searchPath;
        } else
            free(searchPath);
        idx++;
    }
    return NULL;
}

TokenArray getPaths(char *path) {
    TokenArray paths;
    paths.tokens = malloc(sizeof(char *) * 5);
    if (paths.tokens == NULL)
        exit(1);
    paths.size = 0;
    paths.capacity = 5;

    char *token = strtok(path, ":");
    while (token != NULL) {
        if (paths.size == paths.capacity) {
            char **temp =
                realloc(paths.tokens, sizeof(char *) * (paths.capacity + 5));
            if (temp != NULL) {
                paths.tokens = temp;
                paths.capacity += 5;
            } else {
                exit(1);
            }
        }

        *(paths.tokens + paths.size) = token;
        paths.size++;
        token = strtok(NULL, ":");
    }
    return paths;
}

char *trim(char *str) {
    if (strlen(str) > 0) {
        size_t start = 0;
        size_t end = strlen(str) - 1;
        while (start <= end) {
            if (!isspace(*(str + start)) && !isspace(*(str + end)))
                break;
            else if (isspace(*(str + start)))
                start++;
            else if (end > 0 && isspace(*(str + end)))
                end--;
        }
        size_t length = end - start + 1;
        memmove(str, str + start, length);
        str[length] = '\0';
    }
    return str;
}

char *normalizeWhitespaces(char *str) {
    size_t idx = 0;
    size_t len = strlen(str);
    while (*(str + idx) != '\0') {
        if (idx > 0 && isspace(*(str + idx - 1)) && isspace(*(str + idx))) {
            size_t idxSpaces = idx;
            size_t spaces = 0;
            while (isspace(*(str + idxSpaces))) {
                spaces++;
                idxSpaces++;
            }
            memmove(str + idx, str + idxSpaces, len - idx);
            len -= spaces;
            continue;
        }
        idx++;
    }
    return str;
}

TokenArray split(char *str) {
    if (str == NULL || str[0] == '\0')
        return (TokenArray){NULL, 0, 0};
    TokenArray args;
    args.tokens = malloc(sizeof(char *) * 5);

    if (args.tokens == NULL)
        exit(1);

    args.size = 0;
    args.capacity = 5;

    char *token = strtok(str, " \t\n");

    while (token != NULL) {
        checkMemoryTokens(args);

        *(args.tokens + args.size) = token;
        args.size++;

        token = strtok(NULL, " \t\n");
    }

    checkMemoryTokens(args);
    *(args.tokens + args.size) = NULL;
    return args;
}

void checkMemoryTokens(TokenArray args) {
    if (args.size == args.capacity) {
        char **temp =
            realloc(args.tokens, sizeof(char *) * (args.capacity + 5));

        if (temp != NULL) {
            args.tokens = temp;

            args.capacity += 5;
        } else
            exit(1);
    }
}

bool checkMalloc(char *var) {
    if (var != NULL)
        return 0;
    free(var);
    exit(1);
}
