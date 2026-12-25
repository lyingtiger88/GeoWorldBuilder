# GeoNav UE 5.8 implementation roadmap

## Product layout
The Android application and Unreal plugin remain in one Git repository but have independent source trees and build pipelines:
- Android: `app/`
- Unreal plugin: `Plugins/GeoNav/`
- Shared specifications and schemas: `Documentation/`

## Checkbox backlog

### Foundation
- [x] UE 5.8 plugin descriptor and Runtime/Editor modules
- [x] WGS84 coordinate validation
- [x] WGS84 ECEF <-> local ENU conversion
- [x] Geographic import area and layer selection data structures
- [x] Editor menu entry and initial selection window
- [x] Functional layer checkboxes and WGS84 bounds validation
- [ ] Persist area selections as assets/configuration
- [ ] Automated coordinate conversion tests

### Map and area selection
- [ ] Street, satellite and hybrid basemaps
- [ ] Search by place/address/coordinates
- [ ] Rectangle, radius and polygon drawing
- [ ] Multi-area projects
- [ ] Area size, bounds and download estimate
- [ ] Tile cache and attribution display

### Data providers and import
- [ ] Provider abstraction and source metadata
- [x] OpenStreetMap Overpass vector download client (async HTTP, JSON validation, element/category counts, raw response persistence)
- [ ] Convert downloaded OSM geometries into Unreal actors/meshes/splines
- [ ] Elevation/DEM provider adapters
- [ ] Buildings, roads, sidewalks, water, vegetation and POI importers
- [ ] Source confidence, freshness and completeness diagnostics
- [ ] Retry, cancellation, rate-limit and partial-download handling

### World generation
- [ ] Terrain/Landscape generation with vertical datum handling
- [ ] Building mesh generation and building classification
- [ ] Road/sidewalk spline and intersection generation
- [ ] Bridge/tunnel handling
- [ ] PCG vegetation generation
- [ ] Urban/forest/rural/coastal generation profiles
- [ ] Manual override layer that survives re-import

### Scale and offline
- [ ] World Partition and streaming integration
- [ ] LOD/HLOD profiles
- [ ] Nanite/ISM/HISM generation policies
- [ ] Region package format, integrity checks and versioning
- [ ] Offline cache and incremental regional updates
- [ ] Change detection and rollback

### Runtime location and navigation
- [ ] Runtime georeference actor/component
- [ ] GPS provider abstraction (Android/iOS/desktop simulation)
- [ ] GPS simulation and route replay in Editor
- [ ] Position/orientation/speed display
- [ ] Map matching
- [ ] Pedestrian, bicycle and vehicle routing graph
- [ ] Route visualization and navigation events

### Quality
- [ ] UE 5.8 editor build on Windows (not yet run; must be verified on the UE 5.8 Windows environment)
- [ ] Runtime automation tests
- [ ] Sample project and import fixtures
- [ ] Android CI remains isolated from Unreal files


## Implementation status update (2026-12-25)
The Editor window now has a real **Download from OpenStreetMap** action. It sends an asynchronous POST request to the public Overpass endpoint for selected vector layers, validates the HTTP response and JSON payload, reports status/elapsed time/bytes/element counts/category counts, and saves the raw response to `<Project>/Saved/GeoNav/Downloads/`.

Important limitations:
- The Slate map viewport remains a placeholder; there is no live basemap or graphical area drawing yet.
- Overpass returns OSM vector features, not satellite imagery or elevation rasters.
- Downloaded JSON is preserved, but geometry-to-Actor/Mesh/Spline import is not implemented.
- Public Overpass endpoints can throttle or reject large/repeated requests.
- UE 5.8 compilation and an in-editor live request have not yet been verified on a Windows UE installation.
