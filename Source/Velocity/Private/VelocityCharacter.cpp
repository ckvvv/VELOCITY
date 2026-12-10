#include "VelocityCharacter.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "SuperSpeedMovementComponent.h"
#include "VelocityCameraComponent.h"
#include "VelocityGameMode.h"
#include "VelocityRunnerVisuals.h"

AVelocityCharacter::AVelocityCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<USuperSpeedMovementComponent>(
          ACharacter::CharacterMovementComponentName))
{
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    SpeedCamera = CreateDefaultSubobject<UVelocityCameraComponent>(TEXT("SpeedCamera"));
    SpeedCamera->SetupAttachment(GetRootComponent());
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(SpeedCamera, USpringArmComponent::SocketName);
    SpeedCamera->Configure(FollowCamera);
    RunnerVisuals = CreateDefaultSubobject<UVelocityRunnerVisuals>(TEXT("RunnerVisuals"));
}

USuperSpeedMovementComponent* AVelocityCharacter::GetSpeedMovement() const
{
    return CastChecked<USuperSpeedMovementComponent>(GetCharacterMovement());
}

void AVelocityCharacter::CreateInputMappings()
{
    InputMappings = NewObject<UInputMappingContext>(this);
    const auto MakeAction = [this](FName Name, EInputActionValueType Type)
    {
        UInputAction* Action = NewObject<UInputAction>(InputMappings, Name);
        Action->ValueType = Type;
        return Action;
    };
    const auto MapAxis = [this](UInputAction* Action, FKey Key, bool bForward, bool bNegate)
    {
        FEnhancedActionKeyMapping& Mapping = InputMappings->MapKey(Action, Key);
        if (bNegate)
        {
            Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputMappings));
        }
        if (bForward)
        {
            UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(InputMappings);
            Swizzle->Order = EInputAxisSwizzle::YXZ;
            Mapping.Modifiers.Add(Swizzle);
        }
    };
    UInputAction* MoveAction = MakeAction(TEXT("Move"), EInputActionValueType::Axis2D);
    MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
    MapAxis(MoveAction, EKeys::W, true, false);
    MapAxis(MoveAction, EKeys::S, true, true);
    MapAxis(MoveAction, EKeys::A, false, true);
    MapAxis(MoveAction, EKeys::D, false, false);
    InputMappings->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(
        NewObject<UInputModifierDeadZone>(InputMappings));

    UInputAction* LookAction = MakeAction(TEXT("Look"), EInputActionValueType::Axis2D);
    InputMappings->MapKey(LookAction, EKeys::Mouse2D);
    UInputAction* StickAction = MakeAction(TEXT("LookStick"), EInputActionValueType::Axis2D);
    InputMappings->MapKey(StickAction, EKeys::Gamepad_Right2D).Modifiers.Add(
        NewObject<UInputModifierDeadZone>(InputMappings));

    const auto MapButton = [this, &MakeAction](FName Name, FKey Keyboard, FKey Gamepad)
    {
        UInputAction* Action = MakeAction(Name, EInputActionValueType::Boolean);
        InputMappings->MapKey(Action, Keyboard);
        InputMappings->MapKey(Action, Gamepad);
    };
    MapButton(TEXT("Boost"), EKeys::LeftShift, EKeys::Gamepad_RightShoulder);
    MapButton(TEXT("Brake"), EKeys::LeftControl, EKeys::Gamepad_LeftShoulder);
    MapButton(TEXT("Walk"), EKeys::LeftAlt, EKeys::Gamepad_LeftThumbstick);
    MapButton(TEXT("Jump"), EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom);
    MapButton(TEXT("Tier"), EKeys::X, EKeys::Gamepad_FaceButton_Left);
    MapButton(TEXT("Restart"), EKeys::T, EKeys::Gamepad_FaceButton_Right);
    MapButton(TEXT("ReducedEffects"), EKeys::F6, EKeys::Gamepad_DPad_Down);
    MapButton(TEXT("Assistance"), EKeys::F7, EKeys::Gamepad_DPad_Up);
}

void AVelocityCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!Input)
    {
        return;
    }

    if (!InputMappings)
    {
        CreateInputMappings();
    }
    const auto Action = [this](const TCHAR* Name)
    {
        return FindObjectChecked<UInputAction>(InputMappings, Name);
    };
    Input->BindAction(Action(TEXT("Move")), ETriggerEvent::Triggered, this, &AVelocityCharacter::Move);
    Input->BindAction(Action(TEXT("Look")), ETriggerEvent::Triggered, this, &AVelocityCharacter::Look);
    Input->BindAction(Action(TEXT("LookStick")), ETriggerEvent::Triggered, this, &AVelocityCharacter::LookStick);

    const auto BindHeld = [this, Input, &Action](const TCHAR* Name,
        void (AVelocityCharacter::*Handler)(const FInputActionValue&))
    {
        Input->BindAction(Action(Name), ETriggerEvent::Started, this, Handler);
        Input->BindAction(Action(Name), ETriggerEvent::Completed, this, Handler);
        Input->BindAction(Action(Name), ETriggerEvent::Canceled, this, Handler);
    };
    BindHeld(TEXT("Boost"), &AVelocityCharacter::SetBoost);
    BindHeld(TEXT("Brake"), &AVelocityCharacter::SetBrake);
    BindHeld(TEXT("Walk"), &AVelocityCharacter::SetWalk);
    Input->BindAction(Action(TEXT("Jump")), ETriggerEvent::Started, this, &ACharacter::Jump);
    Input->BindAction(Action(TEXT("Jump")), ETriggerEvent::Completed, this, &ACharacter::StopJumping);
    Input->BindAction(Action(TEXT("Jump")), ETriggerEvent::Canceled, this, &ACharacter::StopJumping);
    Input->BindAction(Action(TEXT("Tier")), ETriggerEvent::Started, this, &AVelocityCharacter::CycleTier);
    Input->BindAction(Action(TEXT("Restart")), ETriggerEvent::Started, this, &AVelocityCharacter::RestartTrial);
    Input->BindAction(Action(TEXT("ReducedEffects")), ETriggerEvent::Started, this,
        &AVelocityCharacter::ToggleReducedEffects);
    Input->BindAction(Action(TEXT("Assistance")), ETriggerEvent::Started, this, &AVelocityCharacter::ToggleAssistance);
}

void AVelocityCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();
    if (const APlayerController* Player = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Input =
            ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()))
        {
            Input->AddMappingContext(InputMappings, 0);
        }
    }
}

void AVelocityCharacter::UnPossessed()
{
    if (const APlayerController* Player = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Input =
            ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()))
        {
            Input->RemoveMappingContext(InputMappings);
        }
    }
    Super::UnPossessed();
}

void AVelocityCharacter::Move(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>().GetClampedToMaxSize(1.0);
    const FRotationMatrix CameraYaw(FRotator(0.0, GetControlRotation().Yaw, 0.0));
    AddMovementInput(CameraYaw.GetUnitAxis(EAxis::X), Axis.Y);
    AddMovementInput(CameraYaw.GetUnitAxis(EAxis::Y), Axis.X);
}

void AVelocityCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X * 0.38);
    AddControllerPitchInput(-Axis.Y * 0.32);
}

void AVelocityCharacter::LookStick(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X * 140.0 * GetWorld()->GetDeltaSeconds());
    AddControllerPitchInput(Axis.Y * 100.0 * GetWorld()->GetDeltaSeconds());
}

void AVelocityCharacter::SetBoost(const FInputActionValue& Value)
{
    GetSpeedMovement()->SetBoosting(Value.Get<bool>());
}

void AVelocityCharacter::SetBrake(const FInputActionValue& Value)
{
    GetSpeedMovement()->SetBraking(Value.Get<bool>());
}

void AVelocityCharacter::SetWalk(const FInputActionValue& Value)
{
    GetSpeedMovement()->SetWalkingPace(Value.Get<bool>());
}

void AVelocityCharacter::CycleTier()
{
    GetSpeedMovement()->CycleSpeedTier();
}

void AVelocityCharacter::RestartTrial()
{
    if (AVelocityGameMode* Mode = GetWorld()->GetAuthGameMode<AVelocityGameMode>())
    {
        Mode->ResetTrial(*this);
    }
}

void AVelocityCharacter::ToggleReducedEffects()
{
    bReducedEffects = !bReducedEffects;
    SpeedCamera->SetReducedMotion(bReducedEffects);
}

void AVelocityCharacter::ToggleAssistance()
{
    USuperSpeedMovementComponent* Movement = GetSpeedMovement();
    Movement->TraversalAssistance = Movement->TraversalAssistance > 0.5f ? 0.5f : 1.0f;
}
