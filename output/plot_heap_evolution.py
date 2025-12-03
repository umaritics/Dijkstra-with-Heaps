import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import seaborn as sns

# Set style
sns.set_style('whitegrid')
plt.figure(figsize=(15, 10))

# Colors for different heap types
colors = {'binary': 'blue', 'fibonacci': 'green', 'hollow': 'red'}

# Load binary heap data
df_binary = pd.read_csv('heap_evolution_binary_source23352.csv')
print('binary heap: ' + str(len(df_binary)) + ' snapshots')

# Load fibonacci heap data
df_fibonacci = pd.read_csv('heap_evolution_fibonacci_source23352.csv')
print('fibonacci heap: ' + str(len(df_fibonacci)) + ' snapshots')

# Load hollow heap data
df_hollow = pd.read_csv('heap_evolution_hollow_source23352.csv')
print('hollow heap: ' + str(len(df_hollow)) + ' snapshots')

# Plot 1: Heap Height Evolution
plt.subplot(3, 1, 1)
plt.plot(df_binary['step'], df_binary['heap_height'], label='binary', color=colors['binary'], linewidth=2, alpha=0.8)
plt.plot(df_fibonacci['step'], df_fibonacci['heap_height'], label='fibonacci', color=colors['fibonacci'], linewidth=2, alpha=0.8)
plt.plot(df_hollow['step'], df_hollow['heap_height'], label='hollow', color=colors['hollow'], linewidth=2, alpha=0.8)
plt.title('Heap Height Evolution During Dijkstra (Source: 23352)', fontsize=14)
plt.ylabel('Heap Height', fontsize=12)
plt.legend(fontsize=10)
plt.grid(True, alpha=0.3)

# Plot 2: Number of Roots Evolution
plt.subplot(3, 1, 2)
plt.plot(df_binary['step'], df_binary['root_count'], label='binary', color=colors['binary'], linewidth=2, alpha=0.8)
plt.plot(df_fibonacci['step'], df_fibonacci['root_count'], label='fibonacci', color=colors['fibonacci'], linewidth=2, alpha=0.8)
plt.plot(df_hollow['step'], df_hollow['root_count'], label='hollow', color=colors['hollow'], linewidth=2, alpha=0.8)
plt.title('Number of Roots Evolution', fontsize=14)
plt.ylabel('Number of Roots', fontsize=12)
plt.legend(fontsize=10)
plt.grid(True, alpha=0.3)

# Plot 3: Node Count Evolution
plt.subplot(3, 1, 3)
plt.plot(df_binary['step'], df_binary['node_count'], label='binary', color=colors['binary'], linewidth=2, alpha=0.8)
plt.plot(df_fibonacci['step'], df_fibonacci['node_count'], label='fibonacci', color=colors['fibonacci'], linewidth=2, alpha=0.8)
plt.plot(df_hollow['step'], df_hollow['node_count'], label='hollow', color=colors['hollow'], linewidth=2, alpha=0.8)
plt.title('Node Count Evolution', fontsize=14)
plt.xlabel('Algorithm Step', fontsize=12)
plt.ylabel('Node Count', fontsize=12)
plt.legend(fontsize=10)
plt.grid(True, alpha=0.3)

# Save figure
plt.tight_layout()
plt.savefig('heap_evolution_comparison_source23352.png', 
            dpi=300, bbox_inches='tight', facecolor='white')
plt.show()

print('\nPlot saved as: heap_evolution_comparison_source23352.png')
print('Note: The plots show heap evolution during Dijkstra execution.')
print('Key observations:')
print('1. Binary heap maintains height O(log n) throughout')
print('2. Fibonacci heap may have multiple roots during execution')
print('3. Hollow heap may show different patterns due to lazy deletion')
