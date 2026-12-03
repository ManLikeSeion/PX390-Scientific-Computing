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

  if ((size_t)n_columns > (size_t)-1 / (size_t)bmat->nbrows ||
      (size_t)n_columns > (size_t)-1 / (size_t)bmat->nbrows_inv) {
    return 0;
  }
  matrix_count = (size_t)bmat->nbrows * (size_t)n_columns;
  solver_count = (size_t)bmat->nbrows_inv * (size_t)n_columns;
  if (matrix_count > (size_t)-1 / sizeof(*bmat->array) ||
      solver_count > (size_t)-1 / sizeof(*bmat->array_inv) ||
      (size_t)n_columns > (size_t)-1 / sizeof(*bmat->ipiv)) {
    return 0;
  }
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


int initialise_state(long int N, double L, const double *f_j, const double *g_j, double *t, double *x, double *u, double *v);
int build_matrix(double L, long int N, double rho, const double *T_j, band_mat *A);
int time_step(long int N, double h, band_mat *A, band_mat *B, double *u, double *v, double *u_next, double *rhs);
int write_snapshot(FILE *output, long int N, double time, const double *x, const double *u);

int main(void){
  // First, initialise every variable, pointer/array and matrix
    double L, dt, tf, td, rho;
    long int N;
    int status = 1; //so we don't succeed in premature cleanups
    FILE *input = NULL;
    FILE *coefficients = NULL;
    FILE *output = NULL;
    double *T_j = NULL, *f_j = NULL, *g_j = NULL;
    double *t = NULL, *x = NULL, *u = NULL, *v = NULL;
    double *u_next = NULL, *rhs = NULL;
    band_mat A = {0};
    band_mat B = {0};

  // Slam the input into some of those variables
    input = fopen("input.txt", "r");
    if (input == NULL ||
        fscanf(input, "%lf %ld %lf %lf %lf %lf", &L, &N, &dt, &tf, &td, &rho) != 6) {
        fprintf(stderr, "Could not open input.txt or read its six parameters\n");
        goto cleanup; // Thank god for cleanup
    }
    fclose(input);
    input = NULL; // cull input

    if (N < 3 || N > INT_MAX ||
        (size_t)N > (size_t)-1 / sizeof(double) ||
        !isfinite(L) || L <= 0.0 ||
        !isfinite(dt) || dt <= 0.0 ||
        !isfinite(tf) || tf < 0.0 ||
        !isfinite(td) || td <= 0.0 ||
        !isfinite(rho) || rho <= 0.0) {
        fprintf(stderr, "Input parameters are outside their valid ranges\n");
        goto cleanup;
    }

    coefficients = fopen("coefficients.txt", "r");
    if (coefficients == NULL) {
        perror("Could not open coefficients.txt");
        goto cleanup;
    }

    // all mallocs for the main function
    T_j = malloc((size_t)N * sizeof(*T_j));
    f_j = malloc((size_t)N * sizeof(*f_j));
    g_j = malloc((size_t)N * sizeof(*g_j));
    t = malloc((size_t)N * sizeof(*t));
    x = malloc((size_t)N * sizeof(*x));
    u = malloc((size_t)N * sizeof(*u));
    v = malloc((size_t)N * sizeof(*v));
    u_next = malloc((size_t)N * sizeof(*u_next));
    rhs = malloc((size_t)N * sizeof(*rhs));

  //error handling
    if (T_j == NULL || f_j == NULL || g_j == NULL || t == NULL || x == NULL || u == NULL || v == NULL || u_next == NULL || rhs == NULL) {
        fprintf(stderr, "Could not allocate the simulation arrays\n");
        goto cleanup;
    }

  // putting coefficients into the arrays using a loop this time
    for (long int j = 0; j < N; j++) {
        if (fscanf(coefficients, "%lf %lf %lf", &T_j[j], &f_j[j], &g_j[j]) != 3) {
            fprintf(stderr, "Failed to read coefficients for row %ld\n", j);
            goto cleanup;
        }
    }
    fclose(coefficients);
    coefficients = NULL;

  // call the first function to make the initial grid
    if (!initialise_state(N, L, f_j, g_j, t, x, u, v)) {
        fprintf(stderr, "Could not initialise the grid state\n");
        goto cleanup;
    }

    // make matrix A
    if (!build_matrix(L, N, rho, T_j, &A)) {
        fprintf(stderr, "Could not build the spatial matrix\n");
        goto cleanup;
    }

  // B is reused by time_step; it is refilled for each step length h
    if (!init_band_mat(&B, 2, 1, N)) {
        fprintf(stderr, "Could not allocate the solve matrix\n");
        goto cleanup;
    }


    output = fopen("output.dat", "w");
    if (output == NULL) {
        perror("Could not open output.dat");
        goto cleanup;
    }

    // Make sure we write the initial array to output.dat before stepping
    if (!write_snapshot(output, N, 0.0, x, u)) {
        fprintf(stderr, "Failed to write the initial output snapshot\n");
        goto cleanup;
    }

    // Here, we start stepping
    double current_time = 0.0;
    double next_output = td;
    while (current_time < tf) { // selects each requested output time
      // For each requested output time, advance using steps no larger than dt.
        double target_time = fmin(next_output, tf);
        while (current_time < target_time) { // takes as many steps as it needs to make sure the last one lands
            double remaining = target_time - current_time;
            double h = fmin(dt, remaining);

            if (!time_step(N, h, &A, &B, u, v, u_next, rhs)) {
                fprintf(stderr, "Time step failed at t = %.16g\n", current_time); // mire than 10
                goto cleanup;
            }

            if (h == remaining) {
                current_time = target_time;
            } else {
                current_time += h;
            }
        }

        if (!write_snapshot(output, N, target_time, x, u)) {
            fprintf(stderr, "Failed to write output snapshot at t = %.16g\n",
                    target_time);
            goto cleanup;
        }

        if (target_time == tf) {
            break;
        }
        next_output += td;
    }

    status = 0; // we finally succeed (after cleanup)

  // SEI CERT C MEM12-C: https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/recommendations/memory-management-mem/mem12-c/
cleanup:
    if (input != NULL) fclose(input);
    if (coefficients != NULL) fclose(coefficients);
    if (output != NULL) fclose(output);
    finalise_band_mat(&B);
    finalise_band_mat(&A);
    free(T_j);
    free(f_j);
    free(g_j);
    free(t);
    free(x);
    free(u);
    free(v);
    free(u_next);
    free(rhs);
    return status;
}

