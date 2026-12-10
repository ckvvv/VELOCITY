#include "Misc/AutomationTest.h"
#include "VelocityKinematics.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
constexpr VelocityKinematics::FTuning Profile{4200.0, 4700.0, 4500.0, 9800.0, VelocityKinematics::Pi * 1.5};
constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::EngineFilter;

double AccelerateFor(double Seconds, int32 Rate)
{
    VelocityKinematics::FState State{0.0, 0.0};
    const int32 Frames = FMath::RoundToInt(Seconds * Rate);
    for (int32 Frame = 0; Frame < Frames; ++Frame)
    {
        State = VelocityKinematics::Advance(State, Profile, 1.0, 0.0, false, 0.5, 1.0 / Rate);
    }
    return State.Speed;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVelocityAccelerationTest, "Velocity.Traversal.Acceleration", Flags)

bool FVelocityAccelerationTest::RunTest(const FString& Parameters)
{
    const double At30Hz = AccelerateFor(1.0, 30);
    const double At120Hz = AccelerateFor(1.0, 120);
    TestTrue(TEXT("Straight acceleration agrees across timestep rates"), FMath::IsNearlyEqual(At30Hz, At120Hz, 1.e-7));
    TestTrue(TEXT("The runner accelerates smoothly"), At30Hz > 0.0 && At30Hz < Profile.TopSpeed);
    TestEqual(TEXT("Long straight acceleration obeys the selected speed cap"), AccelerateFor(4.0, 120), Profile.TopSpeed);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVelocityBrakeTest, "Velocity.Traversal.BrakingAndCoasting", Flags)

bool FVelocityBrakeTest::RunTest(const FString& Parameters)
{
    using namespace VelocityKinematics;
    const FState Initial{Profile.TopSpeed, 0.0};
    const FState Braking = Advance(Initial, Profile, 1.0, 0.0, true, 0.5, 0.3);
    const FState Coasting = Advance(Initial, Profile, 0.0, 0.0, false, 0.5, 0.3);
    TestTrue(TEXT("Release preserves momentum"), Coasting.Speed > 0.0 && Coasting.Speed < Initial.Speed);
    TestTrue(TEXT("Active braking overrides held acceleration"), Braking.Speed < Coasting.Speed);
    TestEqual(TEXT("Braking reaches rest"), Advance(Braking, Profile, 1.0, 0.0, true, 0.5, 1.0).Speed, 0.0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVelocitySteeringTest, "Velocity.Traversal.Steering", Flags)

bool FVelocitySteeringTest::RunTest(const FString& Parameters)
{
    using namespace VelocityKinematics;
    const FState Initial{Profile.TopSpeed, 0.0};
    const double Corner = Pi * 0.5;
    const FState Standard = Advance(Initial, Profile, 1.0, Corner, false, 0.5, 1.0 / 120.0);
    const FState Assisted = Advance(Initial, Profile, 1.0, Corner, false, 1.0, 1.0 / 120.0);
    TestTrue(TEXT("The turn is bounded and slows an extreme-speed entry"), Standard.Heading > 0.0 &&
        Standard.Heading < Corner && Standard.Speed < Profile.TopSpeed);
    TestTrue(TEXT("High assistance tightens the turn"), Assisted.Heading > Standard.Heading);
    const FState AcrossWrap = Advance({Profile.TopSpeed, Pi - 0.01}, Profile, 1.0, -Pi + 0.01, false, 0.5, 0.01);
    TestTrue(TEXT("Heading wraps across the shortest arc"), AcrossWrap.Heading > Pi - 0.01);
    return true;
}

#endif
