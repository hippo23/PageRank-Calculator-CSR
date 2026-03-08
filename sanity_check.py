# we start with checking if PageRank answers are accurate within
# a relative tolerance of each other
import os
import math
from networkx.algorithms import pagerank
import numpy as np
import subprocess
import networkx as nx
from parse import parse
from tqdm import tqdm
from pathlib import Path
import itertools
import sys

dir_mode = {"FOREST": 0, "CONNECTED": 1, "FULL": 2, "RANDOM": 3}

# files_generator.c TESTS
def compileAndRunFilesGenerator(max_files: int, max_dirs: int, max_depth: int, mode: int):
    """
    Quickly compile and run the files_generator.c file.
    """
    if (not (1 <= max_files <= 10)):
        raise "MAX_FILES out of range!"
    if (not (1 <= max_dirs <= 10)):
        raise "MAX_DIRS out of range!"
    if (not (1 <= max_depth <= 10)):
        raise "MAX_DEPTH out of range!"
    if (not (0 <= mode <= 3)):
        raise "MODE out of range!"
    
    compileFilesGeneratorString = "gcc files_generator.c -o files_generator"
    os.system(compileFilesGeneratorString)
    os.system(f'./files_generator {max_files} {max_dirs} {max_depth} {mode} > /dev/null')

def compileAndRunMultithreaded(nthreads:int, mode: str):
    """
    Quickly compile and run the multithreaded.c file.
    """
    if (not (0 < nthreads)):
        raise "NTHREADS cannot be negative"
    if (mode.lower() not in ['full', 'forest', 'random', 'connected']):
        raise "unknown MODE"
    
    compileMultithreadedString = "gcc multithreaded.c -o multithreaded 2> /dev/null"
    os.system(compileMultithreadedString)
    os.system(f'./multithreaded {nthreads} {mode.lower()} > /dev/null')

def full_test_helper():
    """
    Helps with checking completeness of all files (every file references every other file).
    """
    # get all files
    files = [str(f) for f in list(Path("files").rglob('*.*'))] 

    # get all pairs
    combs = list(itertools.combinations(files, 2))
    for c in combs:
        a,b = c

        # b is in a
        with open(a, 'r') as f:
            content = f.read()
            assert(b.split("/")[-1] in content)

        # a is in b    
        with open(b, 'r') as f:
            content = f.read()
            assert(a.split("/")[-1] in content)

def full_test():
    compileAndRunFilesGenerator(5, 5, 3, dir_mode["FULL"])
    full_test_helper()
    compileAndRunFilesGenerator(6, 6, 4, dir_mode["FULL"])
    full_test_helper()
    compileAndRunFilesGenerator(4, 4, 4, dir_mode["FULL"])
    full_test_helper()
    compileAndRunFilesGenerator(10, 5, 3, dir_mode["FULL"])
    full_test_helper()
    compileAndRunFilesGenerator(10, 6, 4, dir_mode["FULL"])
    full_test_helper()
    compileAndRunFilesGenerator(10, 4, 4, dir_mode["FULL"])
    full_test_helper()
    compileAndRunFilesGenerator(1, 1, 4, dir_mode["FULL"])
    full_test_helper()

def get_inlinks(file: str):
    os.system(f'grep -r {file.split("/")[-1]} files > temp_cpy.txt')
    inlinks = []
    with open("temp_cpy.txt", "r") as f:
        for line in f:
            inlinks.append(line.split("/")[-1].split(":")[0])
    return inlinks
    
def get_outlinks(file: str):
    outlinks = []
    with open(file, "r") as f:
        for line in f:
            outlinks.append(line)
    return outlinks

def test_multi_helper(nthreads: int, m: str):
    mode = m.lower()
    compileAndRunMultithreaded(nthreads, mode)
    files = [str(f) for f in list(Path("files").rglob('*.*'))] 
    with open(f'part-1-outputs/{mode}_{nthreads}_file_links.txt', "r") as f:
        for line in f:
            line_data = line.split("|")
            line_data = line_data[:2] + [line_data[2].replace("[","").replace("]", "").split(",")] + [line_data[3].replace("\n", "").replace("[","").replace("]", "").split(",")]
            line_data[2] = [x for x in line_data[2] if len(x) > 0]
            line_data[3] = [x for x in line_data[3] if len(x) > 0]
            assert(line_data[0].replace("./", "") in files)
            inlinks = get_inlinks(line_data[1])
            outlinks = list(map(lambda a: a.replace("\n",""),get_outlinks(line_data[0])))
            assert(set(inlinks) == set(line_data[2]))
            assert(set(outlinks) == set(line_data[3]))