// the first function to make the initial grid
int initialise_state(long int N, double L, const double *f_j, const double *g_j, double *t, double *x, double *u, double *v){
    double dx; // 'h'
    if (N < 3 || f_j == NULL || g_j == NULL || t == NULL || x == NULL || u == NULL || v == NULL) {
        return 0;
    } // might be excessive, consider removing

    dx = L / (N - 1); // as per the script recommendation
    for (long int j = 0; j < N; j++) {
        x[j] = j * dx;
        u[j] = f_j[j];
        v[j] = g_j[j];
        t[j] = 0.0;
    } //putting all the numbers in the grid
    return 1;
}

// make matrix A
int build_matrix(double L, long int N, double rho, const double *T_j, band_mat *A){
    double dx;
    if (N < 3 || L <= 0.0 || rho <= 0.0 || T_j == NULL || A == NULL) {
        return 0;
    }
    if (!init_band_mat(A, 1, 1, N)) {
        return 0;
    } // once again might be overkill

    dx = L / (N - 1);
    for (long int j = 1; j < N - 1; j++) { // Use midpoints between j
        double T_right = 0.5 * (T_j[j] + T_j[j + 1]);
        double T_left = 0.5 * (T_j[j] + T_j[j - 1]);
        double scale = 1.0 / (rho * dx * dx);

        setv(A, j, j - 1, T_left * scale);
        setv(A, j, j, -(T_left + T_right) * scale);
        setv(A, j, j + 1, T_right * scale); //assigns each of them to the spot in the matrix
    }
    return 1;
}

// Build matrix B, and start plug walkin (stepping forward in time)
int time_step(long int N, double h, band_mat *A, band_mat *B, double *u, double *v, double *u_next, double *rhs){

  double factor = h * h / 4.0; //For B = \delta_{j,k} - h^2/4 A
  rhs[0] = 0.0; //rhs boundaries
  rhs[N - 1] = 0.0;
  setv(B, 0, 0 , 1.0); //top left is 1

  // A loop to find the acceleration from A, build the new B for each iteration
  for (long j = 1; j < N - 1; j++) {
    // Find the acceleration for this grid point, so it can be 'rhs'ed
    double acceleration =
      getv(A, j, j - 1) * u[j - 1] +
      getv(A, j, j)     * u[j] +
      getv(A, j, j + 1) * u[j + 1];

    // Building the 3 B entries
    setv(B, j, j - 1, -factor * getv(A, j, j - 1));
    setv(B, j, j, 1.0 - factor * getv(A, j, j));
    setv(B, j, j + 1, -factor * getv(A, j, j + 1));

    rhs[j] = u[j] + h * v[j] + (h * h / 4.0) * acceleration; // SUVAT
  }

  // The lowest bottom right entries for the boundary condition from u_x(L) = 0
  setv(B, N-1, N-3, 1.0);
  setv(B, N-1, N-2, -4.0);
  setv(B, N-1, N-1, 3.0);

  if (solve_Ax_eq_b(B, u_next, rhs) != 0) { //Solve for the next displacement
        return 0;  /* failure */
    }

  // Update velocity while u still has the old displacement
    for (long j = 1; j < N - 1; j++) {
        v[j] = 2.0 * (u_next[j] - u[j]) / h - v[j];
    }

  v[0] = 0.0;
  v[N - 1] = (4.0 * v[N - 2] - v[N - 3]) / 3.0; //final boundaries

  for (long j = 0; j < N; j++) {
      u[j] = u_next[j]; // set old u, to new u!
  }

  return 1; // If we succeed
}

// Writing to the output.dat file hell yeah
int write_snapshot(FILE *output, long int N, double time, const double *x, const double *u){
    if (output == NULL || N <= 0 || x == NULL || u == NULL) {
        return 0;
    } // no point in quitting now

    for (long int j = 0; j < N; j++) { //for the current instance,
        if (fprintf(output, "%.16g %.16g %.16g\n", time, x[j], u[j]) < 0) { // today learned about write errors? cool I guess
            return 0;
        }
    }
    return 1;
}
