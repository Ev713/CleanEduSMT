#!/usr/bin/env python3
import matplotlib.pyplot as plt
import csv
from collections import defaultdict

# Read the CSV file and collect times per theory
theory_times = defaultdict(list)

with open('experiment_results.csv', 'r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        if row.get('Error', 'NO') == 'NO':
            theory = row.get('Theory', 'unknown')
            try:
                time_s = float(row['Time(ms)']) / 1000.0
            except Exception:
                continue
            theory_times[theory].append(time_s)

# Sort times for each theory (so x=1..n corresponds to increasing runtime)
for theory in theory_times:
    theory_times[theory].sort()

# Create the plot: x = problem index, y = time (log scale)
plt.figure(figsize=(10, 6))

colors = {'equality': 'blue', 'linear': 'green', 'strings': 'red'}
markers = {'equality': 'o', 'linear': 's', 'strings': '^'}

for theory, times in sorted(theory_times.items()):
    if not times:
        continue
    x = list(range(1, len(times) + 1))
    plt.plot(x, times,
             marker=markers.get(theory, 'o'),
             linestyle='-',
             linewidth=2,
             markersize=6,
             color=colors.get(theory, None),
             label=theory.capitalize())

plt.xlabel('Number of Problems (sorted by runtime per theory)', fontsize=12)
plt.ylabel('Time (seconds) — log scale', fontsize=12)
plt.title('Per-Theory Runtimes: Problem Index vs Time (log Y)', fontsize=14, fontweight='bold')
plt.yscale('log')
plt.grid(True, which='both', ls='-', alpha=0.3)
plt.legend(loc='best', fontsize=11)

plt.tight_layout()
plt.savefig('experiment_results.png', dpi=300, bbox_inches='tight')
print("✓ Plot saved to experiment_results.png")

for theory, times in sorted(theory_times.items()):
    print(f"  {theory}: {len(times)} problems plotted; time range: {min(times):.6f}s - {max(times):.6f}s")
