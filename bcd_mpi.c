#include "common.h"
#include <mpi.h>
int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    int rank, p;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);
    if (argc != 2)
        MPI_Abort(MPI_COMM_WORLD, 2);
    config(argv[1]);
    int first = (long)nb * rank / p, last = (long)nb * (rank + 1) / p, lo = endrow(first);
    load(argv[1], first, last);
    int *counts = malloc(p * sizeof(int)), *displs = malloc(p * sizeof(int));
    for (int j = 0; j < p; j++)
    {
        displs[j] = endrow((long)nb * j / p);
        counts[j] = endrow((long)nb * (j + 1) / p) - displs[j];
    }
    double scale = norm(b);
    if (!scale)
        scale = 1;
    double r = 0;
    int k;
    MPI_Barrier(MPI_COMM_WORLD);
    double t = MPI_Wtime();
    for (k = 0; k <= LIMIT; k++)
    {
        double sum = 0, total;
        for (int j = first; j < last; j++)
            sum += work(j, lo);
        MPI_Allreduce(&sum, &total, 1, MPI_DOUBLE, MPI_SUM, MPI_COMM_WORLD);
        r = sqrt(total) / scale;
        if (r <= TOL || k == LIMIT)
            break;
        MPI_Allgatherv(y + lo, counts[rank], MPI_DOUBLE, x, counts, displs, MPI_DOUBLE, MPI_COMM_WORLD);
    }
    double elapsed = MPI_Wtime() - t, maxelapsed;
    MPI_Reduce(&elapsed, &maxelapsed, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    int status = 0;
    if (!rank)
        status = report(argv[1], "mpi_c", p, k, r, maxelapsed);
    MPI_Bcast(&status, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Finalize();
    return status;
}
