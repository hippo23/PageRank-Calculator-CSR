#include "CSR.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int DEBUG;

void print_csr(const CSR *g) {
  printf("\nROW_PTR: ");

  for (int i = 0; i < 10; i++) {
    printf("%d,", g->row_ptr[i]);
  }

  printf("\n");
  printf("COL_IDX: ");

  for (int i = 0; i < 10; i++) {
    printf("%d,", g->col_idx[i]);
  }

  printf("\n");
  printf("OUTDEGREE: ");

  for (int i = 0; i < 10; i++) {

    printf("%d,", g->outdeg[i]);
  }

  printf("\n\n");
}

void print_vector(double *vector, int length, int worker_id) {
  printf("WORKER VECTOR: %d\n", worker_id);
  printf("[\n");
  for (int i = 0; i < length; i++) {
    printf(" %f, idx: %d\n", vector[i], i);
  }
  printf("]\n\n");
}

// LLM_Log/003_ChatGPT_ParseFileLinkStringInC.pdf
// pages 1 - 4
int *parse_array_str(char *array_str, int *total_elem) {
  // copy the array a first time to find the number of elements
  char *start = strdup(array_str);
  // remove the surrounding brackets
  if (*start == '[')
    start++;

  if (strlen(start) > 0 && start[strlen(start) - 2] == ']') {
    start[strlen(start) - 2] = '\0';
  }

  if (strlen(start) == 0) {
    *total_elem = 0;
    return NULL;
  }
  // add to the element counter
  int elem_ctr = 0;
  char *elem = strtok(start, ",");

  while (elem != NULL) {
    elem_ctr++;
    elem = strtok(NULL, ",");
  }

  // make an array to store the elements on the nex run
  int *ret = malloc(sizeof(int) * elem_ctr);

  // since strtok modifies the array, have to copy again
  start = strdup(array_str);
  if (*start == '[')
    start++;

  if (start[strlen(start) - 2] == ']')
    start[strlen(start) - 2] = '\0';

  // then go through the array a second time
  // this time assigning the elements
  elem = strtok(start, ",");
  elem_ctr = 0;
  while (elem != NULL) {
    int file_num;
    sscanf(elem, "file_%d.txt", &file_num);
    ret[elem_ctr++] = file_num;
    elem = strtok(NULL, ",");
  }

  // and make sure the count is updated
  *total_elem = elem_ctr;

  return ret;
}

int file_mapping(const char *nodes_out_path, int file_num) {
  FILE *nodes = fopen(nodes_out_path, "rb");

  int delta = (file_num * 2) * sizeof(int);
  int mapping[2];

  fseek(nodes, delta, SEEK_SET);
  fread(mapping, sizeof(int), 2, nodes);
  fclose(nodes);

  return mapping[1];
}

int file_mapping_reverse(const char *nodes_out_path, int idx) {
  FILE *nodes = fopen(nodes_out_path, "rb");

  int delta = (idx * 2) * sizeof(int);
  int mapping[2];

  fseek(nodes, delta, SEEK_SET);
  fread(mapping, sizeof(int), 2, nodes);
  fclose(nodes);

  return mapping[1];
}

