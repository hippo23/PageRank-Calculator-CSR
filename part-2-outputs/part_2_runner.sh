gitpath="$(git rev-parse --show-toplevel)"
mkdir -p "$gitpath"/part-2-outputs

outputs="$gitpath"/part-2-outputs
outputs_p1="$gitpath"/part-1-outputs

searchEngine="$gitpath"/SearchEngineTester
searchEngineC="$gitpath"/SearchEngineTester.c
pageRankC="$gitpath"/PageRank.c
csrC="$gitpath"/CSR.c

rm -f "$searchEngine"
gcc "$searchEngineC" "$pageRankC" "$csrC" -o "$searchEngine"

rm -f "$outputs"/time_forest.txt
for ((i = 1; i <= 8; i++)); do
  echo "Parsing forest with NPROCS=$i"
  rm -f "$outputs"/forest_log_$i.txt
  file="$outputs_p1"/forest_1_file_links.txt
  /usr/bin/time "$searchEngine" "$file" $i 100 0.15 0 >"$outputs"/forest_log_$i.txt 2>>"$outputs"/time_forest.txt
done

rm -f "$outputs"/time_connected.txt
for ((i = 1; i <= 8; i++)); do
  echo "Parsing connected with NPROCS=$i"
  rm -f "$outputs"/connected_log_$i.txt
  file="$outputs_p1"/connected_1_file_links.txt
  /usr/bin/time "$searchEngine" "$file" $i 100 0.15 0 >"$outputs"/connected_log_$i.txt 2>>"$outputs"/time_connected.txt
done

rm -f "$outputs"/time_full.txt
for ((i = 1; i <= 8; i++)); do
  echo "Parsing full with NPROCS=$i"
  rm -f "$outputs"/full_log_$i.txt
  file="$outputs_p1"/full_1_file_links.txt
  /usr/bin/time "$searchEngine" "$file" $i 100 0.15 0 >"$outputs"/full_log_$i.txt 2>>"$outputs"/time_full.txt
done

rm -f "$outputs"/time_random.txt
for ((i = 1; i <= 8; i++)); do
  echo "Parsing random with NPROCS=$i"
  rm -f "$outputs"/random_log_$i.txt
  file="$outputs_p1"/random_1_file_links.txt
  /usr/bin/time "$searchEngine" "$file" $i 100 0.15 0 >"$outputs"/random_log_$i.txt 2>>"$outputs"/time_random.txt
done

python3 $outputs/graph_generator.py

