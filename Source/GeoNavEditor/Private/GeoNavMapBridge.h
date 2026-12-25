#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GeoNavMapBridge.generated.h"
DECLARE_MULTICAST_DELEGATE_FourParams(FOnGeoNavBoundsSelected,double,double,double,double);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnGeoNavGeometrySelected,const FString&);
UCLASS() class UGeoNavMapBridge:public UObject{
 GENERATED_BODY()
public:
 FOnGeoNavBoundsSelected OnBoundsSelected;
 FOnGeoNavGeometrySelected OnGeometrySelected;
 UFUNCTION() void OnSelectionChanged(double West,double South,double East,double North){OnBoundsSelected.Broadcast(West,South,East,North);}
 UFUNCTION() void OnGeoJsonChanged(const FString& GeoJson){OnGeometrySelected.Broadcast(GeoJson);}
};