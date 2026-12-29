# Changelog

## 14.3-yt1gs.5

- Added [heliohop-shell](docs/shell.md), which gives the predictions of HelioHop in a terminal,
  without a window. You can type commands or use it in scripts.
- HelioHop shows the Sun and the Moon on all maps, where they are overhead. The Moon has its
  phase.
- HelioHop has a calendar for the date. The start and the stop of the animation now have
  a date too, so it can go through days, months or a year, with steps up to 1 day. These and
  the speed are now in the settings, under Date and Sun.
- HelioHop can show the local time of the computer instead of UTC.
- HelioHop gets the sunspot numbers from NOAA, for past months and predicted up to 2030,
  and shows the solar flux and the A and Kp indices. You can still enter your own number.
- HelioHop: the chart of the frequency and the hour names its axes, the three MUF lines and
  the chosen frequency. Each MUF line has its own style.
- HelioHop: the names of the layers are above the vertical profile, not on it.
- HelioHop: the map and the vertical profile no longer show old results when the file of an
  antenna can't be read. A wrong frequency in the settings now gets a message.

## 14.3-yt1gs.4

- The window program is now called HelioHop, and has a new icon. It was ITURHFPropGUI. It
  keeps your settings, and shows a splash screen for 3 seconds at the start.
- The command line programs have new names too: ITURHFProp is now `heliohop-cli`, and
  ITURNoise is `heliohop-noise`. Change them in your scripts. The options, input files
  and reports are the same.
- The packages are called HelioHop too. The Windows installer doesn't remove ITURHFProp:
  uninstall that one yourself. The `.deb` replaces it.
- Paths longer than 7000 km are calculated much faster, with the same results. The maps of
  HelioHop take about a thirteenth of the time. The magnetic field, the place on the
  ionospheric maps and the position of the Sun are no longer calculated again for every
  hour when they don't change.
- HelioHop: the F2 layer on the vertical profile no longer looks too thick where its peak
  is above 350 km, for example near the magnetic equator. The predictions are the same.

## 14.3-yt1gs.3

- ITURHFPropGUI: added the ground below each antenna: poor, average, good, sea water,
  or from ITU's map of ground conductivities. The program can download or import that
  map, but doesn't contain it. Average ground gives the same results as before.
- ITURHFPropGUI: the colours on the map now match the colour scale at night too, and
  the colours of FT8, CW, RTTY and SSB are easier to tell apart.
- ITURHFPropGUI: added a vertical profile of the ionosphere, with the hops of each
  frequency, to the receiver or to any other place. The layers D, E1, E2, F1 and F2 have
  their own colours, and merge into E and F by night.
- ITURHFPropGUI: click the bands that you want, or add any frequencies. The Bands window
  and the vertical profile show only those.
- ITURHFPropGUI: a bar for the time and the animation, with steps from 1 minute to 1 hour
  and any part of the day. All maps are calculated before the animation starts, with the
  progress on the map. The settings and the menus have a new, simpler order.
- ITURHFPropGUI: added two azimuthal projections of the map, around the transmitter.
- ITURHFPropGUI: the map stays in its place when there is no prediction, and the program
  says what is missing.

## 14.3-yt1gs.2

- Added [ITURHFPropGUI](docs/gui.md), a program with a map, charts and tables. It is
  optional: configure with `-DITURHFPROP_GUI=ON`.
- Added packages for Windows (installer and portable `.zip`) and Linux (`.deb` and
  `.tar.gz`), built on GitHub.
- Fixed a read outside the antenna pattern, when the angle of a very long hop was
  just below the horizon. Such angles now use the gain at 0 degrees.

## 14.3-yt1gs.1

This is a version of the YT1GS fork, based on ITU-R 14.3. It isn't an ITU release.
The P372 library keeps the version 14.3, because the noise model hasn't changed.

- **Corrected the time used in the predictions. The results differ from 14.3:**
  - The position of the Sun was calculated for one hour before the requested hour.
    This changes foE, the absorption and the E layer modes, and so the signal and
    reliability, on paths up to 9000 km. Longer paths already allowed for it.
  - The within-the-month MUF variation (P.1239 Tables 2 and 3) and the equatorial
    scatter time factor used UTC instead of local time.
  - The auroral and other losses (P.533 Table 2) used the wrong column when the
    local time was still on the previous day.
  - The operational MUF used the night ratio in the daytime when sunset was after
    midnight UTC.
