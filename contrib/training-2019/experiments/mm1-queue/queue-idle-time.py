#/usr/bin/env python
import sys

# The default file to read is 'mm1queue.dat', or you may provide a different
# filename as the first argument

x = []
filename = 'mm1queue.dat'
if len(sys.argv) > 1:
    filename= sys.argv[1]
with open(filename, 'r+') as f:
    lines = f.readlines()
    # Do not process the last line yet
    for i in range(0, len(lines) - 1):
        columns = lines[i].split()
        if columns[1] == '-' and columns[2] == '0':
            start_time = float(columns[0])
            nextline = lines[i+1]
            columns2 = nextline.split()
            stop_time = float(columns2[0])
            x.append(stop_time - start_time)
    # The last line will contain the total time
    columns = lines[len(lines) - 1].split()
    end_time = float(columns[0])
    print(sum(x) / end_time)
f.close()
