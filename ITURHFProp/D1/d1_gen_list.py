"""Creates D1.csv from dbank_d1.txt.

d1_input_files.py reads D1.csv to create the input files for ITURHFProp.
"""

import struct


def main() -> None:
    # There are three tables in dbank_d1.txt
    # Table 1 gives the discription of the measured circuit
    # Table 2 gives 24 hrs of measurements for a given circuit, year and month
    # Table 3 gives SSN for a given year and month
    # The output file D1.csv requires all three tables to create prediction
    # scenarios for each measurement in Table 2. So for each prediction scenario
    # Table 2 gives the year, month and circuit ID. Given the month and year
    # from Table 2 the SSN is found from Table 3. Given the circuit ID the
    # coordinates of the TX and RX are found from Table 1. All this information
    # is is then used to describe a prediction scenario that can be run by
    # ITUHFProp()

    # Open data bank D1
    d1 = open('dbank_d1.txt', 'r', encoding='utf-8')

    # Ignore the first 11 lines in dbank_d1.txt as header and ignore them
    for n in range(11):
        line = d1.readline()

    # Read Table 1 into variable Table1
    table1 = []
    for n in range(181):
        table1.append(d1.readline())

    # Ignore the next 7 lines in dbank_d1.txt
    for n in range(7):
        line = d1.readline()

    # read Table 2 into varible Table2
    table2 = []
    for n in range(1613):
        table2.append(d1.readline())

    # Ignore the next 9 lines in dbank_d1.txt
    for n in range(9):
        line = d1.readline()

    # Read Table 3 into variable Table3
    table3 = []
    for n in range(22):
        table3.append(d1.readline())

    # Close dbank_d1.tat
    d1.close()

    # Now unpack each line that was read into Table1
    # There are 9 values in each line
    # 1) Circuit ID
    # 2) TX name
    # 3) RX name
    # 4) Frequency (MHz)
    # 5) TX latitude (Degrees.Minutes)
    # 6) TX longitude (Degrees.Minutes)
    # 7) RX latitude (Degrees.Minutes)
    # 8) RX longitude (Degrees.Minutes)
    # 9) distance (km)
    t1 = []
    for data in table1:
        t1line = []
        field = struct.unpack('3s13s13s5s7s8s7s8s7s', data.encode("utf-8"))
        for n in range(9):
            t1line.append(field[n].decode("utf-8").strip(' \n'))
        t1.append(t1line)

    # Unpack each line in Table2
    # There are 27 values in each line
    # 1) Circuit ID
    # 2) Year
    # 3) Month
    # 4-27) Measurements (99 represent no measurement
    t2 = []
    for data in table2:
        t2line = []
        field = struct.unpack(
            '3s3s2s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s3s4s',
            data.encode("utf-8"))
        for n in range(27):
            t2line.append(field[n].decode("utf-8").strip(' \n'))
        t2.append(t2line)

    # Unpack each line in Table3
    # There are 13 values in each line
    # 1) Year
    # 2-13) Monthly SSN starting in January
    t3 = []
    for data in table3:
        t3line = []
        field = struct.unpack('6s5s5s5s5s5s5s5s5s5s5s5s6s',
                              data.encode("utf-8"))
        for n in range(13):
            t3line.append(field[n].decode("utf-8").strip(' \n'))
        t3.append(t3line)

    # Open the output file
    out_file = open('D1.csv', 'wt', encoding='utf-8')

    # Print a header line
    print(
        'ID ,TX,RX,Freq (MHz),TX Lat (D.M),TX Long (D.M),RX Lat (D.M),'
        'RX Long (D.M),Distance (km),SSN,Year,Month',
        file=out_file)

    # For every measurement there will be a prediction scenario
    for data in t2:
        n = 0  # number of circuits counter for Table 1
        # Stop if you find the circuit ID of interest or run out of circuit IDs
        # (181)
        while (int(data[0]) != int(t1[n][0])) and (n < 181):
            n += 1
        m = 0  # month counter
        # The year in Table 2 has 4 digits and Table 1 is only 2 digits so
        # strip 1900 from the 4 digit year
        yr = int(data[1]) + 1900
        # Load the first SSN year from Table 3 to find the SSN of interest
        ssnyr = int(t3[m][0])
        # Stop if the SSN year is found in Table 3 or there are no yearly SSN
        # data (m)
        while (ssnyr != yr) and (m < 22):
            m += 1
            ssnyr = int(t3[m][0])

        # The SSN month index has been found set it
        ssnmonth = int(data[2])

        # At this point everything is correlated for the present prediction
        # scenario data so the line can be generated to output to D1.csv file
        outstr = []
        outstr = data[0] + ',' + t1[n][1] + ',' + t1[n][2] + ',' + t1[n][
            3] + ',' + t1[n][4] + ',' + t1[n][5] + ',' + t1[n][6] + ',' + t1[n][
                7] + ',' + t1[n][8] + ',' + t3[m][ssnmonth] + ',' + data[
                    1] + ',' + data[2]
        # Print the prediction scenario line to the
        print(outstr, file=out_file)

    # Close D1.csv
    out_file.close()


if __name__ == '__main__':
    main()
