#include "VelocityHUD.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "SuperSpeedMovementComponent.h"
#include "VelocityCharacter.h"
#include "VelocityGameMode.h"

namespace
{
const FLinearColor Background(0.023f, 0.047f, 0.072f, 0.89f);
const FLinearColor Ink(0.93f, 0.97f, 0.99f);
const FLinearColor Secondary(0.67f, 0.77f, 0.83f);
const FLinearColor Cyan(0.28f, 0.97f, 0.94f);
const FLinearColor Amber(1.0f, 0.69f, 0.31f);
}

void AVelocityHUD::DrawHUD()
{
    Super::DrawHUD();
    const AVelocityCharacter* Runner = Cast<AVelocityCharacter>(GetOwningPawn());
    const AVelocityGameMode* Mode = GetWorld()->GetAuthGameMode<AVelocityGameMode>();
    if (!Canvas || !Runner || !Mode)
    {
        return;
    }

    const float Scale = FMath::Clamp(Canvas->ClipY / 900.0f, 0.56f, 2.0f);
    const float Inset = 25.0f * Scale;
    const USuperSpeedMovementComponent* Movement = Runner->GetSpeedMovement();
    const int32 Speed = FMath::RoundToInt(Movement->Velocity.Size2D() * 0.036);

    DrawRect(Background, Inset, Inset, 290.0f * Scale, 90.0f * Scale);
    DrawRect(Cyan, Inset, Inset, 3.0f * Scale, 90.0f * Scale);
    Label(TEXT("KESTREL BAY  /  RELAY YARD"), 14.0f * Scale + Inset, 8.0f * Scale + Inset, Scale, Cyan);
    const FString Objective = Mode->HasFinished() ? TEXT("Course complete") :
        FString::Printf(TEXT("Gate %d / %d"), Mode->GetNextGate() + 1, Mode->GetGateCount());
    Label(Objective, 14.0f * Scale + Inset, 28.0f * Scale + Inset, 1.02f * Scale, Ink, true);
    const FString Time = FString::Printf(TEXT("%.2f s"), Mode->GetElapsedTime());
    const FString Timer = Mode->GetBestTime() >= 0.0 ?
        FString::Printf(TEXT("%s  /  BEST %.2f s"), *Time, Mode->GetBestTime()) : Time;
    Label(Timer, 14.0f * Scale + Inset, 63.0f * Scale + Inset, Scale, Secondary);

    const float Bottom = Canvas->ClipY - Inset;
    DrawRect(Background, Inset, Bottom - 105.0f * Scale, 204.0f * Scale, 105.0f * Scale);
    Label(FString::Printf(TEXT("%03d"), Speed), 14.0f * Scale + Inset, Bottom - 101.0f * Scale,
        2.8f * Scale, Ink, true);
    Label(TEXT("KM/H"), 103.0f * Scale + Inset, Bottom - 73.0f * Scale, 0.9f * Scale, Secondary);
    const FString Tier = FString::Printf(TEXT("TIER %d%s"), Movement->GetSpeedTier(),
        Movement->IsBraking() ? TEXT("  /  BRAKING") : TEXT(""));
    Label(Tier, 14.0f * Scale + Inset, Bottom - 40.0f * Scale, Scale, Movement->IsBraking() ? Amber : Cyan);
    DrawRect(Secondary * 0.4f, 14.0f * Scale + Inset, Bottom - 13.0f * Scale, 175.0f * Scale, 3.0f * Scale);
    DrawRect(Cyan, 14.0f * Scale + Inset, Bottom - 13.0f * Scale, 175.0f * Scale * Movement->GetSpeedFraction(),
        3.0f * Scale);

    const float HintsX = Inset + 225.0f * Scale;
    const float HintsY = Bottom - 23.0f * Scale;
    const bool bCompact = Canvas->ClipX / Scale < 900.0f;
    const FString Controls = bCompact ? TEXT("SHIFT Boost   CTRL Brake   X Tier   T Reset") :
        TEXT("SHIFT Boost     CTRL Brake     SPACE Jump     X Tier     T Reset");
    Label(Controls, HintsX, HintsY, Scale, Ink);
    if (!bCompact)
    {
        const FString Options = FString::Printf(TEXT("F6 Reduced effects %s     F7 Steering assist %s"),
            Runner->UsesReducedEffects() ? TEXT("ON") : TEXT("OFF"),
            Movement->TraversalAssistance > 0.5f ? TEXT("HIGH") : TEXT("STANDARD"));
        Label(Options, HintsX, HintsY - 21.0f * Scale, 0.9f * Scale, Secondary);
    }
    DrawRoute(*Mode, Runner->GetActorLocation(), Scale);

    FVector GateLocation;
    FVector2D Marker;
    if (Mode->GetGateLocation(Mode->GetNextGate(), GateLocation) &&
        GetOwningPlayerController()->ProjectWorldLocationToScreen(GateLocation + FVector(0, 0, 280), Marker) &&
        Marker.X > Canvas->ClipX * 0.12f && Marker.X < Canvas->ClipX * 0.88f &&
        Marker.Y > 115.0f * Scale && Marker.Y < Bottom - 90.0f * Scale)
    {
        const int32 Distance = FMath::RoundToInt(FVector::Dist2D(GateLocation, Runner->GetActorLocation()) / 100.0);
        DrawRect(Background, Marker.X - 34.0f * Scale, Marker.Y - 11.0f * Scale, 68.0f * Scale, 25.0f * Scale);
        Label(FString::Printf(TEXT("%d m"), Distance), Marker.X - 24.0f * Scale, Marker.Y - 9.0f * Scale, Scale, Amber);
    }
}

