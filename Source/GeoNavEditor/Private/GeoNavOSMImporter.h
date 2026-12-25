#pragma once

#include "CoreMinimal.h"
#include "GeoNavTypes.h"

class FGeoNavOSMImporter
{
public:
    using FCompletion = TFunction<void(bool bSuccess, int32 FeatureCount, const FString& Message)>;

    static void ImportPolygon(const FString& GeoJson, const TArray<EGeoNavLayer>& Layers, FCompletion Completion);

private:
    static bool BuildQuery(const FString& GeoJson, const TArray<EGeoNavLayer>& Layers, FString& OutQuery, FString& OutError);
};
