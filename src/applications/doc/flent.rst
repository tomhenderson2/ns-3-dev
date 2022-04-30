.. include:: replace.txt
.. highlight:: cpp

.. heading hierarchy:
      ------------- Chapter
      ************* Section (#.#)
      ============= Subsection (#.#.#)
      ############# Paragraph (no number)

Flent
-----

Flent is a wrapper around netperf (https://hewlettpackard.github.io/netperf/) and similar network benchmarking tools to run predefined tests, 
originally authored by Toke Høiland-Jørgensen `[1]`_. On running any predefined test, flent aggregates 
results into a gzipped file of JSON format. One may open this file with the help of the flent GUI to 
visualize the aggregated results as plots in a very interactive window. 

Inspired by flent, a flent application has been implemented in ns-3 as well.

Model Description
*****************

Just as the flent application on real systems is a wrapper around other traffic benchmarking tools including netperf and ping, the ``FlentApplication`` in ns-3 also wraps
``BulkSendApplication``, and aims to support a subset of flent's tests by also generating a 
JSON trace file that can be read by the flent GUI. Out of the several tests including RRUL tests, 
TCP flow tests, UDP flow tests, VoIP tests, HTTP tests, etc. that Flent supports, the ``FlentApplication`` 
in ns-3 supports the following tests: 

    - Ping Test: This test makes RTT measurements between the host and the remote machine with the help of an ICMP Ping.

    - RRUL (Realtime Response Under Load) Test: This test saturates the bottleneck link between the host and the remote machine with 4 TCP upload, 4 TCP download flows while measuring RTT with the help of an ICMP Ping and 3 UDP Ping flows with different DiffServ classifications.

    - TCP_Upload: This test saturates the bottleneck link between the host and the remote machine with 1 TCP upload flow while measuring RTT with the help of an ICMP Ping.

    - TCP_Download: This test saturates the bottleneck link between the host and the remote machine with 1 TCP Download flow while measuring RTT with the help of an ICMP Ping.

Design
======

The source code for the ``FlentApplication`` is located in the directory ``src/applications/model`` and 
consists of 2 files `flent-application.h` and `flent-application.cc` defining a FlentApplication class.

Although flent will typically gzip the JSON file, the ns-3 JSON file will be uncompressed and parsable by the flent GUI. The flent 
GUI is a part of the installation of flent.

The FlentApplication measures the following metrics: 
    - RTT: Each RTT sample is calculated as the difference of time between the ICMP Echo Request and (if received) ICMP Echo Reply. 
    - Throughput: Each throughput sample is calculated by counting the bytes sent by the sender or receiver in each sampling interval (depending upon if the test is upload or download) and excluding any TCP or UDP (or lower layer) header bytes, and dividing by the sampling interval.

In the actual flent tool, at the start of a test, netperf establishes a TCP control connection 
using BSD sockets. This connection initially helps exchange the details of the test before it is started. 
A separate connection is made while running the    test. At the end of the test, statistics (like bytes 
received, cpu utilization, service demand, time elapsed, cpu rate) about the remote machine are requested 
via the control connection by the sender.

The following points provide useful insights about how flent records metrics:    
    - Flent reuses the definition and implementation of throughput from netperf. It collects the throughput readings that netperf produces. Netperf is a network benchmark tool used to measure the network performance. Flent requires the user to run netserver on the remote machine and netperf on the local machine.
    - The throughput data points are generated on the sender side when the test is running. The sender uses the linux send function `[2]`_ to transmit “send_size” bytes at a time from the tcp socket. When the function returns a value less than send_size, it marks the end of the test. Hence when “send_size” is returned, the sender increments the cumulative bytes sent by send_size everytime it sends a message and records data points for plotting the throughput `[3]`_.    
    - By default, netperf sets the socket send_size as equal to the initial socket buffer size. The socket buffer sizes are dynamic during the execution of the test. ns-3 on the other hand does not have dynamic socket buffer sizes `[4]`_.      
    - The TCP MSS used by netperf is read from the kernel. 
    - It uses socket stats (‘ss’) to measure congestion window, smooth RTT, pacing rate and delivery rate. 
    - It uses ‘tc’ to measure queue delay, queue backlog, drops,and marks. 
    - Since ‘ss’ and ‘tc’ sample data at regular intervals that cannot be less than the execution time of ‘ss’ and ‘tc’ itself (which may vary depending upon the hardware). However ns3 collects data with help of writing into trace files via periodic callbacks. These callbacks have practically negligible execution time. Hence one may expect to see different results for smaller sampling rates while comparing ns3 and flent. 
    - Flent uses the UDP_RR implementation of netperf under the hood for the RRUL test. UDP_RR is a request/response test in netperf that has exactly one outstanding transaction at a time `[5]`_. 
                - Netperf issues subsequent transactions immediately after the previous transaction. In case of datagram loss, UDP does not provide for retransmission of lost UDP datagrams, and netperf does not add anything for that either. This means that if any request or response is lost, the exchange of requests and responses will stop from that point until the test timer expires. This means any packet loss will simply hang the test. 
                - In ns-3 UDP echo client sends a udp packet at regular intervals (default in flent-ns3: 200ms). Because of this one may expect to see higher RTT times recorded with ns-3 UDP compared to netperf `[6]`_. The RRUL test in Fluent application in ns3 uses udp echo client and server. 
    

In the Flent application we keep the ``MaxSize`` of DropTailQueue as 1p to keep the latency to at a minimum values
and further align the results with flent. We are enabling BQL as well which should control the latency for longer queue lengths.
But we keep the MaxSize as 1p to the latency minimum, this does not mean that BQL is working, its just that even with BQL enabled
we would get a little bit higher latency that we are getting now. More details available at ``src/network/doc/queue-limits.rst``

Post processing of raw values
=============================

``FlentApplication::FillXValues`` function fills the x_values parameter in flent file. x_values corresponds to the
x coordinates on the generated plot. We keep the x coordinates based on the step size as we are calculating our results for
all those x coordinates. In this function we incrementally add x_values with the difference of step size

``FlentApplication::ProcessRawValues`` process the raw values and calculates the y coordinate value for the points in x_values.
For each step we find the interpolated measurement value at time t (x_values point) by interpolating between the nearest measurements before
and after t. For the entry we keep the minimum interpolation distance as 0.5 * stepSize to avoid multiple interpolations to the same value.
For the first/last data point we might not have vPrev and vNext so we directly use the values without interpolating.
For all other datapoints we will find the previous and next values; interpolate between them. We assume that the rate of change dv/dt
is constant in the interval, and so can be calculated as (vNext-vPrev)/(tNext-tPrev). Then the value of result at t can be calculated
as v_t=vPrev + dv/dt * (t-tPrev). If the interpolation distance (default max interpolation distance = 5 * stepSize) is too long then
we wont use the value and keep the datapoint as null.

References
==========
\

.. _`[1]`:

[1] Flent Documentation: https://flent.org/intro.html

\ 

.. _`[2]`:

[2] Man Page, Linux Send Function: https://man7.org/linux/man-pages/man2/send.2.html

\

.. _`[3]`:

[3] Netperf Github Repository: https://github.com/HewlettPackard/netperf/blob/HEAD/src/nettest_bsd.c#L2212-L2228

\

.. _`[4]`:

[4] Flent Github Repository: https://github.com/tohojo/flent/blob/HEAD/flent/settings.py#L371-L379


.. _`[5]`: 

[5] Netperf Documentation: https://hewlettpackard.github.io/netperf/doc/netperf.html

.. _`[6]`:

[6] GCP Blog to measure network latency with ping and netperf: https://cloud.google.com/blog/products/networking/using-netperf-and-ping-to-measure-network-latency

Usage
*****

FlentApplication is similar to other ns-3 applications in its usage and configuration, with a helper 
(FlentHelper) and allowing the user to use attributes to configure values away from defaults.The 
flent-example.cc program may be consulted to see the basic usage of this flent application. 

The configurable parameters of flent application are as follows: 
    - TestName: The name of the test to be performed. This shall be one of the predefined tests supported in the flent application. 
    - HostAddress: The address of the remote host.
    - LocalBindAddress: The address of the local host.
    - ImageText: The text to be included in the plot.
    - ImageName: Name of the image to save the output plot.
    - StepSize: The sampling rate that flent application should use. 

Examples
========
An example demonstrating the usage of flent application is ``flent-example.cc`` which is present in 
``src/applications/examples/``. The topology of this example looks like this: 
	                                          	                      
Client <- - - 5000Mbps,1us - - -> router1 <- - - 50Mbps,5ms - - -> router2 <- - - 5000Mbps,1us - - -> Server

where the bottleneck is between router1 and router2. The default bandwidths are represented in the diagram. 
It can be run as follows: 
run::

    $ ./ns3 --run 'flent-example'

The parameters for the example are as follows: 
    - test: Type of ns-3 flent test
    - rtt: Delay value
    - bw: Data Rate
    - delay: Time to delay test (--delay in flent)
    - verbose: To enable logging during the test. The logs will contain events including the sending and receiving of ICMP pings, UDP Pings and 	TCP Packets. 
 
The output produced by this example is a ‘.flent’ file that is of JSON format. However, not all keys in the 
JSON file have been populated (like various fields in the metadata) and have been left null because they are not 
needed for generating plots. Any user may parse this JSON file either as a text output file or view time 
series plots with the help of flent GUI (Since this file is compatible with flent GUI). To use the flent GUI, 
one may install the flent application, use its GUI and view time series plots of throughput and RTT. 

Tests
*****
The Flent application defined in `src/test/applications/flent-application-test-suite` test suite:
    1. Runs the first 4 tests for sanity check and generating the flent files required for the Flent file integrity and Flent results test.
            Flent files generated from the first 4 tests can be reused again for the Flent file integrity and Flent results test.
    2. Runs the Flent file integrity test which reads the files from first 4 tests and check if metadata required for flent-gui is available
    3. Runs the Flent result test which reads the files from the 4 tests and calculate average throughput and average ICMP latency.
            The result is checked if its within bounds obtained from results at the time of writing the test suite.

The test suite can be run using the following commands::

    $ ./ns3 configure --enable-examples --enable-tests
    $ ./ns3 build
    $ ./test.py -s flent-application

The FlentApplication model is tested using :cpp:class:`FlentApplicationTestSuite` class defined in `src/test/applications/flent-application-test-suite.cc`.    The suite includes 6 test cases:

* Test 1: Flent rrul test, checks if the test is running. Generates rrul.flent file which is used in Test 5 and 6.
* Test 2: Flent tcp_upload test, checks if the test is running. Generates tcp_upload.flent file which is used in Test 5 and 6
* Test 3: Flent tcp_download test, checks if the test is running. Generates tcp_download.flent file which is used in Test 5 and 6
* Test 4: Flent ping test, checks if the test is running. Generates ping.flent file which is used in Test 5 and 6
* Test 5: Flent file integrity test, checks if the created flent files have the required fields.
* Test 6: Flent application results test, checks if the average throughput and average ICMP latency are as expected.

Validation
==========

The ns-3 implementation of flent has been validated against data gathered on the POWDER testbed. The tests were performed using POWER 430 nodes and the topology was booted with routes pre-installed.

A four node topology was used for this test: 

- node 0 <--> node 1 <--> node 2 <--> node 3
- Bottleneck Bandwidth: 50Mbps between node 1 and node 2
- Base RTTs of 10ms and 80ms were used.
- Queue Discipline used: FQ Codel

All the plots along with explanations about their differences are documented as follows:
 
TCP Cubic, 10ms RTT:

Ping Test
Here we see sligtly lower latency in ns3 compared to flent because of the absence of UDP flows from the ping test in ns3. This creates lesser traffic and hence lesser average latency in ns3.

.. image:: figures/ns3-cubic-10ms-ping.png
    :width: 49 %
.. image:: figures/testbed-cubic-10ms-ping.png
    :width: 49 %

RRUL Tests
The POWDER test uses fast ethernet but ns3 has a p2p queue on data link layer that is the cause of additional increase in latency of the ping flows in ns3 when the RRUL test is started. 

.. image:: figures/ns3-cubic-10ms-rrul.png
    :width: 49 %
.. image:: figures/testbed-cubic-10ms-rrul.png
    :width: 49 %

TCP Upload Test

.. image:: figures/ns3-cubic-10ms-tcp_upload.png
    :width: 49 %
.. image:: figures/testbed-cubic-10ms-tcp_upload.png
    :width: 49 %

TCP Download Test

.. image:: figures/ns3-cubic-10ms-tcp_download.png
    :width: 49 %
.. image:: figures/testbed-cubic-10ms-tcp_download.png
    :width: 49 %

TCP Cubic, 80ms RTT:

Ping Test
Here also, we see sligtly lower latency in ns3 compared to flent because of the absence of UDP flows from the ping test in ns3. This creates lesser traffic and hence lesser average latency in ns3.

.. image:: figures/ns3-cubic-80ms-ping.png
    :width: 49 %
.. image:: figures/testbed-cubic-80ms-ping.png
    :width: 49 %

RRUL Tests 
The POWDER test uses fast ethernet but ns3 has a p2p queue on data link layer that is the cause of additional increase in latency of the ping flows in ns3 when the RRUL test is started. 

.. image:: figures/ns3-cubic-80ms-rrul.png
    :width: 49 %
.. image:: figures/testbed-cubic-80ms-rrul.png
    :width: 49 %

TCP Upload Test

.. image:: figures/ns3-cubic-80ms-tcp_upload.png
    :width: 49 %
.. image:: figures/testbed-cubic-80ms-tcp_upload.png
    :width: 49 %

TCP Download Test

.. image:: figures/ns3-cubic-80ms-tcp_download.png
    :width: 49 %
.. image:: figures/testbed-cubic-80ms-tcp_download.png
    :width: 49 %

Troubleshooting
===============
- At lower bandwidths ns3 pings can congest the network because it sends a packet every second but flent issues subsequent transactions only after the previous transactions are complete. 
- The presence of a P2P queue in layer 2, adds additional latency because of transmission delay from the P2P queue. 