#include "ShadyportGallery.h"
#include "ShadyportStreet.h"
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
    if (bDone || (!bThumbs && !FParse::Value(FCommandLine::Get(),TEXT("StreetShots="),Folder))) return;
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
        if (bThumbs)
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
                    int32 Parts=0;
                    for (USceneComponent* Child : StreetRig->GetAttachChildren())
                        if (auto* Part=Cast<USkeletalMeshComponent>(Child)) Parts+=Part->GetSkeletalMeshAsset()!=nullptr;
                    const int32 Wanted=int32(Look[Cut]>0)+int32(Look[Beard]>0 && Look[Beard]<Limit(Beard,S));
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
