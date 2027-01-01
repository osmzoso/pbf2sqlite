/**
 * \file functions.c
 * \brief Contains general functions
 */

/**
 * \brief Terminates the program when a database error occurred
 * Displays the last SQLite error message and then terminates the program
 */
void abort_db_error(sqlite3 *db, int rc) {
  fprintf(stderr, BIN_NAME" - (%i) %s - %s\n", rc, sqlite3_errstr(rc), sqlite3_errmsg(db));
  sqlite3_close(db);
  exit(EXIT_FAILURE);
}

/**
 * \brief Displays a message and then terminates the program
 */
void abort_msg(const char *msg) {
  fprintf(stderr, "%s\n", msg);
  exit(EXIT_FAILURE);
}

/**
 * \brief Checks if string contains a valid int64 number
 */
bool str_is_int64(const char *s, int64_t *out){
  if( !s || *s=='\0' ) return false;
  errno = 0;                                      /* Reset errno before conversion */
  char *endptr = NULL;
  int64_t value = strtoll(s, &endptr, 10);
  if( errno==ERANGE ) return false;               /* Overflow or underflow occurred */
  if( endptr==s || *endptr!='\0' ) return false;  /* No digits or other characters */
  *out = value;
  return true;
}

/**
 * \brief Checks if string contains a valid double number
 */
bool str_is_double(const char *s, double *out){
  char *endptr = NULL;
  double value = strtod(s, &endptr);
  if( *endptr!='\0' ) return false;               /* Non-numeric characters */
  *out = value;
  return true;
}

/**
 * \brief Get int64 from ARGV and checks if input is valid int64
 * \return int64
 */
int64_t get_argv_int64(char **argv, int i) {
  int64_t value = 0;
  if( !str_is_int64(argv[i], &value) ){ abort_msg("Invalid integer number."); }
  return value;
}

/**
 * \brief Get double from ARGV and checks if input is valid double
 * \return double
 */
double get_argv_double(char **argv, int i) {
  double value = 0;
  if( !str_is_double(argv[i], &value) ){ abort_msg("Invalid float number."); }
  return value;
}

/**
 * \brief Conversion degree to radians
 */
double radians(double deg) {
  return deg * (M_PI / 180.0);
}

/**
 * \brief Conversion radians to degrees
 */
double degrees(double rad) {
  return rad * (180.0 / M_PI);
}

/**
 * \brief Calculates great circle distance between two coordinates in degrees
 * \return Distance in meters
 */
double distance(double lon1, double lat1, double lon2, double lat2) {
  /* Use earth radius Europe 6371 km (alternatively radius equator 6378 km) */
  const double earth_radius = 6371000;
  /* Avoid a acos error if the two points are identical */
  if( lon1 == lon2 && lat1 == lat2 ) return 0;
  lon1 = radians(lon1);
  lat1 = radians(lat1);
  lon2 = radians(lon2);
  lat2 = radians(lat2);
  double dist = acos(sin(lat1) * sin(lat2) + cos(lat1) * cos(lat2) * cos(lon2 - lon1)) * earth_radius;
  return dist;
}

/**
 * \brief Calculates a bounding box of a specified size in meters around a point
 */
bbox point_bbox(double lon, double lat, double side_length_m) {
  const double earth_radius = 6371000;
  double half_side, delta_lon, delta_lat;
  bbox b;
  half_side = side_length_m / 2.0;
  /* Calculate displacement in degrees */
  delta_lon = degrees(half_side / (earth_radius * cos(radians(lat))));
  delta_lat = degrees(half_side / earth_radius);
  b.min_lat = lat - delta_lat;
  b.max_lat = lat + delta_lat;
  b.min_lon = lon - delta_lon;
  b.max_lon = lon + delta_lon;
  return b;
}

/**
 * \brief Converting WGS84 longitude to Web Mercator x
 */
double mercator_x(double lon) {
  const double r = 6378137.0;
  return r * radians(lon);
}

/**
 * \brief Converting WGS84 latitude to Web Mercator y
 */
double mercator_y(double lat) {
  const double r = 6378137.0;
  return r * log(tan(M_PI / 4 + radians(lat) / 2));
}

/**
 * \brief Custom 'distance' function in SQLite
 */
static void distance_func(sqlite3_context *context, int argc, sqlite3_value **argv) {
  if (argc == 4 && sqlite3_value_type(argv[0]) == SQLITE_FLOAT
                && sqlite3_value_type(argv[1]) == SQLITE_FLOAT
                && sqlite3_value_type(argv[2]) == SQLITE_FLOAT
                && sqlite3_value_type(argv[3]) == SQLITE_FLOAT) {
    double lon1 = sqlite3_value_double(argv[0]);
    double lat1 = sqlite3_value_double(argv[1]);
    double lon2 = sqlite3_value_double(argv[2]);
    double lat2 = sqlite3_value_double(argv[3]);
    double dist = distance(lon1, lat1, lon2, lat2);
    sqlite3_result_double(context, dist);
  } else {
    sqlite3_result_null(context);
  }
}

/**
 * \brief Custom 'mercator_x' function in SQLite
 */
static void mercator_x_func(sqlite3_context *context, int argc, sqlite3_value **argv) {
  if (argc == 1 && sqlite3_value_type(argv[0]) == SQLITE_FLOAT) {
    double lon = sqlite3_value_double(argv[0]);
    double x = mercator_x(lon);
    sqlite3_result_double(context, x);
  } else {
    sqlite3_result_null(context);
  }
}

/**
 * \brief Custom 'mercator_y' function in SQLite
 */
static void mercator_y_func(sqlite3_context *context, int argc, sqlite3_value **argv) {
  if (argc == 1 && sqlite3_value_type(argv[0]) == SQLITE_FLOAT) {
    double lat = sqlite3_value_double(argv[0]);
    double y = mercator_y(lat);
    sqlite3_result_double(context, y);
  } else {
    sqlite3_result_null(context);
  }
}

/**
 * \brief Registering custom functions in SQLite
 */
void register_functions(sqlite3 *db) {
  sqlite3_create_function(db, "distance", 4, SQLITE_UTF8, NULL, distance_func, NULL, NULL);
  sqlite3_create_function(db, "mercator_x", 1, SQLITE_UTF8, NULL, mercator_x_func, NULL, NULL);
  sqlite3_create_function(db, "mercator_y", 1, SQLITE_UTF8, NULL, mercator_y_func, NULL, NULL);
}
