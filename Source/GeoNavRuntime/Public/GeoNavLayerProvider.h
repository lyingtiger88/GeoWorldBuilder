#pragma once
#include "CoreMinimal.h"
#include "GeoNavTypes.h"
class GEONAVRUNTIME_API IGeoNavLayerProvider { public: virtual ~IGeoNavLayerProvider()=default; virtual FName GetProviderId()const=0; virtual FText GetDisplayName()const=0; virtual bool SupportsLayer(EGeoNavLayer Layer)const=0; virtual bool IsConfigured()const=0; };
struct GEONAVRUNTIME_API FGeoNavLayerDescriptor { EGeoNavLayer Layer=EGeoNavLayer::Buildings; FString SourceId; FString SourceVersion; FString License; bool bHasMeasuredElevation=false; bool bHasMeasuredGeometry=false; };