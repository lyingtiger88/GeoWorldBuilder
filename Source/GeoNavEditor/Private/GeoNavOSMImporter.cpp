#include "GeoNavOSMImporter.h"

#include "Dom/JsonObject.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "HAL/FileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace GeoNavOSM
{
    static FString LayerName(EGeoNavLayer Layer)
    {
        switch (Layer)
        {
        case EGeoNavLayer::Buildings: return TEXT("buildings");
        case EGeoNavLayer::Roads: return TEXT("roads");
        case EGeoNavLayer::Sidewalks: return TEXT("sidewalks");
        case EGeoNavLayer::Forests: return TEXT("forests");
        case EGeoNavLayer::Vegetation: return TEXT("vegetation");
        case EGeoNavLayer::Water: return TEXT("water");
        case EGeoNavLayer::Parks: return TEXT("parks");
        case EGeoNavLayer::Bridges: return TEXT("bridges");
        case EGeoNavLayer::Tunnels: return TEXT("tunnels");
        case EGeoNavLayer::Places: return TEXT("places");
        case EGeoNavLayer::Addresses: return TEXT("addresses");
        case EGeoNavLayer::Terrain: return TEXT("terrain/elevation");
        default: return TEXT("unknown");
        }
    }

    static void AddSelector(FString& QueryBody, const FString& Selector)
    {
        QueryBody += Selector;
        QueryBody += TEXT("\n");
    }
}