# multithreaded.c TESTS
def multi_test_full():
    # FOREST TESTS
    print("Testing multithreaded.c on mode=FOREST")
    sys.stdout.write("FOREST: --------------------------------\r")

    compileAndRunFilesGenerator(10, 6, 3, dir_mode["FOREST"])
    test_multi_helper(10, 'forest')
    sys.stdout.write("FOREST: ##########----------------------\r")
    compileAndRunFilesGenerator(5, 10, 3, dir_mode["FOREST"])
    test_multi_helper(10, 'forest')
    sys.stdout.write("FOREST: ####################------------\r")
    compileAndRunFilesGenerator(1, 1, 1, dir_mode["FOREST"])
    test_multi_helper(10, 'forest')
    sys.stdout.write("FOREST: ################################\r")
    sys.stdout.flush()
    sys.stdout.write("\n")
    sys.stdout.flush()

    # CONNECTED TESTS
    print("Testing multithreaded.c on mode=CONNECTED")
    sys.stdout.write("CONNECTED: --------------------------------\r")
    compileAndRunFilesGenerator(10, 6, 3, dir_mode["CONNECTED"])
    test_multi_helper(10, 'connected')
    sys.stdout.write("CONNECTED: ##########----------------------\r")
    compileAndRunFilesGenerator(5, 10, 3, dir_mode["CONNECTED"])
    test_multi_helper(10, 'connected')
    sys.stdout.write("CONNECTED: ####################------------\r")
    compileAndRunFilesGenerator(1, 1, 1, dir_mode["CONNECTED"])
    test_multi_helper(10, 'connected')
    sys.stdout.write("CONNECTED: ################################\r")
    sys.stdout.flush()
    sys.stdout.write("\n")
    sys.stdout.flush()

    # FULL TESTS
    print("Testing multithreaded.c on mode=FULL")
    sys.stdout.write("FULL: --------------------------------\r")
    compileAndRunFilesGenerator(10, 6, 3, dir_mode["FULL"])
    full_test_helper()
    test_multi_helper(10, 'full')
    sys.stdout.write("FULL: ##########----------------------\r")
    compileAndRunFilesGenerator(5, 10, 3, dir_mode["FULL"])
    full_test_helper()
    test_multi_helper(10, 'full')
    sys.stdout.write("FULL: ####################------------\r")
    compileAndRunFilesGenerator(1, 1, 1, dir_mode["FULL"])
    full_test_helper()
    test_multi_helper(10, 'full')
    sys.stdout.write("FULL: ################################\r")
    sys.stdout.flush()
    sys.stdout.write("\n")
    sys.stdout.flush()

    # RANDOM TESTS
    print("Testing multithreaded.c on mode=RANDOM")
    sys.stdout.write("RANDOM: --------------------------------\r")
    compileAndRunFilesGenerator(10, 6, 3, dir_mode["RANDOM"])
    test_multi_helper(10, 'random')
    sys.stdout.write("RANDOM: ##########----------------------\r")
    compileAndRunFilesGenerator(5, 10, 3, dir_mode["RANDOM"])
    test_multi_helper(10, 'random')
    sys.stdout.write("RANDOM: ####################------------\r")
    compileAndRunFilesGenerator(1, 1, 1, dir_mode["RANDOM"])
    test_multi_helper(10, 'random')
    sys.stdout.write("RANDOM: ################################\r")
    sys.stdout.flush()
    sys.stdout.write("\n")
    sys.stdout.flush()
    

# PART 2 TESTS
def read_values(path):
    values = {}
    with open(path, "r") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue


            idx, val = line.split("=")
            if (idx.strip() == 's'):
                continue

            idx = int(idx.strip())
            val = float(val.strip())
            values[idx] = val

    return values

