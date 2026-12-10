#pragma once

#include "GameFramework/SpringArmComponent.h"
#include "VelocityCameraComponent.generated.h"

class UCameraComponent;

UCLASS(ClassGroup=(Velocity))
class VELOCITY_API UVelocityCameraComponent : public USpringArmComponent
{
    GENERATED_BODY()

public:
    UVelocityCameraComponent();
    void Configure(UCameraComponent* InCamera) { Camera = InCamera; }
    void SetReducedMotion(bool bEnabled) { bReduceMotion = bEnabled; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Velocity", meta=(ClampMin="220", ClampMax="750"))
    float BaseDistance = 390.0f;

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
    UPROPERTY()
    TObjectPtr<UCameraComponent> Camera;

    float SpeedBlend = 0.0f;
    bool bReduceMotion = false;
};
