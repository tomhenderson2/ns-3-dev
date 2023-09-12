import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import numpy as np

# Load the data from the CSV file
df = pd.read_csv("cdf-rssi.csv", header=None)

# Extract the RSSI measurements as a NumPy array
rssi_measurements = df.values.flatten()

# Calculate the range of RSSI measurements
rssi_min = np.min(rssi_measurements)
rssi_max = np.max(rssi_measurements)

# Calculate the number of bins to make each bin 1 dBm wide
bin_width = 1
num_bins = int(np.ceil((rssi_max - rssi_min) / bin_width))

# Create a histogram without KDE and normalize it to create a PDF
sns.histplot(np.array(rssi_measurements), kde=False, color='blue', bins=num_bins, stat='density')

# Invert the x-axis
plt.gca().invert_xaxis()

# Set plot labels and title
plt.xlabel("RSSI Measurements")
plt.ylabel("Density")
plt.title("RSSI Histogram")

# Save the plot
plt.savefig("rssi-pdf.png", dpi=300, bbox_inches='tight')
