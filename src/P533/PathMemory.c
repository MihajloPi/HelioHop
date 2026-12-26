#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Local includes
#include "Common.h"
#include "P533.h"
// End local includes

// Dimensions of the ionospheric maps foF2 and M(3000)F2
#define MAP_HRS		24	// Hours
#define MAP_LNG		241	// Longitudes at 1.5 degree increments
#define MAP_LAT		121	// Latitudes at 1.5 degree increments
#define MAP_SSN		2	// SSN (12-month smoothed sun spot numbers) high and low

// Dimensions of the foF2 variability array
#define VAR_SEASON	3	// 1) WINTER 2) EQUINOX 3) SUMMER
#define VAR_HRS		24	// Hours
#define VAR_LAT		19	// Latitudes 0 to 90 by 5 degrees
#define VAR_SSN		3	// 1) R12 < 50 2) 50 <= R12 <= 100 3) R12 > 100
#define VAR_DECILE	2	// 1) lower 2) upper

#define ANT_AZIMUTHS	360	// Azimuths in every antenna pattern

/*
 * FreeArray() and AllocateArray() handle arrays of pointers to arrays, n levels deep. dim holds the
 * size of each level and size is the size of one element in the last level.
 */
static void FreeArray(void *array, const int *dim, int n) {
	int i;

	if(array == NULL) return;
	if(n > 1) {
		for(i=0; i<dim[0]; i++) FreeArray(((void **)array)[i], dim+1, n-1);
	}
	free(array);
}

static void *AllocateArray(const int *dim, int n, size_t size) {
	void **array;
	int i;

	if(n == 1) return calloc(dim[0], size);

	array = (void **) calloc(dim[0], sizeof(void *));
	if(array == NULL) return NULL;
	for(i=0; i<dim[0]; i++) {
		array[i] = AllocateArray(dim+1, n-1, size);
		if(array[i] == NULL) {
			FreeArray(array, dim, n);
			return NULL;
		}
	}
	return array;
}

static const int mapDim[4] = {MAP_HRS, MAP_LNG, MAP_LAT, MAP_SSN};
static const int varDim[5] = {VAR_SEASON, VAR_HRS, VAR_LAT, VAR_SSN, VAR_DECILE};

/*
 * Allocates the Antenna structure (Part of the PathData struct).  This
 * function is called when the antenna types have been defined which in
 * turn define the dimensions of the required data structure.
 */
P533_API int AllocateAntennaMemory(struct Antenna *ant, int freqn, int azin, int elen) {
	const int dim[3] = {freqn, azin, elen};

	ant->freqn = freqn;
	ant->freqs = (double *) malloc(freqn * sizeof(double));
	ant->pattern = (double ***) AllocateArray(dim, 3, sizeof(double));
	if((ant->freqs == NULL) || (ant->pattern == NULL)) return RTN_ERRALLOCATEANT;

	return RTN_ALLOCATEP533OK;
}

static void FreeAntennaMemory(struct Antenna *ant) {
	const int dim[3] = {ant->freqn, ANT_AZIMUTHS, 1};	// The last level needs no size to be freed

	FreeArray(ant->pattern, dim, 3);
	free(ant->freqs);
}


P533_API int AllocatePathMemory(struct PathData *path) {
	/*
	  AllocatePathMemory() - Allocates the memory necessary for the path structure. The data must be read
			into these structures elsewhere.

	 		INPUT
	 			struct PathData *path

	 		OUTPUT
	 			path->foF2
	 			path->M3kF2
	 			path->foF2var
	 			path->noiseP

	 		SUBROUTINES
	 			AllocateNoiseMemory() (P372)
	 */

	/*
	 * The TX and RX antenna arrays are allocated when parsing the input files (e.g. ReadType13) as the
	 * array size varies with the antenna type and the number of frequencies for which pattern data is
	 * available. The arrays are free'd in FreePathMemory.
	 */
	path->A_tx.pattern = NULL;
	path->A_tx.freqs = NULL;
	path->A_tx.freqn = 0;
	path->A_rx.pattern = NULL;
	path->A_rx.freqs = NULL;
	path->A_rx.freqn = 0;

	path->foF2 = (float ****) AllocateArray(mapDim, 4, sizeof(float));
	if(path->foF2 == NULL) return RTN_ERRALLOCATEFOF2;

	path->M3kF2 = (float ****) AllocateArray(mapDim, 4, sizeof(float));
	if(path->M3kF2 == NULL) return RTN_ERRALLOCATEM3KF2;

	path->foF2var = (double *****) AllocateArray(varDim, 5, sizeof(double));
	if(path->foF2var == NULL) return RTN_ERRALLOCATEFOF2VAR;

	if(AllocateNoiseMemory(&path->noiseP) != RTN_ALLOCATEP372OK) return RTN_ERRALLOCATENOISE;

	return RTN_ALLOCATEP533OK;
}


P533_API int FreePathMemory(struct PathData *path) {
	/*
	 	FreePathMemory() - Frees the memory that was dynamically allocated for the structure PathData path

	 		INPUT
	 			struct PathData *path

	 		OUTPUT
	 			None

	 		SUBROUTINES
	 			FreeNoiseMemory() (P372)
	 */

	int retval;

	FreeArray(path->foF2, mapDim, 4);
	FreeArray(path->M3kF2, mapDim, 4);
	FreeArray(path->foF2var, varDim, 5);

	FreeAntennaMemory(&path->A_tx);
	FreeAntennaMemory(&path->A_rx);

	retval = FreeNoiseMemory(&path->noiseP);
	if(retval != RTN_NOISEFREED) return retval;

	return RTN_PATHFREED;
}
