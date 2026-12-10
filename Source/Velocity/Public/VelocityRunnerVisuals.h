#pragma once

#include "Components/ActorComponent.h"
#include "VelocityRunnerVisuals.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;
class UStaticMesh;

UCLASS(ClassGroup=(Velocity))
class VELOCITY_API UVelocityRunnerVisuals : public UActorComponent
{
    GENERATED_BODY()

public:
    UVelocityRunnerVisuals();

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
    USceneComponent* AddJoint(FName Name, USceneComponent* Parent, const FVector& Offset);
    void AddPiece(USceneComponent* Parent, const FVector& Center, const FVector& Size, UMaterialInterface* Material,
        const FRotator& Rotation = FRotator::ZeroRotator, bool bRound = false);
    void UpdateTrail(const FVector& Origin, float DeltaTime, float Intensity);

    UPROPERTY()
    TObjectPtr<UStaticMesh> Cube;

    UPROPERTY()
    TObjectPtr<UStaticMesh> Sphere;

    UPROPERTY()
    TObjectPtr<USceneComponent> Rig;

    UPROPERTY()
    TObjectPtr<USceneComponent> Torso;

    UPROPERTY()
    TObjectPtr<USceneComponent> Legs[2];

    UPROPERTY()
    TObjectPtr<USceneComponent> Arms[2];

    UPROPERTY()
    TObjectPtr<UInstancedStaticMeshComponent> Trail;

    TArray<FVector> TrailPoints;
    FVector PreviousOrigin = FVector::ZeroVector;
    float SampleDebt = 0.0f;
    float StridePhase = 0.0f;
    float Heading = 0.0f;
    float GaitBlend = 0.0f;
    bool bHadTrail = false;
};