- Compared the predictions with VOACAP for 100 cities. See
  [Comparison with VOACAP](docs/comparison.md).
- Fixed the name of an antenna file in the `itu_old22012020` sample, which stopped
  it from running on Linux.
- Converted the C code to C++17.
- P533 and P372 are now static libraries. The DLLs and their `__stdcall`
  interface are gone. See [Library](docs/library.md#moving-from-the-c-dlls).
- The code follows the Google C++ and Python style guides, so public names have
  changed.
- CMake replaces the Makefiles and Visual Studio projects.
- Moved the source code to `src` and `include`, with one copy of each header.
- ITURNoise now also builds and runs on Linux.
- Fixed a crash when the input file has no valid frequency.
- Fixed error messages that could show a random hour.
- Rewrote the documentation.

## 14.3

- Corrected the atmospheric noise of the ITURNoise figures. Harvey Berger found
  the error in the way the coefficient files were used.
- Corrected the use of the time blocks in the atmospheric noise calculation.
- ITURNoise no longer writes SigmaDu twice to the CSV files for the figures.
- Added V_d and sigma_V_d to the atmospheric noise routine.
- Added 64-bit Windows files.
- Corrected the Linux build.
- Fixed issue #17, reported by lzhengp1986.

## 14.1 and 14.2

Special thanks from WP 3L to James Watson for the work on Linux support and HF
antenna patterns.

- Edited Rec P.533-14 Eqn (9) and (10) now F_prob range 0 < F_prob <= 1
- Changed default SNRXX to 99
- Fixed a typo in the P1239 file. '132.' should be '1.32'.
- Added the -c and -t options to the help message.
- Fixed bug with a misplaced return statement that was causing failures when
  using isotropic antennas.
- Applied the max gain value figure to the Type 14 antennas as well. In most
  cases this won't be required as it tends to be 0.0.
- Added the Max gain value to the relative gains to make the const17 type of
  antenna work properly.
- Added a note about the csv option to the man page.
- Added link to RFC4180.
- Added supports for type 11 antennas and checks the antenna type by opening the
  file and passing a file pointer before calling the appropriate file parser.
- Added Antenna Type 14 Support
- Modified the transmit antenna to accept the n14/N14 names.
- Updated to reflect the use of N14/n14 to denote type 14 antennas.
- Changed Type 14 Antenna File Extension to .n14/.N14 NEC2 uses the file
  extension 'N14' to denote type 14 antennas. It seems best to use this existing
  (albeit informal) standard than to try and impose a new standard on users.
- Read the frequency from the file instead of the loop counter as this may be
  better if we start to handle files that don't comprise 30 ordered frequency
  blocks.
- Used the variable freqn when calling AllocateAntennaMemory() as this may be
  clearer.
- Now accepts Upper and Lower Case Suffixes
- Type 14 antennas may be called up with either t14 or T14 file suffixes.
- Changed Antenna.numFreqs to Antenna.freqn to align better with existing
  variable names.
- Removed the redundant 'bearing' arg from the ReadType14() call.
- Removed a number of debug print statements that we added to assist debugging
  Type 14 antennas.
- Added support for multiple frequency patterns and type 14 antennas.
- Removed the relative filepath spec from the libp372 so that we load it from
  the lib dir.
- Added install-data target to copy the data files to
  /usr/local/share/p533/data.
- Rebase the new architecture for ITURHFProp.
- The noise method P.372 is now independently callable from ITURHFProp.
- AntennaGain() and AntennaGain08() require a direction to determine the
  bearing. Although for an isotropic rx/tx antenna this is irrelevant when using
  a real antenna pattern the direction must be used to determine the gain. For
  both programs the direction has now been included as an input
- Corrected wrap around error of the bearing in AntennaGain()
- When a T13 antenna file is read there is an \n at the end of the line that
  adds a line feed to the output. Removed
- Added UNDOCUMENTED option "-t" to the command line to suppress all output save
  the CSV table
- Corrected missing trailer from one line analysis output.
- Fixed Antenna file input problem

## 13.6

This release covers all changes identified up to August 2016.

- New error numbers.
- The `Path.Relr` setting is no longer used or recognised.
- New setting `Path.SNRXXp`, the percentage of days for the signal-to-noise ratio.
- Renamed `P1239-2 Decile Factors.txt` to `P1239-3 Decile Factors.txt`.
