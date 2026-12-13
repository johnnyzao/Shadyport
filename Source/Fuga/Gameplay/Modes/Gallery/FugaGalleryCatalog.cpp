#include "FugaGallery.h"
#include "FugaPeople.h"
#include "FugaFleet.h"
#include "FugaFacetas.h"
#include "FugaEstaleiro.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetData.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
    EExhibit Resource(const FString& Type, FString& Label)
    {
        if (Type==TEXT("StaticMesh") || Type==TEXT("SkeletalMesh")) { Label=TEXT("Malha"); return EExhibit::Mesh; }
        if (Type==TEXT("Material") || Type.StartsWith(TEXT("MaterialInstance"))) { Label=TEXT("Material"); return EExhibit::Material; }
        if (Type==TEXT("Texture2D")) { Label=TEXT("Textura"); return EExhibit::Texture; }
        if (Type==TEXT("AnimSequence")) { Label=TEXT("Animação"); return EExhibit::Clip; }
        if (Type==TEXT("SoundWave") || Type==TEXT("MetaSoundSource")) { Label=TEXT("Som"); return EExhibit::Sound; }
        if (Type==TEXT("NiagaraSystem")) { Label=TEXT("Efeito"); return EExhibit::Effect; }
        Label=Type;
        return EExhibit::Info;
    }

    FString SearchKey(FString S)
    {
        S.ToLowerInline();
        static const FString Accents=TEXT("áàãâéêíóôõúç"), Plain=TEXT("aaaaeeiooouc");
        for (auto& C : S)
        {
            int32 I;
            if (Accents.FindChar(C,I)) C=Plain[I];
        }
        S.ReplaceCharInline(TEXT('_'),TEXT(' '));
        return S;
    }
}

