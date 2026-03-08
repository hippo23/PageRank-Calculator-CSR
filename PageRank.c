#include "PageRank.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern int NPROC;
extern int MAX_ITERS;
extern double DAMPING;
extern int DEBUG;

int sort_pagerank(const void *a, const void *b) {
  PageRankNode a_node = *((PageRankNode *)a);
  PageRankNode b_node = *((PageRankNode *)b);
  if (a_node.value > b_node.value) {
    return -1;
  } else if (a_node.value < b_node.value) {
    return 1;
  } else {
    return 0;
  }
}

void pr_map(int worker_id, int NPROC, int iter_k, const char *csr_path,
            const char *rank_iter_path, const char *tmp_dir) {
  CSR *g = malloc(sizeof(CSR));
  int out[2];
  load_meta(csr_path, out);

  int start_row = worker_id * (out[0] / NPROC);
  int end_row = (worker_id + 1) * (out[0] / NPROC);

  if (worker_id + 1 == NPROC)
    end_row = out[0];

  load_rows(csr_path, start_row, end_row, g);

  double *pi_in = malloc(sizeof(double) * (end_row - start_row));
  double *pi_partial = malloc(sizeof(double) * out[0]);
  memset(pi_partial, 0, sizeof(double) * out[0]);

  FILE *pi_in_file = fopen(rank_iter_path, "rb");
  if (!pi_in_file) {
    perror(rank_iter_path);
    exit(0);
  }
  fseek(pi_in_file, sizeof(double) * start_row, SEEK_SET);
  fread(pi_in, sizeof(double), end_row - start_row, pi_in_file);
  fclose(pi_in_file);

  double dangling;
  ppi_step_full(g, pi_in, pi_partial, &dangling, worker_id);

  char partial_out_path[1024];
  char dangling_out_path[1024];
  snprintf(partial_out_path, sizeof(partial_out_path), "%s/map_k_%d.bin",
           tmp_dir, worker_id);
  snprintf(dangling_out_path, sizeof(dangling_out_path),
           "%s/map_k_%d_dangling.bin", tmp_dir, worker_id);

  FILE *partial_out_file = fopen(partial_out_path, "wb");
  if (!partial_out_file) {
    perror(partial_out_path);
    exit(0);
  }
  fwrite(pi_partial, sizeof(double), out[0], partial_out_file);
  fflush(partial_out_file);
  fclose(partial_out_file);

  FILE *dangling_out_file = fopen(dangling_out_path, "wb");
  if (!dangling_out_file) {
    perror(dangling_out_path);
    exit(0);
  }
  fwrite(&dangling, sizeof(double), 1, dangling_out_file);
  fflush(dangling_out_file);
  fclose(dangling_out_file);
}

void *pr_map_helper(void *args) {
  pr_map_args *parsed = (pr_map_args *)args;
  pr_map(parsed->worker_id, parsed->NPROC, parsed->iter_k, parsed->csr_path,
         parsed->rank_iter_path, parsed->tmp_dir);
  exit(0);
}

void pr_reduce(int reducer_id, int NPROC, int iter_k, int32_t n_total,
               double alpha, const char *tmp_dir, const char *rank_out_dir) {
  int out[2];
  load_meta("./data/P_CSR.bin", out);

  int start_row = reducer_id * (out[0] / NPROC);
  int end_row = (reducer_id + 1) * (out[0] / NPROC);

  if (reducer_id + 1 == NPROC)
    end_row = out[0];

  int L = end_row - start_row;

  double *link_sum = malloc(sizeof(double) * L);
  double *pi_partial = malloc(sizeof(double) * L);
  memset(link_sum, 0, sizeof(double) * L);
  double total_dangling = 0.0;

  char map_worker_path[1024];
  for (int map_worker_id = 0; map_worker_id < NPROC; map_worker_id++) {
    snprintf(map_worker_path, sizeof(map_worker_path), "%s/map_k_%d.bin",
             tmp_dir, map_worker_id);

    FILE *map_worker_pi = fopen(map_worker_path, "rb");
    fseek(map_worker_pi, sizeof(double) * start_row, SEEK_SET);
    fread(pi_partial, sizeof(double), L, map_worker_pi);

    for (int j = 0; j < L; j++) {
      link_sum[j] += pi_partial[j];
    }

    fclose(map_worker_pi);
    snprintf(map_worker_path, sizeof(map_worker_path),
             "%s/map_k_%d_dangling.bin", tmp_dir, map_worker_id);

    double local_dangling;
    FILE *map_worker_dangling = fopen(map_worker_path, "rb");
    fread(&local_dangling, sizeof(double), 1, map_worker_dangling);
    fclose(map_worker_dangling);

    total_dangling += local_dangling;
  }

  double random_part = alpha / out[0];
  double dangling_part = (1.0 - alpha) * (total_dangling / out[0]);

  char output_path[1024];
  snprintf(output_path, sizeof(output_path), "%s/rank_iter_k+1_%d.bin",
           rank_out_dir, reducer_id);
  FILE *output = fopen(output_path, "wb");

  for (int t = 0; t < L; t++) {
    double to_write = random_part + dangling_part + (1.0 - alpha) * link_sum[t];
    fwrite(&to_write, sizeof(double), 1, output);
  }

  fflush(output);
  fclose(output);

  free(link_sum);
  free(pi_partial);
}

