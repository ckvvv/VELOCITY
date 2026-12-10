#include "Misc/AutomationTest.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "SuperSpeedMovementComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "VelocityCharacter.h"
#include "VelocityGameMode.h"

namespace
{
class FDriveRelayYard final : public IAutomationLatentCommand
{
public:
    explicit FDriveRelayYard(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        const FWorldContext* Context = GEditor->GetPIEWorldContext();
        UWorld* World = Context ? Context->World() : nullptr;
        APlayerController* Driver = World ? World->GetFirstPlayerController() : nullptr;
        AVelocityCharacter* Runner = Driver ? Cast<AVelocityCharacter>(Driver->GetPawn()) : nullptr;
        AVelocityGameMode* Mode = World ? World->GetAuthGameMode<AVelocityGameMode>() : nullptr;
        if (!Mode || !Runner)
        {
            if (FPlatformTime::Seconds() - StartedAt > 18.0)
            {
                Test.AddError(TEXT("Relay Yard did not start with a possessed runner in PIE."));
                return true;
            }
            return false;
        }

        USuperSpeedMovementComponent& Movement = *Runner->GetSpeedMovement();
        const double Now = World->GetTimeSeconds();
        const double Speed = Movement.Velocity.Size2D();
        const double LocationX = Runner->GetActorLocation().X;
        switch (Phase)
        {
        case EPhase::Initialize:
            Test.TestEqual(TEXT("All eight course triggers loaded"), Mode->GetGateCount(), 8);
            Mode->ResetTrial(*Runner);
            Movement.CycleSpeedTier();
            Movement.CycleSpeedTier();
            SwitchTo(EPhase::InputReady, Now);
            break;
        case EPhase::InputReady:
            if (Now - PhaseStartedAt >= 0.18)
            {
                Key(*Driver, EKeys::W, true);
                Key(*Driver, EKeys::LeftShift, true);
                SwitchTo(EPhase::Accelerate, Now);
            }
            break;
        case EPhase::Accelerate:
            PeakSpeed = FMath::Max(PeakSpeed, Speed);
            if (Now - PhaseStartedAt >= 2.65)
            {
                Test.AddInfo(FString::Printf(TEXT("Peak speed: %.1f cm/s. Gate count passed: %d."),
                    PeakSpeed, Mode->GetNextGate()));
                Test.TestTrue(TEXT("The physical runner reaches tier-three speed"), PeakSpeed > 3950.0);
                Test.TestEqual(TEXT("Swept traversal crossed the first two gates in order"), Mode->GetNextGate(), 2);
                const UCameraComponent* Camera = Runner->FindComponentByClass<UCameraComponent>();
                Test.TestTrue(TEXT("The speed camera widened the field of view"), Camera && Camera->FieldOfView > 98.0f);
                Key(*Driver, EKeys::W, false);
                Key(*Driver, EKeys::LeftControl, true);
                SwitchTo(EPhase::Brake, Now);
            }
            break;
        case EPhase::Brake:
            if (Now - PhaseStartedAt >= 0.72)
            {
                Test.TestTrue(TEXT("Controlled brake stopped the runner before the boundary"), Speed < 10.0 && LocationX < 12100.0);
                Key(*Driver, EKeys::LeftControl, false);
                Key(*Driver, EKeys::W, true);
                SwitchTo(EPhase::Collision, Now);
            }
            break;
        case EPhase::Collision:
            if (Now - PhaseStartedAt >= 3.0)
            {
                Test.AddInfo(FString::Printf(TEXT("Boundary stop: X=%.1f, speed=%.1f cm/s."), LocationX, Speed));
                Test.TestTrue(TEXT("The solid boundary just beyond X=12200 blocked the capsule sweep"),
                    LocationX > 12130.0 && LocationX < 12225.0 && Speed < 110.0);
                Key(*Driver, EKeys::W, false);
                Key(*Driver, EKeys::LeftShift, false);
                Mode->ResetTrial(*Runner);
                Test.TestEqual(TEXT("Reset clears gate progress"), Mode->GetNextGate(), 0);
                SwitchTo(EPhase::GroundBeforeJump, Now);
            }
            break;
        case EPhase::GroundBeforeJump:
            if (Now - PhaseStartedAt >= 0.18)
            {
                Key(*Driver, EKeys::SpaceBar, true);
                SwitchTo(EPhase::Jump, Now);
            }
            break;
        case EPhase::Jump:
            if (Now - PhaseStartedAt >= 0.24)
            {
                Test.TestTrue(TEXT("The runner leaves the ground under character movement"),
                    Movement.IsFalling() && Runner->GetActorLocation().Z > 140.0);
                Key(*Driver, EKeys::SpaceBar, false);
                Mode->ResetTrial(*Runner);
                Movement.CycleSpeedTier();
                Movement.SetBoosting(true);
                SwitchTo(EPhase::Lap, Now);
            }
            break;
        case EPhase::Lap:
            if (Mode->HasFinished())
            {
                Test.AddInfo(FString::Printf(TEXT("Complete simulated driving lap: %.2f seconds."), Mode->GetElapsedTime()));
                Test.TestTrue(TEXT("The complete lap records a session best"), Mode->GetBestTime() > 0.0);
                return true;
            }
            if (Now - PhaseStartedAt >= 40.0)
            {
                Test.AddError(FString::Printf(TEXT("Lap stalled after gate %d."), Mode->GetNextGate()));
                return true;
            }
            FVector Gate;
            if (Mode->GetGateLocation(Mode->GetNextGate(), Gate))
            {
                Runner->AddMovementInput((Gate - Runner->GetActorLocation()).GetSafeNormal2D());
            }
            break;
        }
        return false;
    }

private:
    enum class EPhase { Initialize, InputReady, Accelerate, Brake, Collision, GroundBeforeJump, Jump, Lap };

    static void Key(APlayerController& Driver, FKey KeyName, bool bDown)
    {
        Driver.InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), KeyName,
            bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f, false, FPlatformTime::Cycles64()));
    }

    void SwitchTo(EPhase NewPhase, double Now)
    {
        Phase = NewPhase;
        PhaseStartedAt = Now;
    }

    FAutomationTestBase& Test;
    double StartedAt = FPlatformTime::Seconds();
    double PhaseStartedAt = 0.0;
    double PeakSpeed = 0.0;
    EPhase Phase = EPhase::Initialize;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVelocityPlayInEditorTest, "Velocity.Play.RelayYard",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FVelocityPlayInEditorTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Maps/RelayYard")));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FDriveRelayYard(*this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

#endif