void AFugaGallery::Catalog()
{
    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    // Editor -game can start before the initial discovery pass has been scheduled.
    if (!FPlatformProperties::RequiresCookedData())
        Registry.ScanPathsSynchronous({TEXT("/Game")});
    Registry.WaitForCompletion();
    TArray<FAssetData> Assets;
    Registry.GetAssetsByPath(TEXT("/Game"),Assets,true,true);
#if !UE_BUILD_SHIPPING
    // Exercise the same discovery path with one extra registry record, only in the test process.
    if (FParse::Param(FCommandLine::Get(),TEXT("GalleryTest")))
    {
        if (const auto* Manny=Assets.FindByPredicate([](const FAssetData& A){return A.AssetName==TEXT("SKM_Manny_Simple");}))
        {
            FAssetData Variant=*Manny;
            Variant.AssetName=TEXT("SKM_Visitante_Simple");
            Assets.Add(Variant);
        }
    }
#endif
    Assets.Sort([](const FAssetData& A,const FAssetData& B){return A.AssetName.LexicalLess(B.AssetName);});
    TArray<FFugaEntry> Technical;
    int32 People=0, Props=0;
    for (const auto& Asset : Assets)
    {
        const FString Path=Asset.PackageName.ToString();
        if (Path.StartsWith(TEXT("/Game/Developers/")) || Path.StartsWith(TEXT("/Game/Collections/"))) continue;
        const FString Type=Asset.AssetClassPath.GetAssetName().ToString();
        if (Type==TEXT("ObjectRedirector")) continue;
        const FString Name=Asset.AssetName.ToString();
        FString Label;
        const EExhibit Kind=Resource(Type,Label);
        Technical.Add({Name,Label,Asset.PackagePath.ToString(),0,Kind,Asset.GetSoftObjectPath().ToString(),{}});
        if (Type!=TEXT("SkeletalMesh")) continue;
        if (Path.StartsWith(TEXT("/Game/Characters/")))
        {
            const FString Title=Name.Replace(TEXT("SKM_"),TEXT("")).Replace(TEXT("_Simple"),TEXT(""));
            const TCHAR* Story = Title==TEXT("Manny") ? TEXT("Depois da missa, vai direto para a oficina do cais.") :
                Title==TEXT("Quinn") ? TEXT("Canta no coro da igreja da Baía. A cruz era da avó.") : TEXT("Corpo em terceira pessoa");
            Items.Add({Title,Title==TEXT("Manny") || Title==TEXT("Quinn") ? TEXT("Jogável") : TEXT("Estudo"),Story,
                3,EExhibit::Person,Path,{},FVector(800+340*(People/3),300+280*(People%3),24),160,184});
            ++People;
        }
    }
    for (int32 I=0;I<Estaleiro::Count;++I)
    {
        const auto& Design=Estaleiro::Designs[I];
        const FVector Stand(700.+320.*(Props/3),-300.-320.*(Props%3),99.);
        Items.Add({Design.Name,Design.Finish,FString::Printf(TEXT("Estaleiro 07   /   %02d   ·   Treino e Último Ferry"),I+1),
            1,EExhibit::Prop,Design.MeshPath(),Design.Asset,Stand,172,46});
        ++Props;
    }
    for (int32 I=0;I<Facetas::Count;++I)
    {
        const auto& F=Facetas::Designs[I];
        Items.Add({F.Name,F.Family,TEXT("Facetas   ·   Doca 07 e Baía"),1,EExhibit::Prop,F.Path(),TEXT("Latch"),
            FVector(700.+320.*I,-1230.,99.),172,32});
    }
    for (int32 Side : {-1,1})
        Items.Add({TEXT("Maré GT"),Side<0 ? TEXT("Poente") : TEXT("Nascente"),TEXT("Garagens da Baía"),
            2,EExhibit::Car,{},TEXT("EngineLoop"),FVector(0,Side*430,18),550,135});
    const auto& Fleet=FugaFleet::Catalog();
    for (int32 I=0;I<Fleet.Num();++I)
    {
        const auto& V=Fleet[I];
        Items.Add({V.Name,V.Variant,TEXT("Estudo · ")+V.Place,2,EExhibit::Fleet,{}, {},
            FVector(3000+1070*(I/2),I%2 ? 555 : -555,18),680,V.Height,I});
    }
    Items.Add({TEXT("Mala"),TEXT("Transporte"),TEXT("Casa de câmbio e ferry"),4,EExhibit::Bag,{},TEXT("CatchBag"),{1590,-300,86},145,53});
    Items.Add({TEXT("Cofre"),TEXT("Fechado"),TEXT("Casa de câmbio"),4,EExhibit::Safe,{},TEXT("Siren"),{1590,-600,22},190,126});
    Items.Add({TEXT("Placa"),TEXT("Treino"),TEXT("Pistas da garagem"),4,EExhibit::Plate,{},TEXT("Chime"),{1590,-910,22},190,145});
    Items.Add({TEXT("Banca"),TEXT("Peixe"),TEXT("Mercado da Maré"),5,EExhibit::Stall,{}, {},{1590,610,18},612,318});
    for (const FString& Name : {FString(TEXT("Duarte")),FString(TEXT("Leonor"))})
    {
        const FString Path=FugaPeople::Path(Name);
        if (!Assets.ContainsByPredicate([&](const FAssetData& A){return A.PackageName.ToString()==Path;})) continue;
        const TCHAR* Story=Name==TEXT("Duarte") ? TEXT("Mecânico do cais. Aos domingos, sai da missa direto para a oficina.") :
            TEXT("Pilota o ferry e canta no coro da igreja da Baía.");
        Items.Add({Name,TEXT("Jogável"),Story,3,EExhibit::Person,Path,{},FVector(800+340*(People/3),300+280*(People%3),24),160,180});
        ++People;
    }
    Items.StableSort([](const FFugaEntry& A,const FFugaEntry& B){return A.Group<B.Group;});
    Items.Reserve(Items.Num()+Technical.Num());
    for (auto& Entry : Technical)
    {
        if (Entry.Kind==EExhibit::Clip) Clips.Add(Items.Num());
        Items.Add(MoveTemp(Entry));
    }
    SearchKeys.Reset();
    Filter();
    UE_LOG(LogTemp,Display,TEXT("FUGA_ESTALEIRO models=%d"),Estaleiro::Count);
    UE_LOG(LogTemp,Display,TEXT("FUGA_GALLERY models=%d assets=%d clips=%d"),Items.Num()-Technical.Num(),Technical.Num(),Clips.Num());
}

void AFugaGallery::Filter()
{
    Results.Reset();
    Row=0;
    const FString Needle=SearchKey(Query);
    // Build the index only on the first non-empty search in this catalogue.
    if (!Needle.IsEmpty() && SearchKeys.IsEmpty())
    {
        SearchKeys.Reserve(Items.Num());
        for (const auto& T : Items)
            SearchKeys.Add(SearchKey(T.Name+TEXT(" ")+T.Variant+TEXT(" ")+T.Place+TEXT(" ")+T.Path));
    }
    for (int32 I=0;I<Items.Num();++I)
    {
        const auto& T=Items[I];
        if (FilterGroup && T.Group!=(FilterGroup==6 ? 0 : FilterGroup)) continue;
        if (Needle.IsEmpty() || SearchKeys[I].Contains(Needle,ESearchCase::CaseSensitive))
            Results.Add(I);
    }
}
