// similarity.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "similarity.h"

/* ------------------- JACCARD SIMILARITY -------------------
   Jaccard = |Intersection| / |Union|
   Works on unique words
------------------------------------------------------------ */

double compute_jaccard(char **tokens1, int n1, char **tokens2, int n2) {
    if ((n1 == 0 && n2 == 0))
        return 1.0;
    if (!tokens1 || !tokens2)
        return 0.0;

    // Build unique set for tokens1
    char **set1 = malloc(n1 * sizeof(char*));
    int s1 = 0;
    for (int i = 0; i < n1; i++) {
        int ok = 1;
        for (int j = 0; j < s1; j++) {
            if (strcmp(tokens1[i], set1[j]) == 0) { ok = 0; break; }
        }
        if (ok) set1[s1++] = tokens1[i];
    }

    // Unique set for tokens2
    char **set2 = malloc(n2 * sizeof(char*));
    int s2 = 0;
    for (int i = 0; i < n2; i++) {
        int ok = 1;
        for (int j = 0; j < s2; j++) {
            if (strcmp(tokens2[i], set2[j]) == 0) { ok = 0; break; }
        }
        if (ok) set2[s2++] = tokens2[i];
    }

    // Intersection count
    int intersection = 0;
    for (int i = 0; i < s1; i++) {
        for (int j = 0; j < s2; j++) {
            if (strcmp(set1[i], set2[j]) == 0) {
                intersection++;
                break;
            }
        }
    }

    // Union = s1 + s2 - intersection
    int uni = s1 + s2 - intersection;
    double result = (uni == 0) ? 1.0 : ((double)intersection / (double)uni);

    free(set1);
    free(set2);

    return result;
}

/* ------------------- COSINE SIMILARITY --------------------
   Cosine = dot(tf1, tf2) / (|tf1| * |tf2|)
   Uses term-frequency vectors
------------------------------------------------------------- */

double compute_cosine(char **tokens1, int n1, char **tokens2, int n2) {
    if (!tokens1 || !tokens2) return 0.0;
    if ((n1 == 0 && n2 == 0)) return 1.0;

    // Build vocabulary
    int cap = n1 + n2;
    char **vocab = malloc(cap * sizeof(char*));
    int v = 0;

    // unique from tokens1
    for (int i = 0; i < n1; i++) {
        int found = 0;
        for (int j = 0; j < v; j++)
            if (strcmp(tokens1[i], vocab[j]) == 0) { found = 1; break; }

        if (!found) vocab[v++] = tokens1[i];
    }

    // unique from tokens2
    for (int i = 0; i < n2; i++) {
        int found = 0;
        for (int j = 0; j < v; j++)
            if (strcmp(tokens2[i], vocab[j]) == 0) { found = 1; break; }

        if (!found) vocab[v++] = tokens2[i];
    }

    // Allocate frequency vectors
    double *f1 = calloc(v, sizeof(double));
    double *f2 = calloc(v, sizeof(double));

    // Fill f1
    for (int i = 0; i < n1; i++) {
        for (int j = 0; j < v; j++) {
            if (strcmp(tokens1[i], vocab[j]) == 0) {
                f1[j] += 1.0;
                break;
            }
        }
    }

    // Fill f2
    for (int i = 0; i < n2; i++) {
        for (int j = 0; j < v; j++) {
            if (strcmp(tokens2[i], vocab[j]) == 0) {
                f2[j] += 1.0;
                break;
            }
        }
    }

    // Dot product + magnitudes
    double dot = 0.0, norm1 = 0.0, norm2 = 0.0;

    for (int i = 0; i < v; i++) {
        dot   += f1[i] * f2[i];
        norm1 += f1[i] * f1[i];
        norm2 += f2[i] * f2[i];
    }

    double denom = sqrt(norm1) * sqrt(norm2);
    double result = (denom == 0.0) ? 0.0 : (dot / denom);

    // Free
    free(vocab);
    free(f1);
    free(f2);

    return result;
}
