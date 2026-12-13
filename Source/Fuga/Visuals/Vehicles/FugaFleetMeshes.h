#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

namespace FugaFleetMeshes
{
    struct FPart
    {
        FName Name;
        FVector Offset;
        UStaticMesh* Mesh=nullptr;
    };

    bool Load(const TCHAR* Slug,const TCHAR* Paint,TArray<FPart>& Parts);
}
