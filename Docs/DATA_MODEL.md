# GeoNav geospatial data model

Each imported region must retain a stable region ID, exact WGS84 selection geometry (GeoJSON), bounding coordinates, geodetic origin, source/provider IDs, source versions and timestamps, license/attribution, selected layers, detail profile, vertical datum, transform version and content hashes.

Each feature must retain a stable feature ID, geometry type, original WGS84 geometry, transformed local geometry, source attributes, source provenance, confidence/quality flags, and an explicit flag for estimated values.

## Coordinate conventions
- Geographic coordinates: WGS84 latitude, longitude and altitude.
- Local frame: East, North, Up.
- Unreal axes: X=East, Y=North, Z=Up.
- Unreal distance unit: centimeters.
- Each region has a geodetic origin. Large worlds must be partitioned and rebased rather than represented with huge raw coordinates.

## Geometry rules
- The selected polygon/rectangle GeoJSON is authoritative; its bounding box is only a spatial query accelerator.
- Do not replace a polygon with its bounding rectangle when clipping or importing features.
- Keep measured and estimated values separate.
- Never invent missing sidewalks, building heights, road classes or elevation data.
