#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SCheckBox.h"
#include "GeoNavTypes.h"
class SWebBrowser; class UGeoNavMapBridge;
class SGeoNavMapWindow:public SCompoundWidget{
public:
 SLATE_BEGIN_ARGS(SGeoNavMapWindow){} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 ~SGeoNavMapWindow();
private:
 void SetBounds(double West,double South,double East,double North);
 void SetGeometry(const FString& GeoJson);
 FReply HandleImport(); FReply HandleClear();
 void HandleLayerChanged(EGeoNavLayer Layer,ECheckBoxState State);
 void HandleOptionChanged(FName Option,ECheckBoxState State);
 FText GetBoundsText()const; FText GetAreaText()const; FText GetStatusText()const;
 TSharedRef<SWidget> MakeLayerRow(EGeoNavLayer Layer,const FText& Label);
 TSharedRef<SWidget> MakeOptionRow(FName Option,const FText& Label);
 FGeoNavBounds SelectedBounds;
 FString SelectedGeometryGeoJson;
 TMap<EGeoNavLayer,bool> LayerSelections;
 TMap<FName,bool> FeatureSelections;
 TSharedPtr<SWebBrowser> MapBrowser;
 UGeoNavMapBridge* MapBridge=nullptr;
 FText StatusText;
 bool bImportInProgress=false;
};