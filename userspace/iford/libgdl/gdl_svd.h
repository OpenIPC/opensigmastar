#ifndef GDL_SVD_H
#define GDL_SVD_H

/* Singular value decomposition: a (rows x cols) becomes u, w the cols values, v is cols x cols */
int gdl_svd(double **a, int rows, int cols, double *w, double **v);

#endif
