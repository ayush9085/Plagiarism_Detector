// src/main.c
// Patched main: lists files from data/ and lets user pick by number
// Compile: gcc src/*.c -o plag_detector -Wall

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>

#include "intro.h"
#include "file_reader.h"
#include "tokenizer.h"
#include "similarity.h"
#include "report_generator.h"
#include "thanks.h"

#define MAX_FILES 50
#define MAX_PATH  512
#define DATA_DIR  "data/"

/* Developer: screenshot local path (uploaded) */
 // /mnt/data/Screenshot 2025-11-22 at 8.23.05 AM.png

/* Helper: flush stdin until newline */
static void flush_stdin(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) { /* empty */ }
}

/* Helper: wait for Enter */
static void wait_enter(void) {
    printf("\nPress Enter to continue...");
    flush_stdin();
}

/* Trim in-place (left and right) */
static void trim_inplace(char *s) {
    if (!s) return;
    size_t len = strlen(s);
    /* right trim */
    while (len > 0 && isspace((unsigned char)s[len-1])) { s[--len] = '\0'; }
    /* left trim */
    size_t start = 0;
    while (s[start] && isspace((unsigned char)s[start])) ++start;
    if (start > 0) memmove(s, s + start, strlen(s + start) + 1);
}

/* Duplicate check */
static int is_duplicate_path(char paths[][MAX_PATH], int count, const char *candidate) {
    for (int i = 0; i < count; ++i) {
        if (strcmp(paths[i], candidate) == 0) return 1;
    }
    return 0;
}

/* Read list of files from data/ directory into array.
   Returns number of files found. The caller uses filenames[i] (basename).
   Only regular files are listed; hidden files (starting with '.') are skipped.
*/
static int list_data_files(char filenames[][256], int max_files) {
    DIR *d = opendir(DATA_DIR);
    if (!d) return 0;
    struct dirent *ent;
    int count = 0;
    while ((ent = readdir(d)) != NULL && count < max_files) {
        if (ent->d_name[0] == '.') continue; // skip hidden and . ..
        // Some systems: check type via d_type (DT_REG)
        int is_reg = 1;
#ifdef DT_REG
        if (ent->d_type != DT_UNKNOWN && ent->d_type != DT_REG) is_reg = 0;
#endif
        // accept likely text files (no strict extension check, but prefer .txt)
        // we'll show all non-hidden files
        if (is_reg) {
            strncpy(filenames[count], ent->d_name, 255);
            filenames[count][255] = '\0';
            count++;
        }
    }
    closedir(d);
    return count;
}

