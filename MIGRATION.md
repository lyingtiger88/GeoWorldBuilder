# Migration record

The Unreal Engine plugin was separated from `lyingtiger88/GeoNav` into this repository.

## Migrated source snapshots

| Original GeoNav ref | Original commit | Destination ref |
|---|---|---|
| `feature/unreal-osm-import-pipeline` | `676c0285b7b65d9486180f4181aacff9c8478522` | `main` |
| `feature/unreal-plugin-ue58` | `fed98aab1866eb01ffaacb28b42f64d6333eb749` | `feature/unreal-overpass-download` |
| `unreal-plugin-ue5.8` | `f76a2dba6d80a6e8350127612467d0debf0cbe12` | `archive/unreal-plugin-ue5.8` |

Android application files and Android workflows were intentionally excluded.

## History note

The repository split was performed as filtered source snapshots. File contents and the listed branch states were migrated, but the original Git commit ancestry was not rewritten into this repository. The original source commit IDs above are retained for traceability.

## Naming

The repository is named `GeoWorldBuilder`. The plugin descriptor and C++ module names remain `GeoNav` in this migration to avoid an unrelated module/asset compatibility rename.
