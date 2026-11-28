/* Program 2C: matrix-vector multiplication y = A.x with Bcast, Scatter, Gather */
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/* Stop all processes if an MPI call fails */
#define CHECK(call)                                                  \
    do {                                                             \
        if ((call) != MPI_SUCCESS) {                                 \
            fprintf(stderr, "MPI error at line %d\n", __LINE__);     \
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);                 \
        }                                                            \
    } while (0)

#define M 8

int main(int argc, char *argv[])
{
    int rank, size, i, j, rows, ok = 1;
    int A[M][M], local_A[M][M], x[M], y[M], local_y[M];

    /* Start MPI */
    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return EXIT_FAILURE;
    }
    /* Return errors so CHECK can handle them */
    CHECK(MPI_Comm_set_errhandler(MPI_COMM_WORLD, MPI_ERRORS_RETURN));
    /* Get this process's rank */
    CHECK(MPI_Comm_rank(MPI_COMM_WORLD, &rank));
    /* Get the number of processes */
    CHECK(MPI_Comm_size(MPI_COMM_WORLD, &size));

    if (M % size != 0) {
        if (rank == 0)
            fprintf(stderr, "The number of processes must divide 8\n");
        /* Shut down MPI */
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    if (rank == 0) {
        for (i = 0; i < M; i++) {
            x[i] = i + 1;
            for (j = 0; j < M; j++)
                A[i][j] = i + j;
        }
    }

    rows = M / size;

    /* Broadcast vector x */
    CHECK(MPI_Bcast(x, M, MPI_INT, 0, MPI_COMM_WORLD));
    /* Split rows of A equally */
    CHECK(MPI_Scatter(A, rows * M, MPI_INT, local_A, rows * M, MPI_INT, 0,
                      MPI_COMM_WORLD));

    for (i = 0; i < rows; i++) {
        local_y[i] = 0;
        for (j = 0; j < M; j++)
            local_y[i] += local_A[i][j] * x[j];
    }

    /* Collect results into y at root */
    CHECK(MPI_Gather(local_y, rows, MPI_INT, y, rows, MPI_INT, 0, MPI_COMM_WORLD));

    if (rank == 0) {
        printf("Processes  : %d\n", size);
        printf("Parallel y : ");
        for (i = 0; i < M; i++)
            printf("%d ", y[i]);

        printf("\nSerial y   : ");
        for (i = 0; i < M; i++) {
            int sum = 0;
            for (j = 0; j < M; j++)
                sum += A[i][j] * x[j];
            printf("%d ", sum);
            if (sum != y[i])
                ok = 0;
        }
        printf("\nVerification: %s\n", ok ? "PASS" : "FAIL");
    }

    /* Shut down MPI */
    CHECK(MPI_Finalize());
    return EXIT_SUCCESS;
}
