Steps to reproduce plots found in:
Verification of ns-3 Wi-Fi Rate Adaptation Models on AWGN Channels
authored by Juan Leon, Tom Henderson, Sumit Roy
(under submission to WNS3 2023)
==================================================================

This file overwrites the usual README.md file in ns-3, with instructions
on how to reproduce Figures 5, 6, and 8 of the WNS3 2023 submission.

The code is based on ns-3.37 release with new C++ programs found
in the scratch directory, and small modifications to ns-3's gnuplot
and wifi modules.  No change to the wifi module logic has been
made; the only change was to introduce a new trace source,
WifiRemoteStationManager::TxVectorChange, to facilitate the plots.

## Table of Contents:

1) [Initial Setup](#initial-setup)
2) [Steps to repoduce plots found in Figures 5, 6 and 8](#Figures-5-6-8)

## Initial Setup

Prerequisites:  You must have the following Python modules installed:

  matplotlib, pandas, numpy, collections, statistics, yaml

and some other built-in modules (see the Python scripts in scripts/ directory).

1) Configure ns-3

```shell
./ns3 configure -d optimized --enable-examples
```

2) IMPORTANT NOTE: To produce all the data necessary it is expected that the average server will take approximately 8Hrs. 

## Produce Figures 5, 6 and 8

1) Give execution permissions to bash script "run.sh"

```shell
sudo chmod +x run.sh
```

2) Obtain data by executing bash script "run.sh" which will take care of running ns-3 and processing output data.

```shell
./run.sh
```

3) Output files:

- all-operation.txt -> Does not correspond to any figure but instead is the verification we provide for the basic operation of all RAAs in Section 3.1.
- distance-output.txt -> Corresponds to the source data for Figure 5.
- distance-throughput.png -> Figure 5.  
- wifi-manager-example-*.plt -> Corresponds to source data for plots in Figure 6.
- wifi-manager-example-*.eps -> Plots found in Figure 6.
- up.csv, up2.csv, drop.csv, drop2.csv -> Corresponds to the source data for plots in Figure 8.
- up.png, up2.png, drop.png, drop2.png -> Plots found in Figure 8.
