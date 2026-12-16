CC = gcc
MPICC = mpicc
CFLAGS = -O3 -std=c11 -D_POSIX_C_SOURCE=200809L -D_FILE_OFFSET_BITS=64 -Wall -Wextra
all: bcd_pthreads bcd_openmp bcd_mpi
bcd_pthreads: bcd_pthreads.c common.h
	$(CC) $(CFLAGS) -pthread $< -o $@ -lm
bcd_openmp: bcd_openmp.c common.h
	$(CC) $(CFLAGS) -fopenmp $< -o $@ -lm
bcd_mpi: bcd_mpi.c common.h
	$(MPICC) $(CFLAGS) $< -o $@ -lm
clean:
	rm -f bcd_pthreads bcd_openmp bcd_mpi
