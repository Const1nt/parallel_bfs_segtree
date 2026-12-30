import os
import subprocess
from statistics import mean

RUNS = 5
BASE_SEED = 30753164
TASKS = ["bfs", "set", "add", "sum"]

times = {"seq": [], "par": []}
print("seed mode", *TASKS, flush=True)
for i in range(RUNS):
    seed = BASE_SEED + i
    modes = ["seq", "par"] if i % 2 == 0 else ["par", "seq"]
    for mode in modes:
        env = dict(os.environ, PARLAY_NUM_THREADS="1" if mode == "seq" else "4")
        row = subprocess.check_output([f"build/release/{mode}", str(seed)], env=env, text=True)
        print(seed, mode, row.strip(), flush=True)
        times[mode].append(list(map(float, row.split())))

print("task seq par speedup")
for i, task in enumerate(TASKS):
    seq, par = (mean(row[i] for row in times[mode]) for mode in ("seq", "par"))
    print(f"{task} {seq:.6f} {par:.6f} {seq / par:.2f}x")
