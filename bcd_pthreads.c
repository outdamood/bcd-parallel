#include "common.h"
#include <pthread.h>
static pthread_barrier_t barrier;
static int p, k, stop;
static double *parts, r, scale;
static void *worker(void *arg)
{
    int id = *(int *)arg;
    for (;;)
    {
        double sum = 0;
        for (int j = (long)nb * id / p; j < (long)nb * (id + 1) / p; j++)
            sum += work(j, 0);
        parts[id] = sum;
        pthread_barrier_wait(&barrier);
        if (id == 0)
        {
            sum = 0;
            for (int j = 0; j < p; j++)
                sum += parts[j];
            r = sqrt(sum) / scale;
            stop = r <= TOL || k == LIMIT;
            if (!stop)
            {
                double *tmp = x;
                x = y;
                y = tmp;
                k++;
            }
        }
        pthread_barrier_wait(&barrier);
        if (stop)
            break;
    }
    return NULL;
}
int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    p = atoi(argv[2]);
    if (p < 1)
        return 2;
    config(argv[1]);
    load(argv[1], 0, nb);
    scale = norm(b);
    if (!scale)
        scale = 1;
    parts = mem(p);
    pthread_t *th = malloc(p * sizeof *th);
    int *ids = malloc(p * sizeof *ids);
    if (pthread_barrier_init(&barrier, NULL, p))
        return 2;
    double t = now();
    for (int i = 0; i < p; i++)
    {
        ids[i] = i;
        if (pthread_create(&th[i], NULL, worker, &ids[i]))
            exit(2);
    }
    for (int i = 0; i < p; i++)
        pthread_join(th[i], NULL);
    double elapsed = now() - t;
    pthread_barrier_destroy(&barrier);
    return report(argv[1], "pthreads", p, k, r, elapsed);
}
