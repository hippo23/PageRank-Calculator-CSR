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
  char *data = argv[1];
  NPROC = atoi(argv[2]);
  MAX_ITERS = atoi(argv[3]);
  DAMPING = atof(argv[4]);
  DEBUG = atoi(argv[5]);

  pid_t child = fork();
  if (child == 0) {
    if (DEBUG)
      printf("File received! Building CSR...\n");
    csr_build_from_struct(data, "./data", "./data");
    if (DEBUG)
      printf("CSR built successfully.\n");

    CSR *sample = malloc(sizeof(CSR));
    load_full("./data/P_CSR.bin", sample);

    if (DEBUG)
      printf("Initial Matrix: \n");
    // print_csr(sample);

    fflush(stdout);
    exit(0);
  } else {
    wait(0);
  }

  child = fork();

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
}