int csr_build_from_struct(const char *struct_path, const char *csr_out_path,
                          const char *nodes_out_path) {

  if (DEBUG)
    printf("Opening %s...\n", struct_path);
  FILE *data = fopen(struct_path, "rb+");

  if (!data) {
    perror(struct_path);
    exit(0);
  }

  // create the maping file at nodes_out_path
  char nodes_file[1024];
  char nodes_reverse_file[1024];
  char csr_file[1024];
  char *line = malloc(sizeof(char) * 100000);

  int id_ctr = 0;

  snprintf(nodes_file, sizeof(nodes_file), "%s/P_nodes.bin", nodes_out_path);
  snprintf(nodes_reverse_file, sizeof(nodes_reverse_file),
           "%s/P_nodes_reverse.bin", nodes_out_path);
  snprintf(csr_file, sizeof(csr_file), "%s/P_CSR.bin", csr_out_path);

  if (DEBUG)
    printf("Creating %s\n", nodes_file);
  FILE *nodes = fopen(nodes_file, "wb+");
  if (DEBUG)
    printf("Creating %s\n", csr_file);
  FILE *csr = fopen(csr_file, "wb+");
  if (DEBUG)
    printf("Creating %s\n", nodes_reverse_file);
  FILE *nodes_reverse = fopen(nodes_reverse_file, "wb+");

  if (DEBUG)
    printf("Mapping file to nodes...\n");
  while (fgets(line, sizeof(char) * 100000, data) != NULL) {
    strtok(line, "|");
    char *file_name = strtok(NULL, "|");

    int file_num;
    sscanf(file_name, "file_%d.txt", &file_num);

    int delta = (file_num * 2) * sizeof(int);
    int reverse_delta = (id_ctr * 2) * sizeof(int);

    fseek(nodes, delta, SEEK_SET);
    fwrite(&file_num, sizeof(int), 1, nodes);
    fwrite(&id_ctr, sizeof(int), 1, nodes);

    fseek(nodes_reverse, reverse_delta, SEEK_SET);
    fwrite(&id_ctr, sizeof(int), 1, nodes_reverse);
    fwrite(&file_num, sizeof(int), 1, nodes_reverse);

    id_ctr++;
  }

  fflush(nodes);
  fflush(nodes_reverse);
  fclose(nodes_reverse);
  fseek(data, 0, SEEK_SET);

  int row_ptr_ctr = 0;
  int row_ptr_buf_ctr = 0;
  int file_buf_ctr = 0;
  int file_ctr = 0;
  if (DEBUG)
    printf("Storing CSR matrix...\n");
  int ROW_BUF_SIZE = 50000;
  int COL_BUF_SIZE = 50000;
  int *row_ptr_buf = malloc(sizeof(int) * ROW_BUF_SIZE);
  int *col_idx_buf = malloc(sizeof(int) * COL_BUF_SIZE);
  while (fgets(line, sizeof(char) * 100000, data) != NULL) {
    strtok(line, "|");
    char *file_name = strtok(NULL, "|");
    strtok(NULL, "|");
    char *outlink = strtok(NULL, "|");

    int outdeg;
    int *outlink_file_num = parse_array_str(outlink, &outdeg);

    int row_ptr_ctr_new = row_ptr_ctr + outdeg;

    row_ptr_buf[file_ctr++ % ROW_BUF_SIZE] = row_ptr_ctr_new;
    if (file_ctr % ROW_BUF_SIZE == 0) {
      // printf("Flushing file buffer...\n");
      fseek(csr, sizeof(int) * ROW_BUF_SIZE * file_buf_ctr, SEEK_SET);
      fwrite(row_ptr_buf, sizeof(int), ROW_BUF_SIZE, csr);
      file_buf_ctr++;
    }

    for (int i = 0; i < outdeg; i++) {
      // printf("Flushing col buffer...\n");
      int id = file_mapping(nodes_file, outlink_file_num[i]);
      col_idx_buf[row_ptr_ctr++ % COL_BUF_SIZE] = id;

      if (row_ptr_ctr % COL_BUF_SIZE == 0) {
        fseek(csr, (COL_BUF_SIZE * row_ptr_buf_ctr + id_ctr) * sizeof(int),
              SEEK_SET);
        fwrite(col_idx_buf, sizeof(int), COL_BUF_SIZE, csr);
        row_ptr_buf_ctr++;
      }
    }

    // printf("  - %s, OUTDEG: %d\n", file_name, outdeg);
  }

  if (file_ctr % ROW_BUF_SIZE != 0) {
    fseek(csr, sizeof(int) * ROW_BUF_SIZE * file_buf_ctr, SEEK_SET);
    fwrite(row_ptr_buf, sizeof(int), file_ctr % ROW_BUF_SIZE, csr);
  }

  if (row_ptr_ctr % COL_BUF_SIZE != 0) {
    fseek(csr, (COL_BUF_SIZE * row_ptr_buf_ctr + id_ctr) * sizeof(int),
          SEEK_SET);
    fwrite(col_idx_buf, sizeof(int), row_ptr_ctr % COL_BUF_SIZE, csr);
  }

  fseek(csr, 0, SEEK_END);

  if (DEBUG)
    printf("Writing number of files: %d\n", id_ctr);
  fwrite(&id_ctr, sizeof(int), 1, csr);
  if (DEBUG)
    printf("Writing number of non-zeroes: %d\n", row_ptr_ctr);
  fwrite(&row_ptr_ctr, 1, sizeof(int), csr);

  if (DEBUG)
    printf("Closing %s...\n", nodes_file);
  fclose(nodes);
  if (DEBUG)
    printf("Closing %s...\n", csr_file);
  fflush(csr);
  fclose(csr);

  free(row_ptr_buf);
  free(col_idx_buf);
  free(line);

  return 0;
}

void load_meta(const char *csr_path, int out[2]) {
  FILE *csr = fopen(csr_path, "rb+");
  if (!csr) {
    perror(csr_path);
    exit(1);
  }
  fseek(csr, sizeof(int) * (-2), SEEK_END);

  fread(out, sizeof(int), 2, csr);

  fclose(csr);
}

