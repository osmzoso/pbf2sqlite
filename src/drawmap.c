/**
 * \file drawmap.c
 * \brief Contains functions for drawing a map
 */

/**
 * \brief Calculates the size of a square world map in pixels for a given zoom level (tile: 256x256 pixel)
 */
int64_t size_world_map(const int zoomlevel){
  int64_t tiles = (int64_t)1 << zoomlevel;
  int64_t world_size = tiles * 256;
  return world_size;
}

/**
 * \brief Converts spherical coordinates into planar coordinates
 */
void spherical_to_mercator(const Matrix *P_sphere, Matrix *P_mercator){
  const double r = 6378137.0;
  double lon = matrix_get(P_sphere, 0, 0);
  double lat = matrix_get(P_sphere, 0, 1);
  matrix_set_point_2d(P_mercator,
   r * radians(lon),
   r * log(tan(M_PI / 4 + radians(lat) / 2))
  );
}

/**
 * \brief Converts planar coordinates into spherical coordinates
 */
void mercator_to_spherical(const Matrix *P_mercator, Matrix *P_sphere){
  const double r = 6378137.0;
  double x = matrix_get(P_mercator, 0, 0);
  double y = matrix_get(P_mercator, 0, 1);
  matrix_set_point_2d(P_sphere,
   degrees(x / r),
   degrees(2 * atan(exp(y / r)) - M_PI / 2.0)
  );
}

/**
 * Test
 */
void test_spherical_to_mercator(const Matrix *P_sphere, Matrix *P_mercator){
  spherical_to_mercator(P_sphere, P_mercator);
  printf(" lon: %13.8f lat: %13.8f  ->  x: %19.9f  y: %19.9f\n",
   matrix_get(P_sphere,   0, 0), matrix_get(P_sphere,   0, 1),
   matrix_get(P_mercator, 0, 0), matrix_get(P_mercator, 0, 1)
  );
}

void test_mercator_to_spherical(const Matrix *P_mercator, Matrix *P_sphere){
  mercator_to_spherical(P_mercator, P_sphere);
  printf(" x: %19.9f y: %19.9f  ->  lon: %13.8f  lat: %13.8f\n",
   matrix_get(P_mercator, 0, 0), matrix_get(P_mercator, 0, 1),
   matrix_get(P_sphere,   0, 0), matrix_get(P_sphere,   0, 1)
  );
}

void test_proj(){
  Matrix* P_sphere = matrix_point_2d(0, 0);
  Matrix* P_mercator = matrix_point_2d(0, 0);
  printf("Test spherical_to_mercator():\n");
  matrix_set_point_2d(P_sphere, 180.0, 85.05112878);
  test_spherical_to_mercator(P_sphere, P_mercator);
  matrix_set_point_2d(P_sphere, -180.0, -85.05112878);
  test_spherical_to_mercator(P_sphere, P_mercator);
  matrix_set_point_2d(P_sphere, 0, 0);
  test_spherical_to_mercator(P_sphere, P_mercator);
  printf("Test mercator_to_spherical():\n");
  matrix_set_point_2d(P_mercator, 20037508.343, 20037508.343);
  test_mercator_to_spherical(P_mercator, P_sphere);
  matrix_set_point_2d(P_mercator, -20037508.343, -20037508.343);
  test_mercator_to_spherical(P_mercator, P_sphere);
  matrix_set_point_2d(P_mercator, 0, 0);
  test_mercator_to_spherical(P_mercator, P_sphere);
  matrix_free(P_sphere);
  matrix_free(P_mercator);
}

/**
 * \brief Creates a map. The output format is SVG.
 */