void *pr_reduce_helper(void *args) {
  pr_reduce_args *parsed = (pr_reduce_args *)args;
  pr_reduce(parsed->reducer_id, parsed->NPROC, parsed->iter_k, parsed->n_total,
            parsed->alpha, parsed->tmp_dir, parsed->rank_out_dir);
  exit(0);
}

void pagerank_run(char *output_file_path) {
  CSR *initial_matrix = malloc(sizeof(CSR));

  int csr_meta[2];
  if (DEBUG)
    printf("Calling load_meta\n");

  load_meta("./data/P_CSR.bin", csr_meta);
  PageRankNode *final_rank = malloc(sizeof(PageRankNode) * csr_meta[0]);
  if (DEBUG)
    printf("Done with load_meta, files: %d, nnz: %d\n", csr_meta[0],
           csr_meta[1]);
  NPROC = NPROC > csr_meta[0] ? csr_meta[0] : NPROC;
  if (DEBUG)
    printf("Changing NPROC...\n");
  pid_t workers[NPROC];
  if (DEBUG)
    printf("Created workers array...\n");

  load_rows("./data/P_CSR.bin", 0, csr_meta[0], initial_matrix);
  if (DEBUG)
    print_csr(initial_matrix);

  if (DEBUG)
    printf("Creating initial vector of size %d...\n", csr_meta[0]);
  FILE *pi_in = fopen("./data/pi/rank_iter.bin", "wb+");

  if (!pi_in) {
    perror("./data/pi/rank_iter.bin");
    exit(1);
  }

  if (DEBUG)
    printf("initial probability is %f\n", 1.0 / csr_meta[0]);
  for (int i = 0; i < csr_meta[0]; i++) {
    double prob = 1.0 / (double)csr_meta[0];
    fwrite(&prob, sizeof(double), 1, pi_in);
  }

  fflush(pi_in);
  fclose(pi_in);

  for (int iter = 0; iter < MAX_ITERS; iter++) {
    // printf("<<iteration %d>>\n", iter);
    pr_map_args args_map[NPROC];

    for (int i = 0; i < NPROC; i++) {
      args_map[i] = (pr_map_args){i,
                                  NPROC,
                                  iter,
                                  "./data/P_CSR.bin",
                                  "./data/pi/rank_iter.bin",
                                  "./data/tmp"};
      workers[i] = fork();

      if (workers[i] == 0)
        pr_map_helper(&args_map[i]);
    }

    for (int i = 0; i < NPROC; i++) {
      int status;
      waitpid(workers[i], &status, 0);
    }

    pr_reduce_args args_reduce[NPROC];
    for (int i = 0; i < NPROC; i++) {
      args_reduce[i] = (pr_reduce_args){i,       NPROC,        iter,       0,
                                        DAMPING, "./data/tmp", "./data/pi"};
      workers[i] = fork();

      if (workers[i] == 0)
        pr_reduce_helper(&args_reduce[i]);
    }

    for (int i = 0; i < NPROC; i++) {
      int status;
      waitpid(workers[i], &status, 0);
    }

    FILE *final = fopen("./data/pi/rank_iter.bin", "wb+");

    int idx = 0;
    double top_values[10] = {0};
    int top_indices[10] = {0};

    FILE *final_output_file;

    if (DEBUG && iter == MAX_ITERS - 1) {
      printf("Writing final output to %s...\n", output_file_path);
      final_output_file = fopen(output_file_path, "w+");
    }
    for (int i = 0; i < NPROC; i++) {
      char reduced_path[1024];
      snprintf(reduced_path, sizeof(reduced_path),
               "./data/pi/rank_iter_k+1_%d.bin", i);

      FILE *reduced_file = fopen(reduced_path, "rb");

      double val;

      // we can log the vector
      while (fread(&val, sizeof(double), 1, reduced_file) == 1) {
        fwrite(&val, sizeof(double), 1, final);

        if (DEBUG && iter == MAX_ITERS - 1) {
          char debug_log[1024];
          snprintf(debug_log, sizeof(debug_log), "%d = %.12f\n", idx, val);
          fwrite(debug_log, sizeof(char), strlen(debug_log), final_output_file);
        }

        if (iter == MAX_ITERS - 1) {
          final_rank[idx].value = val;
          final_rank[idx].idx = idx;
        }
        idx++;
      }

      fclose(reduced_file);
    }

    if (DEBUG && iter == MAX_ITERS - 1) {
      fflush(final_output_file);
      fclose(final_output_file);
    }

    if (iter == MAX_ITERS - 1) {
      qsort(final_rank, csr_meta[0], sizeof(PageRankNode), sort_pagerank);

      for (int i = 0; i < csr_meta[0]; i++) {
        int file_num = file_mapping_reverse("./data/P_nodes_reverse.bin",
                                            final_rank[i].idx);
        char file_name[1024];
        snprintf(file_name, sizeof(file_name), "file_%d.txt", file_num);
        printf("[%d] %s = %.12f\n", final_rank[i].idx, file_name,
               final_rank[i].value);
      }
    }

    fflush(final);
    fclose(final);
  }
}
