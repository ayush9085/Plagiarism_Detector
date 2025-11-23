// tokenizer.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "tokenizer.h"

/* Convert entire buffer to lowercase + replace punctuation with spaces */
static void normalize_text(char *s) {
    for (int i = 0; s[i]; i++) {
        if (isalpha((unsigned char)s[i]))
            s[i] = (char)tolower((unsigned char)s[i]);
        else
            s[i] = ' ';
    }
}

/* Load stopwords from file */
int tokenizer_load_stopwords(const char *path, char ***out_words) {
    FILE *f = fopen(path, "r");
    if (!f) {
        *out_words = NULL;
        return 0;  // no stopwords file → allowed
    }

    char **list = NULL;
    int count = 0, cap = 32;
    list = malloc(cap * sizeof(char*));

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        // trim whitespace/newlines
        size_t len = strlen(line);
        while (len && (line[len-1] == '\n' || line[len-1] == '\r' || isspace(line[len-1])))
            line[--len] = '\0';

        if (len == 0) continue;

        if (count >= cap) {
            cap *= 2;
            list = realloc(list, cap * sizeof(char*));
        }

        list[count] = strdup(line);
        count++;
    }

    fclose(f);
    *out_words = list;
    return count;
}

/* Free stopwords */
void tokenizer_free_wordlist(char **words, int n) {
    if (!words) return;
    for (int i = 0; i < n; i++)
        free(words[i]);
    free(words);
}

/* Tokenize + remove stopwords */
char **tokenize_and_filter(const char *text, char **stopwords, int stop_n, int *out_n) {
    *out_n = 0;

    if (!text || strlen(text) == 0)
        return NULL;

    // duplicate buffer because strtok modifies it
    char *buf = strdup(text);
    if (!buf) return NULL;

    normalize_text(buf);

    char *saveptr;
    char *tok = strtok_r(buf, " \t\r\n", &saveptr);

    char **tokens = NULL;
    int count = 0, cap = 64;
    tokens = malloc(cap * sizeof(char*));

    while (tok) {
        int skip = 0;

        // remove stopwords
        for (int i = 0; i < stop_n; i++) {
            if (strcmp(tok, stopwords[i]) == 0) {
                skip = 1;
                break;
            }
        }

        if (!skip) {
            if (count >= cap) {
                cap *= 2;
                tokens = realloc(tokens, cap * sizeof(char*));
            }
            tokens[count++] = strdup(tok);
        }

        tok = strtok_r(NULL, " \t\r\n", &saveptr);
    }

    free(buf);

    *out_n = count;
    return tokens;
}

/* Free token list */
void tokenizer_free_tokens(char **tokens, int n) {
    if (!tokens) return;
    for (int i = 0; i < n; i++)
        free(tokens[i]);
    free(tokens);
}
