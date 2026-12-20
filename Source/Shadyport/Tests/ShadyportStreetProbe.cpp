#include "ShadyportGallery.h"
#include "ShadyportStreet.h"
#include "ShadyportFitting.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
// -StreetShots=<folder> walks every page and choice of the street wardrobe and saves pictures.
// -StreetThumbs=<folder> saves one close-up per choice, in the order of the thumbnail sheet.
void AShadyportGallery::StreetProbe()
{
    using namespace ShadyportStreet;
    static int32 Step=0;
    static double Next=0;
    static bool bDone=false;
    static TArray<TFunction<void()>> Acts;
    static int32 Failures=0;
    FString Folder;
    const bool bThumbs=FParse::Value(FCommandLine::Get(),TEXT("StreetThumbs="),Folder);
    const bool bOutfit=FParse::Value(FCommandLine::Get(),TEXT("StreetOutfitShots="),Folder);
    const bool bRaven=FParse::Value(FCommandLine::Get(),TEXT("RavenShots="),Folder);
    if (bDone || (!bRaven && !bOutfit && !bThumbs && !FParse::Value(FCommandLine::Get(),TEXT("StreetShots="),Folder))) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Next==0) Next=Now+6;
    if (Now<Next || (!Step && !StreetRig)) return;
    Next=Now+(bThumbs ? .45 : .7);
    const auto Shot=[Folder](const FString& Name,bool bUI){ FScreenshotRequest::RequestScreenshot(Folder/(Name+TEXT(".png")),bUI,false); };
    const auto Expect=[](bool bOk,const TCHAR* What)
    {
        if (!bOk) { ++Failures; UE_LOG(LogTemp,Display,TEXT("STREET_PROBE missing %s"),What); }
    };
    if (Acts.IsEmpty())
    {
        if (!bOutfit) WearStreet(Street,0);
        if (bRaven)
        {
            const auto Verify=[this,Expect](bool Female)
            {
                auto* Mesh=StreetRig->GetSkeletalMeshAsset();
                Expect(Mesh && Mesh->GetName()==(Female ? TEXT("SK_Fit12") : TEXT("SK_Rua_M")),TEXT("body"));
                int32 Grooms=0;
                for (USceneComponent* Child : StreetRig->GetAttachChildren())
                {
                    if (Child->ComponentHasTag(TEXT("RavenHair"))) ++Grooms;
                    if (Female)
                        if (auto* Part=Cast<USkeletalMeshComponent>(Child))
                            Expect(!Part->GetSkeletalMeshAsset(),TEXT("legacy part"));
                }
                Expect(Grooms==int32(Female),TEXT("groom count"));
            };
            Acts.Add([this]{ WearStreet(Hero(0),0); OpenStreetSection(0); });
            Acts.Add([this,Verify]{ Verify(false); StreetKey(EKeys::Right); });
            Acts.Add([Shot,Verify]{ Verify(true); Shot(TEXT("raven"),true); });
            Acts.Add([this]{ StreetKey(EKeys::Down); });
            Acts.Add([Shot,Verify]{ Verify(true); Shot(TEXT("face"),true); });
            Acts.Add([this]{ StreetKey(EKeys::Z); });
            Acts.Add([this,Verify]{ Verify(false); WearStreet(Hero(3),0); });
            Acts.Add([this,Verify,Expect]{
                Verify(true);
                FLook Received;
                Expect(Unpack(Pack(Street),Received) && Received==Street,TEXT("replication"));
                StreetKey(EKeys::Enter);
                Expect(ShadyportStreet::Read()==Street,TEXT("saved profile"));
                Action(EKeys::SpaceBar);
            });
            Acts.Add([Shot,Verify]{ Verify(true); Shot(TEXT("motion"),true); });
        }
        else if (bOutfit)
        {
            const auto Verify=[this,Expect](int32 Pieces)
            {
                Expect(StreetPieces==Pieces,TEXT("outfit state"));
                for (int32 Bit : {StreetFitting::Jacket,StreetFitting::Mask})
                {
                    int32 Found=0;
                    for (USceneComponent* Child : StreetRig->GetAttachChildren())
                    {
                        if (!Child->ComponentHasTag(Bit==1 ? TEXT("RuaJacket") : TEXT("RuaMask"))) continue;
                        const auto* Part=Cast<USkeletalMeshComponent>(Child);
                        ++Found;
                        Expect(Part && Part->LeaderPoseComponent.Get()==StreetRig.Get() && Part->IsVisible(),TEXT("outfit leader"));
                        const FString Asset=FString(Bit==1 ? TEXT("SK_Jacket_") : (Pieces&StreetFitting::Onda) ? TEXT("SK_Onda_") : TEXT("SK_Mask_"))+(Street[Sex] ? TEXT("F") : TEXT("M"));
                        Expect(Part && GetNameSafe(Part->GetSkeletalMeshAsset())==Asset,TEXT("outfit asset"));
                        if (Part && Bit==1)
                            Expect(Part->GetMorphTarget(TEXT("Fit_idle0"))>0.f,TEXT("idle correction"));
                    }
                    Expect(Found==((Pieces&(Bit==1 ? Bit : StreetFitting::FaceSlot)) ? 1 : 0),TEXT("outfit component count"));
                }
            };
            for (int32 S=0;S<2;++S)
            {
                Acts.Add([this,S]{ WearStreet(Hero(S ? 3 : 0),0); OpenStreetSection(8); });
                for (int32 Bits=1;Bits<=3;++Bits)
                {
                    Acts.Add([this]{ StreetKey(EKeys::Right); });
                    Acts.Add([Verify,Bits,Shot,S]{ Verify(Bits); Shot(FString::Printf(TEXT("outfit-%d-%d"),S,Bits),true); });
                }
                Acts.Add([this,Verify]{ StreetKey(EKeys::Z); Verify(2); StreetKey(EKeys::Right); });
                for (int32 B=1;B<Limit(Body,S);++B)
                {
                    Acts.Add([this,B]{ ChooseStreet(ShadyportStreet::Body,B); FrameStreet(); });
                    Acts.Add([Verify,Shot,S,B]{ Verify(3); Shot(FString::Printf(TEXT("body-%d-%d"),S,B),true); });
                }
                if (StreetFitting::HasOnda())
                {
                    Acts.Add([this]{ ChooseStreet(ShadyportStreet::Body,0); StreetKey(EKeys::Right); });
                    Acts.Add([Verify,Shot,S]{ Verify(4); Shot(FString::Printf(TEXT("wave-%d"),S),true); });
                    Acts.Add([this]{ StreetKey(EKeys::Right); });
                    Acts.Add([Verify,Shot,S]{ Verify(5); Shot(FString::Printf(TEXT("wave-coat-%d"),S),true); });
                    Acts.Add([this,Verify]{ StreetKey(EKeys::Right); Verify(0); StreetKey(EKeys::Z); Verify(5); });
                }
                Acts.Add([this]{ ChooseStreet(ShadyportStreet::Body,0); FrameStreet(); Action(EKeys::SpaceBar); });
                Acts.Add([Shot,S]{ Shot(FString::Printf(TEXT("motion-%d"),S),true); });
            }
            Acts.Add([this,Verify]{ WearStreet(Street,0); Verify(0); });
        }
        else if (bThumbs)
        {
            static int32 Id=0;
            const auto Add=[this,Shot](FLook Look,int32 Page,int32 Area=INDEX_NONE)
            {
                Acts.Add([this,Look,Page,Area]{ WearStreet(Look); OpenStreetSection(Page); StreetArea=Area; FrameStreet(); });
                Acts.Add([Shot]{ Shot(FString::Printf(TEXT("%03d"),Id++),false); });
            };
            for (int32 I=0;I<Heroes;++I) Add(Hero(I),2);
            for (const int32 F : {Body,Face,Cut,Beard,Makeup,ShadyportStreet::Mark})
                for (int32 S=0;S<2;++S)
                {
                    const bool bShared=F==Makeup || F==ShadyportStreet::Mark;
                    for (int32 I=F==Body || F==Face ? 0 : 1;I<Limit(F,S);++I)
                    {
                        auto Look=Hero(S);
                        for (int32 A=0;A<InkAreas;++A) Look[InkFace+A]=0;
                        Look[ShadyportStreet::Mark]=Look[Makeup]=Look[Beard]=0;
                        Look[Skin]=2;
                        Look[Cut]=F==Cut ? 0 : 1;
                        Look[F]=I;
                        if (F==Makeup) { Look[Shadow]=4; Look[Lips]=3; }
                        Add(Look,F==Body ? 1 : F==Face ? 2 : F==Cut ? 3 : F==Beard ? 4 : F==Makeup ? 5 : 6);
                    }
                    if (bShared) break;
                }
        }
        else
        {
            for (int32 I=0;I<Heroes;++I)
            {
                Acts.Add([this,I]{ WearStreet(Hero(I)); OpenStreetSection(0); });
                Acts.Add([Shot,I]{ Shot(FString::Printf(TEXT("hero%d"),I),true); });
                Acts.Add([this]{ OpenStreetSection(2); });
                Acts.Add([Shot,I]{ Shot(FString::Printf(TEXT("hero%d-face"),I),true); });
            }
            for (int32 P=1;P<8;++P)
            {
                Acts.Add([this,P]{ WearStreet(Hero(P%2 ? 2 : 1)); OpenStreetSection(P); });
                Acts.Add([Shot,P]{ Shot(FString::Printf(TEXT("page%d"),P),true); });
            }
            Acts.Add([this]{ WearStreet(Hero(0)); OpenStreetSection(7); StreetArea=3; FrameStreet(); });
            Acts.Add([Shot]{ Shot(TEXT("back"),true); });
            Acts.Add([this]{ OpenStreetSection(0); Action(EKeys::SpaceBar); });
            Acts.Add([Shot]{ Shot(TEXT("jog"),true); });
            // Every choice of every field has to resolve its mesh and material slots.
            Acts.Add([this,Expect]
            {
                for (int32 S=0;S<2;++S) for (int32 F=1;F<Count;++F) for (int32 I=0;I<Limit(F,S);++I)
                {
                    auto Look=Hero(S);
                    Look[F]=I;
                    ShadyportStreet::Apply(*StreetRig,Look);
                    if (S && RavenAvailable())
                    {
                        Expect(StreetRig->ComponentHasTag(TEXT("Fit12Body")),TEXT("fixed female body"));
                        Expect(StreetRig->GetAttachChildren().ContainsByPredicate([](const USceneComponent* Part)
                            { return Part && Part->ComponentHasTag(TEXT("RavenHair")); }),TEXT("fixed female hair"));
                    }
                    int32 Parts=0;
                    for (USceneComponent* Child : StreetRig->GetAttachChildren())
                        if (auto* Part=Cast<USkeletalMeshComponent>(Child)) Parts+=Part->GetSkeletalMeshAsset()!=nullptr;
                    const int32 Wanted=(S && RavenAvailable()) ? 0 : int32(Look[Cut]>0)+int32(Look[Beard]>0 && Look[Beard]<Limit(Beard,S));
                    if (Parts!=Wanted) Expect(false,*FString::Printf(TEXT("hair sex=%d field=%d choice=%d"),S,F,I));
                }
                ShadyportStreet::Apply(*StreetRig,Street);
                const auto Before=Street;
                ChooseStreet(Skin,(Street[Skin]+1)%Tones);
                Action(EKeys::Z);
                Expect(Street==Before,TEXT("undo"));
                Action(EKeys::Escape);
                Expect(!StreetRig && !bFitting && Display.IsEmpty() && View==EGalleryView::Menu,TEXT("leave"));
            });
            Acts.Add([]{});
            Acts.Add([this,Expect]{ OpenWardrobe(); Expect(bFitting && StreetRig,TEXT("second visit")); });
            Acts.Add([this,Expect]{ Action(EKeys::Escape); Expect(!bFitting,TEXT("leave again")); });
        }
    }
    if (Step<Acts.Num()) { const auto Act=Acts[Step++]; Act(); return; }
    bDone=true;
    UE_LOG(LogTemp,Display,TEXT("STREET_PROBE %s steps=%d failures=%d"),Failures ? TEXT("FAIL") : TEXT("PASS"),Step,Failures);
    FPlatformMisc::RequestExit(false);
}
#endif
