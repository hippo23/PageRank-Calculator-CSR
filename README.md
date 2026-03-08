# INSTRUCTIONS

## Running part_1_runner.sh

Make sure you are in the root folder! Then execute the following commands:

```bash
./part-1-outputs/part_1_runner.sh
```

If this fails and you get an error like `Permission denied` you may need to run `chmod +x part-1-outputs/part_1_runner.sh` or go into the `part-1-outputs/` folder and run `chmod +x part_1_runner.sh`. This will give the bash script execution permission.

## Running part_2_runner.sh

Make sure you are in the root folder! Then execute the following commands:

```bash
./part-2-outputs/part_2_runner.sh
```

If this fails and you get an error like `Permission denied` you may need to run `chmod +x part-1-outputs/part_1_runner.sh` or go into the `part-1-outputs/` folder and run `chmod +x part_1_runner.sh`. This will give the bash script execution permission.

## Running sanity_check.py

- The sanity check requires a lot of packages. If you haven't already, make sure these python packages are installed. If that doesn't work, you may have to initialize a virtual environment first.

```py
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
```

[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/u5a5Cc-x)
