#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "SuperSpeedMovementComponent.generated.h"

struct FVelocitySpeedProfile;

UCLASS(BlueprintType, ClassGroup=(Velocity))
class VELOCITY_API USuperSpeedMovementComponent : public UCharacterMovementComponent
{
    GENERATED_BODY()

public:
    USuperSpeedMovementComponent();

    UFUNCTION(BlueprintCallable, Category="Velocity")
    void SetBoosting(bool bEnabled) { bBoosting = bEnabled; }

    UFUNCTION(BlueprintCallable, Category="Velocity")
    void SetWalkingPace(bool bEnabled) { bWalkingPace = bEnabled; }

    UFUNCTION(BlueprintCallable, Category="Velocity")
    void SetBraking(bool bEnabled) { bBraking = bEnabled; }

    UFUNCTION(BlueprintCallable, Category="Velocity")
    void CycleSpeedTier();

    UFUNCTION(BlueprintPure, Category="Velocity")
    int32 GetSpeedTier() const { return SpeedTier + 1; }

    UFUNCTION(BlueprintPure, Category="Velocity")
    float GetSpeedFraction() const;

    UFUNCTION(BlueprintPure, Category="Velocity")
    bool IsBraking() const { return bBraking; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Velocity", meta=(ClampMin="0", ClampMax="1"))
    float TraversalAssistance = 0.5f;

protected:
    virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
    virtual float GetMaxSpeed() const override;

private:
    const FVelocitySpeedProfile& GetProfile() const;
    int32 SpeedTier = 0;
    bool bBoosting = false;
    bool bWalkingPace = false;
    bool bBraking = false;
};
