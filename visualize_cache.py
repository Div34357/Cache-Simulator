#!/usr/bin/env python3
import matplotlib.pyplot as plt
import pandas as pd
import numpy as np

# Read data
df = pd.read_csv('cache_stats.csv')

# Create figure with subplots
fig, ((ax1, ax2), (ax3, ax4)) = plt.subplots(2, 2, figsize=(15, 12))
fig.suptitle('Cache Simulator Performance Analysis', fontsize=16)

# 1. Hit Rate Comparison
hit_rates = df[df['Metric'] == 'Hit Rate'].iloc[0, 1:5].values
cache_types = ['L1', 'L2', 'Victim', 'Overall']
colors = ['#FF6B6B', '#4ECDC4', '#45B7D1', '#96CEB4']

bars1 = ax1.bar(cache_types, hit_rates, color=colors)
ax1.set_title('Hit Rate Comparison')
ax1.set_ylabel('Hit Rate (%)')
ax1.set_ylim(0, 100)
for bar, rate in zip(bars1, hit_rates):
    if rate > 0:
        ax1.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 1, 
                f'{rate:.1f}%', ha='center', va='bottom')

# 2. Miss Type Breakdown (Stacked Bar)
miss_types = ['Compulsory Miss %', 'Conflict Miss %', 'Capacity Miss %']
miss_data = []
for miss_type in miss_types:
    row = df[df['Metric'] == miss_type]
    if not row.empty:
        miss_data.append(row.iloc[0, 1])
    else:
        miss_data.append(0)

if sum(miss_data) > 0:
    ax2.pie(miss_data, labels=['Compulsory', 'Conflict', 'Capacity'], 
            autopct='%1.1f%%', colors=['#FFD93D', '#FF6B6B', '#6BCF7F'])
    ax2.set_title('L1 Miss Type Breakdown')
else:
    ax2.text(0.5, 0.5, 'No Miss Data', ha='center', va='center', transform=ax2.transAxes)
    ax2.set_title('L1 Miss Type Breakdown')

# 3. Prefetcher Performance
prefetch_metrics = ['Prefetch Accuracy', 'Prefetch Coverage']
prefetch_values = []
for metric in prefetch_metrics:
    row = df[df['Metric'] == metric]
    if not row.empty:
        prefetch_values.append(row.iloc[0, 1])
    else:
        prefetch_values.append(0)

if sum(prefetch_values) > 0:
    bars3 = ax3.bar(prefetch_metrics, prefetch_values, color=['#FF9F43', '#10AC84'])
    ax3.set_title('Prefetcher Performance')
    ax3.set_ylabel('Percentage (%)')
    ax3.set_ylim(0, 100)
    for bar, val in zip(bars3, prefetch_values):
        if val > 0:
            ax3.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 1, 
                    f'{val:.1f}%', ha='center', va='bottom')
else:
    ax3.text(0.5, 0.5, 'No Prefetch Data', ha='center', va='center', transform=ax3.transAxes)
    ax3.set_title('Prefetcher Performance')

# 4. AMAT Display
amat_row = df[df['Metric'] == 'AMAT']
if not amat_row.empty:
    amat_value = amat_row.iloc[0, 1]
    ax4.bar(['AMAT'], [amat_value], color='#E17055')
    ax4.set_title('Average Memory Access Time')
    ax4.set_ylabel('Cycles')
    ax4.text(0, amat_value + amat_value*0.05, f'{amat_value:.2f}', 
             ha='center', va='bottom', fontsize=12, fontweight='bold')
else:
    ax4.text(0.5, 0.5, 'No AMAT Data', ha='center', va='center', transform=ax4.transAxes)
    ax4.set_title('Average Memory Access Time')

plt.tight_layout()
plt.savefig('cache_performance.png', dpi=300, bbox_inches='tight')
plt.savefig('cache_performance.pdf', bbox_inches='tight')
print("Visualization saved as cache_performance.png and cache_performance.pdf")
plt.show()
