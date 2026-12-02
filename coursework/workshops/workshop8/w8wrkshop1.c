/*****************************************************************
 * This programme defines functions used to generate band
 * matrix for problems in which a solution at some grid point
 * k is coupled to a solution at a number of adjasont points.
 * This has been discussed for both, the implicit method
 * of finding solution to time dependent heat equation and
 * for a stationary solution of the heat equation with given
 * sources. The file also includes a main() function with an
 * example of how to solve a stationary heat equation with a
 * constant source.
 * 
 * Prior to compilation execute following lines on vonneumann:
 * module purge
 * module load intel impi imkl
 * Then:
 * Compile: gcc -o w8wrshop1 w8wrshop1.c -lm -lmkl -liomp5
 * Run: ./bandu
 * ****************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <mkl_lapacke.h>

/* Define structure that holds band matrix information */
struct band_mat{
  long ncol;        /* Number of columns in band matrix */
  long nbrows;      /* Number of rows (bands in original matrix) */
  long nbands_up;   /* Number of bands above diagonal */
  long nbands_low;  /* Number of bands below diagonal */
  double *array;    /* Storage for the matrix in banded format */
  /* Internal temporary storage for solving inverse problem */
  long nbrows_inv;  /* Number of rows of inverse matrix */
  double *array_inv;/* Store the inverse if this is generated */
  int *ipiv;        /* Additional inverse information */
};
/* Define a new type band_mat */
typedef struct band_mat band_mat;

/* Initialise a band matrix of a certain size, allocate memory,
   and set the parameters.  */ 
int init_band_mat(band_mat *bmat, long nbands_lower, long nbands_upper, long n_columns) {
  bmat->nbrows = nbands_lower + nbands_upper + 1;
  bmat->ncol   = n_columns;
  bmat->nbands_up = nbands_upper;
  bmat->nbands_low= nbands_lower;
  bmat->array      = (double *) malloc(sizeof(double)*bmat->nbrows*bmat->ncol);
  bmat->nbrows_inv = bmat->nbands_up*2 + bmat->nbands_low + 1;
  bmat->array_inv  = (double *) malloc(sizeof(double)*(bmat->nbrows+bmat->nbands_low)*bmat->ncol);
  bmat->ipiv       = (int *) malloc(sizeof(int)*bmat->ncol);
  if (bmat->array==NULL||bmat->array_inv==NULL||bmat->ipiv==NULL) {
    free(bmat->array);
    free(bmat->array_inv);
    free(bmat->ipiv);
    bmat->array = NULL;
    bmat->array_inv = NULL;
    bmat->ipiv = NULL;
    return 0;
  }  
  /* Initialise array to zero */
  long i;
  for (i=0;i<bmat->nbrows*bmat->ncol;i++) {
    bmat->array[i] = 0.0;
  }
  return 1;
}

/* Finalise function: should free memory as required */
void finalise_band_mat(band_mat *bmat) {
  free(bmat->array);
  free(bmat->array_inv);
  free(bmat->ipiv);
}

/* Get a pointer to a location in the band matrix, using
   the row and column indexes of the full matrix.           */
double *getp(band_mat *bmat, long row, long column) {
  if(row<0 || column<0 || row>=bmat->ncol || column>=bmat->ncol ) {
    printf("Indexes out of bounds in getp: %ld %ld %ld \n",row,column,bmat->ncol);
    exit(1);
  }
  if (row < column-bmat->nbands_up || row > column+bmat->nbands_low) {
    printf("Indexes outside matrix band in getp: %ld %ld\n", row, column);
    exit(1);
  }
  int bandno = bmat->nbands_up + row - column;
  return &bmat->array[bmat->nbrows*column + bandno];
}

/* Retrun the value of a location in the band matrix, using
   the row and column indexes of the full matrix.           */
double getv(band_mat *bmat, long row, long column) {
  if(row<0 || column<0 || row>=bmat->ncol || column>=bmat->ncol ||
     row < column-bmat->nbands_up || row > column+bmat->nbands_low) {
    return 0.0;
  }
  int bandno = bmat->nbands_up + row - column;
  return bmat->array[bmat->nbrows*column + bandno];
}

