#include "VelocityRunnerVisuals.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "SuperSpeedMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "VelocityCharacter.h"
#include "VelocityPalette.h"

namespace
{
constexpr int32 TrailSegments = 14;
constexpr float SampleInterval = 0.027f;
}

UVelocityRunnerVisuals::UVelocityRunnerVisuals()
{
    PrimaryComponentTick.bCanEverTick = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Cube = CubeAsset.Object;
    Sphere = SphereAsset.Object;
}

USceneComponent* UVelocityRunnerVisuals::AddJoint(FName Name, USceneComponent* Parent, const FVector& Offset)
{
    USceneComponent* Joint = NewObject<USceneComponent>(GetOwner(), Name);
    GetOwner()->AddInstanceComponent(Joint);
    Joint->SetupAttachment(Parent);
    Joint->SetRelativeLocation(Offset);
    Joint->RegisterComponent();
    return Joint;
}

void UVelocityRunnerVisuals::AddPiece(USceneComponent* Parent, const FVector& Center, const FVector& Size,
    UMaterialInterface* Material, const FRotator& Rotation, bool bRound)
{
    UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(GetOwner());
    GetOwner()->AddInstanceComponent(Piece);
    Piece->SetupAttachment(Parent);
    Piece->SetStaticMesh(bRound ? Sphere : Cube);
    Piece->SetMaterial(0, Material);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetRelativeTransform(FTransform(Rotation, Center, Size / 100.0));
    Piece->RegisterComponent();
}

void UVelocityRunnerVisuals::BeginPlay()
{
    Super::BeginPlay();
    AVelocityCharacter* Character = CastChecked<AVelocityCharacter>(GetOwner());
    USuperSpeedMovementComponent* Movement = Character->GetSpeedMovement();
    AddTickPrerequisiteComponent(Movement);

    UMaterialInterface* Suit = LoadVelocityMaterial(TEXT("Suit"));
    UMaterialInterface* Panel = LoadVelocityMaterial(TEXT("Ivory"));
    UMaterialInterface* Signal = LoadVelocityMaterial(TEXT("Signal"));
    UMaterialInterface* Ion = LoadVelocityMaterial(TEXT("Ion"));
    Heading = static_cast<float>(Character->GetActorRotation().Yaw);
    Rig = AddJoint(TEXT("RunnerRig"), Character->GetRootComponent(),
        FVector(0.0, 0.0, -Character->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    Torso = AddJoint(TEXT("RunnerTorso"), Rig, FVector(0.0, 0.0, 95.0));
    AddPiece(Torso, FVector(0, 0, 3), FVector(26, 40, 24), Suit, FRotator::ZeroRotator, true);
    AddPiece(Torso, FVector(0, 0, 35), FVector(33, 57, 55), Suit, FRotator::ZeroRotator, true);
    AddPiece(Torso, FVector(9, 0, 70), FVector(30, 34, 40), Suit, FRotator::ZeroRotator, true);
    AddPiece(Torso, FVector(19, 0, 75), FVector(14, 30, 11), Ion, FRotator::ZeroRotator, true);
    AddPiece(Torso, FVector(-15, 0, 39), FVector(5, 34, 17), Panel, FRotator(-12, 0, 0));
    AddPiece(Torso, FVector(-17, 0, 35), FVector(5, 20, 5), Signal);

    for (int32 Index = 0; Index < 2; ++Index)
    {
        const float Side = Index == 0 ? -1.0f : 1.0f;
        Legs[Index] = AddJoint(Index == 0 ? TEXT("LeftHip") : TEXT("RightHip"), Rig, FVector(0, 12 * Side, 91));
        AddPiece(Legs[Index], FVector(0, 0, -22), FVector(21, 20, 49), Suit, FRotator::ZeroRotator, true);
        AddPiece(Legs[Index], FVector(-4, 0, -63), FVector(17, 16, 38), Panel,
            FRotator(10, 0, 0), true);
        AddPiece(Legs[Index], FVector(5, 0, -82), FVector(29, 18, 17), Suit,
            FRotator::ZeroRotator, true);

        Arms[Index] = AddJoint(Index == 0 ? TEXT("LeftShoulder") : TEXT("RightShoulder"), Torso,
            FVector(0, 27 * Side, 44));
        AddPiece(Arms[Index], FVector(0, 0, -12), FVector(19, 22, 29), Panel,
            FRotator::ZeroRotator, true);
        AddPiece(Arms[Index], FVector(8, 0, -38), FVector(14, 16, 31), Suit,
            FRotator(-28, 0, 0), true);
        AddPiece(Arms[Index], FVector(14, 0, -49), FVector(11, 13, 13), Signal,
            FRotator::ZeroRotator, true);
    }

    Trail = NewObject<UInstancedStaticMeshComponent>(Character, TEXT("RunnerElectricalTrail"));
    Character->AddInstanceComponent(Trail);
    Trail->SetupAttachment(Character->GetRootComponent());
    Trail->SetAbsolute(true, true, true);
    Trail->SetWorldTransform(FTransform::Identity);
    Trail->SetMobility(EComponentMobility::Movable);
    Trail->SetStaticMesh(Cube);
    Trail->SetMaterial(0, Ion);
    Trail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Trail->SetCanEverAffectNavigation(false);
    Trail->SetCastShadow(false);
    Trail->SetVisibility(false);
    Trail->RegisterComponent();
    TrailPoints.Reserve(TrailSegments + 1);
    for (int32 Index = 0; Index < TrailSegments; ++Index)
    {
        Trail->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector));
    }
}

