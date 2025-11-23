// report_generator.c
// Simple, robust report generator for the plagiarism detector
// Writes a human-friendly plagiarism_report.txt

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "report_generator.h"

static FILE *g_report = NULL;
static char g_report_path[1024] = {0};

int report_open(const char *path) {
    if (!path || strlen(path) == 0) return 0;

    // If already open, close first
    if (g_report) {
        fflush(g_report);
        fclose(g_report);
        g_report = NULL;
    }

    strncpy(g_report_path, path, sizeof(g_report_path)-1);
    g_report = fopen(path, "w");
    if (!g_report) {
        g_report = NULL;
        g_report_path[0] = '\0';
        return 0;
    }

    // Write header with timestamp
    time_t now = time(NULL);
    struct tm *tm_now = localtime(&now);
    char timestr[128] = {0};
    if (tm_now) strftime(timestr, sizeof(timestr), "%Y-%m-%d %H:%M:%S", tm_now);

    fprintf(g_report, "Plagiarism Report\n");
    fprintf(g_report, "Generated: %s\n", timestr);
    fprintf(g_report, "============================================================\n\n");
    fflush(g_report);

    return 1;
}

void report_add_pair(const char *file1,
                     const char *file2,
                     double percent,
                     const char *method_name) {

    if (!g_report) {
        // try to auto-open default path
        if (!report_open("plagiarism_report.txt")) {
            // fail silently but print to stderr for debugging
            fprintf(stderr, "report_add_pair: failed to open report file\n");
            return;
        }
    }

    if (!file1) file1 = "(unknown)";
    if (!file2) file2 = "(unknown)";
    if (!method_name) method_name = "Unknown";

    fprintf(g_report, "Method   : %s\n", method_name);
    fprintf(g_report, "File 1   : %s\n", file1);
    fprintf(g_report, "File 2   : %s\n", file2);
    fprintf(g_report, "Similarity: %.2f%%\n", percent);
    fprintf(g_report, "------------------------------------------------------------\n");
    fflush(g_report);
}

void report_close(void) {
    if (!g_report) return;

    fprintf(g_report, "\nEnd of Report\n");
    fprintf(g_report, "============================================================\n");
    fflush(g_report);
    fclose(g_report);
    g_report = NULL;
    g_report_path[0] = '\0';
}
