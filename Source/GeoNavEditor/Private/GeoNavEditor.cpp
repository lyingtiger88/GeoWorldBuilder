#include "GeoNavEditor.h"
#include "GeoNavImportSelection.h"
#include "GeoNavOverpassClient.h"
#include "ToolMenus.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "GeoNavEditor"

namespace
{
    struct FLayerRow { const TCHAR* Label; EGeoNavLayer Layer; };
    const FLayerRow LayerRows[] =
    {
        { TEXT("ساختمان‌ها"), EGeoNavLayer::Buildings },
        { TEXT("خیابان‌ها و جاده‌ها"), EGeoNavLayer::Roads },
        { TEXT("پیاده‌روها و مسیرهای عابر"), EGeoNavLayer::Sidewalks },
        { TEXT("زمین و ارتفاعات"), EGeoNavLayer::Terrain },
        { TEXT("جنگل و پوشش گیاهی"), EGeoNavLayer::Vegetation },
        { TEXT("رودخانه، دریاچه و آب"), EGeoNavLayer::Water },
        { TEXT("پل‌ها و تونل‌ها"), EGeoNavLayer::BridgesAndTunnels },
        { TEXT("نام مکان‌ها و اطلاعات شهری"), EGeoNavLayer::PlacesAndLabels }
    };

    bool ParseLatLon(const FString& Text, FGeoNavGeoCoordinate& OutCoordinate)
    {
        TArray<FString> Parts;
        Text.ParseIntoArray(Parts, TEXT(","), true);
        if (Parts.Num() != 2) return false;
        OutCoordinate.Latitude = FCString::Atod(*Parts[0].TrimStartAndEnd());
        OutCoordinate.Longitude = FCString::Atod(*Parts[1].TrimStartAndEnd());
        OutCoordinate.AltitudeMeters = 0.0;
        return UGeoNavGeoReference::IsValidCoordinate(OutCoordinate);
    }

    bool ReadSelection(const TSharedRef<FGeoNavAreaSelection>& Selection,
        const TSharedPtr<SEditableTextBox>& SouthWestInput,
        const TSharedPtr<SEditableTextBox>& NorthEastInput,
        const TSharedPtr<STextBlock>& StatusText)
    {
        const bool bSWValid = SouthWestInput.IsValid() &&
            ParseLatLon(SouthWestInput->GetText().ToString(), Selection->SouthWest);
        const bool bNEValid = NorthEastInput.IsValid() &&
            ParseLatLon(NorthEastInput->GetText().ToString(), Selection->NorthEast);
        if (!bSWValid || !bNEValid || !Selection->IsValid())
        {
            StatusText->SetText(LOCTEXT("InvalidBounds", "خطا: مختصات نامعتبر است یا جنوب‌غربی/شمال‌شرقی ترتیب درستی ندارد."));
            return false;
        }
        int32 EnabledLayers = 0;
        for (const FGeoNavLayerSelection& Layer : Selection->Layers)
            if (Layer.bEnabled) ++EnabledLayers;
        if (EnabledLayers == 0)
        {
            StatusText->SetText(LOCTEXT("NoLayers", "حداقل یک لایه را انتخاب کنید."));
            return false;
        }
        return true;
    }
}

void FGeoNavEditorModule::StartupModule()
{
    UToolMenus::RegisterStartupCallback(
        FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FGeoNavEditorModule::RegisterMenus));
}

void FGeoNavEditorModule::ShutdownModule()
{
    UToolMenus::UnRegisterStartupCallback(this);
    UToolMenus::UnregisterOwner(this);
}

void FGeoNavEditorModule::RegisterMenus()
{
    FToolMenuOwnerScoped OwnerScoped(this);
    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
    FToolMenuSection& Section = Menu->FindOrAddSection("GeoNav");
    Section.AddMenuEntry("OpenGeoNav",
        LOCTEXT("OpenGeoNav", "GeoNav Map & Import"),
        LOCTEXT("OpenGeoNavTooltip", "Open geographic area and data-layer selection."),
        FSlateIcon(),
        FUIAction(FExecuteAction::CreateRaw(this, &FGeoNavEditorModule::OpenGeoNavWindow)));
}

