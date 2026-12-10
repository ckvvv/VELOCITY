#include "VelocityGameMode.h"
#include "Components/BoxComponent.h"
#include "Engine/TriggerBox.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "RelayYard.h"
#include "SuperSpeedMovementComponent.h"
#include "VelocityCharacter.h"
#include "VelocityHUD.h"

AVelocityGameMode::AVelocityGameMode()
{
    DefaultPawnClass = AVelocityCharacter::StaticClass();
    HUDClass = AVelocityHUD::StaticClass();
}

void AVelocityGameMode::BeginPlay()
{
    Super::BeginPlay();
    const TActorIterator<ARelayYard> Yard(GetWorld());
    if (!Yard)
    {
        return;
    }

    FActorSpawnParameters Parameters;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FTransform& YardTransform = Yard->GetActorTransform();
    for (const FRelayGatePlacement& Placement : Yard->GetRoute())
    {
        ATriggerBox* Gate = GetWorld()->SpawnActor<ATriggerBox>(YardTransform.TransformPosition(Placement.Center),
            YardTransform.TransformRotation(FRotator(0.0, Placement.Yaw, 0.0).Quaternion()).Rotator(), Parameters);
        if (!Gate)
        {
            continue;
        }
        UBoxComponent* Sensor = CastChecked<UBoxComponent>(Gate->GetCollisionComponent());
        Sensor->SetBoxExtent(FVector(95.0, Placement.HalfWidth, 225.0));
        Sensor->SetCollisionResponseToAllChannels(ECR_Ignore);
        Sensor->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
        Gate->OnActorBeginOverlap.AddDynamic(this, &AVelocityGameMode::OnGateOverlap);
        Gates.Add(Gate);
    }
}

void AVelocityGameMode::OnGateOverlap(AActor* OverlappedGate, AActor* OtherActor)
{
    if (!Gates.IsValidIndex(NextGate) || Gates[NextGate].Get() != OverlappedGate || !OtherActor->IsA<AVelocityCharacter>())
    {
        return;
    }

    const double Time = GetWorld()->GetTimeSeconds();
    if (NextGate == 0)
    {
        StartTime = Time;
    }
    ++NextGate;
    if (HasFinished())
    {
        FinishTime = Time - StartTime;
        BestTime = BestTime < 0.0 ? FinishTime : FMath::Min(BestTime, FinishTime);
    }
}

bool AVelocityGameMode::GetGateLocation(int32 Index, FVector& OutLocation) const
{
    if (!Gates.IsValidIndex(Index))
    {
        return false;
    }
    OutLocation = Gates[Index]->GetActorLocation();
    return true;
}

double AVelocityGameMode::GetElapsedTime() const
{
    if (HasFinished())
    {
        return FinishTime;
    }
    return StartTime >= 0.0 ? GetWorld()->GetTimeSeconds() - StartTime : 0.0;
}

void AVelocityGameMode::ResetTrial(AVelocityCharacter& Runner)
{
    AController* Driver = Runner.GetController();
    if (!Driver)
    {
        return;
    }
    const AActor* Start = FindPlayerStart(Driver);
    if (Start && Runner.TeleportTo(Start->GetActorLocation(), Start->GetActorRotation()))
    {
        Runner.GetCharacterMovement()->StopMovementImmediately();
        Driver->SetControlRotation(FRotator(-8.0, Start->GetActorRotation().Yaw, 0.0));
        NextGate = 0;
        StartTime = -1.0;
        FinishTime = -1.0;
    }
}
