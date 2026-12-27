#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "common.h"
#include "iturhfprop.h"
#include "p533.h"

// DumpPathData() - This routine prints out the contents of the structure
//   PathData path. Most of the significant calculated values will be output
//   by this program. Typically this type of output is valuable for
//   point-to-point analysis or debugging purposes. The text file generated
//   by this routine would not be useful to run over an area since it would
//   generate too much data to be reasonably examined. This routine is one
//   of the ways to examine control points and mode data, both of which are
//   dependent on the length of the path. There are no modes calculated for
//   paths in excess of 9000 km Additionally the control points that are
//   used for paths over 9000 km are a combination of those that appear in
//   Table (1a P.533-12 and those dictated by the long path method a.k.a
//   FTZ(). This indicates that some of the calculated values are not
//   reported by this routine, which is indeed the case. But the values that
//   are printed here are significant enough to aid in diagnosing
//   algorithmic problems if necessary. From a user point of view data
//   printed from this routine may illuminate why values are calculated.
//
//   INPUT
//     PathData path
//     ITURHFProp iturhfp
//
//   OUTPUT
//     Printed data to the file named
//       PDDddmmyy-hhnnss.txt - where the path data dump file is time
//         stamped as follows:
//         dd = day
//         mm = month
//         yy = year
//         hh = hour
//         nn = minute
//         ss = seconds
void DumpPathData(const PathData& path, const ITURHFProp& iturhfp) {
  const char* months[] = {"January",   "February", "March",    "April",
                          "May",       "June",     "July",     "August",
                          "September", "October",  "November", "December"};
  // Control point names
  const char* cp[] = {"     T + 1000      ", "     T + d0/2      ",
                      "      MidPath      ", "     R - d0/2      ",
                      "    R - 1000       ", "Nearest Transmitter",
                      "     T + dM/2      ", "      MidPath      ",
                      "      R - dM/2     ", " Nearest Receiver  "};
  // Control point titles
  const char* cpt[] = {"  Control Point  ", "  Control Point  ",
                       "  Control Point  ", "  Control Point  ",
                       "  Control Point  ", "Penetration Point",
                       "  Control Point  ", "  Control Point  ",
                       "  Control Point  ", "Penetration Point"};
  const char* season[] = {"Winter", "Equinox", "Summer"};
  const char* sorl[] = {"Short", "Long"};

  char outstr[64] = "";
  int i;
  int tz;   // time zone
  int cpk;  // offset index for control point display

  double ltime;

  std::FILE* fp;

  // Alias the output file for readability
  fp = iturhfp.rptfp;

  if ((iturhfp.ifrq == 0) && (iturhfp.ihr == 0) && (iturhfp.ilng == 0) &&
      (iturhfp.ilat == 0)) {
    PrintITUHeader(iturhfp.rptfp, std::asctime(iturhfp.time), iturhfp.p533_ver,
                   path.p372_ver);
  }

  // This is a utility program to print out the PathData structure.
  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp,
               "*      DumpPathData - p533() Path data structure         *\n");
  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp,
               "*                 Input Parameters                       *\n");
  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp, "\t%s\n", path.name);
  std::fprintf(fp, "\tYear = %d\n", path.year);
  std::fprintf(fp, "\tMonth = %s\n", months[path.month]);
  std::fprintf(fp, "\tHour  = %d (hour UTC)\n", path.hour + 1);
  std::fprintf(fp, "\tSSN (R12) = %d\n", path.ssn);
  std::fprintf(fp, "\tTx power = % 5.3lf (dB(1kW))\n", path.txpower);
  std::fprintf(fp, "\tTx Location %s\n", path.txname);
  std::fprintf(
      fp, "\tTx latitude  = % 5.3lf (% 5.3lf) [% d %d %d]\n", path.l_tx.lat,
      path.l_tx.lat * kRadToDeg, Degrees(path.l_tx.lat * kRadToDeg),
      Minutes(path.l_tx.lat * kRadToDeg), Seconds(path.l_tx.lat * kRadToDeg));
  std::fprintf(
      fp, "\tTx longitude = % 5.3lf (% 5.3lf) [% d %d %d]\n", path.l_tx.lng,
      path.l_tx.lng * kRadToDeg, Degrees(path.l_tx.lng * kRadToDeg),
      Minutes(path.l_tx.lng * kRadToDeg), Seconds(path.l_tx.lng * kRadToDeg));
  std::fprintf(fp, "\tRx Location %s\n", path.rxname);
  std::fprintf(
      fp, "\tRx latitude  = % 5.3lf (% 5.3lf) [% d %d %d]\n", path.l_rx.lat,
      path.l_rx.lat * kRadToDeg, Degrees(path.l_rx.lat * kRadToDeg),
      Minutes(path.l_rx.lat * kRadToDeg), Seconds(path.l_rx.lat * kRadToDeg));
  std::fprintf(
      fp, "\tRx longitude = % 5.3lf (% 5.3lf) [% d %d %d]\n", path.l_rx.lng,
      path.l_rx.lng * kRadToDeg, Degrees(path.l_rx.lng * kRadToDeg),
      Minutes(path.l_rx.lng * kRadToDeg), Seconds(path.l_rx.lng * kRadToDeg));
  std::fprintf(
      fp, "\tlocal time Rx   = % 02d \n",
      path.hour + 1 + static_cast<int>(path.l_rx.lng / (15.0 * kDegToRad)));
  std::fprintf(
      fp, "\tlocal time Tx   = % 02d \n",
      path.hour + 1 + static_cast<int>(path.l_tx.lng / (15.0 * kDegToRad)));
  std::fprintf(fp, "\tFrequency = % 5.3lf (MHz)\n", path.frequency);
  std::fprintf(fp, "\tBandwidth = % 5.3lf (Hz)\n", path.bw);
  std::fprintf(fp, "\tShort or Long Path = %s\n", sorl[path.sorl]);

  if (path.modulation == kAnalog) {
    std::strcpy(outstr, "ANALOG");
    std::fprintf(fp, "\tModulation = %s\n", outstr);
  } else {
    std::strcpy(outstr, "DIGITAL");
    std::fprintf(fp, "\tModulation = %s\n", outstr);
  }

  std::fprintf(fp, "\tRequired signal-to-noise ratio = % 5.3lf\n", path.snrr);
  std::fprintf(fp, "\tRequired Reliability (%%) = % d\n", path.snrxxp);
  std::fprintf(fp, "\tRequired signal-to-interference ratio = % 5.3lf\n",
               path.sirr);

  if (path.noise_p.man_made_noise == kCity) {
    std::strcpy(outstr, "CITY");
    std::fprintf(fp, "\tMan-made noise = %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kResidential) {
    std::strcpy(outstr, "RESIDENTIAL");
    std::fprintf(fp, "\tMan-made noise = %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kRural) {
    std::strcpy(outstr, "RURAL");
    std::fprintf(fp, "\tMan-made noise = %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kQuietRural) {
    std::strcpy(outstr, "QUIETRURAL");
    std::fprintf(fp, "\tMan-made noise = %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kNoisy) {
    std::strcpy(outstr, "NOISY");
    std::fprintf(fp, "\tMan-made noise = %s\n", outstr);
  } else if (path.noise_p.man_made_noise == kQuiet) {
    std::strcpy(outstr, "QUIET");
    std::fprintf(fp, "\tMan-made noise = %s\n", outstr);
  } else {
    std::fprintf(fp, "\tMan-made noise = % 5.3lf (dB)\n",
                 path.noise_p.man_made_noise);
  }

  if (path.modulation == kDigital) {
    std::fprintf(fp,
                 "\tFrequency dispersion for simple BCR (F0) = % 5.3lf (Hz)\n",
                 path.f0);  // Frequency dispersion at a level -10 dB relative
                            // to the peak signal amplitude
    std::fprintf(fp,
                 "\tTime spread for simple BCR (T0)          = % 5.3lf (mS)\n",
                 path.t0);
    std::fprintf(fp,
                 "\tRequired Amplitude ratio (A)             = % 5.3lf (dB)\n",
                 path.a);
    std::fprintf(fp,
                 "\tTime window                              = % 5.3lf (mS)\n",
                 path.tw);
    std::fprintf(fp,
                 "\tFrequency window                         = % 5.3lf (Hz)\n",
                 path.fw);
  }

  if (iturhfp.antenna_orientation == kPointAtEachOther) {
    std::fprintf(fp,
                 "\tAntenna configuration: Transmitter main beam to receiver "
                 "main beam\n");
  } else if (iturhfp.antenna_orientation == kManual) {
    std::fprintf(fp, "\tAntenna configuration: User determined\n");
  } else {
    std::fprintf(fp, "\tAntenna configuration: UNKNOWN\n");
  }

  std::fprintf(fp, "\tTransmit antenna %.40s\n", path.a_tx.name);
  std::fprintf(fp, "\tTransmit antenna bearing = %lf\n",
               iturhfp.tx_bearing * kRadToDeg);
  std::fprintf(fp, "\tTransmit antenna gain offset = %lf\n", iturhfp.tx_gos);
  std::fprintf(fp, "\tReceive antenna  %.40s\n", path.a_rx.name);
  std::fprintf(fp, "\tReceive antenna bearing = %lf\n",
               iturhfp.rx_bearing * kRadToDeg);
  std::fprintf(fp, "\tReceive antenna gain offset = %lf\n", iturhfp.rx_gos);

  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp,
               "*                 Calculated Parameters                  *\n");
  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp,
               "****************** Distances (km) ************************\n");
  std::fprintf(fp, "\tdistance = % 5.3lf\n", path.distance);
  std::fprintf(fp, "\tslant range = % 5.3lf\n", path.ptick);
  std::fprintf(fp, "\tdmax     = % 5.3lf\n", path.dmax);
  std::fprintf(fp,
               "************ Maximum Usable Frequencies (MHz) ************\n");
  std::fprintf(fp, "\tbasic MUF       = % 5.3lf\n", path.bmuf);
  std::fprintf(fp, "\t10%% MUF         = % 5.3lf\n", path.muf10);
  std::fprintf(fp, "\t50%% MUF         = % 5.3lf\n", path.muf50);
  std::fprintf(fp, "\t90%% MUF         = % 5.3lf\n", path.muf90);
  std::fprintf(fp, "\tOperational MUF = % 5.3lf\n", path.opmuf);
  std::fprintf(fp, "\t10%% OPMUF       = % 5.3lf\n", path.opmuf10);
  std::fprintf(fp, "\t90%% OPMUF       = % 5.3lf\n", path.opmuf90);
  std::fprintf(fp,
               "********* Lowest Order and Dominant Mode *****************\n");
  if (path.n0_f2 != 99)
    std::sprintf(outstr, "%2d", path.n0_f2 + 1);
  else
    std::strcpy(outstr, "No Mode");
  std::fprintf(fp, "\tlowest order F2 layer mode = %s\n", outstr);
  if (path.n0_e != 99)
    std::sprintf(outstr, "%2d", path.n0_e + 1);
  else
    std::strcpy(outstr, "No Mode");
  std::fprintf(fp, "\tlowest order E layer mode = %s\n", outstr);

  // Print the dominant mode
  if (path.dm_idx < 3) {
    std::fprintf(fp, "\tDominant mode: E layer mode %d\n", path.dm_idx + 1);
  } else if ((path.dm_idx >= 3) && (path.dm_idx <= 8)) {
    std::fprintf(fp, "\tDominant mode: F2 layer mode %d\n", path.dm_idx - 2);
  } else if (path.dm_idx == kNoDominantMode) {
    std::fprintf(fp, "\tNo Dominant mode for this path length\n");
  }

  std::fprintf(fp,
               "************************ Season ***************************\n");
  if (path.cp[kMp].l.lat >=
      0)  // The season is defined by the midpoint control point.
    std::fprintf(fp, "\tseason = %s\n", season[path.season]);
  else  // Seasons are the correct order in southern hemisphere.
    std::fprintf(fp, "\tseason = %s\n", season[2 - path.season]);

  std::fprintf(fp,
               "****** Field Strength (dB(1 uV/m)) and Rx Power (dBW) *****\n");
  std::fprintf(fp, "\tField Strength (7000 km > D)           = % 5.3lf\n",
               path.es);
  std::fprintf(fp, "\tField Strength (7000 km < D < 9000 km) = % 5.3lf\n",
               path.ei);
  std::fprintf(fp, "\tField Strength           (D > 9000 km) = % 5.3lf\n",
               path.el);
  std::fprintf(fp, "\tMedian Rx power = % 5.3lf\n", path.pr);
  std::fprintf(fp,
               "**************** Rx Elevation Angle (degs)****************\n");
  std::fprintf(fp, "\tRx Elevation angle = % 5.3lf\n", path.ele * kRadToDeg);

  // Print the short path parameters if the distance is less than 9000
  if (path.distance < 9000.0) {
    std::fprintf(
        fp, "***************** Short Path Parameters *******************\n");
    std::fprintf(fp, "\t\"Not otherwise included loss\" (dB) = % 5.3lf\n",
                 path.lz);
  }

  // Print the long path parameters if the distance is greater than 7000
  if (path.distance > 7000.0) {
    std::fprintf(
        fp, "***************** Long Path Parameters *******************\n");
    std::fprintf(
        fp, "\tFree-space Field Strength 3 MW e.i.r.p. (dB(1uV/m) = % 5.3lf\n",
        path.e0);
    std::fprintf(fp,
                 "\tIncreased Long Distance Field Strength due to Focusing "
                 "(dB) = % 5.3lf\n",
                 path.gap);
    std::fprintf(fp, "\t\"Not otherwise included loss\" (dB) = % 5.3lf\n",
                 path.ly);
    std::fprintf(fp, "\tUpper Reference Frequency (MHz)      = % 5.3lf\n",
                 path.fm);
    std::fprintf(fp, "\tLower Reference Frequency (MHz)      = % 5.3lf\n",
                 path.fl);
    std::fprintf(fp, "\tCorrection Factor at T + dM/2        = % 5.3lf\n",
                 path.k[0]);
    std::fprintf(fp, "\tCorrection Factor at R - dM/2        = % 5.3lf\n",
                 path.k[1]);
    std::fprintf(fp, "\tMax Antenna Gain G_tl (0 to 8 deg)   = % 5.3lf\n",
                 path.gtl);
    std::fprintf(fp, "\tMax Antenna Gain G_w (0 to 8 deg)    = % 5.3lf\n",
                 path.grw);
    std::fprintf(fp, "\tMean gyrofrequency (T + dM/2 & R - dM/2) = % 5.3lf\n",
                 path.fh);
    std::fprintf(fp, "\tScale factor f(f ,fL, fM, fH)        = % 5.3lf\n",
                 path.f);
  }

  // Noise
  std::fprintf(fp,
               "***************** Noise Parameters (dB) *******************\n");
  std::fprintf(fp, "\tAtmospheric noise upper decile = % 5.3lf\n",
               path.noise_p.du_a);
  std::fprintf(fp, "\tAtmospheric noise lower decile = % 5.3lf\n",
               path.noise_p.dl_a);  //
  std::fprintf(fp, "\tAtmospheric noise              = % 5.3lf\n",
               path.noise_p.fa_a);  //
  std::fprintf(fp, "\tMan made noise upper decile    = % 5.3lf\n",
               path.noise_p.du_m);
  std::fprintf(fp, "\tMan made noise lower decile    = % 5.3lf\n",
               path.noise_p.dl_m);
  std::fprintf(fp, "\tMan made noise                 = % 5.3lf\n",
               path.noise_p.fa_m);
  std::fprintf(fp, "\tGalactic noise upper decile    = % 5.3lf\n",
               path.noise_p.du_g);
  std::fprintf(fp, "\tGalactic noise lower decile    = % 5.3lf\n",
               path.noise_p.dl_g);
  std::fprintf(fp, "\tGalactic noise                 = % 5.3lf\n",
               path.noise_p.fa_g);
  std::fprintf(fp, "\tTotal noise upper decile       = % 5.3lf\n",
               path.noise_p.du_t);
  std::fprintf(fp, "\tTotal noise lower decile       = % 5.3lf\n",
               path.noise_p.dl_t);
  std::fprintf(fp, "\tTotal noise                    = % 5.3lf\n",
               path.noise_p.fam_t);

  std::fprintf(fp,
               "********************** SNR Parameters (dB) "
               "*************************************\n");
  std::fprintf(fp,
               "\tMonthly median resultant signal-to-noise ratio = % 5.3lf\n",
               path.snr);
  std::fprintf(fp,
               "\tUpper decile deviation signal-to-noise ratio   = % 5.3lf\n",
               path.du_sn);
  std::fprintf(fp,
               "\tLower decile deviation signal-to-noise ratio   = % 5.3lf\n",
               path.dl_sn);
  std::fprintf(fp,
               "\tSignal-to-noise exceeded for %d%% of the month  = % 5.3lf\n",
               path.snrxxp, path.snrxx);

  std::fprintf(fp,
               "********************** SIR Parameters (dB) "
               "*************************************\n");
  std::fprintf(fp, "\tSignal-to-interference ratio = % 5.3lf\n", path.sir);
  std::fprintf(fp,
               "\tUpper decile deviation of the signal-to-interference ratio = "
               "% 5.3lf\n",
               path.du_si);
  std::fprintf(fp,
               "\tLower decile deviation of the signal-to-interference ratio = "
               "% 5.3lf\n",
               path.dl_si);

  std::fprintf(fp,
               "******************** Reliability Parameters (%%) "
               "*******************************\n");
  std::fprintf(fp,
               "\tBasic Circuit Reliability                      = % 5.3lf\n",
               path.bcr);  //
  std::fprintf(fp,
               "\tMultimode Interference                         = % 5.3lf\n",
               path.mir);  //
  std::fprintf(fp,
               "\tOverall Circuit Reliability without scattering = % 5.3lf\n",
               path.ocr);  //
  std::fprintf(fp,
               "\tOverall Circuit Reliability with scattering    = % 5.3lf\n",
               path.ocrs);  //
  std::fprintf(fp,
               "\tProbability of scattering                      = % 5.3lf\n",
               path.probocc);
  std::fprintf(
      fp,
      "\tProbability required SNR is achieved                      = % 5.3lf\n",
      path.rsn);
  std::fprintf(
      fp,
      "\tProbability required time spread T0 is not exceeded       = % 5.3lf\n",
      path.rt);
  std::fprintf(
      fp,
      "\tProbability required frequency spread f0 is not exceeded  = % 5.3lf\n",
      path.rf);

  if (path.distance <
      9000) {  // Don't print the modes out if they are not calculated
    for (i = 0; i < kMaxF2Mds; i++) {
      std::fprintf(
          fp, "**********************************************************\n");
      std::fprintf(
          fp, "*                      F2 Mode %d                         *\n",
          i + 1);
      std::fprintf(
          fp, "**********************************************************\n");
      std::fprintf(fp, "\tbasic MUF  = % 5.3lf (MHz)\n", path.md_f2[i].bmuf);
      std::fprintf(fp, "\t10%% MUF    = % 5.3lf (MHz)\n", path.md_f2[i].muf10);
      std::fprintf(fp, "\t50%% MUF    = % 5.3lf (MHz)\n", path.md_f2[i].muf50);
      std::fprintf(fp, "\t90%% MUF    = % 5.3lf (MHz)\n", path.md_f2[i].muf90);
      std::fprintf(fp, "\tOPMUF      = % 5.3lf (MHz)\n", path.md_f2[i].opmuf);
      std::fprintf(fp, "\t10%% OPMUF  = % 5.3lf (MHz)\n",
                   path.md_f2[i].opmuf10);
      std::fprintf(fp, "\t90%% OPMUF  = % 5.3lf (MHz)\n",
                   path.md_f2[i].opmuf90);
      std::fprintf(fp, "\tFprob        = % 5.3lf (%%)\n", path.md_f2[i].fprob);
      std::fprintf(fp, "\tLower decile = % 5.3lf\n", path.md_f2[i].deltal);
      std::fprintf(fp, "\tUpper decile = % 5.3lf\n", path.md_f2[i].deltau);
      std::fprintf(fp, "\tE Layer Screen Frequency  = % 5.3lf (MHz)\n",
                   path.md_f2[i].fs);
      std::fprintf(fp, "\tBasic Loss (< 7000 km)    = % 5.3lf (dB)\n",
                   path.md_f2[i].lb);
      std::fprintf(fp, "\tMedian Field Strength     = % 5.3lf (dB(1 uV/m))\n",
                   path.md_f2[i].ew);
      std::fprintf(fp, "\tReceiver Power            = % 5.3lf (dBW)\n",
                   path.md_f2[i].prw);
      std::fprintf(fp, "\tDelay                     = % 5.3lf (mS)\n",
                   path.md_f2[i].tau * 1000.0);
      std::fprintf(fp, "\tElevation angle   = % 5.3lf (degs)\n",
                   path.md_f2[i].ele * kRadToDeg);
      std::fprintf(fp, "\tReflection height = % 5.3lf (km)\n",
                   path.md_f2[i].hr);
      std::fprintf(fp, "\tReceiver Gain = % 5.3lf (dBi)\n", path.md_f2[i].grw);
    }

    for (i = 0; i < kMaxEmds; i++) {
      std::fprintf(
          fp, "**********************************************************\n");
      std::fprintf(
          fp, "*                       E Mode %d                         *\n",
          i + 1);
      std::fprintf(
          fp, "**********************************************************\n");
      std::fprintf(fp, "\tbasic MUF  = % 5.3lf (MHz)\n", path.md_e[i].bmuf);
      std::fprintf(fp, "\t10%% MUF    = % 5.3lf (MHz)\n", path.md_e[i].muf10);
      std::fprintf(fp, "\t50%% MUF    = % 5.3lf (MHz)\n", path.md_e[i].muf50);
      std::fprintf(fp, "\t90%% MUF    = % 5.3lf (MHz)\n", path.md_e[i].muf90);
      std::fprintf(fp, "\tOPMUF      = % 5.3lf (MHz)\n", path.md_e[i].opmuf);
      std::fprintf(fp, "\t10%% OPMUF  = % 5.3lf (MHz)\n", path.md_e[i].opmuf10);
      std::fprintf(fp, "\t90%% OPMUF  = % 5.3lf (MHz)\n", path.md_e[i].opmuf90);
      std::fprintf(fp, "\tFprob        = % 5.3lf (%%)\n", path.md_e[i].fprob);
      std::fprintf(fp, "\tLower decile = % 5.3lf\n", path.md_e[i].deltal);
      std::fprintf(fp, "\tUpper decile = % 5.3lf\n", path.md_e[i].deltau);
      std::fprintf(fp, "\tBasic Loss (< 7000 km)    = % 5.3lf (dB)\n",
                   path.md_e[i].lb);
      std::fprintf(fp, "\tMedian Field Strength     = % 5.3lf (dB(1 uV/m))\n",
                   path.md_e[i].ew);
      std::fprintf(fp, "\tReceiver Power            = % 5.3lf (dBW)\n",
                   path.md_e[i].prw);
      std::fprintf(fp, "\tDelay                     = % 5.3lf (mS)\n",
                   path.md_e[i].tau * 1000.0);
      std::fprintf(fp, "\tElevation angle   = % 5.3lf (degs)\n",
                   path.md_e[i].ele * kRadToDeg);
      std::fprintf(fp, "\tReflection height = % 5.3lf (km)\n", path.md_e[i].hr);
      std::fprintf(fp, "\tReceiver Gain = % 5.3lf (dBi)\n", path.md_e[i].grw);
    }
  }

  // *************************** Print out the Control Points
  // ******************************** Set the offset for the display of the
  // control point title
  cpk = 0;
  if (path.distance > 9000) {
    cpk = 5;
  }
  for (i = 0; i < 5; i++) {
    std::fprintf(
        fp, "**********************************************************\n");
    std::fprintf(fp, "*          %s - %s       *\n", cpt[i + cpk], cp[i + cpk]);
    std::fprintf(
        fp, "**********************************************************\n");
    std::fprintf(fp, "\tLatitude\t=\t% 5.3lf\t(% 5.3lf)\t[%d %d %d]\n",
                 path.cp[i].l.lat, path.cp[i].l.lat * kRadToDeg,
                 Degrees(path.cp[i].l.lat * kRadToDeg),
                 Minutes(path.cp[i].l.lat * kRadToDeg),
                 Seconds(path.cp[i].l.lat * kRadToDeg));
    std::fprintf(fp, "\tLongitude\t=\t% 5.3lf\t(% 5.3lf)\t[%d %d %d]\n",
                 path.cp[i].l.lng, path.cp[i].l.lng * kRadToDeg,
                 Degrees(path.cp[i].l.lng * kRadToDeg),
                 Minutes(path.cp[i].l.lng * kRadToDeg),
                 Seconds(path.cp[i].l.lng * kRadToDeg));
    std::fprintf(fp, "\tdistance = % 5.3lf\n", path.cp[i].distance);
    std::fprintf(fp, "\tMagnetic dip (100 km)  = % 5.3lf (deg)\n",
                 path.cp[i].dip[kHr100Km] * kRadToDeg);
    std::fprintf(fp, "\tGyrofrequency (100 km) = % 5.3lf (MHz)\n",
                 path.cp[i].fh[kHr100Km]);
    std::fprintf(fp, "\tMagnetic dip (300 km)  = % 5.3lf (deg)\n",
                 path.cp[i].dip[kHr300Km] * kRadToDeg);
    std::fprintf(fp, "\tGyrofrequency (300 km) = % 5.3lf (MHz)\n",
                 path.cp[i].fh[kHr300Km]);
    std::fprintf(fp, "\tM(3000)F2 = % 5.3lf\n", path.cp[i].m3kf2);
    std::fprintf(fp, "\tfoE   = % 5.3lf (MHz)\n", path.cp[i].foe);
    std::fprintf(fp, "\tfoF2  = % 5.3lf (MHz)\n", path.cp[i].fof2);
    // The reflection height is calculated at the mid path point so print it
    if (i == kMp)
      std::fprintf(fp, "\treflection height  = % 5.3lf (km)\n", path.cp[i].hr);
    std::fprintf(fp, "\tsolar zenith angle = % 5.3lf (deg)\n",
                 path.cp[i].sun.sza * kRadToDeg);
    std::fprintf(fp, "\tsolar declination  = % 5.3lf (deg)\n",
                 path.cp[i].sun.decl * kRadToDeg);
    std::fprintf(fp, "\tsolar hour angle   = % 5.3lf (deg)\n",
                 path.cp[i].sun.ha * kRadToDeg);
    std::fprintf(fp, "\tequation of time   = % 5.3lf (minutes)\n",
                 path.cp[i].sun.eot);
    // Determine the tz of the control point
    tz = static_cast<int>(path.cp[i].l.lng / (15.0 * kDegToRad));
    ltime = std::fmod(path.cp[i].sun.lsr + tz, 24);
    std::fprintf(fp,
                 "\tlocal sunrise      = % 02d:%02d (UTC) % 02d:%02d (Local)\n",
                 Hours(path.cp[i].sun.lsr), TimeMinutes(path.cp[i].sun.lsr),
                 Hours(ltime), TimeMinutes(ltime));
    ltime = std::fmod(path.cp[i].sun.lsn + tz, 24);
    std::fprintf(fp,
                 "\tlocal solar noon   = % 02d:%02d (UTC) % 02d:%02d (Local)\n",
                 Hours(path.cp[i].sun.lsn), TimeMinutes(path.cp[i].sun.lsn),
                 Hours(ltime), TimeMinutes(ltime));
    ltime = std::fmod(path.cp[i].sun.lss + tz, 24);
    std::fprintf(fp,
                 "\tlocal sunset       = % 02d:%02d (UTC) % 02d:%02d (Local)\n",
                 Hours(path.cp[i].sun.lss), TimeMinutes(path.cp[i].sun.lss),
                 Hours(ltime), TimeMinutes(ltime));
    ltime = std::fmod(path.cp[i].ltime + tz, 24);
    std::fprintf(fp,
                 "\tlocal time         = % 02d:%02d (UTC) % 02d:%02d (Local)\n",
                 Hours(path.cp[i].ltime), TimeMinutes(path.cp[i].ltime),
                 Hours(ltime), TimeMinutes(ltime));
  }

  std::fprintf(fp,
               "**********************************************************\n");
  std::fprintf(fp,
               "*               End DumpPathData()                       *\n");
  std::fprintf(fp,
               "**********************************************************\n");

  return;
}

int Degrees(double coord) {  // Returns the degrees of coordinates
  return static_cast<int>(coord);
}

int Minutes(double coord) {  // Returns the minutes of coordinates
  return std::abs(static_cast<int>((coord - static_cast<int>(coord)) * 60.0));
}

int Seconds(double coord) {  // Returns the seconds of coordinates
  return std::abs(static_cast<int>(
      (((coord - static_cast<int>(coord)) * 60.0) -
       static_cast<int>((coord - static_cast<int>(coord)) * 60.0)) *
      60.0));
}

int Hours(double time) { return static_cast<int>(time) % 24; }

int TimeMinutes(double time) {
  return std::abs(static_cast<int>((time - static_cast<int>(time)) * 60.0));
}

void PrintITUHeader(std::FILE* fp, char* time, const char* p533_ver,
                    const char* p372_ver) {
  std::fprintf(fp,
               "---------------------------------------------------------------"
               "------------\n");
  std::fprintf(fp,
               " International Telecommunications Union - Radiocommunication "
               "Sector (ITU-R)\n");
  std::fprintf(fp, "     ITURHFProp         Ver %s (%s)\n", p533_ver, __DATE__);
  std::fprintf(fp, "     HF Model (P533)    Ver %s\n", p533_ver);
  // If the output is going to stderr then P533() has not run yet so the P372
  // library has not loaded so we do not know the P372 library version or
  // compile time yet. If the P372Version null than don't print it out
  if (std::strcmp(p372_ver, "")) {
    std::fprintf(fp, "     Noise Model (P372) Ver %s\n", p372_ver);
  }
  std::fprintf(fp, "     Analysis Prepared  %s\n", time);
  std::fprintf(fp,
               "---------------------------------------------------------------"
               "------------\n");
  std::fprintf(fp, "\n");
}
