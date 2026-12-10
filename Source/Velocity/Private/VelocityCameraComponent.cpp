#include "VelocityCameraComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"

UVelocityCameraComponent::UVelocityCameraComponent()
{
    TargetArmLength = BaseDistance;
    SetRelativeLocation(FVector(0.0, 0.0, 45.0));
    SocketOffset = FVector(0.0, 20.0, 40.0);
    bUsePawnControlRotation = true;
    bDoCollisionTest = true;
    ProbeSize = 17.0f;
    bEnableCameraLag = true;
    bUseCameraLagSubstepping = true;
    CameraLagSpeed = 17.0f;
    CameraLagMaxDistance = 95.0f;
}

void UVelocityCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* TickFunction)
{
    const FVector Velocity = GetOwner()->GetVelocity();
    const float Speed = static_cast<float>(Velocity.Size2D());
    const float DesiredBlend = bReduceMotion ? 0.0f : FMath::SmoothStep(650.0f, 3800.0f, Speed);
    const float Follow = 1.0f - FMath::Exp(-5.0f * DeltaTime);
    SpeedBlend = FMath::Lerp(SpeedBlend, DesiredBlend, Follow);
    TargetArmLength = BaseDistance + SpeedBlend * 125.0f;
    const FVector Right = FRotationMatrix(FRotator(0.0, GetTargetRotation().Yaw, 0.0)).GetUnitAxis(EAxis::Y);
    const double Sidestep = FVector::DotProduct(Velocity.GetSafeNormal2D(), Right);
    TargetOffset = FMath::Lerp(TargetOffset, Right * (Sidestep * SpeedBlend * 48.0), Follow);
    bEnableCameraLag = !bReduceMotion;

    if (Camera)
    {
        Camera->SetFieldOfView(88.0f + SpeedBlend * 17.0f);
    }
    Super::TickComponent(DeltaTime, TickType, TickFunction);
}
