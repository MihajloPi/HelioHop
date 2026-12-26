"""Finds the groups of measurements to combine according to ITU-R P.1148.

The output is used to compare the measurements with predictions.
"""

import math

DEG_TO_RAD = math.pi / 180.0
RAD_TO_DEG = 180.0 / math.pi
EARTH_RADIUS = 6371.0


def main() -> None:
    # Open D1 Table 2
    table1_file = open('D1_Table1.csv', 'r', encoding='utf-8')

    # First line is a header ignore it
    line = table1_file.readline()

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

    ger = []
    jpn = []
    chn = []
    ind = []
    dw = []
    bbc = []
    aus = []

    ad1 = []
    ad2 = []

    ltimeoffset = []
    lt_ids = []

    for line in table1_file:
        data = line.split(',')

        path_id = int(data[0])
        freq = float(data[3])
        dist = float(data[8])
        ssn = int(data[9])
        season = int(data[11])
        tx_name = data[1]

        # Determine where there the receiver is
        tx_lat = math.radians(
            float(line.split(',')[4].strip('NS').split('.')[0]) +
            (float(line.split(',')[4].strip('NS').split('.')[1]) / 60))
        north_south = line.split(',')[4].strip('-0123456789.')
        tx_lng = math.radians(
            float(line.split(',')[5].strip('EW').split('.')[0]) +
            (float(line.split(',')[5].strip('EW').split('.')[1]) / 60))
        east_west = line.split(',')[5].strip('-0123456789.')

        if north_south == 'S':
            tx_lat = -tx_lat
        if east_west == 'W':
            tx_lng = -tx_lng

        rx_lat = math.radians(
            float(line.split(',')[6].strip('NS').split('.')[0]) +
            (float(line.split(',')[6].strip('NS').split('.')[1]) / 60))
        north_south = line.split(',')[6].strip('-0123456789.')
        rx_lng = math.radians(
            float(line.split(',')[7].strip('EW').split('.')[0]) +
            (float(line.split(',')[7].strip('EW').split('.')[1]) / 60))
        east_west = line.split(',')[6].strip('-0123456789.')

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

        path_id = int(line.split(',')[0])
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
            ltimeoffset.append((midlat - rx_lat) / (15.0 * DEG_TO_RAD))
            lt_ids.append(path_id)
        else:
            ltimeoffset.append((rx_lat - midlat) / (15.0 * DEG_TO_RAD))
            lt_ids.append(path_id)

        # Frequency Groups
        if freq <= 5:
            fg1.append(path_id)
        elif (freq > 5) and (freq <= 10):
            fg2.append(path_id)
        elif (freq > 10) and (freq <= 15):
            fg3.append(path_id)
        elif (freq > 15) and (freq <= 30):
            fg4.append(path_id)

        # Distances
        if (dist >= 0) and (dist <= 999):
            d01.append(path_id)
        elif (dist > 1000) and (dist <= 1999):
            d02.append(path_id)
        elif (dist > 2000) and (dist <= 2999):
            d03.append(path_id)
        elif (dist > 3000) and (dist <= 3999):
            d04.append(path_id)
        elif (dist > 4000) and (dist <= 4999):
            d05.append(path_id)
        elif (dist > 5000) and (dist <= 6999):
            d06.append(path_id)
        elif (dist > 7000) and (dist <= 8999):
            d07.append(path_id)
        elif (dist > 9000) and (dist <= 11999):
            d08.append(path_id)
        elif (dist > 12000) and (dist <= 14999):
            d09.append(path_id)
        elif (dist > 15000) and (dist <= 17999):
            d10.append(path_id)
        elif (dist > 18000) and (dist <= 21999):
            d11.append(path_id)
        elif (dist > 22000) and (dist <= 40000):
            d12.append(path_id)

        # Long or Short distances
        if dist < 9000:
            ad1.append(path_id)
        elif dist > 7000:
            ad2.append(path_id)

        # Sun Spot Number
        if (ssn >= 0) and (ssn <= 14):
            ssn1.append(path_id)
        elif (ssn >= 15) and (ssn <= 44):
            ssn2.append(path_id)
        elif (ssn >= 45) and (ssn <= 74):
            ssn3.append(path_id)
        elif (ssn >= 75) and (ssn <= 104):
            ssn4.append(path_id)
        elif (ssn >= 105) and (ssn <= 149):
            ssn5.append(path_id)
        elif ssn > 149:
            ssn6.append(path_id)

        # Season
        if midlat >= 0:  # Northern hemisphere
            if (season == 11) or (season == 12) or (season == 1) or (season
                                                                     == 2):
                winter.append(path_id)
            elif (season == 3) or (season == 4):
                spring.append(path_id)
            elif (season == 5) or (season == 6) or (season == 7) or (season
                                                                     == 8):
                summer.append(path_id)
            elif (season == 9) or (season == 10):
                autumn.append(path_id)
        elif midlat < 0:
            if (season == 11) or (season == 12) or (season == 1) or (season
                                                                     == 2):
                summer.append(path_id)
            elif (season == 3) or (season == 4):
                autumn.append(path_id)
            elif (season == 5) or (season == 6) or (season == 7) or (season
                                                                     == 8):
                winter.append(path_id)
            elif (season == 9) or (season == 10):
                spring.append(path_id)

        # Geomagnetic Latitude
        gmmidlat = gmmidlat * RAD_TO_DEG

        if (gmmidlat == 0) and (gmmidlat <= 20):
            gl1.append(path_id)
        elif (gmmidlat > 20) and (gmmidlat <= 40):
            gl2.append(path_id)
        elif (gmmidlat > 40) and (gmmidlat <= 60):
            gl3.append(path_id)
        elif gmmidlat > 60:
            gl4.append(path_id)

        # Origin of data
        if tx_name == 'ALLOUIS':
            bbc.append(path_id)
        elif tx_name == 'ANKARA':
            bbc.append(path_id)
        elif tx_name == 'ASCENSION':
            bbc.append(path_id)
        elif tx_name == 'BEIJING':
            chn.append(path_id)
        elif tx_name == 'BOMBAY':
            ind.append(path_id)
        elif tx_name == 'BRACKNELL':
            bbc.append(path_id)
        elif tx_name == 'CANBERRA':
            aus.append(path_id)
        elif tx_name == 'CANBERRA LP':
            aus.append(path_id)
        elif tx_name == 'CARNARVON':
            aus.append(path_id)
        elif tx_name == 'DARWIN':
            aus.append(path_id)
        elif tx_name == 'DAVENTRY':
            bbc.append(path_id)
        elif tx_name == 'DELANO':
            bbc.append(path_id)
        elif tx_name == 'DERBY':
            aus.append(path_id)
        elif tx_name == 'EKALA':
            ind.append(path_id)
        elif tx_name == 'FORT COLLINS':
            bbc.append(path_id)
        elif tx_name == 'GREENVILLE':
            bbc.append(path_id)
        elif tx_name == 'HYDERABAD':
            ind.append(path_id)
        elif tx_name == 'JERUSALEM':
            bbc.append(path_id)
        elif tx_name == 'KAUAI':
            aus.append(path_id)
        elif tx_name == 'KAVALLA':
            bbc.append(path_id)
        elif tx_name == 'KOGANEI':
            jpn.append(path_id)
        elif tx_name == 'KRANJI':
            chn.append(path_id)
        elif tx_name == 'KURSEONG':
            ind.append(path_id)
        elif tx_name == 'KUWAIT':
            bbc.append(path_id)
        elif tx_name == 'LUXEMBURG':
            dw.append(path_id)
        elif tx_name == 'MAHE':
            ind.append(path_id)
        elif tx_name == 'MASIRAH':
            bbc.append(path_id)
        elif tx_name == 'MAURITIUS':
            ind.append(path_id)
        elif tx_name == 'MEYERTON':
            bbc.append(path_id)
        elif tx_name == 'NEW YORK':
            bbc.append(path_id)
        elif tx_name == 'NORFOLK':
            bbc.append(path_id)
        elif tx_name == 'OSLO':
            bbc.append(path_id)
        elif tx_name == 'PLYMOUTH':
            bbc.append(path_id)
        elif tx_name == 'PORI':
            bbc.append(path_id)
        elif tx_name == 'PORO':
            chn.append(path_id)
        elif tx_name == 'QUITO':
            aus.append(path_id)
        elif tx_name == 'RANCHI':
            ind.append(path_id)
        elif tx_name == 'SACKVILLE':
            aus.append(path_id)
        elif tx_name == 'SANWA':
            jpn.append(path_id)
        elif tx_name == 'SANWA LP':
            jpn.append(path_id)
        elif tx_name == 'SHANNON':
            bbc.append(path_id)
        elif tx_name == 'SHEPPART LP':
            bbc.append(path_id)
        elif tx_name == 'SHEPPARTON':
            bbc.append(path_id)
        elif tx_name == 'SKELTON':
            bbc.append(path_id)
        elif tx_name == 'TEHERAN':
            ind.append(path_id)
        elif tx_name == 'TINANG':
            chn.append(path_id)
        elif tx_name == 'TOKYO':
            jpn.append(path_id)
        elif tx_name == 'WASHINGTON':
            bbc.append(path_id)
        elif tx_name == 'WERTACHTAL':
            bbc.append(path_id)
        elif tx_name == 'XIAN':
            chn.append(path_id)

    # sys.exit()

    # Print

    # Frequency Groups

    # Frequency Group 2 - 5 MHZ
    last = 0
    outstr = []
    count = 0
    for path_id in fg1:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Frequency Group 2 - 5 MHZ ', count)
    print('FG0205 = ', outstr)

    # Frequency Group > 5 - 10 MHZ
    last = 0
    outstr = []
    count = 0
    for path_id in fg2:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Frequency Group > 5 - 10 MHZ ', count)
    print('FG0510 = ', outstr)

    # Frequency Group > 10 - 15 MHZ
    last = 0
    outstr = []
    count = 0
    for path_id in fg3:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Frequency Group > 10 - 15 MHZ ', count)
    print('FG1015 = ', outstr)

    # Frequency Group > 15 - 30 MHZ
    last = 0
    outstr = []
    count = 0
    for path_id in fg4:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Frequency Group > 15 - 30 MHZ ', count)
    print('FG1530 = ', outstr)

    # Distance Group

    # Distance Group  0 - 999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d01:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 0 - 999 km ', count)
    print('DG01 = ', outstr)

    # Distance Group > 1000 - 1999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d02:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 1000 - 1999 km ', count)
    print('DG02 = ', outstr)

    # Distance Group 2000 - 2999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d03:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 2000 - 2999 km ', count)
    print('DG03 = ', outstr)

    # Distance Group 3000 - 3999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d04:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 3000 - 3999 km ', count)
    print('DG04 = ', outstr)

    # Distance Group 4000 - 4999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d05:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 4000 - 4999 km ', count)
    print('DG05 = ', outstr)

    # Distance Group 5000 - 6999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d06:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 5000 - 6999 km ', count)
    print('DG06 = ', outstr)

    # Distance Group 7000 - 8999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d07:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 7000 - 8999 km ', count)
    print('DG07 = ', outstr)

    # Distance Group 9000 - 11999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d08:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 9000 - 11999 km ', count)
    print('DG08 = ', outstr)

    # Distance Group 12000 - 14999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d09:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 12000 - 14999 km ', count)
    print('DG09 = ', outstr)

    # Distance Group 15000 - 17999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d10:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 15000 - 17999 km ', count)
    print('DG10 = ', outstr)

    # Distance Group 18000 - 21999 km
    last = 0
    outstr = []
    count = 0
    for path_id in d11:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 18000 - 21999 km ', count)
    print('DG11 = ', outstr)

    # Distance Group 22000 - 40000 km
    last = 0
    outstr = []
    count = 0
    for path_id in d12:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Distance Group 22000 - 40000 km ', count)
    print('DG12 = ', outstr)

    # Sunspot number groups

    # Sunspot Group 0 - 14
    last = 0
    outstr = []
    count = 0
    for path_id in ssn1:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Sunspot Group 0 - 14 ', count)
    print('SSN1 = ', outstr)

    # Sunspot Group 15 - 44
    last = 0
    outstr = []
    count = 0
    for path_id in ssn2:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Sunspot Group 15 - 44 ', count)
    print('SSN2 = ', outstr)

    # Sunspot Group 45 - 74
    last = 0
    outstr = []
    count = 0
    for path_id in ssn3:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Sunspot Group 45 - 74 ', count)
    print('SSN3 = ', outstr)

    # Sunspot Group 75 - 104
    last = 0
    outstr = []
    count = 0
    for path_id in ssn4:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Sunspot Group 75 - 104 ', count)
    print('SSN4 = ', outstr)

    # Sunspot Group 105 - 149
    last = 0
    outstr = []
    count = 0
    for path_id in ssn5:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Sunspot Group 105 - 149 ', count)
    print('SSN5 = ', outstr)

    # Sunspot Group > 149
    last = 0
    outstr = []
    count = 0
    for path_id in ssn6:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Sunspot Group 149 ', count)
    print('SSN6 = ', outstr)

    # Winter
    last = 0
    outstr = []
    count = 0
    for path_id in winter:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Winter ', count)
    print('Winter = ', outstr)

    # Spring
    last = 0
    outstr = []
    count = 0
    for path_id in spring:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Spring ', count)
    print('Spring = ', outstr)

    # Summer
    last = 0
    outstr = []
    count = 0
    for path_id in summer:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Summer ', count)
    print('Summer = ', outstr)

    # Autumn
    last = 0
    outstr = []
    count = 0
    for path_id in autumn:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Autumn ', count)
    print('Autumn = ', outstr)

    # Geomagnetic Latitude 0 - 20 degrees
    last = 0
    outstr = []
    count = 0
    for path_id in gl1:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Geomagnetic Latitude 0 - 20 degrees ', count)
    print('GL1 = ', outstr)

    # Geomagnetic Latitude >20 - 40 degrees
    last = 0
    outstr = []
    count = 0
    for path_id in gl2:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Geomagnetic Latitude >20 - 40 degrees ', count)
    print('GL2 = ', outstr)

    # Geomagnetic Latitude >40 - 60 degrees
    last = 0
    outstr = []
    count = 0
    for path_id in gl3:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Geomagnetic Latitude >40 - 60 degrees ', count)
    print('GL3 = ', outstr)

    # Geomagnetic Latitude >60 degrees
    last = 0
    outstr = []
    count = 0
    for path_id in gl4:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Geomagnetic Latitude >60 degrees ', count)
    print('GL4 = ', outstr)

    # All distances < 9000 km
    last = 0
    outstr = []
    count = 0
    for path_id in ad1:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# All distances < 9000 km ', count)
    print('AD1 = ', outstr)

    # All distances > 7000 km
    last = 0
    outstr = []
    count = 0
    for path_id in ad2:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# All distances > 7000 km ', count)
    print('AD2 = ', outstr)

    # Origin Germany
    last = 0
    outstr = []
    count = 0
    for path_id in ger:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Origin Germany ', count)
    print('GER = ', outstr)

    # Origin Japan
    last = 0
    outstr = []
    count = 0
    for path_id in jpn:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Origin Japan ', count)
    print('JPN = ', outstr)

    # Origin China
    last = 0
    outstr = []
    count = 0
    for path_id in chn:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Origin China ', count)
    print('CHN = ', outstr)

    # Origin India
    last = 0
    outstr = []
    count = 0
    for path_id in ind:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Origin India ', count)
    print('IND = ', outstr)

    # Origin Deutsche Welle
    last = 0
    outstr = []
    count = 0
    for path_id in dw:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Origin Deutsche Welle ', count)
    print('DW = ', outstr)

    # Origin BBC/EBU
    last = 0
    outstr = []
    count = 0
    for path_id in bbc:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Origin BBC/EBU ', count)
    print('IND = ', outstr)

    # Origin Austrailia
    last = 0
    outstr = []
    count = 0
    for path_id in aus:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
        last = path_id
    print('# Origin Austrailia ', count)
    print('AUS = ', outstr)

    # Local time offset
    last = 0
    outstr = []
    ltimestr = []
    count = 0
    for path_id in lt_ids:
        count = count + 1
        # Print the ID if it is unique
        if last != path_id:
            outstr.append(path_id)
            ltimestr.append(ltimeoffset[count])
        last = path_id
    print('# Local time offset', count)
    print('LT = ', outstr)
    print('LT offset =', ltimestr)

    table1_file.close()


if __name__ == '__main__':
    main()
