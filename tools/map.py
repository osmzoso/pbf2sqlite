#!/usr/bin/env python
"""
Prototype for the command "map"

spherical : lon (-180 to +180 degrees), lat (-90 to +90 degrees)
mercator  : x (-20037508.343 to -20037508.343 meter), y (-20037508.343 to -20037508.343)
world     : Square world map (size in pixels is arbitrary)
picture   : part of world, translate to 0,0
"""
import sys
import sqlite3
import math as m
import numpy as np


#
# Size world map
#
def size_world_map(zoomlevel):
    "Calculates the size of a square world map in pixels for a given zoom level"
    tile_size = 256     # tile 256px x 256px
    world_size = 2**zoomlevel * tile_size
    return world_size


#
# Mercator Projection
#
def spherical_to_mercator(lon, lat):
    "Converts spherical coordinates into planar coordinates"
    r = 6378137.0
    x = r * m.radians(lon)
    y = r * m.log(m.tan(m.pi / 4 + m.radians(lat) / 2))
    return x, y


def mercator_to_spherical(x, y):
    "Converts planar coordinates into spherical coordinates"
    r = 6378137.0
    lon = m.degrees(x / r)
    lat = m.degrees(2 * m.atan(m.exp(y / r)) - m.pi / 2.0)
    return lon, lat


#
# Matrices for transforming a point in 2D
#
def matrix_scaling_2d(sx, sy):
    "Returns a scaling matrix for 2D point transformation"
    return np.array([
     (sx,  0,  0),
     ( 0, sy,  0),
     ( 0,  0,  1) ])


def matrix_rotation_2d(theta):
    "Returns a rotation matrix for 2D point transformation"
    return np.array([
     (   np.cos(theta), np.sin(theta), 0),
     (-1*np.sin(theta), np.cos(theta), 0),
     (               0,             0, 1) ])


def matrix_translation_2d(tx, ty):
    "Returns a translation matrix for 2D point transformation"
    return np.array([
     ( 1,  0,  0),
     ( 0,  1,  0),
     (tx, ty,  1) ])


def transform_point(x, y, t):
    "Transform a point (x, y) with a matrix t"
    point = np.array([x, y, 1]) @ t
    return (point[0], point[1])


#
# Test transform matrices
#
def test_t_mercator_to_world(mx, my, world_size, t_mercator_to_world):
    "Test matrix t_mercator_to_world"
    wx, wy = transform_point(mx, my, t_mercator_to_world)
    wx = int(round(wx , 0))
    wy = int(round(wy , 0))
    print(f'world_size: {world_size:10} t_mercator_to_world mx: {mx:19.9f} my: {my:19.9f} -> wx: {wx:10} wy: {wy:10}')


def test_t_world_to_mercator(wx, wy, world_size, t_world_to_mercator):
    "Test matrix t_world_to_mercator"
    mx, my = transform_point(wx, wy, t_world_to_mercator)
    print(f'world_size: {world_size:10} t_world_to_mercator wx: {wx:10} wy: {wy:10} -> mx: {mx:19.9f} my: {my:19.9f}')


