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
plt.xlabel("RSSI (dBm)")
plt.ylabel("Density")
plt.title("RSSI Histogram")

# Get unique RSSI values
unique_rssi_values = np.unique(np.array(rssi_measurements))

# Specify the maximum line width for wrapping
max_line_width = 60  # Adjust as needed

# Create lines of unique RSSI values with line wrapping
unique_rssi_lines = []
line = ""
for rssi in unique_rssi_values:
    if len(line) + len(str(rssi)) + 2 <= max_line_width:
        line += f"{rssi}, "
    else:
        unique_rssi_lines.append(line.rstrip(", "))
        line = f"{rssi}, "
unique_rssi_lines.append(line.rstrip(", "))

# Create a text string with wrapped unique RSSI values
unique_rssi_text = "Unique RSSI Values:\n" + "\n".join(unique_rssi_lines)

# Add the unique RSSI values as text below the plot
plt.figtext(0.05, -0.1, unique_rssi_text, fontsize=10, bbox=dict(facecolor='white', alpha=1))

# Save the plot
plt.savefig("rssi-pdf.png", dpi=300, bbox_inches='tight')
