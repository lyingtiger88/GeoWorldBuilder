#include "GeoNavGeoReference.h"

namespace GeoNavWGS84
{
    constexpr double A = 6378137.0;
    constexpr double E2 = 6.69437999014e-3;
    constexpr double DegreesToRadians = PI / 180.0;

    FVector ToECEF(const FGeoNavGeoCoordinate& C)
    {
        const double Lat = C.Latitude * DegreesToRadians;
        const double Lon = C.Longitude * DegreesToRadians;
        const double SinLat = FMath::Sin(Lat);
        const double CosLat = FMath::Cos(Lat);
        const double N = A / FMath::Sqrt(1.0 - E2 * SinLat * SinLat);
        return FVector(
            (N + C.AltitudeMeters) * CosLat * FMath::Cos(Lon),
            (N + C.AltitudeMeters) * CosLat * FMath::Sin(Lon),
            (N * (1.0 - E2) + C.AltitudeMeters) * SinLat);
    }
}

bool UGeoNavGeoReference::IsValidCoordinate(const FGeoNavGeoCoordinate& C)
{
    return FMath::IsFinite(C.Latitude) && FMath::IsFinite(C.Longitude) &&
        FMath::IsFinite(C.AltitudeMeters) && C.Latitude >= -90.0 && C.Latitude <= 90.0 &&
        C.Longitude >= -180.0 && C.Longitude <= 180.0;
}

FVector UGeoNavGeoReference::GeographicToLocalENU(const FGeoNavGeoCoordinate& C, const FGeoNavGeoCoordinate& Origin)
{
    if (!IsValidCoordinate(C) || !IsValidCoordinate(Origin)) return FVector::ZeroVector;

    const FVector Delta = GeoNavWGS84::ToECEF(C) - GeoNavWGS84::ToECEF(Origin);
    const double Lat = Origin.Latitude * GeoNavWGS84::DegreesToRadians;
    const double Lon = Origin.Longitude * GeoNavWGS84::DegreesToRadians;
    const double SinLat = FMath::Sin(Lat), CosLat = FMath::Cos(Lat);
    const double SinLon = FMath::Sin(Lon), CosLon = FMath::Cos(Lon);

    const double East = -SinLon * Delta.X + CosLon * Delta.Y;
    const double North = -SinLat * CosLon * Delta.X - SinLat * SinLon * Delta.Y + CosLat * Delta.Z;
    const double Up = CosLat * CosLon * Delta.X + CosLat * SinLon * Delta.Y + SinLat * Delta.Z;
    return FVector(East, North, Up);
}

FGeoNavGeoCoordinate UGeoNavGeoReference::LocalENUToGeographic(const FVector& ENU, const FGeoNavGeoCoordinate& Origin)
{
    FGeoNavGeoCoordinate Result = Origin;
    if (!IsValidCoordinate(Origin)) return Result;

    // Iterative inverse of the local tangent-plane transform; adequate for local project extents.
    const double Lat0 = Origin.Latitude * GeoNavWGS84::DegreesToRadians;
    const double Lon0 = Origin.Longitude * GeoNavWGS84::DegreesToRadians;
    const double SinLat = FMath::Sin(Lat0), CosLat = FMath::Cos(Lat0);
    const double SinLon = FMath::Sin(Lon0), CosLon = FMath::Cos(Lon0);
    const FVector ECEFDelta(
        -SinLon * ENU.X - SinLat * CosLon * ENU.Y + CosLat * CosLon * ENU.Z,
         CosLon * ENU.X - SinLat * SinLon * ENU.Y + CosLat * SinLon * ENU.Z,
         CosLat * ENU.Y + SinLat * ENU.Z);
    const FVector P = GeoNavWGS84::ToECEF(Origin) + ECEFDelta;

    const double Lon = FMath::Atan2(P.Y, P.X);
    const double Rho = FMath::Sqrt(P.X * P.X + P.Y * P.Y);
    double Lat = FMath::Atan2(P.Z, Rho * (1.0 - GeoNavWGS84::E2));
    double Alt = 0.0;
    for (int32 I = 0; I < 8; ++I)
    {
        const double S = FMath::Sin(Lat);
        const double N = GeoNavWGS84::A / FMath::Sqrt(1.0 - GeoNavWGS84::E2 * S * S);
        Alt = Rho / FMath::Max(FMath::Cos(Lat), 1.e-12) - N;
        Lat = FMath::Atan2(P.Z, Rho * (1.0 - GeoNavWGS84::E2 * N / (N + Alt)));
    }
    Result.Latitude = FMath::RadiansToDegrees(Lat);
    Result.Longitude = FMath::RadiansToDegrees(Lon);
    Result.AltitudeMeters = Alt;
    return Result;
}