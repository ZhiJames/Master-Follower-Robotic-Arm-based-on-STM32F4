from pathlib import Path

import pandas as pd
import matplotlib.pyplot as plt

root = Path(__file__).resolve().parents[1]
df = pd.read_csv(root / "data/trajectory_test.csv")
time = (df["timestamp_ms"] - df["timestamp_ms"].iloc[0]) / 1000

plt.rcParams["svg.hashsalt"] = "trajectory"
plt.figure(figsize=(10, 4.5))
for i in range(1, 4):
    plt.plot(time, df[f"joint{i}_target"], label=f"Joint {i}")

plt.xlabel("Time (s)")
plt.ylabel("Target position (counts)")
plt.title("Three-joint sinusoidal trajectories")
plt.legend(loc="upper center", ncol=3, bbox_to_anchor=(0.5, -0.16), frameon=False)
plt.grid(alpha=0.25)
plt.savefig(root / "docs/trajectory.svg", bbox_inches="tight", metadata={"Date": None})
plt.show()
