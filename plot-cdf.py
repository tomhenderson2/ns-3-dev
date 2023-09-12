import numpy as np
import matplotlib.pyplot as plt
from scipy.stats import gaussian_kde

# Replace with your file path
file_path = "cdf-rssi.csv"

# Read the CSV file into a NumPy array
rssi_values = np.loadtxt(file_path, delimiter=',')

# Sort the RSSI measurements in ascending order
sorted_rssi = np.sort(rssi_values)

# Calculate the cumulative probabilities
cumulative_prob = np.arange(1, len(sorted_rssi) + 1) / len(sorted_rssi)

# Create a plot for the CDF using Matplotlib
plt.figure(figsize=(8, 6))
plt.plot(np.flip(sorted_rssi,0), cumulative_prob, marker='.', linestyle='-', color='b', label='CDF')

# Invert the x-axis
plt.gca().invert_xaxis()

# # Smooth the RSSI values using kernel density estimation (KDE)
# kde = gaussian_kde(sorted_rssi)
# x = np.linspace(min(sorted_rssi), max(sorted_rssi), 1000)
# y = kde(x)

# # Normalize the KDE estimate by scaling the maximum density to 1
# y = y / y.max()

# # Overlay the normalized smoothed line on the CDF plot
# plt.plot(x, y, color='r', label='Smoothed Line (KDE)')


# Set labels and title
plt.xlabel('RSSI (dBm)')
plt.ylabel('Probability Density')
plt.title('Cumulative Distribution Function')

# Show a legend
plt.legend(loc=0)

# Show the grid
plt.grid(True)

# Show the plot
plt.savefig("rssi-cdf.png", dpi=300, bbox_inches='tight')

