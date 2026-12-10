#pragma once

#include <algorithm>
#include <cmath>

namespace VelocityKinematics
{
constexpr double Pi = 3.14159265358979323846;

struct FTuning
{
    double TopSpeed;
    double Acceleration;
    double ReleaseDeceleration;
    double BrakeDeceleration;
    double TurnRadiansPerSecond;
};

struct FState
{
    double Speed;
    double Heading;
};

inline FState Advance(FState State, const FTuning& Profile, double Input, double DesiredHeading,
    bool bBrake, double Assistance, double Seconds)
{
    const double TopSpeed = std::max(1.0, Profile.TopSpeed);
    double Alignment = 1.0;
    if (Input > 0.01)
    {
        if (State.Speed <= 15.0)
        {
            State.Heading = DesiredHeading;
        }
        const double Delta = std::remainder(DesiredHeading - State.Heading, 2.0 * Pi);
        Alignment = std::cos(Delta);
        const double SpeedFraction = std::clamp(State.Speed / TopSpeed, 0.0, 1.0);
        const double TurnLimit = Profile.TurnRadiansPerSecond * Seconds *
            (1.0 + (1.0 - SpeedFraction) * 0.7 + Assistance * 0.45);
        State.Heading += std::clamp(Delta, -TurnLimit, TurnLimit);
    }

    if (bBrake)
    {
        State.Speed = std::max(0.0, State.Speed - Profile.BrakeDeceleration * Seconds);
        return State;
    }

    const double TurnThrottle = 1.0 - (1.0 - std::max(0.0, Alignment)) * (0.65 - Assistance * 0.15);
    const double TargetSpeed = Input > 0.01 ? TopSpeed * Input * TurnThrottle : 0.0;
    if (State.Speed < TargetSpeed)
    {
        // Integrate the acceleration curve analytically within the current movement step.
        constexpr double CurveStrength = 0.65;
        const double Rate = Profile.Acceleration * CurveStrength / TopSpeed;
        const double Remaining = TargetSpeed - State.Speed;
        const double Gain = (Remaining + TopSpeed * (1.0 - CurveStrength) / CurveStrength) *
            -std::expm1(-Rate * Seconds);
        State.Speed += std::min(Remaining, Gain);
    }
    else
    {
        const double Deceleration = Alignment < -0.15 ? Profile.BrakeDeceleration : Profile.ReleaseDeceleration;
        State.Speed = std::max(TargetSpeed, State.Speed - Deceleration * Seconds);
    }
    return State;
}
} // namespace VelocityKinematics