bool FGeoNavOSMImporter::BuildQuery(const FString& GeoJson, const TArray<EGeoNavLayer>& Layers, FString& OutQuery, FString& OutError)
{
    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(GeoJson);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        OutError = TEXT("The selected geometry is not valid GeoJSON.");
        return false;
    }

    const TSharedPtr<FJsonObject>* GeometryObject = nullptr;
    if (!Root->TryGetObjectField(TEXT("geometry"), GeometryObject) || !GeometryObject || !GeometryObject->IsValid())
    {
        OutError = TEXT("GeoJSON must be a Feature with a Polygon geometry.");
        return false;
    }

    FString GeometryType;
    if (!(*GeometryObject)->TryGetStringField(TEXT("type"), GeometryType) || GeometryType != TEXT("Polygon"))
    {
        OutError = TEXT("Only Polygon geometry is currently supported for exact OSM area queries.");
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* Rings = nullptr;
    if (!(*GeometryObject)->TryGetArrayField(TEXT("coordinates"), Rings) || !Rings || Rings->Num() == 0 || !(*Rings)[0].IsValid())
    {
        OutError = TEXT("Polygon has no outer coordinate ring.");
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>> Ring = (*Rings)[0]->AsArray();
    if (Ring.Num() < 4)
    {
        OutError = TEXT("Polygon outer ring must contain at least four coordinates.");
        return false;
    }

    FString Poly;
    for (const TSharedPtr<FJsonValue>& PointValue : Ring)
    {
        if (!PointValue.IsValid() || PointValue->Type != EJson::Array)
        {
            OutError = TEXT("Polygon contains an invalid coordinate.");
            return false;
        }

        const TArray<TSharedPtr<FJsonValue>>& Point = PointValue->AsArray();
        if (Point.Num() < 2 || !Point[0].IsValid() || !Point[1].IsValid())
        {
            OutError = TEXT("Polygon coordinate must contain longitude and latitude.");
            return false;
        }

        const double Longitude = Point[0]->AsNumber();
        const double Latitude = Point[1]->AsNumber();
        if (!FMath::IsFinite(Longitude) || !FMath::IsFinite(Latitude) ||
            Longitude < -180.0 || Longitude > 180.0 || Latitude < -90.0 || Latitude > 90.0)
        {
            OutError = TEXT("Polygon contains a coordinate outside WGS84 bounds.");
            return false;
        }

        if (!Poly.IsEmpty())
        {
            Poly += TEXT(" ");
        }
        Poly += FString::Printf(TEXT("%.8f %.8f"), Latitude, Longitude);
    }

    FString Body;
    bool bHasOSMLayer = false;
    for (const EGeoNavLayer Layer : Layers)
    {
        const FString Area = FString::Printf(TEXT("(poly:\"%s\");"), *Poly);
        switch (Layer)
        {
        case EGeoNavLayer::Buildings:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("nwr[\"building\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Roads:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("way[\"highway\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Sidewalks:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("way[\"footway\"=\"sidewalk\"]%s"), *Area));
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("way[\"sidewalk\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Forests:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("nwr[\"landuse\"=\"forest\"]%s"), *Area));
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("nwr[\"natural\"=\"wood\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Vegetation:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("node[\"natural\"=\"tree\"]%s"), *Area));
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("way[\"natural\"=\"tree_row\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Water:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("nwr[\"natural\"=\"water\"]%s"), *Area));
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("way[\"waterway\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Parks:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("nwr[\"leisure\"=\"park\"]%s"), *Area));
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("nwr[\"leisure\"=\"garden\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Bridges:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("way[\"bridge\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Tunnels:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("way[\"tunnel\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Places:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("nwr[\"place\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Addresses:
            GeoNavOSM::AddSelector(Body, FString::Printf(TEXT("nwr[\"addr:housenumber\"]%s"), *Area)); bHasOSMLayer = true; break;
        case EGeoNavLayer::Terrain:
            break; // Elevation requires a DEM provider; never fabricate it from OSM.
        default:
            break;
        }
    }

    if (!bHasOSMLayer)
    {
        OutError = TEXT("The selected layers do not have an OpenStreetMap data source yet. Terrain/elevation requires a DEM provider.");
        return false;
    }

    OutQuery = FString::Printf(TEXT("[out:json][timeout:120];\n(\n%s);\nout body geom;"), *Body);
    OutError.Empty();
    return true;
}

void FGeoNavOSMImporter::ImportPolygon(const FString& GeoJson, const TArray<EGeoNavLayer>& Layers, FCompletion Completion)
{
    const TSharedRef<FCompletion> CompletionPtr = MakeShared<FCompletion>(MoveTemp(Completion));

    FString Query;
    FString Error;
    if (!BuildQuery(GeoJson, Layers, Query, Error))
    {
        (*CompletionPtr)(false, 0, Error);
        return;
    }

    const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(TEXT("https://overpass-api.de/api/interpreter"));
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/x-www-form-urlencoded; charset=utf-8"));
    Request->SetHeader(TEXT("User-Agent"), TEXT("GeoNav-Unreal-Plugin/0.2"));
    Request->SetTimeout(150.0f);
    Request->SetContentAsString(TEXT("data=") + FGenericPlatformHttp::UrlEncode(Query));

    Request->OnProcessRequestComplete().BindLambda(
        [GeoJson, Query, Layers, CompletionPtr](FHttpRequestPtr HttpRequest, FHttpResponsePtr Response, bool bConnected)
        {
            if (!bConnected || !Response.IsValid())
            {
                (*CompletionPtr)(false, 0, TEXT("Could not connect to the Overpass API. Check the network connection and try again."));
                return;
            }

            if (Response->GetResponseCode() != 200)
            {
                (*CompletionPtr)(false, 0, FString::Printf(TEXT("Overpass API returned HTTP %d. Try a smaller area or retry later."), Response->GetResponseCode()));
                return;
            }

            TSharedPtr<FJsonObject> DataObject;
            const TSharedRef<TJsonReader<>> DataReader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
            if (!FJsonSerializer::Deserialize(DataReader, DataObject) || !DataObject.IsValid())
            {
                (*CompletionPtr)(false, 0, TEXT("Overpass returned data that could not be parsed as JSON."));
                return;
            }

            const TArray<TSharedPtr<FJsonValue>>* Elements = nullptr;
            if (!DataObject->TryGetArrayField(TEXT("elements"), Elements) || !Elements)
            {
                (*CompletionPtr)(false, 0, TEXT("Overpass response does not contain an elements array."));
                return;
            }

            TSharedRef<FJsonObject> Manifest = MakeShared<FJsonObject>();
            Manifest->SetStringField(TEXT("provider"), TEXT("OpenStreetMap Overpass API"));
            Manifest->SetStringField(TEXT("provider_endpoint"), TEXT("https://overpass-api.de/api/interpreter"));
            Manifest->SetStringField(TEXT("license"), TEXT("Open Database License (ODbL)"));
            Manifest->SetStringField(TEXT("attribution"), TEXT("© OpenStreetMap contributors"));
            Manifest->SetStringField(TEXT("retrieved_at_utc"), FDateTime::UtcNow().ToIso8601());
            Manifest->SetStringField(TEXT("overpass_query"), Query);

            TArray<TSharedPtr<FJsonValue>> RequestedLayers;
            TArray<TSharedPtr<FJsonValue>> UnsupportedLayers;
            for (const EGeoNavLayer Layer : Layers)
            {
                RequestedLayers.Add(MakeShared<FJsonValueString>(GeoNavOSM::LayerName(Layer)));
                if (Layer == EGeoNavLayer::Terrain)
                {
                    UnsupportedLayers.Add(MakeShared<FJsonValueString>(GeoNavOSM::LayerName(Layer)));
                }
            }
            Manifest->SetArrayField(TEXT("requested_layers"), RequestedLayers);
            Manifest->SetArrayField(TEXT("unsupported_layers"), UnsupportedLayers);
            Manifest->SetStringField(TEXT("geometry_filter"), TEXT("Exact outer polygon ring via Overpass poly selector"));
            Manifest->SetStringField(TEXT("selection_geojson"), GeoJson);
            Manifest->SetNumberField(TEXT("element_count"), Elements->Num());
            Manifest->SetObjectField(TEXT("data"), DataObject.ToSharedRef());

            FString Output;
            const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
            if (!FJsonSerializer::Serialize(Manifest, Writer))
            {
                (*CompletionPtr)(false, 0, TEXT("Could not serialize the import manifest."));
                return;
            }

            const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("GeoNav"), TEXT("Imports"));
            IFileManager::Get().MakeDirectory(*Directory, true);
            const FString FileName = FString::Printf(TEXT("GeoNav_OSM_%s.json"), *FDateTime::UtcNow().ToString(TEXT("%Y%m%d_%H%M%S")));
            const FString FilePath = FPaths::Combine(Directory, FileName);
            if (!FFileHelper::SaveStringToFile(Output, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            {
                (*CompletionPtr)(false, 0, TEXT("Data was downloaded but could not be saved in the project's Saved/GeoNav/Imports folder."));
                return;
            }

            FString SuccessMessage = FString::Printf(TEXT("Imported %d OSM elements. Source data and attribution saved to: %s"), Elements->Num(), *FilePath);
            if (Layers.Contains(EGeoNavLayer::Terrain))
            {
                SuccessMessage += TEXT("\\nTerrain/elevation was not downloaded; it requires a separate DEM provider.");
            }
            (*CompletionPtr)(true, Elements->Num(), SuccessMessage);
        });

    if (!Request->ProcessRequest())
    {
        (*CompletionPtr)(false, 0, TEXT("The HTTP request could not be started."));
    }
}
