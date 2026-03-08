#include "PageRank.h"
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int NPROC;
int MAX_ITERS;
double DAMPING;
int DEBUG = 0;

// hehe from stack overflow I was too lazy:
// https://stackoverflow.com/questions/35181913/converting-char-to-uppercase-in-c
void str_to_upper(char *temp) {
  char *s = temp;
  while (*s) {
    *s = toupper((unsigned char)*s);
    s++;
  }
}

// from stack overflow:
// https://stackoverflow.com/questions/43163677/how-do-i-strip-a-file-extension-from-a-string-in-c
void strip_ext(char *fname) {
  char *end = fname + strlen(fname);

  while (end > fname && *end != '.') {
    --end;
  }

  if (end > fname) {
    *end = '\0';
  }
}

int main(int argc, char *argv[]) {
  printf("\nStarting PageRank...\n");
  NPROC = atoi(argv[1]);
  MAX_ITERS = atoi(argv[2]);
  DAMPING = atof(argv[3]);
  DEBUG = atoi(argv[4]);

  int setup = 0;

  char file_path[1024];
  for (;;) {
    printf("$ ");
    fflush(stdout);

    char cmd[1024] = "";
    char data[1024] = "";

    fgets(cmd, sizeof(cmd), stdin);

    str_to_upper(cmd);

    if (!strcmp(cmd, "PAGERANK SETUP\n")) {
      pid_t child = fork();
      if (child == 0) {

        printf("Enter a file\n");
        printf(">> ");
        fgets(data, sizeof(data), stdin);

        data[strcspn(data, "\n")] = 0;

        printf("File received! Building CSR...\n");
        csr_build_from_struct(data, "./data", "./data");
        printf("CSR built successfully.\n");

        CSR *sample = malloc(sizeof(CSR));
        load_full("./data/P_CSR.bin", sample);

        printf("Initial Matrix: \n");
        print_csr(sample);

        fflush(stdout);
        exit(0);
      } else {
        wait(0);
        setup = 1;
      }
    } else if (!strcmp(cmd, "PAGERANK RUN\n")) {
      if (!setup) {
        printf("No CSR matrix has been created. Please use PAGERANK SETUP.\n");
        continue;
      }

      pid_t child = fork();

      if (child == 0) {
        if (DEBUG) {
          char *data_copy = strdup(data);
          strip_ext(data_copy);
          char output_path[1024];
          // output it in the same directory as the test
          snprintf(output_path, sizeof(output_path), "%s-final.txt", data_copy);
          pagerank_run(output_path);
        } else {
          pagerank_run(NULL);
        }
        exit(0);
      } else {
        wait(0);
      }
    } else if (!strncmp(cmd, "QUERY\n", 6)) {

    } else if (!strcmp(cmd, "QUIT\n")) {
      printf("\nExiting PageRank...\n");
      return 0;
    } else {
      printf("\nusage: please enter one of the following: ");
      printf("\n  - PAGERANK SETUP\n");
      printf("  - PAGERANK RUN\n");
      printf("  - QUERY <search_term>\n");
      printf("  - QUIT\n\n");
    }
  }
}