void FGeoNavEditorModule::OpenGeoNavWindow()
{
    TSharedRef<FGeoNavAreaSelection> Selection = MakeShared<FGeoNavAreaSelection>();
    for (const FLayerRow& Row : LayerRows)
    {
        FGeoNavLayerSelection Layer;
        Layer.Layer = Row.Layer;
        Layer.bEnabled = Row.Layer != EGeoNavLayer::Terrain;
        Selection->Layers.Add(Layer);
    }

    TSharedPtr<SEditableTextBox> SouthWestInput;
    TSharedPtr<SEditableTextBox> NorthEastInput;
    TSharedPtr<STextBlock> StatusText;
    TSharedRef<SVerticalBox> LayerList = SNew(SVerticalBox);

    for (int32 Index = 0; Index < UE_ARRAY_COUNT(LayerRows); ++Index)
    {
        LayerList->AddSlot().AutoHeight().Padding(0, 3)
        [
            SNew(SCheckBox)
            .IsChecked_Lambda([Selection, Index]()
            {
                return Selection->Layers[Index].bEnabled ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
            })
            .OnCheckStateChanged_Lambda([Selection, Index](ECheckBoxState State)
            {
                Selection->Layers[Index].bEnabled = State == ECheckBoxState::Checked;
            })
            [ SNew(STextBlock).Text(FText::FromString(LayerRows[Index].Label)) ]
        ];
    }

    TSharedRef<SWindow> Window = SNew(SWindow)
        .Title(LOCTEXT("WindowTitle", "GeoNav | انتخاب محدوده و لایه‌ها"))
        .ClientSize(FVector2D(1120, 760))
        .SupportsMinimize(true)
        .SupportsMaximize(true);

    Window->SetContent(
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(12)
        [
            SNew(STextBlock).Text(LOCTEXT("Intro", "GeoNav | انتخاب محدوده جغرافیایی و دریافت داده واقعی OpenStreetMap"))
        ]
        + SVerticalBox::Slot().FillHeight(1).Padding(12)
        [
            SNew(SSplitter)
            + SSplitter::Slot().Value(0.68f)
            [
                SNew(SBorder).Padding(12)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(STextBlock).Text(LOCTEXT("MapTitle", "نمای نقشه"))
                    ]
                    + SVerticalBox::Slot().FillHeight(1).Padding(0, 10)
                    [
                        SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center)
                        [
                            SNew(STextBlock).Justification(ETextJustify::Center)
                            .Text(LOCTEXT("MapPlaceholder", "نمایش نقشه تعاملی هنوز پیاده‌سازی نشده است.\n\nدر این مرحله محدوده با مختصات WGS84 تعیین می‌شود و داده برداری واقعی از Overpass دریافت خواهد شد."))
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(STextBlock).Text(LOCTEXT("MapNote", "منبع: OpenStreetMap Overpass | داده برداری، نه تصویر ماهواره‌ای | © OpenStreetMap contributors"))
                    ]
                ]
            ]
            + SSplitter::Slot().Value(0.32f)
            [
                SNew(SBorder).Padding(12)
                [
                    SNew(SScrollBox)
                    + SScrollBox::Slot().Padding(0, 4)
                    [ SNew(STextBlock).Text(LOCTEXT("BoundsTitle", "محدوده WGS84")) ]
                    + SScrollBox::Slot().Padding(0, 3)
                    [ SNew(STextBlock).Text(LOCTEXT("SWLabel", "جنوب غربی: Latitude, Longitude")) ]
                    + SScrollBox::Slot().Padding(0, 3)
                    [ SAssignNew(SouthWestInput, SEditableTextBox).HintText(LOCTEXT("SWHint", "35.6892, 51.3890")) ]
                    + SScrollBox::Slot().Padding(0, 3)
                    [ SNew(STextBlock).Text(LOCTEXT("NELabel", "شمال شرقی: Latitude, Longitude")) ]
                    + SScrollBox::Slot().Padding(0, 3)
                    [ SAssignNew(NorthEastInput, SEditableTextBox).HintText(LOCTEXT("NEHint", "35.6992, 51.3990")) ]
                    + SScrollBox::Slot().Padding(8, 12)
                    [ SNew(STextBlock).Text(LOCTEXT("LayersTitle", "لایه‌های قابل دریافت")) ]
                    + SScrollBox::Slot().Padding(0, 2)
                    [ LayerList ]
                ]
            ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(12)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SAssignNew(StatusText, STextBlock)
                .AutoWrapText(true)
                .Text(LOCTEXT("Status", "وضعیت: محدوده و لایه‌ها را انتخاب کنید."))
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 8)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
                [
                    SNew(SButton).Text(LOCTEXT("ValidateBounds", "اعتبارسنجی محدوده"))
                    .OnClicked_Lambda([Selection, SouthWestInput, NorthEastInput, StatusText]()
                    {
                        if (!ReadSelection(Selection, SouthWestInput, NorthEastInput, StatusText))
                            return FReply::Handled();
                        int32 Enabled = 0;
                        for (const FGeoNavLayerSelection& Layer : Selection->Layers) if (Layer.bEnabled) ++Enabled;
                        StatusText->SetText(FText::Format(LOCTEXT("ValidSelection", "محدوده معتبر است؛ {0} لایه انتخاب شده."), FText::AsNumber(Enabled)));
                        return FReply::Handled();
                    })
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton).Text(LOCTEXT("DownloadOSM", "دریافت داده از OpenStreetMap"))
                    .OnClicked_Lambda([Selection, SouthWestInput, NorthEastInput, StatusText]()
                    {
                        if (!ReadSelection(Selection, SouthWestInput, NorthEastInput, StatusText))
                            return FReply::Handled();

                        StatusText->SetText(LOCTEXT("RequestStarted", "در حال اتصال به overpass-api.de و دریافت داده..."));
                        TWeakPtr<STextBlock> WeakStatus = StatusText;
                        const bool bStarted = FGeoNavOverpassClient::DownloadArea(
                            *Selection,
                            [WeakStatus](int64 Received, int64)
                            {
                                if (TSharedPtr<STextBlock> Text = WeakStatus.Pin())
                                    Text->SetText(FText::Format(LOCTEXT("DownloadProgress", "دریافت داده... {0} بایت دریافت شده"), FText::AsNumber(Received)));
                            },
                            [WeakStatus](const FGeoNavDownloadReport& Report)
                            {
                                if (TSharedPtr<STextBlock> Text = WeakStatus.Pin())
                                {
                                    if (Report.bSucceeded)
                                    {
                                        Text->SetText(FText::FromString(FString::Printf(
                                            TEXT("دریافت و ذخیره موفق | HTTP %d | %d عنصر | ساختمان %d | راه %d | آب %d | پوشش گیاهی %d | مکان %d | %lld بایت | %.2f ثانیه | فایل: %s"),
                                            Report.HttpStatus, Report.ElementCount, Report.BuildingCount,
                                            Report.RoadCount, Report.WaterCount, Report.VegetationCount,
                                            Report.PlaceCount, Report.ResponseBytes, Report.ElapsedSeconds,
                                            *Report.SavedFilePath)));
                                    }
                                    else
                                    {
                                        Text->SetText(FText::FromString(FString::Printf(TEXT("دریافت ناموفق | HTTP %d | %s"), Report.HttpStatus, *Report.Error)));
                                    }
                                }
                                UE_LOG(LogTemp, Display, TEXT("GeoNav Overpass: success=%d http=%d elements=%d bytes=%lld elapsed=%.2f error=%s"),
                                    Report.bSucceeded, Report.HttpStatus, Report.ElementCount, Report.ResponseBytes,
                                    Report.ElapsedSeconds, *Report.Error);
                            });
                        if (!bStarted)
                            StatusText->SetText(LOCTEXT("RequestStartFailed", "درخواست شروع نشد؛ محدوده یا لایه‌های انتخابی را بررسی کنید."));
                        return FReply::Handled();
                    })
                ]
            ]
        ]);

    FSlateApplication::Get().AddWindow(Window);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FGeoNavEditorModule, GeoNavEditor)
