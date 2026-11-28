/* Program 2A: parallel array sum with MPI_Scatter and MPI_Reduce */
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

#define N 1000000

int main(int argc, char *argv[])
{
    int rank, size, i, chunk;
    int *arr = NULL, *local;
    long long local_sum = 0, global_sum = 0, expected;
    double start, elapsed;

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

    if (N % size != 0) {
        if (rank == 0)
            fprintf(stderr, "N must be divisible by the number of processes\n");
        /* Shut down MPI */
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    chunk = N / size;
    local = malloc(chunk * sizeof(int));
    if (rank == 0)
        arr = malloc(N * sizeof(int));
    if (local == NULL || (rank == 0 && arr == NULL)) {
        fprintf(stderr, "Memory allocation failed\n");
        /* Stop all if memory allocation fails */
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    }

    if (rank == 0)
        for (i = 0; i < N; i++)
            arr[i] = i + 1;

    /* Sync before timing */
    CHECK(MPI_Barrier(MPI_COMM_WORLD));
    /* Start timer */
    start = MPI_Wtime();

    /* Split the array equally */
    CHECK(MPI_Scatter(arr, chunk, MPI_INT, local, chunk, MPI_INT, 0, MPI_COMM_WORLD));

    for (i = 0; i < chunk; i++)
        local_sum += local[i];

    /* Add local sums at root */
    CHECK(MPI_Reduce(&local_sum, &global_sum, 1, MPI_LONG_LONG, MPI_SUM, 0,
                     MPI_COMM_WORLD));

    /* Stop timer */
    elapsed = MPI_Wtime() - start;

    if (rank == 0) {
        expected = (long long)N * (N + 1) / 2;
        printf("Processes    : %d\n", size);
        printf("Computed sum : %lld\n", global_sum);
        printf("Expected sum : %lld\n", expected);
        printf("Result       : %s\n", global_sum == expected ? "PASS" : "FAIL");
        printf("Elapsed time : %.6f seconds\n", elapsed);
    }

    free(local);
    free(arr);

    /* Shut down MPI */
    CHECK(MPI_Finalize());
    return EXIT_SUCCESS;
}
