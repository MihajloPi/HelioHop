#ifndef ITURHFPROP_ITURNOISE_ITURNOISE_H_
#define ITURHFPROP_ITURNOISE_ITURNOISE_H_

// ITURNoise Return codes
//  Error codes
inline constexpr int kRtnErrYear = 100;   // ERROR: Invalid Input Year
inline constexpr int kRtnErrMonth = 101;  // ERROR: Invalid Input Month
inline constexpr int kRtnErrHour = 102;   // ERROR: Invalid Input Hour
inline constexpr int kRtnErrFreq = 103;   // ERROR: Invalid Input Frequency
inline constexpr int kRtnErrDataFilePath =
    104;  // ERROR: Invalid Input Data File Path
inline constexpr int kRtnErrCommandLineArgs =
    105;  // ERROR: Insufficient Number of Command Line Arguments
inline constexpr int kRtnErrCantOpenFile =
    106;  // ERROR: Can't open output file
inline constexpr int kRtnErrBadDataFilePath =
    107;  // ERROR: Data file path does not exist
inline constexpr int kRtnErrVDCantOpenFile =
    108;  // ERROR: Input file .\P372\DATA\V_d.txt can't be opened
inline constexpr int kRtnErrSigmaVDCantOpenFile =
    109;  // ERROR: Input file .\P372\DATA\sigma_V_d.txt can't be opened

// Successfull return codes
inline constexpr int kRtnIturnoiseOk = 90;  // Normal successful exit
inline constexpr int kRtnAtmosFilesOk =
    91;  // All atmospheric noise files created
// End ITURNoise return codes

// ITURNoise Print Flag
inline constexpr int kPrintCsv =
    101;  // Print just csv output line for single run
inline constexpr int kPrintCsvAll = 102;  // Print CSV header and line

#endif  // ITURHFPROP_ITURNOISE_ITURNOISE_H_