void command_map(
  sqlite3 *db,
  const double lon_map_center,
  const double lat_map_center,
  const int zoomlevel,
  const int width,
  const int height,
  const char *svg_file
){
  Matrix *T, *S, *T_mercator_to_world, *T_world_to_mercator, *T_world_to_picture, *T_mercator_to_picture;
  Matrix *P_sphere, *P_mercator, *P_world;
  double webmercator, tx, ty, sx, sy;
  double x, y;
  double x1, y1, x2, y2;          /* Boundingbox world */
  double lon1, lat1, lon2, lat2;  /* Boundingbox spherical */
  bool bOriginTopLeft = false;    /**< Flag Origin is top left */
  /* Determine the size of the world map */
  double world_size = (double) size_world_map(zoomlevel);
  /* Create transformation matrix mercator to world */
  webmercator = 20037508.342789244;
  tx = webmercator;                           /* 1. Translate coordinates to avoid negative numbers */
  ty = webmercator;
  T = matrix_translation_2d(tx, ty);
  sx = (world_size - 1) / (2 * webmercator);  /* 2. Scale webmercator to world coordinates */
  sy = (world_size - 1) / (2 * webmercator);
  S = matrix_scaling_2d(sx, sy);
  T_mercator_to_world = matrix_multiply_alloc(T, S);
  matrix_free(T);
  matrix_free(S);
  /* Calculate boundingbox world x1,y1,x2,y2 */
  P_sphere = matrix_point_2d(0, 0);
  P_mercator = matrix_point_2d(0, 0);
  P_world = matrix_point_2d(0, 0);
  matrix_set_point_2d(P_sphere, lon_map_center, lat_map_center);
  spherical_to_mercator(P_sphere, P_mercator);
  transform_point_2d(P_mercator, T_mercator_to_world, P_world);
  x = matrix_get(P_world, 0, 0);
  y = matrix_get(P_world, 0, 1);
  x1 = x - ((double)width / 2);
  y1 = y - ((double)height / 2);
  x2 = x + ((double)width / 2);
  y2 = y + ((double)height / 2);
  /* Create transformation matrix world to mercator */
  tx = -1 * world_size / 2;                   /* 1. Translate coordinates to get negative numbers */
  ty = -1 * world_size / 2;
  T = matrix_translation_2d(tx, ty);
  sx = (2 * webmercator) / (world_size - 1);  /* 2. Scale world to webmercator coordinates */
  sy = (2 * webmercator) / (world_size - 1);
  S = matrix_scaling_2d(sx, sy);
  T_world_to_mercator = matrix_multiply_alloc(T, S);
  matrix_free(T);
  matrix_free(S);
  /* Calculate boundingbox spherical lon1,lat1,lon2,lat2 */
  matrix_set_point_2d(P_world, x1, y1);
  transform_point_2d(P_world, T_world_to_mercator, P_mercator);
  mercator_to_spherical(P_mercator, P_sphere);
  lon1 = matrix_get(P_sphere, 0, 0);
  lat1 = matrix_get(P_sphere, 0, 1);
  matrix_set_point_2d(P_world, x2, y2);
  transform_point_2d(P_world, T_world_to_mercator, P_mercator);
  mercator_to_spherical(P_mercator, P_sphere);
  lon2 = matrix_get(P_sphere, 0, 0);
  lat2 = matrix_get(P_sphere, 0, 1);
  matrix_free(P_sphere);
  matrix_free(P_mercator);
  matrix_free(P_world);
  /* Create transformation matrix world to picture */
  bOriginTopLeft = true;                      /* Set true if origin (0,0) is top left */
  sx = 1;                                     /* 1. Scale (no change in magnitude; relevant only due to the sign) */
  sy = 1;
  if( bOriginTopLeft ){
    sy = sy * -1;
  }
  S = matrix_scaling_2d(sx, sy);
  tx = -1 * ((double)width * x1) / (x2 - x1); /* 2. Translate to the origin */
  ty = -1 * ((double)height * y1) / (y2 - y1);
  if( bOriginTopLeft ){
    ty = (((double)height * y1) / (y2 - y1)) + height;
  }
  T = matrix_translation_2d(tx, ty);
  T_world_to_picture = matrix_multiply_alloc(S, T);
  matrix_free(S);
  matrix_free(T);
  /* Create transformation matrix mercator to picture */
  T_mercator_to_picture = matrix_multiply_alloc(T_mercator_to_world, T_world_to_picture);

  /* Test */
  if( bVerbose ){
    /* test_proj(); */
    printf("lon lat zoomlevel width height  : %f %f %d %d %d\n",
      lon_map_center, lat_map_center, zoomlevel, width, height);
    printf("svg_file                        : %s\n", svg_file);
    printf("world_size                      : %.9f\n", world_size);
    matrix_display(T_mercator_to_world, "T_mercator_to_world");
    matrix_display(T_world_to_mercator, "T_world_to_mercator");
    matrix_display(T_world_to_picture, "T_world_to_picture");
    matrix_display(T_mercator_to_picture, "T_mercator_to_picture");
    printf("x1 y1 x2 y2         : %.9f %.9f %.9f %.9f (boundingbox world)\n", x1, y1, x2, y2);
    printf("lon1 lat1 lon2 lat2 : %.9f %.9f %.9f %.9f (boundingbox spherical)\n", lon1, lat1, lon2, lat2);
  }

  /* Create SVG file */
  FILE *svg;
  svg = fopen(svg_file, "w");
  if( svg==NULL ) abort_msg("Error opening file");
  fprintf(svg, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\">\n", width, height);
  char *stroke = "#ff0000";
  int stroke_width = 18;
  char *stroke_linecap = "round";
  fprintf(svg, "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"%s\" "
               "stroke-width=\"%d\" stroke-linecap=\"%s\"/>\n",
                20, 20, 300, 300, stroke, stroke_width, stroke_linecap);
  fprintf(svg, "</svg>\n");
  if( fclose(svg)!=0 ) abort_msg("Error closing file");

  /* free all */
  matrix_free(T_mercator_to_world);
  matrix_free(T_world_to_mercator);
  matrix_free(T_world_to_picture);
  matrix_free(T_mercator_to_picture);
}
