#include "GeoNavMapWindow.h"
#include "GeoNavMapBridge.h"
#include "GeoNavOSMImporter.h"
#include "Async/Async.h"
#include "SWebBrowser.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#define LOCTEXT_NAMESPACE "GeoNavMapWindow"
static const TCHAR* GeoNavLeafletPage=TEXT(R"HTML(
<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css"><link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/leaflet.draw/1.0.4/leaflet.draw.css"><link rel="stylesheet" href="https://unpkg.com/leaflet-control-geocoder/dist/Control.Geocoder.css">
<style>html,body,#map{height:100%;width:100%;margin:0;background:#17212b}.leaflet-container{font:13px sans-serif}.hint{position:absolute;z-index:1000;bottom:12px;left:12px;background:#17212bdd;color:white;padding:8px 12px;border-radius:6px}</style></head><body><div id="map"></div><div class="hint">Search for a place, then draw a rectangle or polygon to select the exact area.</div>
<script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script><script src="https://cdnjs.cloudflare.com/ajax/libs/leaflet.draw/1.0.4/leaflet.draw.js"></script><script src="https://unpkg.com/leaflet-control-geocoder/dist/Control.Geocoder.js"></script><script>
const map=L.map('map').setView([20,0],2);L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png',{maxZoom:19,attribution:'&copy; OpenStreetMap contributors'}).addTo(map);
L.Control.geocoder({defaultMarkGeocode:true,placeholder:'Search city, street or place'}).addTo(map);
const drawn=new L.FeatureGroup();map.addLayer(drawn);map.addControl(new L.Control.Draw({draw:{rectangle:true,polygon:{allowIntersection:false},polyline:false,circle:false,circlemarker:false,marker:false},edit:{featureGroup:drawn}}));
function notify(layer){const b=layer.getBounds();const bridge=window.ue&&window.ue.geonavbridge;if(bridge){bridge.onselectionchanged(b.getWest(),b.getSouth(),b.getEast(),b.getNorth());bridge.ongeojsonchanged(JSON.stringify(layer.toGeoJSON()));}}
function clearSelection(){const bridge=window.ue&&window.ue.geonavbridge;if(bridge){bridge.onselectionchanged(0,0,0,0);bridge.ongeojsonchanged('');}}
map.on(L.Draw.Event.CREATED,e=>{drawn.clearLayers();drawn.addLayer(e.layer);notify(e.layer);});map.on(L.Draw.Event.EDITED,e=>e.layers.eachLayer(notify));map.on(L.Draw.Event.DELETED,clearSelection);
window.GeoNavClearSelection=()=>{drawn.clearLayers();clearSelection();};
</script></body></html>)HTML");
void SGeoNavMapWindow::Construct(const FArguments& Args){
 StatusText=LOCTEXT("Initial","Search for a place or navigate the map, then draw your region. Map tiles require internet access.");
 for(uint8 I=0;I<=static_cast<uint8>(EGeoNavLayer::Addresses);++I)LayerSelections.Add(static_cast<EGeoNavLayer>(I),false);
 const FName OptionIds[]={TEXT("generate_lod"),TEXT("world_partition"),TEXT("pcg_vegetation"),TEXT("offline_cache"),TEXT("incremental_update"),TEXT("preserve_overrides"),TEXT("preserve_metadata"),TEXT("allow_estimated"),TEXT("preview_cost"),TEXT("vehicle_navigation"),TEXT("pedestrian_navigation"),TEXT("cycling_navigation"),TEXT("gps_simulation")};
 for(const FName& Id:OptionIds)FeatureSelections.Add(Id,false);
 MapBridge=NewObject<UGeoNavMapBridge>(GetTransientPackage());MapBridge->AddToRoot();
 MapBridge->OnBoundsSelected.AddRaw(this,&SGeoNavMapWindow::SetBounds);
 MapBridge->OnGeometrySelected.AddRaw(this,&SGeoNavMapWindow::SetGeometry);
 ChildSlot[SNew(SSplitter)+SSplitter::Slot().Value(.72f)[SAssignNew(MapBrowser,SWebBrowser).InitialURL(TEXT("about:blank")).ShowControls(false).SupportsTransparency(false)]
 +SSplitter::Slot().Value(.28f)[SNew(SBorder).Padding(12)[SNew(SVerticalBox)
 +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(LOCTEXT("Title","GeoNav | Region & Layers")).Font(FCoreStyle::GetDefaultFontStyle("Bold",14))]
 +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(LOCTEXT("Help","Select an area on the map, then choose the data layers to import.")).AutoWrapText(true)]
 +SVerticalBox::Slot().FillHeight(1)[SNew(SScrollBox)
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Buildings,LOCTEXT("Buildings","Buildings & attributes"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Roads,LOCTEXT("Roads","Roads & streets"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Sidewalks,LOCTEXT("Sidewalks","Sidewalks & crossings"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Terrain,LOCTEXT("Terrain","Terrain, elevation & slope"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Forests,LOCTEXT("Forests","Forests"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Vegetation,LOCTEXT("Vegetation","Other vegetation"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Water,LOCTEXT("Water","Water bodies & waterways"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Parks,LOCTEXT("Parks","Parks & recreation"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Bridges,LOCTEXT("Bridges","Bridges"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Tunnels,LOCTEXT("Tunnels","Tunnels"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Places,LOCTEXT("Places","Places & POIs"))]
 +SScrollBox::Slot()[MakeLayerRow(EGeoNavLayer::Addresses,LOCTEXT("Addresses","Address labels"))]
 +SScrollBox::Slot().Padding(0,12,0,4)[SNew(STextBlock).Text(LOCTEXT("AdvancedTitle","Build & Runtime Options")).Font(FCoreStyle::GetDefaultFontStyle("Bold",11))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("generate_lod"),LOCTEXT("LOD","Generate LOD / HLOD"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("world_partition"),LOCTEXT("WorldPartition","Prepare for World Partition"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("pcg_vegetation"),LOCTEXT("PCG","Procedural vegetation (PCG)"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("offline_cache"),LOCTEXT("Offline","Create offline region package"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("incremental_update"),LOCTEXT("Incremental","Enable incremental region updates"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("preserve_overrides"),LOCTEXT("Overrides","Preserve manual edits on update"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("preserve_metadata"),LOCTEXT("Metadata","Preserve source metadata and licenses"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("allow_estimated"),LOCTEXT("Estimated","Allow clearly-marked estimated values"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("preview_cost"),LOCTEXT("Preview","Preview data size and build cost"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("vehicle_navigation"),LOCTEXT("VehicleNav","Build vehicle navigation graph"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("pedestrian_navigation"),LOCTEXT("PedestrianNav","Build pedestrian navigation graph"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("cycling_navigation"),LOCTEXT("CyclingNav","Build bicycle navigation graph"))]
 +SScrollBox::Slot()[MakeOptionRow(TEXT("gps_simulation"),LOCTEXT("GPSSim","Enable Editor GPS simulation"))]]
 +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,4)[SNew(STextBlock).Text(this,&SGeoNavMapWindow::GetBoundsText).AutoWrapText(true)]
 +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(this,&SGeoNavMapWindow::GetAreaText)]
 +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(this,&SGeoNavMapWindow::GetStatusText).AutoWrapText(true)]
 +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
 +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)[SNew(SButton).Text(LOCTEXT("Prepare","Prepare Import")).OnClicked(this,&SGeoNavMapWindow::HandleImport)]
 +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(LOCTEXT("Clear","Clear")).OnClicked(this,&SGeoNavMapWindow::HandleClear)]]]]];
 MapBrowser->BindUObject(TEXT("geonavbridge"),MapBridge,true);
 MapBrowser->LoadString(GeoNavLeafletPage,TEXT("https://geonav.local/"));
}
SGeoNavMapWindow::~SGeoNavMapWindow(){if(MapBridge){MapBridge->OnBoundsSelected.RemoveAll(this);MapBridge->OnGeometrySelected.RemoveAll(this);MapBridge->RemoveFromRoot();MapBridge=nullptr;}}
TSharedRef<SWidget> SGeoNavMapWindow::MakeLayerRow(EGeoNavLayer Layer,const FText& Label){return SNew(SCheckBox).IsChecked_Lambda([this,Layer](){return LayerSelections.FindRef(Layer)?ECheckBoxState::Checked:ECheckBoxState::Unchecked;}).OnCheckStateChanged_Lambda([this,Layer](ECheckBoxState State){HandleLayerChanged(Layer,State);})[SNew(STextBlock).Text(Label)];}
void SGeoNavMapWindow::HandleLayerChanged(EGeoNavLayer Layer,ECheckBoxState State){LayerSelections.FindOrAdd(Layer)=State==ECheckBoxState::Checked;}
TSharedRef<SWidget> SGeoNavMapWindow::MakeOptionRow(FName Option,const FText& Label){return SNew(SCheckBox).IsChecked_Lambda([this,Option](){return FeatureSelections.FindRef(Option)?ECheckBoxState::Checked:ECheckBoxState::Unchecked;}).OnCheckStateChanged_Lambda([this,Option](ECheckBoxState State){HandleOptionChanged(Option,State);})[SNew(STextBlock).Text(Label)];}
void SGeoNavMapWindow::HandleOptionChanged(FName Option,ECheckBoxState State){FeatureSelections.FindOrAdd(Option)=State==ECheckBoxState::Checked;}
void SGeoNavMapWindow::SetBounds(double W,double S,double E,double N){SelectedBounds.West=W;SelectedBounds.South=S;SelectedBounds.East=E;SelectedBounds.North=N;StatusText=SelectedBounds.IsValid()?LOCTEXT("Selected","Area selected. Exact geometry received; validating layer selections is now possible."):LOCTEXT("NoArea","No geographic area selected.");}
void SGeoNavMapWindow::SetGeometry(const FString& GeoJson){SelectedGeometryGeoJson=GeoJson;}
FText SGeoNavMapWindow::GetBoundsText()const{if(!SelectedBounds.IsValid())return LOCTEXT("NoSelection","No area selected.");return FText::FromString(FString::Printf(TEXT("W %.6f | S %.6f\nE %.6f | N %.6f"),SelectedBounds.West,SelectedBounds.South,SelectedBounds.East,SelectedBounds.North));}
FText SGeoNavMapWindow::GetAreaText()const{return FText::FromString(FString::Printf(TEXT("Approx. bounds area: %.3f km²"),SelectedBounds.GetApproximateAreaSquareKilometers()));}
FText SGeoNavMapWindow::GetStatusText()const{return StatusText;}
FReply SGeoNavMapWindow::HandleImport(){
 if(bImportInProgress){StatusText=LOCTEXT("ImportRunning","An OSM import is already running.");return FReply::Handled();}
 if(!SelectedBounds.IsValid()||SelectedGeometryGeoJson.IsEmpty()){StatusText=LOCTEXT("NeedArea","Draw a valid rectangle or polygon on the map first.");return FReply::Handled();}
 TArray<EGeoNavLayer> SelectedLayers;
 for(const auto& Pair:LayerSelections)if(Pair.Value)SelectedLayers.Add(Pair.Key);
 if(SelectedLayers.IsEmpty()){StatusText=LOCTEXT("NeedLayers","Select at least one data layer.");return FReply::Handled();}
 bImportInProgress=true;
 StatusText=LOCTEXT("DownloadingOSM","Requesting selected OpenStreetMap features for the drawn polygon...");
 TWeakPtr<SGeoNavMapWindow> WeakThis=StaticCastSharedRef<SGeoNavMapWindow>(AsShared());
 FGeoNavOSMImporter::ImportPolygon(SelectedGeometryGeoJson,SelectedLayers,[WeakThis](bool, int32, const FString& Message){
  AsyncTask(ENamedThreads::GameThread,[WeakThis,Message](){
   if(TSharedPtr<SGeoNavMapWindow> Pinned=WeakThis.Pin()){
    Pinned->bImportInProgress=false;
    Pinned->StatusText=FText::FromString(Message);
   }
  });
 });
 return FReply::Handled();
}
FReply SGeoNavMapWindow::HandleClear(){SelectedBounds=FGeoNavBounds();SelectedGeometryGeoJson.Empty();if(MapBrowser.IsValid())MapBrowser->ExecuteJavascript(TEXT("window.GeoNavClearSelection && window.GeoNavClearSelection();"));StatusText=LOCTEXT("Cleared","Selection cleared.");return FReply::Handled();}
#undef LOCTEXT_NAMESPACE