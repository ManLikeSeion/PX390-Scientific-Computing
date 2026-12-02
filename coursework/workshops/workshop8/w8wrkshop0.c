/* This program demonstrates how to convert
   indices (i=row, j=column) of a 2D matrix
   into a single index of a heap memory block. */ 
#include <stdlib.h>
#include <stdio.h>

int main(void){ 
    int i, j, k=0;;
    /* Declare a pointer to array on heap */
    double *harp;
    /* 2D array on the stack with assigned values */
    double sarr[4][4]={{0,1,2,3},
                       {4,5,6,7},
                       {8,9,10,11},
                       {12,13,14,15}};

    /* Allocated memeory of the heap array */
    harp = (double*) malloc(16*sizeof(double));
    /* Print elements of stack array */
    printf("Stack array elements are:");
    for(i=0; i<4; i++){
        printf("\n");
        for(j=0; j<4; j++){
            printf("%g ", sarr[i][j]);
        }
    }
    printf("\n*************************************\n");
    /* Copying 2D sarray into a single memory block of harp.
       We choose to copy elements following columns of each row. */
    for(i=0; i<4; i++){
        for(j=0; j<4; j++){
            k = 4*i + j;
            harp[k] = sarr[i][j];
        }
    }
    /* Print elements of harp, constructing the
       index from the sarr row/column indices. This
       demonstrates that it is always possible to
       access a correct element of harp if the method
       of constructing k is known. */
    printf("Heap memory array elements version 1:");
    k = 0;
    for(i=0; i<4; i++){
        printf("\n");
        for(j=0; j<4; j++){
            k = 4*i + j;
            printf("%g ", harp[k]);
        }
    }
    printf("\n*************************************\n");

    /* Print elements of harrp using a single index. 
       Again, it should be clear that I can access any
       desired element because I know how I have arranged
       them when k index has been constructed. */
    printf("Heap memory array elements version 2:\n");
    for(k=0; k<16; k++){
        if((k>0) && (k%4==0)) printf("||");
        printf("%g ", harp[k]);
    }
    printf("\n*************************************\n");
    free(harp);
    return(0);
}