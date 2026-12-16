#include "ShadyportGallery.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetData.h"

// Animation clips for the preview of the Vestuário (Espaço).
void AShadyportGallery::Catalog()
{
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    // Editor -game can start before the initial discovery pass has been scheduled.
    if (!FPlatformProperties::RequiresCookedData())
        Registry.ScanPathsSynchronous({TEXT("/Game")});
    Registry.WaitForCompletion();
    TArray<FAssetData> Assets;
    FARFilter Filter;
    Filter.PackagePaths.Add(TEXT("/Game"));
    Filter.bRecursivePaths=true;
    Filter.ClassPaths.Add(FTopLevelAssetPath(TEXT("/Script/Engine"),TEXT("AnimSequence")));
    Registry.GetAssets(Filter,Assets);
    Assets.Sort([](const FAssetData& A,const FAssetData& B){return A.AssetName.LexicalLess(B.AssetName);});
    for (const auto& Asset : Assets)
        Clips.Add({Asset.AssetName.ToString(),Asset.GetSoftObjectPath().ToString()});
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GALLERY clips=%d"),Clips.Num());
}
