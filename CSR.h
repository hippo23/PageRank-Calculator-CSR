#include <stdint.h>

typedef struct {
  int32_t n;
  int32_t nnz;
  int32_t *row_ptr;
  int32_t *col_idx;
  int32_t *outdeg;
} CSR;

void print_csr(const CSR *g);

void load_meta(const char *csr_path, int out[2]);

int csr_build_from_struct(const char *struct_path, const char *csr_out_path,
                          const char *nodes_out_path);

int load_full(const char *csr_path, CSR *g_out);

int load_rows(const char *csr_path, int32_t start_row, int32_t end_row,
              CSR *g_partial_out);

void csr_free(CSR *g);

void ppi_step_full(const CSR *g, const double *pi_in, double *pi_out,
                   double *dangling_out, int worker_id);

void ppi_step_partial(const CSR *g, int32_t start_row, int32_t end_row,
                      const double *pi_in, double *pi_out,
                      double *dangling_out);

int file_mapping_reverse(const char *nodes_out_path, int idx);
