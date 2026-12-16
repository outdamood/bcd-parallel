from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent / 'tests'
ROOT.mkdir(exist_ok=True)
rng = np.random.default_rng(42)
for n in (4, 16, 128, 1024, 1025, 4096):
    block = min(32, max(2, n // 4))
    A = rng.uniform(-1, 1, (n, n))
    A = (A + A.T) / 2
    np.fill_diagonal(A, 0)
    np.fill_diagonal(A, 1.25 * np.sum(np.abs(A), axis=1) + 1)
    b = rng.normal(size=n)
    expected = np.linalg.solve(A, b)
    folder = ROOT / str(n)
    folder.mkdir(exist_ok=True)
    A.astype('<f8').tofile(folder / 'A.bin')
    b.astype('<f8').tofile(folder / 'b.bin')
    expected.astype('<f8').tofile(folder / 'expected.bin')
    (folder / 'config.txt').write_text(f'{n} {block}\n')
    print(f'n={n}, block={block}: generated')
