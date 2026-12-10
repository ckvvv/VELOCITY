#pragma once

#include "GameFramework/Actor.h"
#include "RelayYard.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

USTRUCT(BlueprintType)
struct VELOCITY_API FRelayGatePlacement
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Course")
    FVector Center = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, Category="Course")
    float Yaw = 0.0f;

    UPROPERTY(EditAnywhere, Category="Course", meta=(ClampMin="200"))
    float HalfWidth = 600.0f;
};

UCLASS()
class VELOCITY_API ARelayYard : public AActor
{
    GENERATED_BODY()

public:
    ARelayYard();
    virtual void OnConstruction(const FTransform& Transform) override;
    const TArray<FRelayGatePlacement>& GetRoute() const { return Route; }

private:
    enum class ESurface : uint8
    {
        Road, Concrete, Slate, Facade, Glass, Water, Leaves, Ivory, Signal, Ion, Count
    };

    void Box(ESurface Surface, const FVector& Center, const FVector& Dimensions, float Yaw = 0.0f);
    void Building(const FVector2D& Center, const FVector2D& Footprint, float Height, bool bLightFacade);

    UPROPERTY(EditInstanceOnly, Category="Course")
    TArray<FRelayGatePlacement> Route;

    UPROPERTY()
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> Surfaces;
};
