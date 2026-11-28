/* Program 2B: distributed prime counter with MPI_Bcast and MPI_Gather */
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

static int is_prime(int n)
{
    int d;
    if (n < 2)
        return 0;
    for (d = 2; d <= n / d; d++)
        if (n % d == 0)
            return 0;
    return 1;
}

int main(int argc, char *argv[])
{
    int rank, size, r, n, chunk, low, high;
    int range[2], local_count = 0, total = 0;
    int *counts = NULL;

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

    if (argc != 3) {
        if (rank == 0)
            fprintf(stderr, "Usage: mpirun -np 4 ./q2b <a> <b>\n");
        /* Shut down MPI */
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    if (rank == 0) {
        range[0] = atoi(argv[1]);
        range[1] = atoi(argv[2]);
        if (range[1] < range[0]) {
            fprintf(stderr, "b must not be smaller than a\n");
            /* Stop all on invalid input */
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }
    }

    /* Broadcast a and b together */
    CHECK(MPI_Bcast(range, 2, MPI_INT, 0, MPI_COMM_WORLD));

    chunk = (range[1] - range[0] + 1) / size;
    low = range[0] + rank * chunk;
    high = low + chunk - 1;
    if (rank == size - 1)
        high = range[1];    /* last process takes the remainder */

    for (n = low; n <= high; n++)
        if (is_prime(n))
            local_count++;

    if (rank == 0) {
        counts = malloc(size * sizeof(int));
        if (counts == NULL)
            /* Stop all if memory allocation fails */
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    }

    /* Collect all counts at root */
    CHECK(MPI_Gather(&local_count, 1, MPI_INT, counts, 1, MPI_INT, 0, MPI_COMM_WORLD));

    if (rank == 0) {
        for (r = 0; r < size; r++) {
            printf("Process %d local count: %d\n", r, counts[r]);
            total += counts[r];
        }
        printf("Total primes between %d and %d: %d\n", range[0], range[1], total);
        if (range[0] == 2 && range[1] == 100000)
            printf("Check against known value 9592: %s\n",
                   total == 9592 ? "PASS" : "FAIL");
        free(counts);
    }

    /* Shut down MPI */
    CHECK(MPI_Finalize());
    return EXIT_SUCCESS;
}
