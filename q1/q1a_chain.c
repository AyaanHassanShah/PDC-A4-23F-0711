/* Program 1A: point-to-point message chain (exactly 4 processes) */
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

int main(int argc, char *argv[])
{
    int rank, size, x, result;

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

    if (size != 4) {
        if (rank == 0)
            fprintf(stderr, "Run this program with exactly 4 processes\n");
        /* Shut down MPI */
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    if (rank == 0) {
        x = 42;
        /* Send x to P1 with tag 0 */
        CHECK(MPI_Send(&x, 1, MPI_INT, 1, 0, MPI_COMM_WORLD));
        printf("P0: initialized x = %d, sent %d to P1\n", x, x);
    } else if (rank == 1) {
        /* Receive from P0 with tag 0 */
        CHECK(MPI_Recv(&x, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
        result = x * 2;
        /* Send the doubled value to P2 with tag 1 */
        CHECK(MPI_Send(&result, 1, MPI_INT, 2, 1, MPI_COMM_WORLD));
        printf("P1: received %d, sent %d to P2\n", x, result);
    } else if (rank == 2) {
        /* Receive from P1 with tag 1 */
        CHECK(MPI_Recv(&x, 1, MPI_INT, 1, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
        result = x + 10;
        /* Send the new value to P3 with tag 2 */
        CHECK(MPI_Send(&result, 1, MPI_INT, 3, 2, MPI_COMM_WORLD));
        printf("P2: received %d, sent %d to P3\n", x, result);
    } else {
        /* Receive from P2 with tag 2 */
        CHECK(MPI_Recv(&x, 1, MPI_INT, 2, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
        printf("P3: received %d, final value = %d\n", x, x);
    }

    /* Shut down MPI */
    CHECK(MPI_Finalize());
    return EXIT_SUCCESS;
}
