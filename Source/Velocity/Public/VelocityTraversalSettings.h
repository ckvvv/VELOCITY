#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "VelocityTraversalSettings.generated.h"

USTRUCT(BlueprintType)
struct VELOCITY_API FVelocitySpeedProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1", Units="cm/s"))
    float TopSpeed = 1600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
    float Acceleration = 3400.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
    float ReleaseDeceleration = 3300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
    float BrakeDeceleration = 6900.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1", Units="deg"))
    float CorneringRate = 410.0f;
};

UCLASS(Config=Engine, DefaultConfig, meta=(DisplayName="VELOCITY Traversal"))
class VELOCITY_API UVelocityTraversalSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    UPROPERTY(Config, EditAnywhere, Category="Movement")
    FVelocitySpeedProfile Walk;

    UPROPERTY(Config, EditAnywhere, Category="Movement")
    FVelocitySpeedProfile Jog;

    UPROPERTY(Config, EditAnywhere, Category="Movement")
    TArray<FVelocitySpeedProfile> SpeedTiers;
};
