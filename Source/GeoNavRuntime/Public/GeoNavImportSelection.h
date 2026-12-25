#pragma once

#include "CoreMinimal.h"
#include "GeoNavGeoReference.h"
#include "GeoNavImportSelection.generated.h"

UENUM(BlueprintType)
enum class EGeoNavLayer : uint8
{
    Buildings,
    Roads,
    Sidewalks,
    Terrain,
    Vegetation,
    Water,
    BridgesAndTunnels,
    PlacesAndLabels
};

USTRUCT(BlueprintType)
struct GEONAVRUNTIME_API FGeoNavLayerSelection
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Import")
    EGeoNavLayer Layer = EGeoNavLayer::Buildings;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Import")
    bool bEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Import")
    int32 DetailLevel = 2;
};

USTRUCT(BlueprintType)
struct GEONAVRUNTIME_API FGeoNavAreaSelection
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Import")
    FGeoNavGeoCoordinate SouthWest;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Import")
    FGeoNavGeoCoordinate NorthEast;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Import")
    TArray<FGeoNavLayerSelection> Layers;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Import")
    FString DataSourceId = TEXT("OpenStreetMap");

    bool IsValid() const
    {
        return UGeoNavGeoReference::IsValidCoordinate(SouthWest) &&
            UGeoNavGeoReference::IsValidCoordinate(NorthEast) &&
            SouthWest.Latitude < NorthEast.Latitude &&
            SouthWest.Longitude < NorthEast.Longitude;
    }
};