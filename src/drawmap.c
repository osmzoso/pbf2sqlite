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
  Matrix *P_sphere, *P_mercator, *P_world, *P_picture;
  double webmercator, tx, ty, sx, sy;
  double x, y;
  double x1, y1, x2, y2;          /* Boundingbox world */
  double lon1, lat1, lon2, lat2;  /* Boundingbox spherical */
  bool bOriginTopLeft = false;    /**< Flag Origin is top left */
  sqlite3_stmt *stmt_ways, *stmt_way_nodes;
  FILE *svg;
  int64_t way_id;
  double lon, lat;
  int i;
  /* allocate memory */
  T = matrix_malloc(3, 3);
  S = matrix_malloc(3, 3);
  P_sphere = matrix_malloc(1, 3);
  P_mercator = matrix_malloc(1, 3);
  P_world = matrix_malloc(1, 3);
  P_picture = matrix_malloc(1, 3);
  /* Determine the size of the world map */
  double world_size = (double) size_world_map(zoomlevel);
  /* Create transformation matrix mercator to world */
  webmercator = 20037508.342789244;
  tx = webmercator;                           /* 1. Translate coordinates to avoid negative numbers */
  ty = webmercator;
  matrix_translate_2d(T, tx, ty);
  sx = (world_size - 1) / (2 * webmercator);  /* 2. Scale webmercator to world coordinates */
  sy = (world_size - 1) / (2 * webmercator);
  matrix_scale_2d(S, sx, sy);
  T_mercator_to_world = matrix_malloc_multiply(T, S);
  matrix_multiply(T, S, T_mercator_to_world);
  /* Calculate boundingbox world x1,y1,x2,y2 */
  matrix_set_point_2d(P_sphere, lon_map_center, lat_map_center);
  spherical_to_mercator(P_sphere, P_mercator);
  matrix_multiply(P_mercator, T_mercator_to_world, P_world);
  x = matrix_get(P_world, 0, 0);
  y = matrix_get(P_world, 0, 1);
  x1 = x - ((double)width / 2);
  y1 = y - ((double)height / 2);
  x2 = x + ((double)width / 2);
  y2 = y + ((double)height / 2);
  /* Create transformation matrix world to mercator */
  tx = -1 * world_size / 2;                   /* 1. Translate coordinates to get negative numbers */
  ty = -1 * world_size / 2;
  matrix_translate_2d(T, tx, ty);
  sx = (2 * webmercator) / (world_size - 1);  /* 2. Scale world to webmercator coordinates */
  sy = (2 * webmercator) / (world_size - 1);
  matrix_scale_2d(S, sx, sy);
  T_world_to_mercator = matrix_malloc_multiply(T, S);
  matrix_multiply(T, S, T_world_to_mercator);
  /* Calculate boundingbox spherical lon1,lat1,lon2,lat2 */
  matrix_set_point_2d(P_world, x1, y1);
  matrix_multiply(P_world, T_world_to_mercator, P_mercator);
  mercator_to_spherical(P_mercator, P_sphere);
  lon1 = matrix_get(P_sphere, 0, 0);
  lat1 = matrix_get(P_sphere, 0, 1);
  matrix_set_point_2d(P_world, x2, y2);
  matrix_multiply(P_world, T_world_to_mercator, P_mercator);
  mercator_to_spherical(P_mercator, P_sphere);
  lon2 = matrix_get(P_sphere, 0, 0);
  lat2 = matrix_get(P_sphere, 0, 1);
  /* Create transformation matrix world to picture */
  bOriginTopLeft = true;                      /* Set true if origin (0,0) is top left */
  sx = 1;                                     /* 1. Scale (no change in magnitude; relevant only due to the sign) */
  sy = 1;
  if( bOriginTopLeft ){
    sy = sy * -1;
  }
  matrix_scale_2d(S, sx, sy);
  tx = -1 * ((double)width * x1) / (x2 - x1); /* 2. Translate to the origin */
  ty = -1 * ((double)height * y1) / (y2 - y1);
  if( bOriginTopLeft ){
    ty = (((double)height * y1) / (y2 - y1)) + height;
  }
  matrix_translate_2d(T, tx, ty);
  T_world_to_picture = matrix_malloc_multiply(S, T);
  matrix_multiply(S, T, T_world_to_picture);
  /* Create transformation matrix mercator to picture */
  T_mercator_to_picture = matrix_malloc_multiply(T_mercator_to_world, T_world_to_picture);
  matrix_multiply(T_mercator_to_world, T_world_to_picture, T_mercator_to_picture);

  /* Test */
  if( bVerbose ){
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
  svg = fopen(svg_file, "w");
  if( svg==NULL ) abort_msg("Error opening file");
  fprintf(svg, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\">\n", width, height);
  /* Prepare the queries */
  rc = sqlite3_prepare_v2(db,
    " SELECT way_id"
    " FROM rtree_way"
    " WHERE max_lon>=?1 AND min_lon<=?2"
    "  AND  max_lat>=?3 AND min_lat<=?4", -1, &stmt_ways, NULL);
  if( rc!=SQLITE_OK ) abort_db_error(db, rc);
  rc = sqlite3_prepare_v2(db,
    " SELECT nodes.lon,nodes.lat"
    " FROM way_nodes"
    " LEFT JOIN nodes ON way_nodes.node_id=nodes.node_id"
    " WHERE way_nodes.way_id=?1"
    " ORDER BY way_nodes.node_order", -1, &stmt_way_nodes, NULL);
  if( rc!=SQLITE_OK ) abort_db_error(db, rc);
  /*  */
  sqlite3_bind_double(stmt_ways, 1, lon1);
  sqlite3_bind_double(stmt_ways, 2, lon2);
  sqlite3_bind_double(stmt_ways, 3, lat1);
  sqlite3_bind_double(stmt_ways, 4, lat2);
  while( sqlite3_step(stmt_ways)==SQLITE_ROW ){
    way_id = (int64_t) sqlite3_column_int64(stmt_ways, 0);
    fprintf(svg, "<path id=\"way_%" PRId64 "\"", way_id);
    /* d points */
    fprintf(svg, " d=\"");
    i = 0;
    sqlite3_bind_int64(stmt_way_nodes, 1, way_id);
    while( sqlite3_step(stmt_way_nodes)==SQLITE_ROW ){
      lon = (double) sqlite3_column_double(stmt_way_nodes, 0);
      lat = (double) sqlite3_column_double(stmt_way_nodes, 1);
      matrix_set_point_2d(P_sphere, lon, lat);
      spherical_to_mercator(P_sphere, P_mercator);
      matrix_multiply(P_mercator, T_mercator_to_picture, P_picture);
      if( i==0 ){
        fprintf(svg, "M ");
      }else{
        fprintf(svg, " L ");
      }
      fprintf(svg, "%d %d", (int) matrix_get(P_picture, 0, 0), (int) matrix_get(P_picture, 0, 1));
      i++;
    }
    fprintf(svg, "\"");
    sqlite3_reset(stmt_way_nodes);
    fprintf(svg, " style=\"fill:none;stroke:#0000ff;stroke-width:1\"");
    fprintf(svg, " />\n");
  }
  /*  */
  sqlite3_finalize(stmt_ways);
  sqlite3_finalize(stmt_way_nodes);
  /*  */
  fprintf(svg, "</svg>\n");
  if( fclose(svg)!=0 ) abort_msg("Error closing file");
  /* free memory */
  matrix_free(T);
  matrix_free(S);
  matrix_free(P_sphere);
  matrix_free(P_mercator);
  matrix_free(P_world);
  matrix_free(P_picture);
  matrix_free(T_mercator_to_world);
  matrix_free(T_world_to_mercator);
  matrix_free(T_world_to_picture);
  matrix_free(T_mercator_to_picture);
}
