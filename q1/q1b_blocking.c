/* Program 1B, version 1: ring using blocking MPI_Send / MPI_Recv */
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
    int rank, size, next, prev, val;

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

    if (size < 2) {
        if (rank == 0)
            fprintf(stderr, "Need at least 2 processes\n");
        /* Shut down MPI */
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    next = (rank + 1) % size;
    prev = (rank - 1 + size) % size;

    /* Even ranks send first, odd ranks receive first, so no deadlock */
    if (rank % 2 == 0) {
        /* Send my rank to next */
        CHECK(MPI_Send(&rank, 1, MPI_INT, next, 0, MPI_COMM_WORLD));
        /* Receive from previous */
        CHECK(MPI_Recv(&val, 1, MPI_INT, prev, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
    } else {
        /* Receive from previous */
        CHECK(MPI_Recv(&val, 1, MPI_INT, prev, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
        /* Send my rank to next */
        CHECK(MPI_Send(&rank, 1, MPI_INT, next, 0, MPI_COMM_WORLD));
    }

    printf("Process %d: sent %d to P%d, received %d from P%d\n",
           rank, rank, next, val, prev);

    /* Shut down MPI */
    CHECK(MPI_Finalize());
    return EXIT_SUCCESS;
}