#
#
#
def draw_map(cur, lon_map_center, lat_map_center, zoomlevel, width, height, outfile):
    """
    Draw a map.
    """
    debug = True
    # Determine the size of the world map
    world_size = size_world_map(zoomlevel)
    # Create transformation matrix mercator to world
    webmercator = 20037508.342789244
    tx = webmercator                           # 1. Translate coordinates to avoid negative numbers
    ty = webmercator
    t = matrix_translation_2d(tx, ty)
    sx = (world_size - 1) / (2 * webmercator)  # 2. Scale webmercator to world coordinates
    sy = (world_size - 1) / (2 * webmercator)
    s = matrix_scaling_2d(sx, sy)
    t_mercator_to_world = t @ s
    if debug:
        print('t_mercator_to_world =\n', t_mercator_to_world)
        test_t_mercator_to_world( 20037508.343,  20037508.343, world_size, t_mercator_to_world)
        test_t_mercator_to_world(            0,             0, world_size, t_mercator_to_world)
        test_t_mercator_to_world(-20037508.343, -20037508.343, world_size, t_mercator_to_world)
    # Calculate world boundingbox x1,y1,x2,y2
    x, y = spherical_to_mercator(lon_map_center, lat_map_center)
    x, y = transform_point(x, y, t_mercator_to_world)
    x1 = x - int(width / 2)
    y1 = y - int(height / 2)
    x2 = x + int(width / 2)
    y2 = y + int(height / 2)
    # Create transformation matrix world to mercator
    tx = -1 * world_size / 2                   # 1. Translate coordinates to get negative numbers
    ty = -1 * world_size / 2
    t_world_to_mercator = matrix_translation_2d(tx, ty)
    sx = (2 * webmercator) / (world_size - 1)  # 2. Scale world to webmercator coordinates
    sy = (2 * webmercator) / (world_size - 1)
    t_world_to_mercator = t_world_to_mercator @ matrix_scaling_2d(sx, sy)
    if debug:
        print('t_world_to_mercator =\n', t_world_to_mercator)
        test_t_world_to_mercator( world_size - 1,  world_size - 1, world_size, t_world_to_mercator)
        test_t_world_to_mercator( world_size / 2,  world_size / 2, world_size, t_world_to_mercator)
        test_t_world_to_mercator(              0,               0, world_size, t_world_to_mercator)
    # Calculate spherical boundingbox lon1,lat1,lon2,lat2
    x, y = transform_point(x1, y1, t_world_to_mercator)
    lon1, lat1 = mercator_to_spherical(x, y)
    x, y = transform_point(x2, y2, t_world_to_mercator)
    lon2, lat2 = mercator_to_spherical(x, y)
    # Create transformation matrix world to picture
    origin_top_left = True                     # Set true if origin (0,0) is top left
    sx = 1.0                                   # 1. Scale (no change in magnitude; relevant only due to the sign)
    sy = 1.0
    if origin_top_left:
        sy = sy * -1
    t_world_to_picture = matrix_scaling_2d(sx, sy)
    tx = -1 * (width * x1) / (x2 - x1)         # 2. Translate to the origin
    ty = -1 * (height * y1) / (y2 - y1)
    if origin_top_left:
        ty = ((height * y1) / (y2 - y1)) + height
    t_world_to_picture = t_world_to_picture @ matrix_translation_2d(tx, ty)
    # Create transformation matrix mercator to picture
    t_mercator_to_picture = t_mercator_to_world @ t_world_to_picture
    # Create SVG file
    svg = open(outfile, 'w', encoding='utf-8')
    svg.write(f'<svg height="{height}" width="{width}" xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink">\n')
    cur.execute("""
    SELECT way_id
    FROM rtree_way
    WHERE max_lon>=? AND min_lon<=?
     AND  max_lat>=? AND min_lat<=?
    """, (lon1, lon2, lat1, lat2))  # get all ways in the boundingbox
    for (way_id,) in cur.fetchall():
        d = ""  # contains SVG path
        i = 0
        cur.execute("""
        SELECT nodes.lon,nodes.lat
        FROM way_nodes
        LEFT JOIN nodes ON way_nodes.node_id=nodes.node_id
        WHERE way_nodes.way_id=?
        ORDER BY way_nodes.node_order
        """, (way_id,))
        for (lon, lat) in cur.fetchall():
            x, y = spherical_to_mercator(lon, lat)
            x, y = transform_point(x, y, t_mercator_to_picture)
            x = int(x)  # float to int
            y = int(y)
            #
            if i == 0:
                d += "M "
            else:
                d += " L "
            d += f"{x} {y}"
            i = i + 1
        #
        cur.execute("SELECT key,value FROM way_tags WHERE way_id=?", (way_id,))
        for (key, value) in cur.fetchall():
            pass
        #
        svg.write(f'<path id="way_{way_id}" d="{d}" style="fill:none;stroke:#0000ff;stroke-width:1" />\n')
    #
    svg.write('</svg>')
    svg.close()


#
# Test proj
#
def test_spherical_to_mercator(lon, lat):
    "Test"
    mx, my = spherical_to_mercator(lon, lat)
    print(f' lon: {lon:13.8f} lat: {lat:13.8f}  ->  mx: {mx:19.9f} my: {my:19.9f}')


def test_mercator_to_spherical(mx, my):
    "Test"
    lon, lat = mercator_to_spherical(mx, my)
    print(f' mx: {mx:19.9f} my: {my:19.9f}  ->  lon: {lon:13.8f} lat: {lat:13.8f}')


def test_proj():
    "Test"
    print('Test size_world_map():')
    for zoomlevel in range(19):
        world_size = size_world_map(zoomlevel)
        print(f'zoomlevel: {zoomlevel:3}  ->  world_size: {world_size:10}')
    print('Test spherical_to_mercator():')
    test_spherical_to_mercator( 180.00,  85.05112878)
    test_spherical_to_mercator(-180.00, -85.05112878)
    test_spherical_to_mercator(   0.00,   0.00)
    test_spherical_to_mercator(   7.81,  48.00)
    print('Test mercator_to_spherical():')
    test_mercator_to_spherical( 20037508.343,  20037508.343)
    test_mercator_to_spherical(-20037508.343, -20037508.343)
    test_mercator_to_spherical(0,0)


#
#
#
def main():
    """entry point"""
    if len(sys.argv) == 1:
        print('Draw a simple map. Output format is SVG.\n'
              'Usage:\n'
              f'{sys.argv[0]} DATABASE LON LAT ZOOMLEVEL WIDTH HEIGHT SVGFILE\n'
              f'{sys.argv[0]} test\n')
        sys.exit(1)
    if len(sys.argv) >= 8:
        con = sqlite3.connect(sys.argv[1])  # database connection
        cur = con.cursor()                  # new database cursor
        lon = float(sys.argv[2])
        lat = float(sys.argv[3])
        zoomlevel = int(sys.argv[4])
        width = int(sys.argv[5])
        height = int(sys.argv[6])
        svgfile = sys.argv[7]
        #
        draw_map(cur, lon, lat, zoomlevel, width, height, svgfile)
    if sys.argv[1] == 'test' and len(sys.argv) == 2:
        test_proj()


if __name__ == '__main__':
    main()
