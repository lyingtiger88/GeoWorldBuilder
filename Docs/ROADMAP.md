# GeoNav UE 5.8 roadmap

## Foundation
- [x] Runtime/Editor module split and plugin descriptor
- [x] Embedded Leaflet map, OSM raster display and area drawing
- [x] Layer checkbox selection and bounds validation
- [x] WGS84/local ENU coordinate conversion
- [x] Provider provenance contract
- [ ] Compile and smoke-test on UE 5.8

## Real data and import
- [ ] OSM vector provider (buildings, roads, paths, waterways, landuse, POIs)
- [ ] DEM provider and Copernicus DEM adapter
- [ ] Source license, coverage, timestamp and quality reporting
- [ ] Async downloads, retry/resume and throttling
- [ ] GeoJSON/GeoPackage intermediate feature model
- [ ] Building mesh generation and attribute preservation
- [ ] Road/sidewalk spline and junction generation
- [ ] DEM-to-Landscape conversion with vertical datum metadata
- [ ] Water, forest and vegetation conversion

## Region management
- [ ] Region manifests, hashes, offline packages and integrity checks
- [ ] Incremental updates, diffing and rollback
- [ ] Manual overrides preserved across re-import
- [ ] LOD profiles, preview cost estimation, World Partition/HLOD
- [ ] PCG foliage and Nanite-compatible building output

## Runtime
- [ ] GPS adapter and editor GPS simulation
- [ ] Runtime georeference component and large-world origin strategy
- [ ] Road and pedestrian graphs
- [ ] Valhalla/GraphHopper routing adapter
- [ ] Map matching and route playback

## Quality gates
- [ ] Coordinate round-trip automation tests at multiple latitudes
- [ ] Dateline/polar handling and precision tests
- [ ] Provider attribution/license validation
- [ ] UE 5.8 Editor build and packaged Runtime build