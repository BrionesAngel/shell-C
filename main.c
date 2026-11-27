#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ssize_t read_line(char **line, size_t *cap);
void evaluate(char *line, ssize_t len);
char *trim(char str[]);
char *normalizeWhitespaces(char *str);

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
    char echo[] = "echo ";

    if (strcmp(line, quit) == 0)
        exit(0);

    if (strstr(line, echo)) {
        if (strncmp(line, echo, 5) == 0)
            printf("%s\n", line + strlen(echo));

        return;
    }

    if (len > 0)
        printf("%s: command not found", line);

    printf("\n");
}

char *trim(char *str) {
    if (strlen(str) > 0) {
        size_t start = 0;
        size_t end = strlen(str) - 1;
        while (start < end) {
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