/* Set an element of a band matrix to a desired value based on the pointer
   to a location in the band matrix, using the row and column indexes
   of the full matrix.           */
double setv(band_mat *bmat, long row, long column, double val) {
  *getp(bmat,row,column) = val;
  return val;
}

/* Solve the equation Ax = b for a matrix a stored in band format
   and x and b real arrays                                          */
int solve_Ax_eq_b(band_mat *bmat, double *x, double *b) {
  /* Copy bmat array into the temporary store */
  int i,bandno;
  for(i=0;i<bmat->ncol;i++) { 
    for (bandno=0;bandno<bmat->nbrows;bandno++) {
      bmat->array_inv[bmat->nbrows_inv*i+(bandno+bmat->nbands_low)] = 
      bmat->array[bmat->nbrows*i+bandno];
    }
    x[i] = b[i];
  }

  lapack_int nrhs = 1;
  lapack_int ldab = (lapack_int)(bmat->nbands_low*2 + bmat->nbands_up + 1);
  lapack_int n = (lapack_int)bmat->ncol;
  lapack_int kl = (lapack_int)bmat->nbands_low;
  lapack_int ku = (lapack_int)bmat->nbands_up;
  lapack_int info = LAPACKE_dgbsv(LAPACK_COL_MAJOR, n, kl, ku, nrhs,
                                  bmat->array_inv, ldab, bmat->ipiv, x, n);
  return info;
}

int printmat(band_mat *bmat) {
  long i,j;
  for(i=0; i<bmat->ncol; i++) {
    for(j=0; j<bmat->ncol; j++) {
      printf(" %g ", getv(bmat, i, j));
    }
    printf("\n");
  }
  return 0;
}

/* An example of how to use the band matrix routines to solve a PDE:
   The equation solved is related to the steady state solution of the heat 
   diffusion equation.   
*/
int main() {
  double amat[4][4] = { {-2,1,0,0}, {2,-2,2,0}, {0,3,-2,3}, {0,0,4,-2} };
  band_mat bmat;
  long ncols = 4;
  /* We have a three-point stencil (domain of numerical dependence) of
     our finite-difference equations:
     1 point to the left  -> nbands_low = 1
     1       to the right -> nbands_up  = 1
  */
  long nbands_low = 1;  
  long nbands_up  = 1;
  if (!init_band_mat(&bmat, nbands_low, nbands_up, ncols)) {
    fprintf(stderr, "Unable to allocate band matrix\n");
    return 1;
  }
  double *x = malloc(sizeof(double)*ncols);
  double *b = malloc(sizeof(double)*ncols);
  if (x == NULL || b == NULL) {
    fprintf(stderr, "Unable to allocate solution arrays\n");
    free(x);
    free(b);
    finalise_band_mat(&bmat);
    return 1;
  }

  long i, j;
  /* Loop over the equation number and set the matrix
     values equal to the coefficients of the grid values. 
     Note that boundaries are treated with special cases */
  for(i=0; i<ncols; i++) {
    if(i>0)       {setv(&bmat,i,i-1,1.0*(i+1));};
    setv(               &bmat,i,i,   -2.0);
    if(i<ncols-1) {setv(&bmat,i,i+1,1.0*(i+1));}
    /* Uniform source term in heat equation */
    b[i] = 1.0;   
  }
  /* Print A matrix */
  printf("Variable ncols = %ld\n", ncols);
  printf("The full coefficient matrix is:\n");
  for(i=0; i < ncols; i++){
      printf(" | ");
      for(j=0; j<ncols; j++){
         printf(" %lg ", amat[i][j]);
      }
      printf(" | \n");
  }  
  /*  Print coefficient matrix for debugging: */ 
  printf("\nReduced matrix elements are:\n");
  /* Print indices and values in b matrix */
  printmat(&bmat);
  printf("\n****************************\n");
  lapack_int info = solve_Ax_eq_b(&bmat, x, b);
  if (info != 0) {
    fprintf(stderr, "LAPACK dgbsv failed with info = %d\n", info);
  }

  for(i=0; i<ncols; i++) {
    printf("%ld %g %g \n",i,x[i],b[i]);
  }

  free(x);
  free(b);
  finalise_band_mat(&bmat);
  return(0);
}