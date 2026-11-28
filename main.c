#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char **tokens;
    size_t size;
    size_t capacity;
} TokenArray;

ssize_t read_line(char **line, size_t *cap);
void evaluate(char *line, ssize_t len);
char *trim(char str[]);
char *normalizeWhitespaces(char *str);
TokenArray split(char *str);
void printTokenArray(TokenArray args);

int main(int argc, char *argv[]) {
    setbuf(stdout, NULL);

    char *line = NULL;
    size_t cap = 0;

    while (true) {
        printf("$ ");
        ssize_t len = read_line(&line, &cap);
        if (len == -1)
            break;
        line = normalizeWhitespaces(line);
        evaluate(line, len);
    }

    free(line);
    return 0;
}

ssize_t read_line(char **line, size_t *cap) {
    ssize_t len = getline(line, cap, stdin);
    *line = trim(*line);
    return len;
}

void evaluate(char *line, ssize_t len) {
    char quit[] = "exit";
    char echo[] = "echo";
    char type[] = "type";

    TokenArray tokenArray = split(line);
    char *command = tokenArray.tokens[0];

    if (strcmp(command, quit) == 0)
        exit(0);

    else if (tokenArray.size == 2) {

        if (strcmp(command, type) && (strcmp(tokenArray.tokens[1], quit) ||
                                      strcmp(tokenArray.tokens[1], echo) ||
                                      strcmp(tokenArray.tokens[1], type)))
            printf("%s is a shell builtin", tokenArray.tokens[1]);
        else
            printf("%s: not found", tokenArray.tokens[1]);

    }

    else if (strcmp(command, echo) == 0) {
        for (size_t i = 1; i < tokenArray.size; i++)
            printf("%s ", tokenArray.tokens[i]);
    } else {
        printf("command not found");
    }

    printf("\n");
}

char *trim(char *str) {
    if (strlen(str) > 0) {
        size_t start = 0;
        size_t end = strlen(str) - 1;
        while (start <= end) {
            if (!isspace(*(str + start)) && !isspace(*(str + end)))
                break;

            if (isspace(*(str + start)))
                start++;
            if (isspace(*(str + end)))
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

void printTokenArray(TokenArray args) {
    printf("size array: %zu\n", args.size);
    for (ssize_t idx = 0; idx < args.size; idx++) {
        printf("array %zu: %s\n", idx, *(args.tokens + idx));
    }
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
        if (args.size == args.capacity) {
            char **temp =
                realloc(args.tokens, sizeof(char *) * (args.capacity + 5));

            if (temp != NULL) {
                args.tokens = temp;

                args.capacity += 5;
            } else
                exit(1);
        }

        *(args.tokens + args.size) = token;
        args.size++;

        token = strtok(NULL, " \t\n");
    }
    return args;
}
