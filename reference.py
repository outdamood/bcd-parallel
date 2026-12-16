from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent / 'tests'
TOL = 1e-8
MAX_ITER = 10000

def bcd(A, b, block):
    n = len(b)
    x = np.zeros(n)
    blocks = [slice(i, min(i + block, n)) for i in range(0, n, block)]
    inverses = [np.linalg.inv(A[s, s]) for s in blocks]
    scale = np.linalg.norm(b) or 1.0
    for k in range(MAX_ITER + 1):
        g = A @ x - b
        residual = np.linalg.norm(g) / scale
        if residual <= TOL:
            return x, k, residual
        if k == MAX_ITER:
            raise RuntimeError('Iteration limit reached')
        new = x.copy()
        for s, inv in zip(blocks, inverses):
            new[s] = x[s] - inv @ g[s]
        x = new

if __name__ == '__main__':
    for folder in sorted(ROOT.iterdir(), key=lambda p: int(p.name)):
        n, block = map(int, (folder / 'config.txt').read_text().split())
        A = np.fromfile(folder / 'A.bin', dtype='<f8').reshape(n, n)
        b = np.fromfile(folder / 'b.bin', dtype='<f8')
        expected = np.fromfile(folder / 'expected.bin', dtype='<f8')
        x, iterations, residual = bcd(A, b, block)
        error = np.linalg.norm(x - expected) / (np.linalg.norm(expected) or 1.0)
        passed = error <= 1e-6 and residual <= TOL
        print(f'n={n:5d} iterations={iterations:3d} residual={residual:.3e} error={error:.3e} {"PASS" if passed else "FAIL"}')
        assert passed