rm -f fg
gcc files_generator.c -o fg
rm -f m
gcc multithreaded.c -o m

# forest run
rm -f part-1-outputs/time_forest.txt
./fg 5 5 5 0 >/dev/null
for ((i = 1; i <= 10; i++)); do
  rm -f part-1-outputs/forest_log_$i.txt
  echo "Running forest with NTHREADS=$i"
  /usr/bin/time ./m $i forest >part-1-outputs/forest_log_$i.txt 2>>part-1-outputs/time_forest.txt
done

# connected run
rm -f part-1-outputs/time_connected.txt
./fg 5 5 5 1 >/dev/null
for ((i = 1; i <= 10; i++)); do
  rm -f part-1-outputs/connected_log_$i.txt
  echo "Running connected with NTHREADS=$i"
  /usr/bin/time ./m $i connected >part-1-outputs/connected_log_$i.txt 2>>part-1-outputs/time_connected.txt
done

# full run
rm -f part-1-outputs/time_full.txt
./fg 5 5 5 2 >/dev/null
for ((i = 1; i <= 10; i++)); do
  rm -f part-1-outputs/full_log_$i.txt
  echo "Running full with NTHREADS=$i"
  /usr/bin/time ./m $i full >part-1-outputs/full_log_$i.txt 2>>part-1-outputs/time_full.txt
done

# random run
rm -f part-1-outputs/time_random.txt
./fg 5 5 5 3 >/dev/null
for ((i = 1; i <= 10; i++)); do
  rm -f part-1-outputs/random_log_$i.txt
  echo "Running random with NTHREADS=$i"
  /usr/bin/time ./m $i random >part-1-outputs/random_log_$i.txt 2>>part-1-outputs/time_random.txt
done

python3 part-1-outputs/graph_generator.py
