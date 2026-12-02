#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <mkl_lapacke.h>

typedef struct band_mat {
  long ncol;
  long nbrows;
  long nbands_up;
  long nbands_low;
  double *array;
  long nbrows_inv;
  double *array_inv;
  lapack_int *ipiv;
} band_mat;

void finalise_band_mat(band_mat *bmat);

int init_band_mat(band_mat *bmat, long nbands_lower, long nbands_upper, long n_columns) {
  size_t matrix_count;
  size_t solver_count;

  if (bmat == NULL || nbands_lower < 0 || nbands_upper < 0 || n_columns <= 0 ||
      nbands_lower > INT_MAX || nbands_upper >= INT_MAX || n_columns > INT_MAX ||
      nbands_lower > (INT_MAX - nbands_upper - 1) / 2) {
    return 0;
  }

  bmat->ncol = n_columns;
  bmat->nbands_up = nbands_upper;
  bmat->nbands_low = nbands_lower;
  bmat->nbrows = nbands_lower + nbands_upper + 1;
  bmat->nbrows_inv = 2 * nbands_lower + nbands_upper + 1;
  bmat->array = NULL;
  bmat->array_inv = NULL;
  bmat->ipiv = NULL;

  matrix_count = (size_t)bmat->nbrows * (size_t)n_columns;
  solver_count = (size_t)bmat->nbrows_inv * (size_t)n_columns;
  bmat->array = calloc(matrix_count, sizeof(*bmat->array));
  bmat->array_inv = calloc(solver_count, sizeof(*bmat->array_inv));
  bmat->ipiv = malloc((size_t)n_columns * sizeof(*bmat->ipiv));

  if (bmat->array == NULL || bmat->array_inv == NULL || bmat->ipiv == NULL) {
    finalise_band_mat(bmat);
    return 0;
  }
  return 1;
}

void finalise_band_mat(band_mat *bmat) {
  if (bmat == NULL) {
    return;
  }
  free(bmat->array);
  free(bmat->array_inv);
  free(bmat->ipiv);
  bmat->array = NULL;
  bmat->array_inv = NULL;
  bmat->ipiv = NULL;
}

double *getp(band_mat *bmat, long row, long column) {
  long bandno;
  if (bmat == NULL || bmat->array == NULL || row < 0 || column < 0 ||
      row >= bmat->ncol || column >= bmat->ncol) {
    return NULL;
  }
  bandno = bmat->nbands_up + row - column;
  if (bandno < 0 || bandno >= bmat->nbrows) {
    return NULL;
  }
  return &bmat->array[bmat->nbrows * column + bandno];
}

double getv(band_mat *bmat, long row, long column) {
  double *value = getp(bmat, row, column);
  return value == NULL ? NAN : *value;
}

double setv(band_mat *bmat, long row, long column, double val) {
  double *value = getp(bmat, row, column);
  if (value == NULL) {
    return NAN;
  }
  *value = val;
  return val;
}

int solve_Ax_eq_b(band_mat *bmat, double *x, double *b) {
  long i;
  long bandno;
  lapack_int n;
  lapack_int kl;
  lapack_int ku;
  lapack_int nrhs = 1;
  lapack_int ldab;
  lapack_int info;

  if (bmat == NULL || bmat->array == NULL || bmat->array_inv == NULL ||
      bmat->ipiv == NULL || x == NULL || b == NULL) {
    return -1;
  }

  n = (lapack_int)bmat->ncol;
  kl = (lapack_int)bmat->nbands_low;
  ku = (lapack_int)bmat->nbands_up;
  ldab = (lapack_int)bmat->nbrows_inv;

  for (i = 0; i < bmat->ncol; i++) {
    for (bandno = 0; bandno < bmat->nbrows; bandno++) {
      bmat->array_inv[bmat->nbrows_inv * i + bandno + kl] =
          bmat->array[bmat->nbrows * i + bandno];
    }
    x[i] = b[i];
  }

  info = LAPACKE_dgbsv(LAPACK_COL_MAJOR, n, kl, ku, nrhs, bmat->array_inv,
                       ldab, bmat->ipiv, x, n);
  return (int)info;
}

int printmat(band_mat *bmat) {
  long i;
  long j;
  if (bmat == NULL || bmat->array == NULL) {
    return -1;
  }
  for (i = 0; i < bmat->ncol; i++) {
    for (j = 0; j < bmat->nbrows; j++) {
      printf("%ld %ld %g\n", i, j, bmat->array[bmat->nbrows * i + j]);
    }
  }
  return 0;
}

/* Changes: consolidated the matrix type and routines into a self-contained block, removed the example main, validated dimensions and allocations, corrected LAPACK workspace sizing for asymmetric bands, and handled invalid band access safely. */

