import matplotlib.pyplot as plt

forest_times = []
with open("part-1-outputs/time_forest.txt", "r") as f:
    for line in f:
        line = line.strip()
        if ("user" in line):
          arr = line.split()
          time = arr[2].replace("elapsed", "")
          minutes, seconds = time.split(":")
          time_in_seconds = float(minutes) * 60 + float(seconds)
          forest_times.append(time_in_seconds * 1000)
for i, time in enumerate(forest_times):
   with open(f'part-1-outputs/forest_log_{i+1}.txt', "a") as f:
      f.write(str(time))

runs = [1,2,3,4,5,6,7,8,9,10]
plt.bar(runs, forest_times)
plt.xticks(runs)
plt.xlabel("NTHREADS")
plt.ylabel("Time (ms)")
plt.title("FOREST execution times")
plt.savefig("part-1-outputs/forest_times.png")
plt.close()

connected_times = []
with open("part-1-outputs/time_connected.txt", "r") as f:
    for line in f:
        line = line.strip()
        if ("user" in line):
          arr = line.split()
          time = arr[2].replace("elapsed", "")
          minutes, seconds = time.split(":")
          time_in_seconds = float(minutes) * 60 + float(seconds)
          connected_times.append(time_in_seconds * 1000)
for i, time in enumerate(connected_times):
   with open(f'part-1-outputs/connected_log_{i+1}.txt', "a") as f:
      f.write(str(time))
      
plt.bar(runs, connected_times)
plt.xticks(runs)
plt.xlabel("NTHREADS")
plt.ylabel("Time (ms)")
plt.title("CONNECTED execution times")
plt.savefig("part-1-outputs/connected_times.png")
plt.close()

full_times = []
with open("part-1-outputs/time_full.txt", "r") as f:
    for line in f:
        line = line.strip()
        if ("user" in line):
          arr = line.split()
          time = arr[2].replace("elapsed", "")
          minutes, seconds = time.split(":")
          time_in_seconds = float(minutes) * 60 + float(seconds)
          full_times.append(time_in_seconds * 1000)
for i, time in enumerate(full_times):
   with open(f'part-1-outputs/full_log_{i+1}.txt', "a") as f:
      f.write(str(time))

plt.bar(runs, full_times)
plt.xticks(runs)
plt.xlabel("NTHREADS")
plt.ylabel("Time (ms)")
plt.title("FULL execution times")
plt.savefig("part-1-outputs/full_times.png")
plt.close()

random_times = []
with open("part-1-outputs/time_random.txt", "r") as f:
    for line in f:
        line = line.strip()
        if ("user" in line):
          arr = line.split()
          time = arr[2].replace("elapsed", "")
          minutes, seconds = time.split(":")
          time_in_seconds = float(minutes) * 60 + float(seconds)
          random_times.append(time_in_seconds * 1000)
for i, time in enumerate(random_times):
   with open(f'part-1-outputs/random_log_{i+1}.txt', "a") as f:
      f.write(str(time))

plt.bar(runs, random_times)
plt.xticks(runs)
plt.xlabel("NTHREADS")
plt.ylabel("Time (ms)")
plt.title("RANDOM execution times")
plt.savefig("part-1-outputs/random_times.png")
plt.close()
