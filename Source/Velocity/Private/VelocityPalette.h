#pragma once

#include "Materials/MaterialInterface.h"

inline UMaterialInterface* LoadVelocityMaterial(const TCHAR* Name)
{
    const FString ObjectPath = FString::Printf(TEXT("/Game/Generated/Materials/M_%s.M_%s"), Name, Name);
    return LoadObject<UMaterialInterface>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn);
}
