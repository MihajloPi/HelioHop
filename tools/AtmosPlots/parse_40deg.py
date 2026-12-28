"""Lists the atmospheric noise at 40 degrees latitude.

The argument is a file with the full output of heliohop-noise.
"""

import sys


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit('Usage: python parse_40deg.py ITURNOISE_OUTPUT')
    with open(sys.argv[1], encoding='utf-8') as f:
        lines = f.readlines()

    month = time = lat = lng = ''
    print('*********************************************************')
    print('Month, time (UTC), time (LT), lat (deg), Long (deg), Fam (dB)')
    for line in lines:
        fields = line.split(' ')
        if '(UTC' in line:
            month = fields[0].strip('\t')
            time = fields[2]
        if '(deg lat)' in line:
            lat = fields[0].strip('\t')
            lng = fields[3]
        if 'Noise Component (Atmospheric)' in line:
            fam = fields[-1].strip('\n')
            local_time = int(time) + int(float(lng) / 15.0) % 24
            if local_time >= 24:
                local_time = 0
            print(f'{month},\t{time},\t{local_time},\t{lat},\t{lng},\t{fam}')
    print('*********************************************************')


if __name__ == '__main__':
    main()
