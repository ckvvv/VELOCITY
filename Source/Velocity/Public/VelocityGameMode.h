#pragma once

#include "GameFramework/GameModeBase.h"
#include "VelocityGameMode.generated.h"

class ATriggerBox;
class AVelocityCharacter;

UCLASS()
class VELOCITY_API AVelocityGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AVelocityGameMode();
    void ResetTrial(AVelocityCharacter& Runner);
    double GetElapsedTime() const;
    double GetBestTime() const { return BestTime; }
    int32 GetNextGate() const { return NextGate; }
    int32 GetGateCount() const { return Gates.Num(); }
    bool HasFinished() const { return !Gates.IsEmpty() && NextGate == Gates.Num(); }
    bool GetGateLocation(int32 Index, FVector& OutLocation) const;

protected:
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void OnGateOverlap(AActor* OverlappedGate, AActor* OtherActor);

    UPROPERTY()
    TArray<TObjectPtr<ATriggerBox>> Gates;

    int32 NextGate = 0;
    double StartTime = -1.0;
    double FinishTime = -1.0;
    double BestTime = -1.0;
};
