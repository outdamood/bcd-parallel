#ifndef COMMON_H
#define COMMON_H
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
#define TOL 1e-8
#define LIMIT 10000
static int n, B, nb;
static double *a, *b, *x, *y, *L;
static void *mem(size_t count)
{
    void *p = calloc(count, sizeof(double));
    if (!p)
    {
        perror("calloc");
        exit(2);
    }
    return p;
}
static FILE *file(const char *dir, const char *name, const char *mode)
{
    char path[4096];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, mode);
    if (!f)
    {
        perror(path);
        exit(2);
    }
    return f;
}
static void readvec(const char *dir, const char *name, double *p, size_t count)
{
    FILE *f = file(dir, name, "rb");
    if (fread(p, sizeof(double), count, f) != count)
    {
        fprintf(stderr, "short read\n");
        exit(2);
    }
    fclose(f);
}
static void config(const char *dir)
{
    FILE *f = file(dir, "config.txt", "r");
    if (fscanf(f, "%d%d", &n, &B) != 2 || n < 1 || B < 1 || B > n)
        exit(2);
    fclose(f);
    nb = (n + B - 1) / B;
}
static int endrow(int k)
{
    int e = k * B;
    return e < n ? e : n;
}
static void load(const char *dir, int first, int last)
{
    int lo = endrow(first), hi = endrow(last);
    size_t rows = hi - lo;
    a = mem(rows * (size_t)n + 1);
    b = mem(n);
    x = mem(n);
    y = mem(n);
    L = mem(rows * (size_t)B + 1);
    FILE *f = file(dir, "A.bin", "rb");
    if (fseeko(f, (off_t)lo * n * sizeof(double), SEEK_SET) || fread(a, sizeof(double), rows * (size_t)n, f) != rows * (size_t)n)
        exit(2);
    fclose(f);
    readvec(dir, "b.bin", b, n);
    for (int k = first; k < last; k++)
    {
        int s = endrow(k), m = endrow(k + 1) - s;
        for (int i = 0; i < m; i++)
            for (int j = 0; j <= i; j++)
            {
                double v = a[(size_t)(s + i - lo) * n + s + j];
                for (int t = 0; t < j; t++)
                    v -= L[(size_t)(s + i - lo) * B + t] * L[(size_t)(s + j - lo) * B + t];
                if (i == j)
                {
                    if (v <= 0)
                        exit(2);
                    v = sqrt(v);
                }
                else
                    v /= L[(size_t)(s + j - lo) * B + j];
                L[(size_t)(s + i - lo) * B + j] = v;
            }
    }
}
static double work(int k, int lo)
{
    int s = endrow(k), m = endrow(k + 1) - s;
    double r = 0;
    for (int i = 0; i < m; i++)
    {
        double g = -b[s + i];
        const double *row = a + (size_t)(s + i - lo) * n;
        for (int j = 0; j < n; j++)
            g += row[j] * x[j];
        r += g * g;
        y[s + i] = g;
    }
    for (int i = 0; i < m; i++)
    {
        double v = y[s + i];
        for (int j = 0; j < i; j++)
            v -= L[(size_t)(s + i - lo) * B + j] * y[s + j];
        y[s + i] = v / L[(size_t)(s + i - lo) * B + i];
    }
    for (int i = m - 1; i >= 0; i--)
    {
        double v = y[s + i];
        for (int j = i + 1; j < m; j++)
            v -= L[(size_t)(s + j - lo) * B + i] * y[s + j];
        y[s + i] = v / L[(size_t)(s + i - lo) * B + i];
    }
    for (int i = 0; i < m; i++)
        y[s + i] = x[s + i] - y[s + i];
    return r;
}
static double norm(const double *v)
{
    double t = 0;
    for (int i = 0; i < n; i++)
        t += v[i] * v[i];
    return sqrt(t);
}
static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}
static int report(const char *dir, const char *method, int p, int k, double r, double seconds)
{
    double *e = mem(n);
    readvec(dir, "expected.bin", e, n);
    double scale = norm(e);
    for (int i = 0; i < n; i++)
        e[i] = x[i] - e[i];
    double err = norm(e) / (scale ? scale : 1);
    int pass = r <= TOL && err <= 1e-6;
    printf("%s,%d,%d,%d,%.9g,%.9g,%.9g,%s\n", method, p, n, k, seconds, r, err, pass ? "PASS" : "FAIL");
    free(e);
    return !pass;
}
#endif
