#!/usr/bin/env python3
import sys, time, re, pathlib
import serial, numpy as np, pandas as pd
import matplotlib.pyplot as plt

port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"
ser = serial.Serial(port, 115200, timeout=1)
ser.reset_input_buffer()

meta, rows, started = {}, [], False
last_try, t0 = 0, time.time()
while time.time() - t0 < 120:
    if not started and time.time() - last_try > 2:
        ser.write(b"r"); last_try = time.time()
    line = ser.readline().decode(errors="replace").strip()
    if not line:
        continue
    if line.startswith("#"):
        print(line)
        for k, v in re.findall(r"(\w+)=(\S+)", line):
            meta[k] = v
        started |= "start" in line
        if "done" in line:
            break
        continue
    try:
        name, val = line.split(",")
        rows.append((name, int(val)))
    except ValueError:
        pass

df = pd.DataFrame(rows, columns=["scenario", "dt_clk"])
clk_hz, period_us = float(meta["clk_hz"]), float(meta["period_us"])
df["dev_us"] = df.dt_clk / clk_hz * 1e6 - period_us      # отклонение от идеального периода

out = pathlib.Path("results"); out.mkdir(exist_ok=True)
stamp = time.strftime("%Y%m%d_%H%M%S")
df.to_csv(out / f"jitter_{stamp}.csv", index=False)

def stats(s):
    return pd.Series({
        "n": len(s), "min": s.min(), "mean": s.mean(), "std": s.std(),
        "p50": s.quantile(.5), "p99": s.quantile(.99),
        "p99.9": s.quantile(.999), "max": s.max()})
print("\nОтклонение периода, мкс (разрешение %.0f нс):" % (1e9 / clk_hz))
print(df.groupby("scenario", sort=False).dev_us.apply(stats).unstack().round(2))

fig, ax = plt.subplots(1, 2, figsize=(13, 4.5))
for name, g in df.groupby("scenario", sort=False):
    ax[0].plot(g.dev_us.values, lw=.6, label=name)
    ax[1].hist(g.dev_us, bins=100, alpha=.6, label=name)
ax[0].set(title="Отклонение по времени", xlabel="номер отсчёта", ylabel="мкс")
ax[1].set(title="Гистограмма", xlabel="мкс", yscale="log")
ax[0].legend(); plt.tight_layout()
plt.savefig(out / f"jitter_{stamp}.png", dpi=130)
plt.show()
