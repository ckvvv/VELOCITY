#pragma once

#include "GameFramework/Character.h"
#include "VelocityCharacter.generated.h"

class UCameraComponent;
class UInputMappingContext;
class USuperSpeedMovementComponent;
class UVelocityCameraComponent;
class UVelocityRunnerVisuals;
struct FInputActionValue;

UCLASS()
class VELOCITY_API AVelocityCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    explicit AVelocityCharacter(const FObjectInitializer& ObjectInitializer);
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void PawnClientRestart() override;
    virtual void UnPossessed() override;

    UFUNCTION(BlueprintPure, Category="Velocity")
    USuperSpeedMovementComponent* GetSpeedMovement() const;

    bool UsesReducedEffects() const { return bReducedEffects; }

private:
    void CreateInputMappings();
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void LookStick(const FInputActionValue& Value);
    void SetBoost(const FInputActionValue& Value);
    void SetBrake(const FInputActionValue& Value);
    void SetWalk(const FInputActionValue& Value);
    void CycleTier();
    void RestartTrial();
    void ToggleReducedEffects();
    void ToggleAssistance();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Velocity", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UVelocityCameraComponent> SpeedCamera;

    UPROPERTY()
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY()
    TObjectPtr<UVelocityRunnerVisuals> RunnerVisuals;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> InputMappings;

    bool bReducedEffects = false;
};
