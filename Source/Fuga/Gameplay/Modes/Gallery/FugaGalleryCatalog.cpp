#include "FugaGallery.h"
#include "FugaPeople.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetData.h"

// The Vestuário shows the playable character. Its animation clips stay available
// to the preview (Espaço) without listing the rest of the project.
void AFugaGallery::Catalog()
{
    Items.Add({TEXT("Ladrão"),TEXT("Jogável"),TEXT("Blusão amarelo · Personagem principal"),
        3,EExhibit::Person,FugaPeople::MainMesh,{},FVector::ZeroVector,160,182});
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
    {
        Clips.Add(Items.Num());
        Items.Add({Asset.AssetName.ToString(),TEXT("Animação"),Asset.PackagePath.ToString(),0,EExhibit::Clip,
            Asset.GetSoftObjectPath().ToString(),{}});
    }
    UE_LOG(LogTemp,Display,TEXT("FUGA_GALLERY clips=%d"),Clips.Num());
}
