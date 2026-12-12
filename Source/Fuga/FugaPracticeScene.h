#pragma once
#include "CoreMinimal.h"

class UStaticMeshComponent;
namespace FugaRangeScene
{
    AActor* Group(UWorld* World);
    UStaticMeshComponent* Shape(AActor* Parent,FVector Centre,FVector Size,const TCHAR* Color,bool Soft=false);
    void Label(AActor* Parent,FVector Pos,float Height,const FString& Title);
}
