#!/bin/bash
control_c()
{
  echo "Exiting control-C"
  exit $?
}
trap control_c SIGINT

for i in $(seq 1 10 101); do
    LD_LIBRARY_PATH=`pwd`/build/lib ./build/scratch/distance --distance=$i --manager=ns3::IdealWifiManager
done
for i in $(seq 1 10 101); do
    LD_LIBRARY_PATH=`pwd`/build/lib ./build/scratch/distance --distance=$i --manager=ns3::MinstrelHtWifiManager
done
for i in $(seq 1 10 101); do
    LD_LIBRARY_PATH=`pwd`/build/lib ./build/scratch/distance-random --distance=$i --manager=ns3::IdealWifiManager
done
for i in $(seq 1 10 101); do
    LD_LIBRARY_PATH=`pwd`/build/lib ./build/scratch/distance-random --distance=$i --manager=ns3::MinstrelHtWifiManager
done