int main(void) {
    const char *synopsis_path = "/mnt/data/Plagiarism_Detector_Synopsis.pdf"; // uploaded file (local)

    showIntro();

    while (1) {
        system("clear");
        printf("\nPlagiarism Detector — Main Menu\n");
        printf("1) Compare files (choose from data/)\n");
        printf("2) View plagiarism_report.txt\n");
        printf("3) Open project synopsis PDF (for demo)\n");
        printf("4) Exit\n\n");
        printf("Enter choice (1-4): ");

        int choice = 0;
        if (scanf("%d", &choice) != 1) {
            flush_stdin();
            printf("Invalid input. Enter a number between 1 and 4.\n");
            wait_enter();
            continue;
        }
        flush_stdin();

        if (choice == 1) {
            // show files in data/
            char files[256][256];
            int file_count = list_data_files(files, 256);
            if (file_count == 0) {
                printf("\nNo files found in '%s' directory.\n", DATA_DIR);
                printf("Please add your .txt files (and stopwords.txt) into the '%s' folder and retry.\n", DATA_DIR);
                wait_enter();
                continue;
            }

            printf("\nFiles available in '%s':\n", DATA_DIR);
            for (int i = 0; i < file_count; ++i) {
                printf("  %2d) %s\n", i+1, files[i]);
            }
            printf("\nYou will be asked to pick files by their number (e.g. 1, 3, 5)\n");

            int n = 0;
            printf("\nHow many files do you want to compare? (2 - %d): ", MAX_FILES);
            if (scanf("%d", &n) != 1) {
                flush_stdin();
                printf("Invalid number.\n");
                wait_enter();
                continue;
            }
            flush_stdin();
            if (n < 2 || n > MAX_FILES) {
                printf("Please enter a number between 2 and %d.\n", MAX_FILES);
                wait_enter();
                continue;
            }

            char paths[MAX_FILES][MAX_PATH];
            int selected_count = 0;
            for (int i = 0; i < n; ++i) {
                printf("Enter file number for file %d (1 - %d): ", i+1, file_count);
                int idx;
                if (scanf("%d", &idx) != 1) {
                    flush_stdin();
                    printf("Invalid choice. Try again.\n");
                    --i;
                    continue;
                }
                flush_stdin();
                if (idx < 1 || idx > file_count) {
                    printf("Number out of range. Try again.\n");
                    --i;
                    continue;
                }

                char fullpath[MAX_PATH];
                snprintf(fullpath, sizeof(fullpath), DATA_DIR "%s", files[idx-1]);

                if (is_duplicate_path(paths, selected_count, fullpath)) {
                    printf("You already selected that file. Pick a different one.\n");
                    --i;
                    continue;
                }

                // Validate file via file_reader
                if (!file_exists_and_readable(fullpath)) {
                    printf("File not readable (unexpected): %s\n", fullpath);
                    --i;
                    continue;
                }
                long sz = file_size_bytes(fullpath);
                if (sz <= 0) {
                    printf("File is empty or unreadable: %s\n", fullpath);
                    --i;
                    continue;
                }
                strncpy(paths[selected_count], fullpath, MAX_PATH-1);
                paths[selected_count][MAX_PATH-1] = '\0';
                selected_count++;
            }

            // method selection
            printf("\nChoose similarity method:\n 1) Jaccard (set-based)\n 2) Cosine (term-frequency)\nEnter choice (1 or 2): ");
            int method = 1;
            if (scanf("%d", &method) != 1) {
                method = 1;
            }
            flush_stdin();
            if (method != 1 && method != 2) { printf("Invalid method. Defaulting to Jaccard.\n"); method = 1; }

            // Optional stopwords load (data/stopwords.txt)
            char stop_path[MAX_PATH];
            snprintf(stop_path, sizeof(stop_path), DATA_DIR "stopwords.txt");
            char **stopwords = NULL;
            int stop_n = tokenizer_load_stopwords(stop_path, &stopwords);
            if (stop_n > 0) printf("Loaded %d stopwords from %s\n", stop_n, stop_path);

            // Read & tokenize
            char **tokens[MAX_FILES];
            int counts[MAX_FILES];
            for (int i = 0; i < selected_count; ++i) { tokens[i] = NULL; counts[i] = 0; }

            int read_error = 0;
            for (int i = 0; i < selected_count; ++i) {
                char *text = read_file_text(paths[i]);
                if (!text) {
                    printf("Skipping file due to read error: %s\n", paths[i]);
                    read_error = 1;
                    break;
                }
                tokens[i] = tokenize_and_filter(text, stopwords, stop_n, &counts[i]);
                free(text);
                if (!tokens[i] || counts[i] == 0) {
                    printf("Warning: file %s produced 0 tokens after preprocessing.\n", paths[i]);
                }
            }

            if (read_error) {
                for (int i = 0; i < selected_count; ++i) if (tokens[i]) tokenizer_free_tokens(tokens[i], counts[i]);
                if (stop_n) tokenizer_free_wordlist(stopwords, stop_n);
                wait_enter();
                continue;
            }

            // open report
            if (!report_open("output/plagiarism_report.txt")) {
                printf("Error: cannot create report file in output/ directory.\n");
                for (int i = 0; i < selected_count; ++i) if (tokens[i]) tokenizer_free_tokens(tokens[i], counts[i]);
                if (stop_n) tokenizer_free_wordlist(stopwords, stop_n);
                wait_enter();
                continue;
            }

            const char *method_name = (method == 1) ? "Jaccard" : "Cosine";
            printf("\nComputing similarities using %s...\n\n", method_name);
            for (int i = 0; i < selected_count; ++i) {
                for (int j = i+1; j < selected_count; ++j) {
                    double sim = (method == 1)
                                 ? compute_jaccard(tokens[i], counts[i], tokens[j], counts[j])
                                 : compute_cosine(tokens[i], counts[i], tokens[j], counts[j]);
                    double percent = sim * 100.0;
                    printf("Files (%d vs %d): %.2f%%\n", i+1, j+1, percent);
                    report_add_pair(paths[i], paths[j], percent, method_name);
                }
            }

            report_close();
            printf("\nReport saved to output/plagiarism_report.txt\n");

            for (int i = 0; i < selected_count; ++i) if (tokens[i]) tokenizer_free_tokens(tokens[i], counts[i]);
            if (stop_n) tokenizer_free_wordlist(stopwords, stop_n);

            wait_enter();

        } else if (choice == 2) {
            FILE *f = fopen("output/plagiarism_report.txt", "r");
            if (!f) {
                printf("No report found. Run a comparison first.\n");
                wait_enter();
            } else {
                fclose(f);
                int res = system("command -v less >/dev/null 2>&1");
                if (res == 0) system("less output/plagiarism_report.txt");
                else {
                    FILE *r = fopen("output/plagiarism_report.txt", "r");
                    char buf[1024];
                    while (fgets(buf, sizeof(buf), r)) fputs(buf, stdout);
                    fclose(r);
                    wait_enter();
                }
            }

        } else if (choice == 3) {
            FILE *f = fopen(synopsis_path, "r");
            if (!f) {
                printf("Synopsis PDF not found at: %s\n", synopsis_path);
                wait_enter();
            } else {
                fclose(f);
                char cmd[1024];
                snprintf(cmd, sizeof(cmd), "open \"%s\"", synopsis_path);
                int r = system(cmd);
                if (r != 0) printf("Could not open PDF using 'open' command. Path: %s\n", synopsis_path);
                wait_enter();
            }

        } else if (choice == 4) {
            showThankYou();
            break;
        } else {
            printf("Invalid choice. Enter 1, 2, 3 or 4.\n");
            wait_enter();
        }
    }

    return 0;
}
