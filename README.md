# GeoNav Unreal Plugin (UE 5.8)

GeoNav is an Unreal Engine 5.8 geospatial plugin. It shares this repository with the Android app but has an isolated source tree and branch/build workflow.

## Modules
- **GeoNavRuntime**: WGS84 coordinate validation, ECEF/ENU conversion, import selection models, and asynchronous OpenStreetMap Overpass HTTP client.
- **GeoNavEditor**: Tools menu entry, Slate area/layer selection window, live Overpass download action, HTTP result reporting, and download log output.

## Current working workflow
1. Open **Tools > GeoNav Map & Import** in Unreal Editor.
2. Enter southwest and northeast WGS84 coordinates as `latitude, longitude`.
3. Select the OSM layers to request. Terrain is disabled by default because Overpass does not provide elevation rasters.
4. Choose **دریافت داده از OpenStreetMap**.
5. The panel reports HTTP status, returned element count, category counts, response bytes, elapsed time, and the saved JSON path.
6. Raw OSM JSON is saved under `<Project>/Saved/GeoNav/Downloads/`.

Provider endpoint: `https://overpass-api.de/api/interpreter`. This is vector feature data, not raster/satellite imagery. Overpass availability and rate limits depend on the public service. Keep requested areas small and avoid repeated bulk requests.

## Explicit implementation boundaries
Implemented: plugin descriptor, Runtime/Editor modules, WGS84 validation and ECEF/ENU conversion, area/layer selection, asynchronous Overpass POST request, HTTP/progress metrics, JSON validation and element/category counts, and raw response persistence.

Not implemented yet: interactive basemap viewport, address search, graphical polygon drawing, DEM/elevation download, conversion of downloaded OSM geometries into Unreal meshes/splines/actors, editable generated-world persistence, offline tile cache, World Partition streaming, GPS, and routing. A successful provider download is not yet a completed Unreal world import.

## Coordinate convention
- Geographic input: WGS84 latitude/longitude in decimal degrees.
- Altitude: WGS84 ellipsoidal height in metres.
- Local frame: East, North, Up in metres.
- Convert ENU metres to Unreal centimetres at the integration boundary (multiply by 100).
- Vertical datum conversion is not automatic. Terrain sources must declare their vertical datum before combining elevations.
