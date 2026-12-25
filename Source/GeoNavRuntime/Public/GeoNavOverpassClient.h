#pragma once

#include "CoreMinimal.h"
#include "GeoNavImportSelection.h"

/** Result of a real OpenStreetMap Overpass request. Counts describe returned OSM elements, not generated Unreal actors. */
struct GEONAVRUNTIME_API FGeoNavDownloadReport
{
    bool bSucceeded = false;
    int32 HttpStatus = 0;
    int32 ElementCount = 0;
    int32 BuildingCount = 0;
    int32 RoadCount = 0;
    int32 WaterCount = 0;
    int32 VegetationCount = 0;
    int32 PlaceCount = 0;
    int64 ResponseBytes = 0;
    double ElapsedSeconds = 0.0;
    FString Provider = TEXT("OpenStreetMap Overpass");
    FString Error;
    FString RawJson;
    FString SavedFilePath;
};

/** Asynchronous, cancellable-at-request-level provider entry point for OSM vector data. */
class GEONAVRUNTIME_API FGeoNavOverpassClient
{
public:
    using FOnProgress = TFunction<void(int64 BytesReceived, int64 BytesExpected)>;
    using FOnComplete = TFunction<void(const FGeoNavDownloadReport&)>;

    static bool DownloadArea(
        const FGeoNavAreaSelection& Selection,
        FOnProgress Progress,
        FOnComplete Complete);
};
