# run_benchmarks.py
# Builds all benches and runs them for two sizes, collects CSV output and writes an Excel file.

import subprocess
import csv
import os
from pathlib import Path
import pandas as pd

BENCHES = [
    ("bench_sparse", "bench_sparse.cpp ../RegistryLogic/Registry.cpp ../RegistryLogic/SparseArray.cpp ../RegistryLogic/Entity.cpp ../EventBus/EventBus.cpp ../World.cpp ../InputsHandler/InputManager.cpp"),
    ("bench_spawn", "bench_spawn.cpp ../RegistryLogic/Registry.cpp ../RegistryLogic/SparseArray.cpp ../RegistryLogic/Entity.cpp ../EventBus/EventBus.cpp ../World.cpp ../InputsHandler/InputManager.cpp"),
    ("bench_destroy", "bench_destroy.cpp ../RegistryLogic/Registry.cpp ../RegistryLogic/SparseArray.cpp ../RegistryLogic/Entity.cpp ../EventBus/EventBus.cpp ../World.cpp ../InputsHandler/InputManager.cpp"),
    ("bench_iteration", "bench_iteration.cpp ../RegistryLogic/Registry.cpp ../RegistryLogic/SparseArray.cpp ../RegistryLogic/Entity.cpp ../EventBus/EventBus.cpp ../World.cpp ../InputsHandler/InputManager.cpp"),
    ("bench_random_access", "bench_random_access.cpp ../RegistryLogic/Registry.cpp ../RegistryLogic/SparseArray.cpp ../RegistryLogic/Entity.cpp ../EventBus/EventBus.cpp ../World.cpp ../InputsHandler/InputManager.cpp"),
]

SIZES = [100000, 1000000]
TICKS = 50

TMP_DIR = Path("./tmp")
TMP_DIR.mkdir(exist_ok=True)

BUILD_CMD = "g++ -O2 -std=c++20 -march=native -pipe -I. -g -o {out} {src} -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio -I/opt/homebrew/include -L/opt/homebrew/lib -I/opt/homebrew/opt/sfml@3/include -L/opt/homebrew/opt/sfml@3/lib"

results = []

for name, src in BENCHES:
    out = TMP_DIR / name
    print(f"Building {src} -> {out}")
    cmd = BUILD_CMD.format(out=out, src=src)
    print(f"cmd for compiling is : {cmd}")
    r = subprocess.run(cmd, shell=True)
    if r.returncode != 0:
        print(f"Failed to build {src}")
        continue

    for size in SIZES:
        print(f"Running {name} with {size} entities")
        proc = subprocess.run([f"./{out}", str(size), str(TICKS)], stdout=subprocess.PIPE, text=True)
        if proc.returncode != 0:
            print(f"{name} failed")
            continue
        line = proc.stdout.strip()
        # expected CSV: bench,entities,components,systems,ticks,total_seconds,time_per_tick
        parts = line.split(',')
        if len(parts) >= 7:
            results.append({
                'bench': parts[0],
                'entities': int(parts[1]),
                'components': int(parts[2]),
                'systems': int(parts[3]),
                'ticks': int(parts[4]),
                'total_seconds': float(parts[5]),
                'time_per_tick': float(parts[6])
            })

# Write excel
if results:
    df = pd.DataFrame(results)
    out_xlsx = Path('./results/ecs_bench_results.xlsx')
    df.to_excel(out_xlsx, index=False)
    print(f"Wrote {out_xlsx}")
else:
    print("No results to write.")

for f in TMP_DIR.iterdir():
    try:
        if f.is_file() or f.is_symlink():
            f.unlink()
        elif f.is_dir():
            import shutil
            shutil.rmtree(f)
    except Exception as e:
        print(f"Failed to remove {f}: {e}")


print("Cleaned up tmp directory.")
