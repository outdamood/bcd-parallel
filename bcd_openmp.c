#include "common.h"
#include <omp.h>
int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    int p = atoi(argv[2]);
    if (p < 1)
        return 2;
    config(argv[1]);
    load(argv[1], 0, nb);
    omp_set_dynamic(0);
    omp_set_num_threads(p);
    int actual = 0;
#pragma omp parallel
    {
#pragma omp single
        actual = omp_get_num_threads();
    }
    if (actual != p)
    {
        return 2;
    }
    double scale = norm(b);
    if (!scale)
        scale = 1;
    double r = 0, t = now();
    int k;
    for (k = 0; k <= LIMIT; k++)
    {
        double sum = 0;
#pragma omp parallel for reduction(+ : sum) schedule(static)
        for (int j = 0; j < nb; j++)
            sum += work(j, 0);
        r = sqrt(sum) / scale;
        if (r <= TOL || k == LIMIT)
            break;
        double *tmp = x;
        x = y;
        y = tmp;
    }
    return report(argv[1], "openmp", p, k, r, now() - t);
}
