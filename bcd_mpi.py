import os
for key in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS','BLIS_NUM_THREADS'):
    os.environ[key]='1'
import sys
from pathlib import Path
import numpy as np
from mpi4py import MPI

def main():
    comm=MPI.COMM_WORLD
    rank,p=comm.rank,comm.size
    folder=Path(sys.argv[1])
    n,B=map(int,(folder/'config.txt').read_text().split())
    nb=(n+B-1)//B
    offsets=[min(n,(nb*j//p)*B) for j in range(p+1)]
    counts=np.diff(offsets).tolist()
    lo,hi=offsets[rank:rank+2]
    with (folder/'A.bin').open('rb') as f:
        f.seek(lo*n*8)
        A=np.fromfile(f,dtype='<f8',count=(hi-lo)*n).reshape(hi-lo,n)
    b=np.fromfile(folder/'b.bin',dtype='<f8')
    x=np.zeros(n); y=np.empty(hi-lo)
    blocks=[]
    for s in range(lo,hi,B):
        e=min(s+B,hi); sl=slice(s-lo,e-lo)
        blocks.append((sl,slice(s,e),np.linalg.inv(A[sl,s:e])))
    scale=np.linalg.norm(b) or 1.0
    comm.Barrier(); t=MPI.Wtime()
    for k in range(10001):
        g=A@x-b[lo:hi]
        for sl,gs,inv in blocks:
            y[sl]=x[gs]-inv@g[sl]
        r=np.sqrt(comm.allreduce(float(g@g),op=MPI.SUM))/scale
        if r<=1e-8 or k==10000: break
        comm.Allgatherv(y,[x,counts,offsets[:-1],MPI.DOUBLE])
    elapsed=comm.reduce(MPI.Wtime()-t,op=MPI.MAX,root=0)
    status=0
    if rank==0:
        expected=np.fromfile(folder/'expected.bin',dtype='<f8')
        err=np.linalg.norm(x-expected)/(np.linalg.norm(expected) or 1.)
        status=int(not(r<=1e-8 and err<=1e-6))
        print(f'mpi_python,{p},{n},{k},{elapsed:.9g},{r:.9g},{err:.9g},{"FAIL" if status else "PASS"}')
    return comm.bcast(status,root=0)
if __name__=='__main__': sys.exit(main())
