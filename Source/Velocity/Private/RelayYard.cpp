#include "RelayYard.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "VelocityPalette.h"

namespace
{
const TCHAR* const SurfaceNames[] = {
    TEXT("Road"), TEXT("Concrete"), TEXT("Slate"), TEXT("Facade"), TEXT("Glass"),
    TEXT("Water"), TEXT("Leaves"), TEXT("Ivory"), TEXT("Signal"), TEXT("Ion")
};
}

ARelayYard::ARelayYard()
{
    PrimaryActorTick.bCanEverTick = false;
    USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(SceneRoot);
    SceneRoot->SetMobility(EComponentMobility::Static);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    for (int32 Index = 0; Index < static_cast<int32>(ESurface::Count); ++Index)
    {
        UInstancedStaticMeshComponent* Group = CreateDefaultSubobject<UInstancedStaticMeshComponent>(
            FName(SurfaceNames[Index]));
        Group->SetupAttachment(SceneRoot);
        Group->SetMobility(EComponentMobility::Static);
        Group->SetStaticMesh(Cube.Object);
        const bool bSolid = Index <= static_cast<int32>(ESurface::Facade);
        Group->SetCollisionProfileName(bSolid ? FName(TEXT("BlockAll")) : FName(TEXT("NoCollision")));
        Group->SetCanEverAffectNavigation(false);
        Group->SetCastShadow(bSolid);
        Surfaces.Add(Group);
    }

    Route = {
        {FVector(1800, 0, 215), 0.0f, 580.0f},
        {FVector(7450, 0, 215), 0.0f, 580.0f},
        {FVector(10000, 1600, 215), 90.0f, 620.0f},
        {FVector(10000, 5100, 215), 90.0f, 620.0f},
        {FVector(8200, 6650, 215), 180.0f, 580.0f},
        {FVector(3750, 6650, 215), 180.0f, 580.0f},
        {FVector(-500, 5000, 215), -90.0f, 600.0f},
        {FVector(-500, 1750, 215), -90.0f, 600.0f}
    };
}

