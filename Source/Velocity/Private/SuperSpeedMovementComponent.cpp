#include "SuperSpeedMovementComponent.h"
#include "VelocityKinematics.h"
#include "VelocityTraversalSettings.h"

USuperSpeedMovementComponent::USuperSpeedMovementComponent()
{
    MaxAcceleration = 4500.0f;
    JumpZVelocity = 480.0f;
    AirControl = 0.24f;
    FallingLateralFriction = 0.1f;
    GravityScale = 1.18f;
    MaxStepHeight = 43.0f;
    MaxSimulationTimeStep = 1.0f / 120.0f;
    MaxSimulationIterations = 20;
    bOrientRotationToMovement = false;
    bUseControllerDesiredRotation = false;
}

void USuperSpeedMovementComponent::CycleSpeedTier()
{
    const int32 TierCount = GetDefault<UVelocityTraversalSettings>()->SpeedTiers.Num();
    SpeedTier = (SpeedTier + 1) % FMath::Max(TierCount, 1);
}

const FVelocitySpeedProfile& USuperSpeedMovementComponent::GetProfile() const
{
    const UVelocityTraversalSettings& Settings = *GetDefault<UVelocityTraversalSettings>();
    if (bBoosting && Settings.SpeedTiers.IsValidIndex(SpeedTier))
    {
        return Settings.SpeedTiers[SpeedTier];
    }
    return bWalkingPace ? Settings.Walk : Settings.Jog;
}

float USuperSpeedMovementComponent::GetMaxSpeed() const
{
    if (IsMovingOnGround())
    {
        return GetProfile().TopSpeed;
    }
    if (IsFalling())
    {
        // Let the standard air solver carry horizontal take-off momentum.
        return FMath::Max(GetProfile().TopSpeed, static_cast<float>(Velocity.Size2D()));
    }
    return Super::GetMaxSpeed();
}

float USuperSpeedMovementComponent::GetSpeedFraction() const
{
    const UVelocityTraversalSettings& Settings = *GetDefault<UVelocityTraversalSettings>();
    float PeakSpeed = Settings.Jog.TopSpeed;
    for (const FVelocitySpeedProfile& Tier : Settings.SpeedTiers)
    {
        PeakSpeed = FMath::Max(PeakSpeed, Tier.TopSpeed);
    }
    return FMath::Clamp(static_cast<float>(Velocity.Size2D()) / FMath::Max(PeakSpeed, 1.0f), 0.0f, 1.0f);
}

void USuperSpeedMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid,
    float BrakingDeceleration)
{
    if (!IsMovingOnGround() || HasAnimRootMotion() || !HasValidData() || DeltaTime < MIN_TICK_TIME)
    {
        Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
        return;
    }

    const FVelocitySpeedProfile& Profile = GetProfile();
    const VelocityKinematics::FTuning Tuning{Profile.TopSpeed, Profile.Acceleration,
        Profile.ReleaseDeceleration, Profile.BrakeDeceleration, FMath::DegreesToRadians(Profile.CorneringRate)};
    const double InputStrength = FMath::Clamp(
        Acceleration.Size2D() / FMath::Max(static_cast<double>(GetMaxAcceleration()), 1.0), 0.0, 1.0);
    const VelocityKinematics::FState Next = VelocityKinematics::Advance(
        {Velocity.Size2D(), FMath::Atan2(Velocity.Y, Velocity.X)}, Tuning, InputStrength,
        FMath::Atan2(Acceleration.Y, Acceleration.X), bBraking,
        FMath::Clamp(TraversalAssistance, 0.0f, 1.0f), DeltaTime);
    // PhysWalking applies the capsule sweep, step-up and wall slide using this velocity.
    Velocity.X = Next.Speed * FMath::Cos(Next.Heading);
    Velocity.Y = Next.Speed * FMath::Sin(Next.Heading);
}
