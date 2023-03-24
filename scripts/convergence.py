import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import statistics
from collections import defaultdict
import pandas as pd
import numpy as np
import math
from statistics import NormalDist


SMALL_SIZE = 12
MEDIUM_SIZE = 14
BIGGER_SIZE = 16

plt.rc('font', size=MEDIUM_SIZE)          # controls default text sizes
plt.rc('axes', titlesize=SMALL_SIZE)     # fontsize of the axes title
plt.rc('axes', labelsize=MEDIUM_SIZE)    # fontsize of the x and y labels
plt.rc('xtick', labelsize=SMALL_SIZE)    # fontsize of the tick labels
plt.rc('ytick', labelsize=SMALL_SIZE)    # fontsize of the tick labels
plt.rc('legend', fontsize=SMALL_SIZE)    # legend fontsize
plt.rc('figure', titlesize=BIGGER_SIZE)  # fontsize of the figure title


def num_samples(stddev, confidence , error_margin):
    z = NormalDist().inv_cdf((1 + confidence) / 2.)
    return math.ceil((z * stddev / error_margin) ** 2)

def remove_outliers(group):
    q1 = group.quantile(0.25)
    q3 = group.quantile(0.75)
    iqr = q3 - q1
    lower_bound = q1 - 1.5 * iqr
    upper_bound = q3 + 1.5 * iqr
# Code to disable outlier removal
    lower_bound = 0
    upper_bound = 1000
    filtered_group = group[(group >= lower_bound) & (group <= upper_bound)]
    outliers = group[(group < lower_bound) | (group > upper_bound)]
    if not outliers.empty:
        print(f"Group {group.name} Outliers found: {outliers.tolist()}")
    return filtered_group

def plot_convergence(dg,out):
    print("\nScenario: ",out)
    df = dg.copy()

    # Group by (test, manager) and apply remove_outliers to timetoconverge
    df['timetoconverge_filtered'] = df.groupby(['test', 'manager'])['timetoconverge'].transform(remove_outliers)

    # Calculate average time to converge and standard deviation for each (test, manager) pair
    df_avg = df.groupby(['test', 'manager']).agg(avg_time_to_converge=('timetoconverge_filtered', 'mean'),
                                                 std_time_to_converge=('timetoconverge_filtered', 'std'))

    # Reshape the data to have one column per manager
    df_pivot = df_avg.reset_index().pivot(index='test', columns='manager', values='avg_time_to_converge')

    # Invert the order of the bars
    df_pivot = df_pivot.iloc[::-1]

    df_error = df.groupby(['test', 'manager']).agg(std_time_to_converge=('timetoconverge_filtered', 'std'))
    df_error = df_error.reset_index().pivot(index='test', columns='manager', values='std_time_to_converge')
    df_error = df_error.iloc[::-1]
    errors = [df_error[manager] for manager in df_pivot.columns]

    # Plot the bar graph with a gap between groups
    n_tests = len(df['test'].unique())
    n_managers = len(df['manager'].unique())
    bar_width = 0.8 / n_managers
    ax = df_pivot.plot(kind='bar', width=bar_width, yerr=errors, capsize=2, ecolor='black')


    ax.set_ylabel('Time to Converge (sec)')
    ax.set_xticklabels(df_pivot.index, rotation=20)
    ax.legend(title='Manager')
    
    # set the x ticks in the middle of each group of bars
    ax.set_xticks(np.arange(n_tests) + (n_managers-1)/2 * bar_width)

    # Check if it's a drop or increase scenario
    isItDrop = True
    for ind in df_pivot.index:
        if(ind%2 == 1):
            isItDrop = False

    # Adjust the axis labels and limits based on the scenario
    if(isItDrop):
        ax.set_xlabel('Magnitude of SNR decrease')
        ax.set_ylim(0,5.4)
        ax.set_title('Initial SNR 32dB')
        ax.set_xticklabels(["-25dB","-20dB","-15dB","-10dB","-5dB"][::-1])
    else:
        ax.set_xlabel('Magnitude of SNR increase')
        ax.set_ylim(0,5.4)
        ax.set_title('Initial SNR 7dB')
        ax.set_xticklabels(["+25dB","+20dB","+15dB","+10dB","+5dB"][::-1])
    ax.set_xlim(left=-0.4, right=n_tests + (n_managers-1) * bar_width)  # set the x axis limits to include the gaps between groups
    ax.spines['right'].set_visible(False)
    ax.spines['top'].set_visible(False)
    ax.spines['left'].set_linewidth(0.5)
    ax.spines['bottom'].set_linewidth(0.5)

    plt.savefig(out,dpi=300,bbox_inches='tight')



df = pd.read_csv("drop.csv")
df.columns = ["test", "manager", "timetoconverge"]
plot_convergence(df,"drop.png")


dp = pd.read_csv("up.csv")
dp.columns = ["test", "manager", "timetoconverge"]
plot_convergence(dp,"up.png")


dl = pd.read_csv("drop2.csv")
dl.columns = ["test", "manager", "timetoconverge"]
plot_convergence(dl,"drop2.png")


dm = pd.read_csv("up2.csv")
dm.columns = ["test", "manager", "timetoconverge"]
plot_convergence(dm,"up2.png")
