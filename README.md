# GeoWorldBuilder

Standalone Unreal Engine 5.8 geospatial world-building plugin repository. The plugin descriptor and C++ module names remain `GeoNav` for compatibility with the existing Unreal project integration.

## Implemented foundation
- Window > GeoNav Map Editor tab.
- Embedded Leaflet map with OpenStreetMap raster tiles and attribution (internet required).
- Place search through Leaflet Control Geocoder.
- Rectangle and polygon drawing; WGS84 bounds and exact GeoJSON geometry are passed from browser JavaScript to Unreal through the UE WebBrowser UObject bridge.
- Independent layer checkboxes: buildings, roads, sidewalks, terrain/elevation, forests, vegetation, water, parks, bridges, tunnels, places and address labels.
- Advanced checkboxes for LOD/HLOD, World Partition preparation, PCG vegetation, offline packaging, incremental updates, manual override preservation, source metadata, estimated values, cost preview, vehicle/pedestrian/bicycle navigation graphs and Editor GPS simulation.
- WGS84 geodetic <-> local East-North-Up conversion in Unreal centimeters.
- Provider contract and provenance model.
- Automation test source for coordinate round-trip validation.
- Polygon-scoped OpenStreetMap import through the Overpass API, with source attribution and raw feature data saved under `Saved/GeoNav/Imports/`.\n- GitHub Actions UE 5.8 Win64 plugin packaging workflow (self-hosted Windows runner).

## Install
Copy the plugin folder into `YourProject/Plugins/GeoNav/`, enable it, regenerate project files and build the Editor target with UE 5.8. Open **Window > GeoNav Map Editor**.

## Current functional boundary
The map, place search, area drawing, GeoJSON selection bridge, checkbox state and coordinate transform are implemented in source. Advanced option checkboxes currently record configuration choices in the editor widget; their processing systems are not connected yet.

The **Prepare Import** action currently validates the selection and configuration only. No OSM/DEM download, feature parsing, mesh or Landscape generation, GPS device integration, routing, offline package creation, incremental update or LOD generation is claimed as operational. The plugin has not yet been compiled in a real UE 5.8 installation.

## Data integrity
Preserve original WGS84 geometry, source IDs, license, timestamp, quality and vertical datum. Keep measured and estimated values separate. The exact polygon GeoJSON is authoritative; its bounding box is only a query accelerator. Never fabricate missing sidewalks, building heights or terrain values.
