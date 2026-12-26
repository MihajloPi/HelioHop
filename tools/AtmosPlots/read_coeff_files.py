"""Prints the fakp table of the CCIR coefficient files.

The argument is the folder of the COEFFnnW.txt files.
"""

import glob
import math
import os
import sys


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit('Usage: python read_coeff_files.py DATA_FOLDER')
    for path in sorted(glob.glob(os.path.join(sys.argv[1], 'COEFF??W.*'))):
        print(f'CCIR COEFF FILE: {path}')
        with open(path, encoding='utf-8') as f:
            lines = f.readlines()
        line_count = math.ceil(29 * 16 * 6 / 5)
        for i, line in enumerate(lines):
            if 'fakp(29,16,6)' in line:
                for row in lines[i + 1:i + 1 + line_count]:
                    for value in row.split():
                        print(value)


if __name__ == '__main__':
    main()
