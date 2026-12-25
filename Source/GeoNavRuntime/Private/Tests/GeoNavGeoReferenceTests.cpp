#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "GeoNavGeoReference.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeoNavGeoReferenceRoundTripTest,
    "GeoNav.Runtime.GeoReference.WGS84RoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGeoNavGeoReferenceRoundTripTest::RunTest(const FString& Parameters)
{
    UGeoNavGeoReference* Reference = NewObject<UGeoNavGeoReference>();
    Reference->Origin.Latitude = 40.4093;
    Reference->Origin.Longitude = 49.8671;
    Reference->Origin.AltitudeMeters = 28.0;

    FGeoNavCoordinate Input;
    Input.Latitude = 40.4103;
    Input.Longitude = 49.8684;
    Input.AltitudeMeters = 63.0;

    const FVector World = Reference->GeodeticToWorld(Input);
    const FGeoNavCoordinate Output = Reference->WorldToGeodetic(World);

    TestTrue(TEXT("Origin must be valid"), Reference->IsOriginValid());
    TestTrue(TEXT("World position must be finite"), FMath::IsFinite(World.X) && FMath::IsFinite(World.Y) && FMath::IsFinite(World.Z));
    TestTrue(TEXT("Latitude round trip"), FMath::Abs(Output.Latitude - Input.Latitude) < 1.e-7);
    TestTrue(TEXT("Longitude round trip"), FMath::Abs(Output.Longitude - Input.Longitude) < 1.e-7);
    TestTrue(TEXT("Altitude round trip"), FMath::Abs(Output.AltitudeMeters - Input.AltitudeMeters) < 0.02);
    return true;
}
#endif