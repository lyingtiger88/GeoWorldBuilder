#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GeoNavTypes.h"
#include "GeoNavGeoReference.generated.h"
UCLASS(BlueprintType) class GEONAVRUNTIME_API UGeoNavGeoReference:public UObject { GENERATED_BODY() public: UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="GeoNav|Reference") FGeoNavCoordinate Origin; UFUNCTION(BlueprintCallable,Category="GeoNav|Reference") bool IsOriginValid()const; UFUNCTION(BlueprintCallable,Category="GeoNav|Reference") FVector GeodeticToWorld(const FGeoNavCoordinate& Coordinate)const; UFUNCTION(BlueprintCallable,Category="GeoNav|Reference") FGeoNavCoordinate WorldToGeodetic(const FVector& WorldCentimeters)const; };