def read_values_arr(path):
    values = []
    with open(path, "r") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue


            idx, val = line.split("=")
            if (idx.strip() == 's'):
                continue

            idx = int(idx.strip())
            val = float(val.strip())
            values.append(val)

    return values

def pagerank_test():
    with open("./unit-tests/all-tests-pagerank.txt", "r") as f:
        tests = [line.strip() for line in f if line.strip()]

    for file_name_entry in tests:
        entry_arr = file_name_entry.split('|')
        file_name = entry_arr[0]
        input_file = f"./unit-tests/pagerank/{file_name}_formatted.txt"

        print(f"Running PageRank for {input_file}...")


        proc = subprocess.Popen(
            ["./SearchEngine", "8", "100", "0.15", "1"],
            stderr=subprocess.DEVNULL,
            stdin=subprocess.PIPE,
            stdout=subprocess.DEVNULL,
            text=True
        )


        proc.communicate(input=f"pagerank setup\n{input_file}\npagerank run\nquit\n")

        proc.wait()

    for file_name_entry in tests:
        entry_arr = file_name_entry.split('|')
        file_name = entry_arr[0]
        control_file = f"./unit-tests/pagerank/{file_name}-pr-p.txt"
        comparison_file = f"./unit-tests/pagerank/{file_name}_formatted-final.txt"

        a = read_values(control_file)
        b = read_values(comparison_file)

        abs_tol = 1e-5
        rel_tol = 1e-7

        all_ok = True
        missing = False

        # credits to ChatGPT :)
        # LLM_Logs/001_ChatGPT_UsingTheTQDMPackageInPython.pdf
        for i in tqdm(sorted(a.keys()), desc=">> Checking PageRank values", colour="green", ncols=100):
            if i not in b:
                print(f"Missing {i} in b")
                missing = True
                continue

            x = a[i]
            y = b[i]

            if not math.isclose(x, y, rel_tol=rel_tol, abs_tol=abs_tol):
                diff = abs(x - y)
                print(f"{i}: NOT close | a={x} b={y} diff={diff:.3e}")
                all_ok = False

        if not all_ok:
            print(f">> Have differences with {control_file}")
        elif missing:
            print(f">> Missing elements with {control_file}")

        missing = False
        print()


def pagerank_test_random():
    with open("./unit-tests/all-tests-pagerank.txt", "r") as f:
        tests = [line.strip() for line in f if line.strip()]

    for file_name_entry in tests:
        entry_arr = file_name_entry.split('|')
        file_name = entry_arr[0]
        input_file = f"./unit-tests/pagerank/{file_name}_random.txt"

        print(f"Running PageRank for {input_file}...")


        proc = subprocess.Popen(
            ["./SearchEngine", "8", "100", "0.15", "1"],
            stderr=subprocess.DEVNULL,
            stdin=subprocess.PIPE,
            stdout=subprocess.DEVNULL,
            text=True
        )


        proc.communicate(input=f"pagerank setup\n{input_file}\npagerank run\nquit\n")

        proc.wait()

    for file_name_entry in tests:
        entry_arr = file_name_entry.split('|')
        file_name = entry_arr[0]
        control_file = f"./unit-tests/pagerank/{file_name}-pr-p.txt"
        comparison_file = f"./unit-tests/pagerank/{file_name}_random-final.txt"

        a = read_values_arr(control_file)
        b = read_values_arr(comparison_file)

        a.sort()
        b.sort()

        abs_tol = 1e-5
        rel_tol = 1e-7

        all_ok = True


        print(f">> Checking PageRank values of {comparison_file}")
        # credits to ChatGPT :)
        for i in tqdm(range(len(a)), colour="green", ncols=100):

            if (len(a) != len(b)):
                print(">> Different vector length. ❌")
                break

            x = a[i]
            y = b[i]

            if not math.isclose(x, y, rel_tol=rel_tol, abs_tol=abs_tol):
                diff = abs(x - y)
                print(f"{i}: NOT close | a={x} b={y} diff={diff:.3e}")
                all_ok = False

        if not all_ok:
            print(f">> Have differences with {control_file}")