void ARelayYard::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    for (int32 Index = 0; Index < Surfaces.Num(); ++Index)
    {
        Surfaces[Index]->ClearInstances();
        Surfaces[Index]->SetMaterial(0, LoadVelocityMaterial(SurfaceNames[Index]));
    }

    Box(ESurface::Road, FVector(4850, 3150, -140), FVector(15000, 11300, 280));
    Box(ESurface::Water, FVector(4800, 10830, -155), FVector(29000, 5700, 60));
    Box(ESurface::Concrete, FVector(4850, 8340, 12), FVector(15000, 930, 24));
    Box(ESurface::Concrete, FVector(4850, 8750, 51), FVector(15000, 44, 104));
    Box(ESurface::Concrete, FVector(4850, -2450, 52), FVector(15000, 100, 110));
    Box(ESurface::Concrete, FVector(-2580, 3150, 52), FVector(120, 11100, 110));
    Box(ESurface::Concrete, FVector(12280, 3150, 52), FVector(120, 11100, 110));

    for (const double Y : {-1060.0, 1000.0, 5650.0, 7700.0})
    {
        Box(ESurface::Concrete, FVector(4600, Y, 9), FVector(8500, 95, 18));
    }
    for (int32 X = 200; X <= 9500; X += 590)
    {
        Box(ESurface::Ivory, FVector(X, -235, 2), FVector(170, 13, 4));
        Box(ESurface::Ivory, FVector(X, 6900, 2), FVector(170, 13, 4));
    }
    for (int32 Y = 90; Y <= 6600; Y += 555)
    {
        Box(ESurface::Ivory, FVector(-740, Y, 2), FVector(13, 170, 4));
        Box(ESurface::Ivory, FVector(10230, Y, 2), FVector(13, 170, 4));
    }

    Building(FVector2D(2420, 2110), FVector2D(2460, 1830), 1410, false);
    Building(FVector2D(6010, 2020), FVector2D(2800, 1750), 1980, true);
    Building(FVector2D(2560, 4700), FVector2D(2550, 1490), 1790, true);
    Building(FVector2D(6440, 4660), FVector2D(2870, 1670), 1190, false);
    Building(FVector2D(11490, 1540), FVector2D(850, 1730), 1600, true);
    Building(FVector2D(11500, 4660), FVector2D(920, 2200), 2310, false);
    Building(FVector2D(3850, -1760), FVector2D(4300, 1040), 1850, false);
    Building(FVector2D(8250, -1830), FVector2D(2680, 980), 1190, true);
    Building(FVector2D(-1870, 5950), FVector2D(850, 2400), 990, false);
    Building(FVector2D(-1820, 2400), FVector2D(920, 2650), 1230, true);

    // The central gap gives the runner a narrower east-west line between the buildings.
    for (int32 X = 1620; X < 8500; X += 950)
    {
        Box(ESurface::Ivory, FVector(X, 3400, 2), FVector(160, 15, 4));
    }
    for (int32 X = 1800; X < 8500; X += 950)
    {
        Box(ESurface::Slate, FVector(X, 8030, 93), FVector(45, 45, 186));
        Box(ESurface::Ion, FVector(X, 8030, 199), FVector(67, 67, 18));
        Box(ESurface::Concrete, FVector(X, 8500, 30), FVector(540, 260, 60));
        Box(ESurface::Leaves, FVector(X, 8500, 81), FVector(480, 208, 45));
    }

    // A low step, a jump-height barrier and a solid wall share an optional outer lane.
    Box(ESurface::Concrete, FVector(10920, -1040, 16), FVector(150, 1030, 32));
    Box(ESurface::Signal, FVector(10920, -1040, 33), FVector(153, 1035, 4));
    Box(ESurface::Concrete, FVector(11290, -1040, 32), FVector(130, 1030, 64));
    Box(ESurface::Signal, FVector(11290, -1040, 65), FVector(136, 1035, 4));
    Box(ESurface::Concrete, FVector(11920, -1040, 190), FVector(120, 1060, 380));

    for (const FRelayGatePlacement& Gate : Route)
    {
        const FVector Right = FRotator(0, Gate.Yaw, 0).RotateVector(FVector::RightVector);
        for (const double Side : {-1.0, 1.0})
        {
            const FVector Post = Gate.Center + Right * (Gate.HalfWidth + 30.0) * Side;
            Box(ESurface::Slate, Post, FVector(65, 65, Gate.Center.Z * 2.0), Gate.Yaw);
            Box(ESurface::Ion, Post + FVector(0, 0, 137), FVector(79, 79, 59), Gate.Yaw);
        }
        Box(ESurface::Slate, Gate.Center + FVector(0, 0, 217), FVector(62, Gate.HalfWidth * 2 + 128, 36), Gate.Yaw);
        Box(ESurface::Signal, Gate.Center + FVector(0, 0, 232), FVector(67, 340, 13), Gate.Yaw);
    }
}

void ARelayYard::Box(ESurface Surface, const FVector& Center, const FVector& Dimensions, float Yaw)
{
    Surfaces[static_cast<int32>(Surface)]->AddInstance(
        FTransform(FRotator(0.0, Yaw, 0.0), Center, Dimensions / 100.0));
}

void ARelayYard::Building(const FVector2D& Center, const FVector2D& Footprint, float Height, bool bLightFacade)
{
    const ESurface Walls = bLightFacade ? ESurface::Facade : ESurface::Slate;
    Box(ESurface::Concrete, FVector(Center.X, Center.Y, 10),
        FVector(Footprint.X + 155, Footprint.Y + 155, 20));
    Box(Walls, FVector(Center.X, Center.Y, Height / 2.0), FVector(Footprint.X, Footprint.Y, Height));
    Box(ESurface::Concrete, FVector(Center.X, Center.Y, Height + 19),
        FVector(Footprint.X + 40, Footprint.Y + 40, 38));
    Box(Walls, FVector(Center.X - Footprint.X * 0.22, Center.Y, Height + 135),
        FVector(Footprint.X * 0.26, Footprint.Y * 0.42, 240));

    for (float Z = 215; Z < Height - 60; Z += 172)
    {
        for (const double Side : {-1.0, 1.0})
        {
            Box(ESurface::Glass, FVector(Center.X, Center.Y + Side * (Footprint.Y * 0.5 + 4), Z),
                FVector(Footprint.X * 0.84, 12, 86));
            Box(ESurface::Glass, FVector(Center.X + Side * (Footprint.X * 0.5 + 4), Center.Y, Z),
                FVector(12, Footprint.Y * 0.81, 86));
        }
    }
}
