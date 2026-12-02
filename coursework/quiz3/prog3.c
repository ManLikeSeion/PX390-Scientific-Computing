//This contains the band utility and the includes
#pragma region Band utility
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <mkl_lapacke.h>

typedef struct band_mat{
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

/* Had to make a few changes to the code: consolidated the matrix type and routines into a self-contained block, removed the example main, fixed weird dimensions, fixed LAPACK workspace sizing (asymmetric bands), and handled invalid band access just incase */


#pragma endregion


int calculator(double L, long int N, double dt, double tf, double td, double rho, double *T_j, double *f_j, double *g_j, double *t, double *x, double *u);

int main(void){
    // ============================================================
    // First, read in the input parameters and check they all exist
    // ============================================================
    double L, dt, tf, td, rho;
    long int N;

    FILE *input = fopen("input.txt", "r");
    if (input == NULL) {
        perror("Could not open input.txt");
        return 1;
    }
    if (fscanf(input, "%lf %ld %lf %lf %lf %lf",
               &L, &N, &dt, &tf, &td, &rho) != 6) {
        fprintf(stderr, "Failed to read all six parameters from input.txt\n");
        fclose(input);
        return 1;
    }

    if (N < 3) {
        fprintf(stderr, "N must be at least 3\n");
        return 1;
    } // Simple check just in case, since the script was oddly specific

    fclose(input); //and close the input file

    // ============================================================
    // Now, read in the coefficients, much like the above, just for arrays
    // ============================================================

    FILE *coefficients = fopen("coefficients.txt", "r");
    if (coefficients == NULL) {
        perror("Could not open coefficients.txt");
        return 1;
    }

    double *T_j = malloc(N*sizeof(*T_j));
    double *f_j = malloc(N*sizeof(*f_j));
    double *g_j = malloc(N*sizeof(*g_j));

    if (T_j == NULL || f_j == NULL || g_j == NULL) {
        fprintf(stderr, "Failed to allocate coefficient arrays\n");
        fclose(coefficients);
        free(T_j);
        free(f_j);
        free(g_j);
        return 1;
    } // checks AGAIN

    for (long int j = 0; j < N; j++) { // Iterating over each row this time
        if (fscanf(coefficients, "%lf %lf %lf",
                   &T_j[j], &f_j[j], &g_j[j]) != 3) {
            fprintf(stderr, "Failed to read coefficients for row %ld\n", j);
            fclose(coefficients);
            free(T_j);
            free(f_j);
            free(g_j);
            return 1;
        }
    }

    fclose(coefficients);

    // Define pointers to our arrays that we want to assign values to in our calculator.
    double *t = malloc(N*sizeof(double));
    double *x = malloc(N*sizeof(double));
    double *u = malloc(N*sizeof(double));

    if(t == NULL || x == NULL || u == NULL){
        free(t);
        free(x);
        free(u);
        free(T_j);
        free(f_j);
        free(g_j); //this is going to get very old very fast
        perror("Could not assign result arrays\n");
        return 1; 
    }

    // Give all the parameters to our function, which returns 0 for success, 1 for failure

    int result = calculator(L, N, dt, tf, td, rho, T_j, f_j, g_j, t, x, u);

    if(result == 1){
        perror("Calculator errored, exiting");
        free(T_j);
        free(f_j);
        free(g_j);
        free(t);
        free(x);
        free(u);
        return 1;
    }

    // Next, print this all to an output file


    // Finally, free all memory
    free(T_j);
    free(f_j);
    free(g_j);
    free(t);
    free(x);
    free(u);
    return 0;
}

int calculator(double L, long int N, double dt, double tf, double td, double rho, double *T_j, double *f_j, double *g_j, double *t, double *x, double *u){
  // ======================================
  // Set up the initial state of the arrays
  // ======================================
  double dx = L/(N-1);
  int j;
  double *v = malloc(N*sizeof(double)); // We also need a velocity array
  if(v==NULL){
    return 1;
  }
  for(j = 0; j<N; j++){
    x[j] = j*dx;
    u[j] = f_j[j];
    t[j] = 0;
    v[j] = g_j[j];
  }

  //=======================================
  // Building the spatial operator
  //=======================================

  band_mat A;
  if (!init_band_mat(&A, 1, 1, N)) {
    free(v);
    return 1;
  } // Another check woohoo

  for(j=1; j<N-1; j++){
    // Find each of the derivative values necessary
    double T_jph = (T_j[j] + T_j[j+1]) / 2;
    double T_jmh = (T_j[j] + T_j[j-1]) / 2;
    double G_jph = T_jph*(u[j+1]-u[j])/dx;
    double G_jmh = T_jmh*(u[j]-u[j-1])/dx;
    double G_x = (G_jph - G_jmh) /dx;
    double u_tt = G_x/rho;
    double scale = 1/(rho*dx*dx);
    double left = T_jmh*scale;
    double mid = -(T_jph+T_jmh)*scale;
    double right = T_jph*scale;

    // Put the relevant values in the matrix A
    setv(&A, j, j-1, left);
    setv(&A, j, j, mid);
    setv(&A, j, j + 1, right);
  }

  free(v);
  return 0;
}