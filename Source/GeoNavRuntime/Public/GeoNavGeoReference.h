#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GeoNavGeoReference.generated.h"

/** Geographic origin and local tangent-plane conversion for a GeoNav world.
 *  Latitude/longitude are WGS84 degrees; altitude is ellipsoidal height in metres.
 *  Local coordinates are East, North, Up in metres.
 */
USTRUCT(BlueprintType)
struct GEONAVRUNTIME_API FGeoNavGeoCoordinate
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Coordinates")
    double Latitude = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Coordinates")
    double Longitude = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GeoNav|Coordinates")
    double AltitudeMeters = 0.0;
};

UCLASS()
class GEONAVRUNTIME_API UGeoNavGeoReference : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category="GeoNav|Coordinates")
    static bool IsValidCoordinate(const FGeoNavGeoCoordinate& Coordinate);

    /** Convert WGS84 geodetic coordinates to local ENU metres around Origin. */
    UFUNCTION(BlueprintPure, Category="GeoNav|Coordinates")
    static FVector GeographicToLocalENU(const FGeoNavGeoCoordinate& Coordinate, const FGeoNavGeoCoordinate& Origin);

    /** Convert local ENU metres around Origin back to WGS84 geodetic coordinates. */
    UFUNCTION(BlueprintPure, Category="GeoNav|Coordinates")
    static FGeoNavGeoCoordinate LocalENUToGeographic(const FVector& ENU, const FGeoNavGeoCoordinate& Origin);
};