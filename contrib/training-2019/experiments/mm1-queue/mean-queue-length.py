mport sys
import numpy as np

# The default file to read is 'mm1queue.dat', or you may provide a different
# filename as the first argument

x = []
a = np.zeros(100)
filename = 'mm1queue.dat'
if len(sys.argv) > 1:
    filename= sys.argv[1]
with open(filename, 'r+') as f:
    lines = f.readlines()
    previous = lines[0].split()
    start_time = float(previous[0])
    length = int(previous[2])
    for i in range(1, len(lines)):
        current = lines[i].split()
        end_time = float(current[0])
        a[length] += (end_time - start_time)
        start_time = float(current[0])
        length = int(current[2])
        previous = current
mean_queue_length = 0
for i in range (0, len(a)):
    mean_queue_length += i * a[i]/end_time
print(mean_queue_length)
f.close()
