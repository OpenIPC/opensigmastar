#ifndef GDL_HOMOGRAPHY_H
#define GDL_HOMOGRAPHY_H

#include <vector>

#include "ezsift.h"

/* Finds the 3 x 3 matrix h that maps point 1 (column, row) of the pairs to point 2.
   Returns the number of pairs that fit; h keeps its content if none does. */
int gdl_find_homography(const std::vector<ezsift::MatchPair> &pairs, double *h);

#endif