void UVelocityRunnerVisuals::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    const AVelocityCharacter* Character = CastChecked<AVelocityCharacter>(GetOwner());
    const USuperSpeedMovementComponent* Movement = Character->GetSpeedMovement();
    const FVector Velocity = Movement->Velocity;
    const float Speed = static_cast<float>(Velocity.Size2D());
    const float Fraction = Movement->GetSpeedFraction();
    const bool bInAir = Movement->IsFalling();
    if (Speed > 35.0f)
    {
        Heading = FMath::FixedTurn(Heading, static_cast<float>(Velocity.Rotation().Yaw), 850.0f * DeltaTime);
    }

    const float DesiredGait = bInAir ? 0.0f : FMath::SmoothStep(20.0f, 420.0f, Speed);
    GaitBlend = FMath::Lerp(GaitBlend, DesiredGait, 1.0f - FMath::Exp(-13.0f * DeltaTime));
    StridePhase = FMath::Fmod(StridePhase + DeltaTime * (7.0f + FMath::Min(Speed / 110.0f, 13.0f)), 2.0f * UE_PI);
    const float Pitch = Movement->IsBraking() ? -13.0f * GaitBlend : 20.0f * Fraction + 6.0f * GaitBlend;
    const float Bob = FMath::Abs(FMath::Cos(StridePhase)) * 7.0f * GaitBlend;
    Rig->SetRelativeLocation(FVector(0.0, 0.0, Bob - Character->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    Rig->SetRelativeRotation(FRotator(0.0, Heading - Character->GetActorRotation().Yaw, 0.0));
    Torso->SetRelativeRotation(FRotator(-Pitch, 0.0, 3.0f * FMath::Sin(StridePhase) * GaitBlend));
    const float Swing = FMath::Sin(StridePhase) * GaitBlend;
    Legs[0]->SetRelativeRotation(FRotator(42.0f * Swing + (bInAir ? -21.0f : 0.0f), 0.0, 0.0));
    Legs[1]->SetRelativeRotation(FRotator(-42.0f * Swing + (bInAir ? 34.0f : 0.0f), 0.0, 0.0));
    Arms[0]->SetRelativeRotation(FRotator(-32.0f * Swing - 8.0f, 0.0, -8.0));
    Arms[1]->SetRelativeRotation(FRotator(32.0f * Swing - 8.0f, 0.0, 8.0));

    const FVector Origin = Character->GetActorLocation() - FVector(0.0, 0.0, 54.0) -
        Rig->GetForwardVector() * 28.0;
    const float Intensity = Character->UsesReducedEffects() ? 0.0f : FMath::SmoothStep(850.0f, 3800.0f, Speed);
    UpdateTrail(Origin, DeltaTime, Intensity);
}

void UVelocityRunnerVisuals::UpdateTrail(const FVector& Origin, float DeltaTime, float Intensity)
{
    if (Intensity <= 0.015f || FVector::DistSquared(PreviousOrigin, Origin) > FMath::Square(750.0))
    {
        TrailPoints.Reset();
        SampleDebt = 0.0f;
        if (bHadTrail)
        {
            Trail->SetVisibility(false);
            bHadTrail = false;
        }
        PreviousOrigin = Origin;
        return;
    }

    SampleDebt += DeltaTime;
    const int32 Samples = FMath::Min(FMath::FloorToInt(SampleDebt / SampleInterval), TrailSegments);
    SampleDebt = FMath::Fmod(SampleDebt, SampleInterval);
    for (int32 Index = Samples - 1; Index >= 0; --Index)
    {
        const float Age = SampleDebt + Index * SampleInterval;
        TrailPoints.Insert(FMath::Lerp(PreviousOrigin, Origin,
            FMath::Clamp(1.0f - Age / FMath::Max(DeltaTime, UE_SMALL_NUMBER), 0.0f, 1.0f)), 0);
    }
    TrailPoints.SetNum(FMath::Min(TrailPoints.Num(), TrailSegments), EAllowShrinking::No);
    PreviousOrigin = Origin;
    if (TrailPoints.IsEmpty())
    {
        return;
    }
    if (!bHadTrail)
    {
        Trail->SetVisibility(true);
        bHadTrail = true;
    }

    FVector From = Origin;
    for (int32 Index = 0; Index < TrailSegments; ++Index)
    {
        FTransform Instance(FQuat::Identity, Origin, FVector::ZeroVector);
        if (TrailPoints.IsValidIndex(Index))
        {
            const FVector To = TrailPoints[Index] + FVector(0, 0, Index % 2 == 0 ? 8 : -8) * Intensity;
            const FVector Edge = To - From;
            const double Width = (2.0 + 5.0 * Intensity) * (1.0 - Index / static_cast<double>(TrailSegments));
            if (!Edge.IsNearlyZero())
            {
                Instance = FTransform(FQuat::FindBetweenNormals(FVector::ForwardVector, Edge.GetSafeNormal()),
                    (From + To) * 0.5, FVector(Edge.Size() + 1.5, Width, Width) / 100.0);
            }
            From = To;
        }
        Trail->UpdateInstanceTransform(Index, Instance, false, Index == TrailSegments - 1, true);
    }
}
