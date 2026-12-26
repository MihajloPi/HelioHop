"""Collects the ITURHFProp results in out/ and compares them with D1."""

import csv
import glob
import math
import operator
import sys

DEG_TO_RAD = math.pi / 180.0
RAD_TO_DEG = 180.0 / math.pi
EARTH_RADIUS = 6371.0


def main() -> None:
    # Open output text file
    comp_file = open("D1Comp.csv", 'wt', encoding='utf-8')
    # Print the header
    print(' ID, Y, M,' + ','.join(f'{hour:02d}' for hour in range(1, 25)),
          file=comp_file)

    # This program assumes that it is in the .\D1\ directory
    # and that there is a .\D1\out\ directory that is populated with the *.out
    # files generated from ITUHFProp from the D1 database
    outfiles = glob.glob(".\\out\\*.out")

    for d1file in outfiles:
        path_name = open(d1file, "rt", encoding='utf-8')

        # Read the file in chunks
        for line in path_name:
            # Read to the Header
            if line.count('* P533 Input Parameters *') != 0:
                break
        # Read Header until you find 'Data Format'
        for line in path_name:
            if line.count('Data Format') != 0:
                break
            # Find the following in the header
            if line.count('Test case ID') != 0:
                test_case = line.split()
                year = int(test_case[5])
                month = int(test_case[7])
                path_id = int(test_case[3].split(":")[0])

            elif line.count('Rx Location') != 0:
                rx = line.split()[2]
            elif line.count('SSN (R12) =') != 0:
                out_ssn = int(line.split(" = ")[1])
            elif line.count('Hour =') != 0:
                hour = int(line.split()[2])
            elif line.count('Distance =') != 0:
                out_distance = float(line.split()[2])
            elif line.count('Frequency') != 0:
                out_freq = float(line.split()[2])

        # Read to the data
        for line in path_name:
            if line.count('Calculated Parameters') != 0:
                break

        data = []
        for line in path_name:
            if line.count(',') == 0:
                continue  # Ignore the line
            elif line.count('End Calculated Parameters') != 0:
                break  # End of the file
            else:
                data.append(-float(line.replace(' |\n', ' ').split(',')[6]))

        # Format the output
        print('%3d,' % path_id, file=comp_file, end="")
        print('%02d,' % year, file=comp_file, end="")
        print('%02d,' % month, file=comp_file, end="")
        for n in range(len(data)):
            if data[n] >= 99.5:
                print('99', file=comp_file, end="")
            else:
                print('%2.0f' % data[n], file=comp_file, end="")
            if n != 23:
                print(',', file=comp_file, end="")
        print(file=comp_file)

    comp_file.close()

    # Now sort the file
    comp_file = open('D1Comp.csv', 'r', encoding='utf-8')
    d1_comp_csv = csv.reader(comp_file)
    sortedlist = sorted(d1_comp_csv, key=operator.itemgetter(0, 1, 2))
    comp_file.close()

    # Replace the file
    comp_file = open('D1Comp.csv', 'w', encoding='utf-8')
    d1_comp_csv = csv.writer(comp_file, lineterminator="\r")

    for row in sortedlist:
        d1_comp_csv.writerow(row)

    comp_file.close()

    # Now Start the Comparison
    # Open the D1 Compare file
    comp_file = open('D1Comp.csv', 'r', encoding='utf-8')

    # Open D1 Table 1
    table1_file = open('D1_Table1.csv', 'r', encoding='utf-8')

    # Open D1 Table 2
    table2_file = open('D1_Table2.csv', 'r', encoding='utf-8')

    # Open D1 Table 3
    table3_file = open('D1_Table3.csv', 'r', encoding='utf-8')

    fg1 = []
    fg2 = []
    fg3 = []
    fg4 = []

    d01 = []
    d02 = []
    d03 = []
    d04 = []
    d05 = []
    d06 = []
    d07 = []
    d08 = []
    d09 = []
    d10 = []
    d11 = []
    d12 = []

    ssn1 = []
    ssn2 = []
    ssn3 = []
    ssn4 = []
    ssn5 = []
    ssn6 = []

    winter = []
    summer = []
    spring = []
    autumn = []

    gl1 = []
    gl2 = []
    gl3 = []
    gl4 = []

    jpn = []
    chn = []
    ind = []
    dw = []
    bbc = []
    aus = []

    ad1 = []
    ad2 = []

    lt1 = []
    lt2 = []
    lt3 = []
    lt4 = []
    lt5 = []
    lt6 = []

    # Ignore the first line in the D1 Table 1 file
    table1_data = table1_file.readline()

    # Ignore the first line in the D1 Table 2 file
    table2_data = table2_file.readline()

    m = 1

    for comp_data in comp_file:

        # Parse the data to compare
        comp_data = comp_data.split(',')

        # Read the corresponding D1 Table 1 data
        table1_data = table1_file.readline().split(',')

        path_id = int(table1_data[0])
        freq = float(table1_data[3])
        dist = float(table1_data[8])
        ssn = int(table1_data[9])
        season = int(table1_data[11])
        tx_name = table1_data[1]

        # Determine where there the receiver is
        tx_lat = math.radians(
            float(table1_data[4].strip('NS').split('.')[0]) +
            (float(table1_data[4].strip('NS').split('.')[1]) / 60))
        north_south = table1_data[4].strip('-0123456789.')
        tx_lng = math.radians(
            float(table1_data[5].strip('EW').split('.')[0]) +
            (float(table1_data[5].strip('EW').split('.')[1]) / 60))
        east_west = table1_data[5].strip('-0123456789.')

        if north_south == 'S':
            tx_lat = -tx_lat
        if east_west == 'W':
            tx_lng = -tx_lng

        rx_lat = math.radians(
            float(table1_data[6].strip('NS').split('.')[0]) +
            (float(table1_data[6].strip('NS').split('.')[1]) / 60))
        north_south = table1_data[6].strip('-0123456789.')
        rx_lng = math.radians(
            float(table1_data[7].strip('EW').split('.')[0]) +
            (float(table1_data[7].strip('EW').split('.')[1]) / 60))
        east_west = table1_data[6].strip('-0123456789.')

        if north_south == 'S':
            rx_lat = -rx_lat
        if east_west == 'W':
            rx_lng = -rx_lng

        # Determine the path distance
        distance = 2.0 * EARTH_RADIUS * math.asin(
            math.sqrt(
                math.pow((math.sin((tx_lat - rx_lat) / 2.0)), 2.0) +
                math.cos(tx_lat) * math.cos(rx_lat) * math.pow((math.sin(
                    (tx_lng - rx_lng) / 2.0)), 2.0)))

        path_id = int(table1_data[0])
        if path_id >= 169:  # Long way round
            distance = 2.0 * EARTH_RADIUS * math.pi - distance

        # Find the path mid point
        d = distance / EARTH_RADIUS
        a = math.sin((0.5) * d) / math.sin(d)
        b = math.sin(0.5 * d) / math.sin(d)
        x = a * math.cos(tx_lat) * math.cos(tx_lng) + b * math.cos(
            rx_lat) * math.cos(rx_lng)
        y = a * math.cos(tx_lat) * math.sin(tx_lng) + b * math.cos(
            rx_lat) * math.sin(rx_lng)
        z = a * math.sin(tx_lat) + b * math.sin(rx_lat)
        midlat = math.atan2(z, math.sqrt(math.pow(x, 2) + math.pow(y, 2)))
        midlng = math.atan2(y, x)

        # Find the gormagnetic latitude
        geomag_pole_lat = 78.5 * DEG_TO_RAD
        geomag_pole_lng = -68.2 * DEG_TO_RAD

        gmmidlat = math.asin(
            math.sin(midlat) * math.sin(geomag_pole_lat) + math.cos(midlat) *
            math.cos(geomag_pole_lat) * math.cos(midlng - geomag_pole_lng))
        gmmidlng = math.asin(
            math.cos(midlat) * math.sin(midlng - geomag_pole_lng) /
            math.cos(gmmidlat))

        # Determine the mid path time offset from the Rx
        if path_id >= 169:  # Long way round
            ltimeoffset = int((midlat - rx_lat) / (15.0 * DEG_TO_RAD))
        else:
            ltimeoffset = int((rx_lat - midlat) / (15.0 * DEG_TO_RAD))

        # Read the measurement data
        # Read the corresponding D1 Table 2 data
        table2_data = table2_file.readline().split(',')
        if int(comp_data[0]) != int(table2_data[0]):
            print('Error: IDs #', m, ' do not match. Prediction ID ',
                  int(comp_data[0]), 'D1 ', int(table2_data[0]))
            sys.exit()

        # Check to see if the IDs match if not print an error and exit

        for hr in range(24):

            ltime = hr + ltimeoffset
            # roll over the hour
            if ltime > 23:
                ltime = 0
            elif ltime < 0:
                ltime = 23

            if int(table2_data[hr + 3]) != 99:
                diff = int(comp_data[hr + 3]) - int(table2_data[hr + 3])
                # Frequency Groups
                if freq <= 5:
                    fg1.append(diff)
                elif (freq > 5) and (freq <= 10):
                    fg2.append(diff)
                elif (freq > 10) and (freq <= 15):
                    fg3.append(diff)
                elif (freq > 15) and (freq <= 30):
                    fg4.append(diff)

                # Distances
                if (dist >= 0) and (dist <= 999):
                    d01.append(diff)
                elif (dist > 1000) and (dist <= 1999):
                    d02.append(diff)
                elif (dist > 2000) and (dist <= 2999):
                    d03.append(diff)
                elif (dist > 3000) and (dist <= 3999):
                    d04.append(diff)
                elif (dist > 4000) and (dist <= 4999):
                    d05.append(diff)
                elif (dist > 5000) and (dist <= 6999):
                    d06.append(diff)
                elif (dist > 7000) and (dist <= 8999):
                    d07.append(diff)
                elif (dist > 9000) and (dist <= 11999):
                    d08.append(diff)
                elif (dist > 12000) and (dist <= 14999):
                    d09.append(diff)
                elif (dist > 15000) and (dist <= 17999):
                    d10.append(diff)
                elif (dist > 18000) and (dist <= 21999):
                    d11.append(diff)
                elif (dist > 22000) and (dist <= 40000):
                    d12.append(diff)

                # Long or Short distances
                if dist < 9000:
                    ad1.append(diff)
                elif dist > 7000:
                    ad2.append(diff)

                # Sun Spot Number
                if (ssn >= 0) and (ssn <= 14):
                    ssn1.append(diff)
                elif (ssn >= 15) and (ssn <= 44):
                    ssn2.append(diff)
                elif (ssn >= 45) and (ssn <= 74):
                    ssn3.append(diff)
                elif (ssn >= 75) and (ssn <= 104):
                    ssn4.append(diff)
                elif (ssn >= 105) and (ssn <= 149):
                    ssn5.append(diff)
                elif ssn > 149:
                    ssn6.append(diff)

                # Mdiffpoint hour
                if (ltime >= 0) and (ltime <= 3):
                    lt1.append(diff)
                elif (ltime > 3) and (ltime <= 7):
                    lt2.append(diff)
                elif (ltime > 8) and (ltime <= 11):
                    lt3.append(diff)
                elif (ltime > 12) and (ltime <= 15):
                    lt4.append(diff)
                elif (ltime > 16) and (ltime <= 19):
                    lt5.append(diff)
                elif (ltime > 19) and (ltime <= 23):
                    lt6.append(diff)

                # Season
                if midlat >= 0:  # Northern hemisphere
                    if (season == 11) or (season == 12) or (season
                                                            == 1) or (season
                                                                      == 2):
                        winter.append(diff)
                    elif (season == 3) or (season == 4):
                        spring.append(diff)
                    elif (season == 5) or (season == 6) or (season
                                                            == 7) or (season
                                                                      == 8):
                        summer.append(diff)
                    elif (season == 9) or (season == 10):
                        autumn.append(diff)
                elif midlat < 0:
                    if (season == 11) or (season == 12) or (season
                                                            == 1) or (season
                                                                      == 2):
                        summer.append(diff)
                    elif (season == 3) or (season == 4):
                        autumn.append(diff)
                    elif (season == 5) or (season == 6) or (season
                                                            == 7) or (season
                                                                      == 8):
                        winter.append(diff)
                    elif (season == 9) or (season == 10):
                        spring.append(diff)

                # Geomagnetic Latitude
                gmmidlat = gmmidlat * RAD_TO_DEG

                if (gmmidlat == 0) and (gmmidlat <= 20):
                    gl1.append(diff)
                elif (gmmidlat > 20) and (gmmidlat <= 40):
                    gl2.append(diff)
                elif (gmmidlat > 40) and (gmmidlat <= 60):
                    gl3.append(diff)
                elif gmmidlat > 60:
                    gl4.append(diff)

                # Origin of data
                if tx_name == 'ALLOUIS':
                    bbc.append(diff)
                elif tx_name == 'ANKARA':
                    bbc.append(diff)
                elif tx_name == 'ASCENSION':
                    bbc.append(diff)
                elif tx_name == 'BEIJING':
                    chn.append(diff)
                elif tx_name == 'BOMBAY':
                    ind.append(diff)
                elif tx_name == 'BRACKNELL':
                    bbc.append(diff)
                elif tx_name == 'CANBERRA':
                    aus.append(diff)
                elif tx_name == 'CANBERRA LP':
                    aus.append(diff)
                elif tx_name == 'CARNARVON':
                    aus.append(diff)
                elif tx_name == 'DARWIN':
                    aus.append(diff)
                elif tx_name == 'DAVENTRY':
                    bbc.append(diff)
                elif tx_name == 'DELANO':
                    bbc.append(diff)
                elif tx_name == 'DERBY':
                    aus.append(diff)
                elif tx_name == 'EKALA':
                    ind.append(diff)
                elif tx_name == 'FORT COLLINS':
                    bbc.append(diff)
                elif tx_name == 'GREENVILLE':
                    bbc.append(diff)
                elif tx_name == 'HYDERABAD':
                    ind.append(diff)
                elif tx_name == 'JERUSALEM':
                    bbc.append(diff)
                elif tx_name == 'KAUAI':
                    aus.append(diff)
                elif tx_name == 'KAVALLA':
                    bbc.append(diff)
                elif tx_name == 'KOGANEI':
                    jpn.append(diff)
                elif tx_name == 'KRANJI':
                    chn.append(diff)
                elif tx_name == 'KURSEONG':
                    ind.append(diff)
                elif tx_name == 'KUWAIT':
                    bbc.append(diff)
                elif tx_name == 'LUXEMBURG':
                    dw.append(diff)
                elif tx_name == 'MAHE':
                    ind.append(diff)
                elif tx_name == 'MASIRAH':
                    bbc.append(diff)
                elif tx_name == 'MAURITIUS':
                    ind.append(diff)
                elif tx_name == 'MEYERTON':
                    bbc.append(diff)
                elif tx_name == 'NEW YORK':
                    bbc.append(diff)
                elif tx_name == 'NORFOLK':
                    bbc.append(diff)
                elif tx_name == 'OSLO':
                    bbc.append(diff)
                elif tx_name == 'PLYMOUTH':
                    bbc.append(diff)
                elif tx_name == 'PORI':
                    bbc.append(diff)
                elif tx_name == 'PORO':
                    chn.append(diff)
                elif tx_name == 'QUITO':
                    aus.append(diff)
                elif tx_name == 'RANCHI':
                    ind.append(diff)
                elif tx_name == 'SACKVILLE':
                    aus.append(diff)
                elif tx_name == 'SANWA':
                    jpn.append(diff)
                elif tx_name == 'SANWA LP':
                    jpn.append(diff)
                elif tx_name == 'SHANNON':
                    bbc.append(diff)
                elif tx_name == 'SHEPPART LP':
                    bbc.append(diff)
                elif tx_name == 'SHEPPARTON':
                    bbc.append(diff)
                elif tx_name == 'SKELTON':
                    bbc.append(diff)
                elif tx_name == 'TEHERAN':
                    ind.append(diff)
                elif tx_name == 'TINANG':
                    chn.append(diff)
                elif tx_name == 'TOKYO':
                    jpn.append(diff)
                elif tx_name == 'WASHINGTON':
                    bbc.append(diff)
                elif tx_name == 'WERTACHTAL':
                    bbc.append(diff)
                elif tx_name == 'XIAN':
                    chn.append(diff)
        # Increment the line counter
        m = m + 1
    # Output the report
    print(' Frequency group (MHz)\t\tcount\t\tMean(dB)\t\tStd (dB)')
    n = 0
    total = 0
    sqr_total = 0
    for data in fg1:
        n = n + 1
        total = total + data
        sqr_total = sqr_total + math.pow(data, 2.0)
    mean = total / n
    std = math.sqrt((sqr_total - (math.pow(total, 2.0) / n)) / (n - 1))

    print(' 2 - 5 ', n, mean, std)

    n = 0
    total = 0
    sqr_total = 0
    for data in fg2:
        n = n + 1
        total = total + data
        sqr_total = sqr_total + math.pow(data, 2.0)
    mean = total / n
    std = math.sqrt((sqr_total - (math.pow(total, 2.0) / n)) / (n - 1))

    print(' >5 -10 ', n, mean, std)

    n = 0
    total = 0
    sqr_total = 0
    for data in fg3:
        n = n + 1
        total = total + data
        sqr_total = sqr_total + math.pow(data, 2.0)
    mean = total / n
    std = math.sqrt((sqr_total - (math.pow(total, 2.0) / n)) / (n - 1))

    print(' >10 - 15 ', n, mean, std)

    n = 0
    total = 0
    sqr_total = 0
    for data in fg4:
        n = n + 1
        total = total + data
        sqr_total = sqr_total + math.pow(data, 2.0)
    mean = total / n
    std = math.sqrt((sqr_total - (math.pow(total, 2.0) / n)) / (n - 1))

    print(' >15 - 30 ', n, mean, std)


if __name__ == '__main__':
    main()
