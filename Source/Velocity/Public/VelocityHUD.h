#pragma once

#include "GameFramework/HUD.h"
#include "VelocityHUD.generated.h"

UCLASS()
class VELOCITY_API AVelocityHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void Label(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, bool bLarge = false);
    void DrawRoute(const class AVelocityGameMode& Mode, const FVector& Position, float Scale);
};
