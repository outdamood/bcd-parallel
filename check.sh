#!/usr/bin/env bash
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1 OMP_NUM_THREADS=1 BLIS_NUM_THREADS=1
launcher=${MPI_LAUNCHER:-mpirun}
flag=${MPI_NFLAG:--np}
echo 'method,workers,n,iterations,seconds,residual,error,status'
for n in 4 16 128 1024 1025 4096; do
  for p in 1 4; do
    ./bcd_pthreads tests/$n "$p"
    ./bcd_openmp tests/$n "$p"
    "$launcher" "$flag" "$p" ./bcd_mpi tests/$n
    "$launcher" "$flag" "$p" python3 bcd_mpi.py tests/$n
  done
done