int load_full(const char *csr_path, CSR *g_out) {
  FILE *csr = fopen(csr_path, "rb+");

  fseek(csr, sizeof(int) * (-2), SEEK_END);
  int csr_meta[2];

  fread(csr_meta, sizeof(int), 2, csr);

  int *row_ptr = malloc(sizeof(int) * (csr_meta[0] + 1));
  row_ptr[0] = 0;
  int *col_idx = malloc(sizeof(int) * csr_meta[1]);
  int *outdeg = malloc(sizeof(int) * csr_meta[0]);

  fseek(csr, 0, SEEK_SET);
  fread(row_ptr + 1, sizeof(int), csr_meta[0], csr);
  fread(col_idx, sizeof(int), csr_meta[1], csr);

  int row_prev = 0;
  for (int i = 0; i < csr_meta[0]; i++) {
    outdeg[i] = row_ptr[i + 1] - row_prev;
    row_prev = row_ptr[i + 1];
  }

  g_out->col_idx = col_idx;
  g_out->row_ptr = row_ptr;
  g_out->n = csr_meta[0];
  g_out->nnz = csr_meta[1];
  g_out->outdeg = outdeg;

  fclose(csr);

  return 0;
}

int load_rows(const char *csr_path, int32_t start_row, int32_t end_row,
              CSR *g_partial_out) {
  FILE *csr = fopen(csr_path, "rb+");

  fseek(csr, sizeof(int) * (-2), SEEK_END);
  int csr_meta[2];
  int size_row_ptr = end_row - start_row + 1;

  // // will need this to know the offsets
  fread(csr_meta, sizeof(int), 2, csr);

  // we only read the amount of rows we need
  // amount of rows (end_row is exclusive) plus 1 for the zero
  int *row_ptr = malloc(sizeof(int) * (size_row_ptr));
  int *outdeg = malloc(sizeof(int) * (size_row_ptr - 1));
  // fseek should be set to the start_row
  if (start_row == 0) {
    row_ptr[0] = 0;
    fseek(csr, (start_row * sizeof(int)), SEEK_SET);
    fread(row_ptr + 1, sizeof(int), size_row_ptr - 1, csr);
  } else {
    fseek(csr, ((start_row - 1) * sizeof(int)), SEEK_SET);
    fread(row_ptr, sizeof(int), size_row_ptr, csr);
  }

  int col_idx_delta = row_ptr[0];

  if (start_row != 0) {
    for (int i = 0; i < size_row_ptr; i++) {
      row_ptr[i] = row_ptr[i] - col_idx_delta;
    }
  }
  // // and use the last value of the row_ptr to get the amount of col
  int *col_idx = malloc(sizeof(int) * (row_ptr[size_row_ptr - 1]));

  fseek(csr, (csr_meta[0] + col_idx_delta) * sizeof(int), SEEK_SET);
  fread(col_idx, sizeof(int), row_ptr[size_row_ptr - 1], csr);

  int row_prev = 0;
  for (int i = 0; i < size_row_ptr - 1; i++) {
    outdeg[i] = row_ptr[i + 1] - row_prev;
    row_prev = row_ptr[i + 1];
  }

  g_partial_out->col_idx = col_idx;
  g_partial_out->row_ptr = row_ptr;
  g_partial_out->n = size_row_ptr - 1;
  g_partial_out->nnz = row_ptr[size_row_ptr - 1];
  g_partial_out->outdeg = outdeg;

  fclose(csr);

  return 0;
}

// need another function to load STRIPES of rows in case we want to handle
// larger sizes of vectors

void csr_free(CSR *g) {
  free(g->outdeg);
  free(g->col_idx);
  free(g->row_ptr);
  free(g);
}

void ppi_step_full(const CSR *g, const double *pi_in, double *pi_out,
                   double *dangling_out, int worker_id) {
  double dangling = 0;
  for (int i = 0; i < g->n; i++) {
    // get the current outdeg of the row
    int outdeg = g->row_ptr[i + 1] - g->row_ptr[i];
    if (outdeg == 0) {
      dangling += pi_in[i];
    } else {
      for (int j = 0; j < outdeg; j++) {
        int col_idx_idx = g->row_ptr[i] + j;
        int col_idx = g->col_idx[col_idx_idx];
        // each go to a specific part of the out column
        // equivalent to out_idx
        double val = (1.0 / outdeg) * pi_in[i];
        pi_out[col_idx] += val;
      }
    }
  }

  *dangling_out = dangling;
}

void ppi_step_partial(const CSR *g, int32_t start_row, int32_t end_row,
                      const double *pi_in, double *pi_out,
                      double *dangling_out) {
  double dangling = 0;
  for (int i = start_row; i < end_row; i++) {
    // get the current outdeg of the row
    int outdeg = g->row_ptr[i + 1] - g->row_ptr[i];
    if (outdeg == 0) {
      dangling += pi_in[i];
    } else {
      for (int j = 0; j < outdeg; j++) {
        int col_idx_idx = g->row_ptr[i] + j;
        int col_idx = g->col_idx[col_idx_idx];
        // each go to a specific part of the out column
        // equivalent to out_idx
        double val = (1.0 / outdeg) * pi_in[i];
        pi_out[col_idx] += val;
      }
    }
  }

  *dangling_out = dangling;
}
