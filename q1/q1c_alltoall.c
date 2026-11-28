/* Program 1C: all-to-all exchange using only MPI_Send / MPI_Recv */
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
    int rank, size, i, j, ok = 1;
    int local_data[64], recv_buf[64];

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

    if (size > 64) {
        if (rank == 0)
            fprintf(stderr, "Use at most 64 processes\n");
        /* Shut down MPI */
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    for (i = 0; i < size; i++)
        local_data[i] = rank * 10 + i;

    recv_buf[rank] = local_data[rank];

    /* No deadlock: partners are handled in rank order. In each pair the
       lower rank sends first and the higher rank receives first. */
    for (j = 0; j < size; j++) {
        if (j == rank)
            continue;
        if (rank < j) {
            /* Send to j */
            CHECK(MPI_Send(&local_data[j], 1, MPI_INT, j, 0, MPI_COMM_WORLD));
            /* Receive from j */
            CHECK(MPI_Recv(&recv_buf[j], 1, MPI_INT, j, 0, MPI_COMM_WORLD,
                           MPI_STATUS_IGNORE));
        } else {
            /* Receive from j */
            CHECK(MPI_Recv(&recv_buf[j], 1, MPI_INT, j, 0, MPI_COMM_WORLD,
                           MPI_STATUS_IGNORE));
            /* Send to j */
            CHECK(MPI_Send(&local_data[j], 1, MPI_INT, j, 0, MPI_COMM_WORLD));
        }
    }

    for (i = 0; i < size; i++)
        if (recv_buf[i] != i * 10 + rank)
            ok = 0;

    printf("Process %d: recv_buf = [", rank);
    for (i = 0; i < size; i++)
        printf("%d%s", recv_buf[i], i < size - 1 ? ", " : "");
    printf("]  %s\n", ok ? "PASS" : "FAIL");

    /* Shut down MPI */
    CHECK(MPI_Finalize());
    return EXIT_SUCCESS;
}
