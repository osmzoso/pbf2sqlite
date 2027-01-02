/**
 * \file matrix.c
 * \brief Contains functions for matrix multiplication
 * Row-major: Rows are positioned directly one after another in memory
 * 0-based starting index (the first element at the top left is [0][0])
 */

/**
 * \brief Contains a matrix
 */
typedef struct {
  double *data;      /**< Array where the float numbers are stored */
  int rows;          /**< Number of rows in the matrix */
  int cols;          /**< Number of columns in the matrix */
} Matrix;

/**
 * \brief Allocate memory for a matrix
 */
Matrix* matrix_malloc(int rows, int cols){
  Matrix *m = (Matrix*) malloc(sizeof(Matrix));
  m->rows = rows;
  m->cols = cols;
  m->data = (double*) malloc(sizeof(double[rows][cols]));
  return m;
}

/**
 * \brief Allocate memory for the result matrix of a matrix multiplication A ⋅ B
 * \return Empty result matrix C
 */
Matrix* matrix_malloc_multiply(const Matrix *a, const Matrix *b){
  if( a->cols != b->rows ){
    fprintf(stderr, "matrix error: matrix multiply a->cols != b->rows, shapes not aligned\n");
    exit(1);
  }
  Matrix *c = matrix_malloc(a->rows, b->cols);
  return c;
}

/**
 * \brief Free the memory of the matrix
 */
void matrix_free(Matrix *m){
  free(m->data);
  free(m);
}

/**
 * \brief Set value in a given matrix
 */
void matrix_set(Matrix *m, int row, int col, double value){
  if( row>m->rows || col>m->cols ){
    fprintf(stderr, "matrix error: Setting a value outside the dimensions of the matrix\n");
    exit(1);
  }
  m->data[col + (row * m->cols)] = value;
}

/**
 * \brief Get element of the matrix
 */
double matrix_get(const Matrix *m, int row, int col){
  if( row>m->rows || col>m->cols ){
    fprintf(stderr, "matrix error: Reading a value outside the dimensions of the matrix\n");
    exit(1);
  }
  return m->data[col + (row * m->cols)];
}

/**
 * \brief Fill the matrix with a value
 */
void matrix_fill(Matrix *m, double value){
  for(int i=0; i<m->rows*m->cols; i++) m->data[i] = value;
}

/**
 * \brief Fill the matrix with values to obtain an identity matrix
 */
void matrix_identity(Matrix *m){
  if( m->rows != m->cols ){
    fprintf(stderr, "matrix error: For an identity matrix, the matrix must be square (rows=cols)\n");
    exit(1);
  }
  matrix_fill(m, 0);
  for(int i=0; i<m->rows; i++) matrix_set(m, i, i, 1);
}

/**
 * \brief Fill the matrix with values to obtain a scaling matrix for 2D point transformation
 */
void matrix_scale_2d(Matrix *m, double sx, double sy){
  if( m->rows!=3 || m->cols!=3 ){
    fprintf(stderr, "matrix error: For a 2D scaling matrix the rows and cols must be 3\n");
    exit(1);
  }
  matrix_identity(m);
  matrix_set(m, 0, 0, sx);
  matrix_set(m, 1, 1, sy);
}

/**
 * \brief Fill the matrix with values to obtain a translation matrix for 2D point transformation
 */
void matrix_translate_2d(Matrix *m, double tx, double ty){
  if( m->rows!=3 || m->cols!=3 ){
    fprintf(stderr, "matrix error: For a 2D translation matrix the rows and cols must be 3\n");
    exit(1);
  }
  matrix_identity(m);
  matrix_set(m, 2, 0, tx);
  matrix_set(m, 2, 1, ty);
}

/**
 * \brief Set x,y values in a 2D point matrix (1 row, 3 cols)
 */
void matrix_set_point_2d(Matrix *m, const double x, const double y){
  if( m->rows!=1 || m->cols!=3 ){
    fprintf(stderr, "matrix error: The size of a 2d point matrix must be 1 row and 3 cols\n");
    exit(1);
  }
  matrix_set(m, 0, 0, x);
  matrix_set(m, 0, 1, y);
  matrix_set(m, 0, 2, 1);
}

/**
 * \brief Matrix multiplication A ⋅ B. A suitable result matrix C must also be provided.
 */
void matrix_multiply(const Matrix *a, const Matrix *b, Matrix *c){
  for(int i = 0; i < a->rows; i++){
    for(int j = 0; j < b->cols; j++){
      double tmp = 0;
      for(int k = 0; k < a->cols; k++){
        tmp += a->data[i * a->cols + k] * b->data[k * b->cols + j];
      }
      matrix_set(c, i, j, tmp);
    }
  }
}

/**
 * \brief Display the matrix
 */
void matrix_display(Matrix *m, char *name){
  int i, j;
  printf("%s =\n", name);
  for(i = 0; i < m->rows; i++){
    printf(" |");
    for(j = 0; j < m->cols; j++){
      printf(" %.8e ", matrix_get(m, i, j));
    }
    printf("|\n");
  }
  /* printf("(%d rows, %d cols)\n", m->rows, m->cols); */
}
