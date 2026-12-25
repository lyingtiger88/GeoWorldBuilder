#include "GeoNavOverpassClient.h"

#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GenericPlatform/GenericPlatformHttp.h"

namespace
{
    FString BuildOverpassQuery(const FGeoNavAreaSelection& Selection)
    {
        const double South = Selection.SouthWest.Latitude;
        const double West = Selection.SouthWest.Longitude;
        const double North = Selection.NorthEast.Latitude;
        const double East = Selection.NorthEast.Longitude;
        const FString Box = FString::Printf(TEXT("(%.8f,%.8f,%.8f,%.8f)"), South, West, North, East);

        TArray<FString> Filters;
        for (const FGeoNavLayerSelection& Layer : Selection.Layers)
        {
            if (!Layer.bEnabled) continue;
            switch (Layer.Layer)
            {
            case EGeoNavLayer::Buildings:
                Filters.Add(TEXT("way[\"building\"]") + Box);
                break;
            case EGeoNavLayer::Roads:
                Filters.Add(TEXT("way[\"highway\"]") + Box);
                break;
            case EGeoNavLayer::Sidewalks:
                Filters.Add(TEXT("way[\"highway\"=\"footway\"]") + Box);
                Filters.Add(TEXT("way[\"highway\"=\"pedestrian\"]") + Box);
                Filters.Add(TEXT("way[\"footway\"]") + Box);
                break;
            case EGeoNavLayer::Water:
                Filters.Add(TEXT("way[\"waterway\"]") + Box);
                Filters.Add(TEXT("way[\"natural\"~\"water|coastline\"]") + Box);
                Filters.Add(TEXT("relation[\"water\"]") + Box);
                Filters.Add(TEXT("relation[\"waterway\"]") + Box);
                break;
            case EGeoNavLayer::Vegetation:
                Filters.Add(TEXT("way[\"natural\"~\"wood|scrub|heath\"]") + Box);
                Filters.Add(TEXT("way[\"landuse\"~\"forest|grass\"]") + Box);
                break;
            case EGeoNavLayer::BridgesAndTunnels:
                Filters.Add(TEXT("way[\"bridge\"]") + Box);
                Filters.Add(TEXT("way[\"tunnel\"]") + Box);
                break;
            case EGeoNavLayer::PlacesAndLabels:
                Filters.Add(TEXT("node[\"place\"]") + Box);
                Filters.Add(TEXT("node[\"amenity\"]") + Box);
                break;
            case EGeoNavLayer::Terrain:
                // Elevation rasters are not available from Overpass; handled by a DEM provider in a later milestone.
                break;
            default:
                break;
            }
        }

        if (Filters.IsEmpty()) return FString();
        return TEXT("[out:json][timeout:60];(") + FString::Join(Filters, TEXT(";")) + TEXT(";);out body geom;");
    }

    void CountElementTags(const TSharedPtr<FJsonObject>& Element, FGeoNavDownloadReport& Report)
    {
        const TSharedPtr<FJsonObject>* TagsPtr = nullptr;
        if (!Element->TryGetObjectField(TEXT("tags"), TagsPtr) || !TagsPtr || !TagsPtr->IsValid()) return;
        const TSharedPtr<FJsonObject>& Tags = *TagsPtr;

        if (Tags->HasField(TEXT("building"))) ++Report.BuildingCount;
        if (Tags->HasField(TEXT("highway"))) ++Report.RoadCount;
        FString Natural;
        FString Landuse;
        Tags->TryGetStringField(TEXT("natural"), Natural);
        Tags->TryGetStringField(TEXT("landuse"), Landuse);
        if (Tags->HasField(TEXT("waterway")) || Natural == TEXT("water")) ++Report.WaterCount;
        if (Natural == TEXT("wood") || Landuse == TEXT("forest")) ++Report.VegetationCount;
        if (Tags->HasField(TEXT("place")) || Tags->HasField(TEXT("amenity"))) ++Report.PlaceCount;
    }
}

bool FGeoNavOverpassClient::DownloadArea(
    const FGeoNavAreaSelection& Selection,
    FOnProgress Progress,
    FOnComplete Complete)
{
    if (!Selection.IsValid() || !Complete) return false;

    const FString Query = BuildOverpassQuery(Selection);
    if (Query.IsEmpty()) return false;

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(TEXT("https://overpass-api.de/api/interpreter"));
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/x-www-form-urlencoded"));
    Request->SetHeader(TEXT("User-Agent"), TEXT("GeoNav-Unreal-Plugin/0.1 (UE 5.8)"));
    Request->SetContentAsString(TEXT("data=") + FGenericPlatformHttp::UrlEncode(Query));
    Request->SetTimeout(90.0f);

    if (Progress)
    {
        Request->OnRequestProgress64().BindLambda(
            [Progress](FHttpRequestPtr, uint64 Sent, uint64 Received)
            {
                Progress(static_cast<int64>(Received), 0);
            });
    }

    Request->OnProcessRequestComplete().BindLambda(
        [Complete](FHttpRequestPtr HttpRequest, FHttpResponsePtr Response, bool bTransportSucceeded)
        {
            FGeoNavDownloadReport Report;
            Report.ElapsedSeconds = HttpRequest.IsValid() ? HttpRequest->GetElapsedTime() : 0.0;
            Report.HttpStatus = Response.IsValid() ? Response->GetResponseCode() : 0;
            Report.RawJson = Response.IsValid() ? Response->GetContentAsString() : FString();
            Report.ResponseBytes = Response.IsValid() ? Response->GetContent().Num() : 0;

            if (!bTransportSucceeded || !Response.IsValid())
            {
                Report.Error = TEXT("اتصال به سرویس Overpass برقرار نشد یا پاسخ HTTP دریافت نشد.");
                Complete(Report);
                return;
            }
            if (!EHttpResponseCodes::IsOk(Report.HttpStatus))
            {
                Report.Error = FString::Printf(TEXT("سرویس Overpass پاسخ HTTP %d برگرداند."), Report.HttpStatus);
                Complete(Report);
                return;
            }

            TSharedPtr<FJsonObject> Root;
            const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Report.RawJson);
            if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
            {
                Report.Error = TEXT("پاسخ سرویس دریافت شد اما JSON معتبر نبود.");
                Complete(Report);
                return;
            }

            const TArray<TSharedPtr<FJsonValue>>* Elements = nullptr;
            if (!Root->TryGetArrayField(TEXT("elements"), Elements) || !Elements)
            {
                Report.Error = TEXT("پاسخ JSON فاقد آرایه elements است.");
                Complete(Report);
                return;
            }

            Report.ElementCount = Elements->Num();
            for (const TSharedPtr<FJsonValue>& Value : *Elements)
            {
                if (Value.IsValid() && Value->Type == EJson::Object)
                    CountElementTags(Value->AsObject(), Report);
            }
            const FString OutputDirectory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("GeoNav"), TEXT("Downloads"));
            IFileManager::Get().MakeDirectory(*OutputDirectory, true);
            const FString FileName = FString::Printf(TEXT("osm_%s.json"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
            Report.SavedFilePath = FPaths::Combine(OutputDirectory, FileName);
            if (!FFileHelper::SaveStringToFile(Report.RawJson, *Report.SavedFilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            {
                Report.Error = TEXT("داده از سرور دریافت شد اما ذخیره فایل روی دیسک ناموفق بود.");
                Complete(Report);
                return;
            }
            Report.bSucceeded = true;
            Complete(Report);
        });

    return Request->ProcessRequest();
}
