#include "CSR.h"
#include <stdint.h>

typedef struct {
  int worker_id;
  int NPROC;
  int iter_k;
  const char *csr_path;
  const char *rank_iter_path;
  const char *tmp_dir;
} pr_map_args;

typedef struct {
  int reducer_id;
  int NPROC;
  int iter_k;
  int32_t n_total;
  double alpha;
  const char *tmp_dir;
  const char *rank_out_dir;
} pr_reduce_args;

typedef struct PageRankNode {
  double value;
  int idx;
} PageRankNode;

void *pr_map_helper(void *arg);
void *pr_reduce_helper(void *arg);

void pr_map(int worker_id, int NPROC, int iter_k,
            const char *csr_path,       // e.g., "data/P_CSR.bin"
            const char *rank_iter_path, // e.g., "data/pi/rank_iter.bin"
            const char *tmp_dir);       // e.g., "data/tmp/"

void pr_reduce(int reducer_id, int NPROC, int iter_k, int32_t n_total,
               double alpha,
               const char *tmp_dir,       // "data/tmp/"
               const char *rank_out_dir); // "data/pi/"

void pagerank_run(char *output_file_path);
