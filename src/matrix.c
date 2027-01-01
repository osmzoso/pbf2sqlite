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
 * \brief Init matrix with defined values from an array
 * Warning: Memory error – array length is not checked!
 */
Matrix* matrix_init(int rows, int cols, const double values[]){
  Matrix *m = matrix_malloc(rows, cols);
  for(int i=0; i<rows*cols; i++){
    m->data[i] = values[i];
  }
  return m;
}

/**
 * \brief Init matrix with zeros
 */
Matrix* matrix_zeros(int rows, int cols){
  Matrix *m = matrix_malloc(rows, cols);
  for(int i=0; i<rows*cols; i++) m->data[i] = 0;
  return m;
}

/**
 * \brief Init matrix with ones
 */
Matrix* matrix_ones(int rows, int cols){
  Matrix *m = matrix_malloc(rows, cols);
  for(int i=0; i<rows*cols; i++) m->data[i] = 1;
  return m;
}

/**
 * \brief Init identity matrix
 */
Matrix* matrix_identity(int dim){
  Matrix *m = matrix_malloc(dim, dim);
  for(int i=0; i<dim; i++){
    for(int j=0; j<dim; j++){
      if( i==j ){
        m->data[i + j*dim] = 1;
      }else{
        m->data[i + j*dim] = 0;
      }
    }
  }
  return m;
}

/**
 * \brief Set value in a given matrix
 */
void matrix_set(Matrix *m, int row, int col, double value){
  if( row<m->rows && col<m->cols ){
    m->data[col + (row * m->cols)] = value;
  }else{
    fprintf(stderr, "Error: Element in a matrix set outside the permissible limits\n");
    exit(1);
  }
}

/**
 * \brief Get element of the matrix
 */
double matrix_get(const Matrix *m, int row, int col){
  if( row<m->rows && col<m->cols ){
    return m->data[col + (row * m->cols)];
  }else{
    fprintf(stderr, "Error: Accessing an element in a matrix outside the permitted bounds\n");
    exit(1);
  }
}

/**
 * \brief Free the memory of the matrix
 */
void matrix_free(Matrix *m){
  free(m->data);
  free(m);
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

/**
 * \brief Matrix multiplication A ⋅ B. Allocate memory for the result matrix C.
 * \return Result matrix C
 */
Matrix* matrix_multiply_alloc(const Matrix *a, const Matrix *b){
  /* first check dimensions */
  if(a->cols != b->rows){
    fprintf(stderr, "matrix multiply: a->cols != b->rows, shapes not aligned\n");
    exit(1);
  }
  /* create result matrix */
  Matrix *c = matrix_malloc(a->rows, b->cols);
  /* Multiply */
  for(int i = 0; i < a->rows; i++){
    for(int j = 0; j < b->cols; j++){
      double tmp = 0;
      for(int k = 0; k < a->cols; k++){
        tmp += a->data[i * a->cols + k] * b->data[k * b->cols + j];
      }
      matrix_set(c, i, j, tmp);
    }
  }
  return c;
}

/**
 * \brief Allocate memory for the result matrix of a matrix multiplication A ⋅ B
 * \return Empty result matrix C
 */
Matrix* matrix_malloc_multiply(const Matrix *a, const Matrix *b){
  /* first check dimensions */
  if(a->cols != b->rows){
    fprintf(stderr, "matrix multiply: a->cols != b->rows, shapes not aligned\n");
    exit(1);
  }
  /* create result matrix */
  Matrix *c = matrix_malloc(a->rows, b->cols);
  return c;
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
 * \brief Returns a scaling matrix for 2D point transformation
 */
Matrix* matrix_scaling_2d(double sx, double sy){
  Matrix *m = matrix_identity(3);
  matrix_set(m, 0, 0, sx);
  matrix_set(m, 1, 1, sy);
  return m;
}

/**
 * \brief Returns a translation matrix for 2D point transformation
 */
Matrix* matrix_translation_2d(double tx, double ty){
  Matrix *m = matrix_identity(3);
  matrix_set(m, 2, 0, tx);
  matrix_set(m, 2, 1, ty);
  return m;
}

/**
 * \brief Returns a matrix for a 2D point
 */
Matrix* matrix_point_2d(const double x, const double y){
  Matrix* p = matrix_malloc(1, 3);
  p->data[0] = x;
  p->data[1] = y;
  p->data[2] = 1;
  return p;
}

/**
 * \brief Set x,y values in a 2D point matrix (1 row, 3 cols)
 */
void matrix_set_point_2d(const Matrix *p, const double x, const double y){
  if( p->rows==1 && p->cols==3 ){
    p->data[0] = x;
    p->data[1] = y;
    p->data[2] = 1;
  }else{
    fprintf(stderr, "Error: Set matrix out of bounds\n");
    exit(1);
  }
}

/**
 * \brief Transform a 2D point (wrapper for the matrix multiplication P1 ⋅ T = P2)
 */
void transform_point_2d(const Matrix *P1, const Matrix *T, Matrix *P2){
  matrix_multiply(P1, T, P2);
}