void AVelocityHUD::Label(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, bool bLarge)
{
    FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text),
        bLarge ? GEngine->GetLargeFont() : GEngine->GetSmallFont(), Color);
    Item.Scale = FVector2D(Size);
    Item.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.65f));
    Canvas->DrawItem(Item);
}

void AVelocityHUD::DrawRoute(const AVelocityGameMode& Mode, const FVector& Position, float Scale)
{
    const float Side = 156.0f * Scale;
    const FVector2D TopLeft(Canvas->ClipX - Side - 25.0f * Scale, 25.0f * Scale);
    DrawRect(Background, TopLeft.X, TopLeft.Y, Side, Side * 0.78f);
    const auto ToMap = [TopLeft, Side](const FVector& World)
    {
        return TopLeft + FVector2D(0.1 + 0.8 * FMath::GetMappedRangeValueClamped(FVector2D(-2600, 12400),
            FVector2D(0, 1), World.X), 0.10 + 0.58 * FMath::GetMappedRangeValueClamped(FVector2D(8750, -2450),
            FVector2D(0, 1), World.Y)) * Side;
    };
    const int32 Count = Mode.GetGateCount();
    for (int32 Index = 0; Index < Count; ++Index)
    {
        FVector Current;
        FVector Next;
        if (Mode.GetGateLocation(Index, Current) && Mode.GetGateLocation((Index + 1) % Count, Next))
        {
            const FVector2D Here = ToMap(Current);
            const FVector2D There = ToMap(Next);
            DrawLine(Here.X, Here.Y, There.X, There.Y, Secondary * 0.5f, Scale);
        }
    }
    for (int32 Index = 0; Index < Count; ++Index)
    {
        FVector Gate;
        if (Mode.GetGateLocation(Index, Gate))
        {
            const FVector2D Point = ToMap(Gate);
            const FLinearColor Color = Index == Mode.GetNextGate() ? Amber : Index < Mode.GetNextGate() ? Cyan : Secondary;
            DrawRect(Color, Point.X - 2.5f * Scale, Point.Y - 2.5f * Scale, 5.0f * Scale, 5.0f * Scale);
        }
    }
    const FVector2D Player = ToMap(Position);
    DrawRect(Ink, Player.X - 3.0f * Scale, Player.Y - 3.0f * Scale, 6.0f * Scale, 6.0f * Scale);
}