def csr_test():
    # will ignore erdos here, can add later
    with open("./unit-tests/all-tests-csr.txt", "r") as f:
        tests = [line.strip() for line in f if line.strip()]

    for file_name_entry in tests:
        entry_arr = file_name_entry.split('|')
        file_name = entry_arr[0]
        print(f"Comparing with {file_name}...")
        graph_file = f"./unit-tests/graph-files/{file_name}.txt"

        G = nx.read_edgelist(graph_file, create_using=nx.DiGraph(), nodetype=int)

        if len(entry_arr) == 2 and G.number_of_nodes() < int(entry_arr[1]):
            nodes = int(entry_arr[1])
            G.add_nodes_from(range(0, nodes))


        input_file = f"./unit-tests/pagerank/{file_name}_random.txt"
        print(f">> Running PageRank for {input_file}...")
        proc = subprocess.Popen(
            ["./SearchEngine", "8", "100", "0.15", "1"],
            stderr=subprocess.DEVNULL,
            stdin=subprocess.PIPE,
            stdout=subprocess.DEVNULL,
            text=True
        )
        proc.communicate(input=f"pagerank setup\n{input_file}\nquit\n")
        proc.wait()
        print(f">> Finished processing matrix. ✅")
        print(f">> Reading from binary file...")

        # get the mapping used in creating the file (the script for the mapping was made using ChatGPT)
        # taken and modified from LLM_Logs/000_ChatGPT_ParsingTheOutputOfMultiThreadedForSanityChecking.pdf
        # page 2 and 3
        nodes_sorted = sorted(G.nodes())
        node_to_idx = {node: idx for idx, node in enumerate(nodes_sorted)}
        idx_to_node = {idx: node for node, idx in node_to_idx.items()}
        idx_to_name = {idx: f"file_{idx}.txt" for idx in node_to_idx.values()}

        # we go through the formatted file that was entered to produce the same mapping
        # that our c does

        with open(input_file, 'r') as inp:
            # mapping from c_idx to file_num, where file_num = idx (in python)
            file_entries = [line.strip() for line in inp if line.strip()]

        c_idx_to_file_num = {}

        for idx, entry in enumerate(file_entries):
            parts = entry.split('|')
            entry_name = parts[1]
            # used chatGPT for this statement
            # LLM_Logs/002_ChatGPT_UsingTheParsePackageInPython.pdf
            # Pages 1 and 2
            file_num = parse('file_{}.txt', entry_name)
            c_idx_to_file_num[idx] = int(file_num.fixed[0]) # type: ignore

        with open("./data/P_CSR.bin", 'rb') as csr_bin:
            row_ptr_load = np.fromfile(csr_bin, dtype=np.int32, count=G.number_of_nodes())
            row_ptr = np.empty(G.number_of_nodes() + 1, dtype=np.int32)
            row_ptr[0] = 0
            row_ptr[1:] = row_ptr_load
            col_idx = np.fromfile(csr_bin, dtype=np.int32, count=G.number_of_edges())
            meta = np.fromfile(csr_bin, dtype=np.int32, count=2)

            if (meta[0] != G.number_of_nodes()):
                print(f">> Different number of nodes in P_CSR.bin. ❌")
                return

            if (meta[1] != G.number_of_edges()):
                print(f">> Different number of edges in P_CSR.bin. ❌")
                return

            print(" >> Nodes and edges are the same. ✅")

            for c_idx in tqdm(range(G.number_of_nodes()), desc=">> Comparing file attributes", colour="green", ncols=100, leave=True):
                idx = c_idx_to_file_num[c_idx]
                node = idx_to_node[idx]
                outlinks = list(G.successors(node))
                translated_outlinks = [node_to_idx[link] for link in outlinks]
                file_name_node = idx_to_name[idx]
                outdeg = row_ptr[c_idx+1] - row_ptr[c_idx]

                if len(outlinks) != outdeg:
                    print(f">>>> Outdegree is not the same for {file_name_node}. ❌ ")
                    continue

                for j in range(outdeg):
                    points_to = col_idx[row_ptr[c_idx] + j]
                    points_to_idx = c_idx_to_file_num[points_to]

                    if points_to_idx not in translated_outlinks:
                        print(f">>>> Incorrect outlink found. ❌")

        print(f">> All cases passed for {input_file} ✅")
            

def main():
    print("Initializing test suite...")
    pagerank_test_random()
    pagerank_test() 
    csr_test()
    multi_test_full()
    print("Test suite finished!")

main()
