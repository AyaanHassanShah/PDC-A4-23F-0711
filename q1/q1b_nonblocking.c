/* Program 1B, version 2: ring using MPI_Isend / MPI_Irecv / MPI_Waitall */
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
    MPI_Request requests[2];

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

    /* Start receive from previous */
    CHECK(MPI_Irecv(&val, 1, MPI_INT, prev, 0, MPI_COMM_WORLD, &requests[0]));
    /* Start send to next */
    CHECK(MPI_Isend(&rank, 1, MPI_INT, next, 0, MPI_COMM_WORLD, &requests[1]));
    /* Wait for both to finish */
    CHECK(MPI_Waitall(2, requests, MPI_STATUSES_IGNORE));

    printf("Process %d: sent %d to P%d, received %d from P%d\n",
           rank, rank, next, val, prev);

    /* Shut down MPI */
    CHECK(MPI_Finalize());
    return EXIT_SUCCESS;
}
