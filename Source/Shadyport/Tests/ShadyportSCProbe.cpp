#include "ShadyportPremiumStore.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportAdminMenu.h"
#include "ShadyportConnection.h"
#include "ShadyportGallery.h"
#include "ShadyportMenu.h"
#include "ShadyportHomeMode.h"
#include "../Commerce/ShadyportLocalCommerce.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "UObject/UObjectIterator.h"

struct FShadyportSCProbe
{
    static void Check(bool Ok,const TCHAR* Stage)
    {
        if (!Ok)
        {
            UE_LOG(LogTemp,Error,TEXT("SC_PROBE FAIL %s"),Stage);
            FPlatformMisc::RequestExit(false);
        }
    }

    static void Run(APlayerController& PC)
    {
        FString Path;
        if (!FParse::Param(FCommandLine::Get(),TEXT("TideProbe")) ||
            !FParse::Value(FCommandLine::Get(),TEXT("SCProfile="),Path) ||
            !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Path),FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("output")))) return;
        const FString Dir=FPaths::GetPath(Path);
        FTimerHandle Timer;
        PC.GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(&PC,[&PC,Dir,Step=0]() mutable
        {
            auto& Wallet=ShadyportSC::Get();
            auto Shot=[&Dir](const FString& Name) { FScreenshotRequest::RequestScreenshot(Dir/(Name+TEXT(".png")),true,false); };
            auto Key=[&PC](FKey Press)
            {
                for (bool Down:{true,false})
                    PC.InputKey(FInputKeyEventArgs(PC.GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                        Press,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            ++Step;
            if (auto* Menu=Cast<AShadyportGallery>(&PC))
            {
                if (PC.GetWorld()->URL.GetOption(TEXT("SCBack="),nullptr))
                {
                    Check(Menu->Store.bOpen && Menu->Store.Finish==1 && !Wallet.Owns(1) && Wallet.Balance()==500,TEXT("trial return"));
                    UE_LOG(LogTemp,Display,TEXT("SC_PROBE DONE balance=%d"),Wallet.Balance());
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                if (Step==1) Shot(TEXT("menu"));
                if (Step==2)
                {
                    Menu->MenuRow=ShadyportMenu::Premium;
                    Menu->Action(EKeys::Enter);
                    Check(Menu->Store.bOpen,TEXT("menu entry"));
                    // The flat Store that My base still opens is what the next steps press.
                    Menu->Store=ShadyportStoreCase::FCase();
                    ShadyportPremiumStore::Open(*Menu);
                }
                if (Step<3) return;
                UShadyportPremiumStore* UI=nullptr;
                for (TObjectIterator<UShadyportPremiumStore> It;It;++It)
                    if (It->GetOwningPlayer()==Menu && It->IsInViewport()) UI=*It;
                if (!UI) { Check(false,TEXT("widget")); return; }
                using A=UShadyportPremiumStore::EAction;
                using D=UShadyportPremiumStore::EDialog;
                switch (Step)
                {
                case 3: Shot(TEXT("store")); break;
                case 4: UI->Activate(A::Buy,0); Check(UI->Dialog==D::Packs,TEXT("shortfall")); break;
                case 5: Shot(TEXT("packs")); break;
                case 6: UI->Activate(A::Exact); Check(UI->Quote==350,TEXT("exact")); break;
                case 7: Shot(TEXT("confirm")); break;
                case 8: UI->Submit(); Check(Wallet.Balance()==1200 && !Wallet.Owns(0),TEXT("credit only")); break;
                case 9: UI->Back(); UI->Activate(A::Buy,0); Check(UI->Dialog==D::Confirm,TEXT("buy")); break;
                case 10: UI->Submit(); Check(Wallet.Balance()==0 && Wallet.Owns(0),TEXT("purchase")); break;
                case 11: Shot(TEXT("receipt")); break;
                case 12: UI->Activate(A::Equip); Check(Wallet.Equipped(0),TEXT("equip")); UI->Activate(A::Inspect); break;
                case 14: Check(UI->Inspection!=nullptr,TEXT("3D")); Shot(TEXT("inspect")); break;
                case 15: UI->Back(); UI->Activate(A::Page,3); break;
                case 16: Shot(TEXT("collection")); break;
                case 17: UI->Back(); AShadyportHomeMode::Travel(Menu); break;
                }
                return;
            }
            if (PC.GetWorld()->URL.GetOption(TEXT("SCTrial="),nullptr))
            {
                if (Step==4) Shot(TEXT("trial"));
                if (Step==5) Key(EKeys::Escape);
                return;
            }
            auto* Home=Cast<AShadyportPlayerController>(&PC);
            if (!Home || !Home->Admin) { Check(false,TEXT("base")); return; }
            auto& Admin=*Home->Admin;
            if (Step==1)
            {
                Key(EKeys::K);
                Check(Admin.bOpen,TEXT("K"));
                for (int32 I=0;I<FShadyportAdminMenu::CategoryCount && Admin.Tab!=FShadyportAdminMenu::Economy;++I) Key(EKeys::Tab);
                Check(Admin.Tab==FShadyportAdminMenu::Economy && Admin.Visible.Num()>=22,TEXT("economy"));
            }
            if (Step==2) Shot(TEXT("admin"));
            if (Step==3)
            {
                Admin.Row=2;
                Key(EKeys::Enter);
                Check(Wallet.Balance()==500,TEXT("admin grant"));
                Admin.Row=0;
                Key(EKeys::Enter);
                Check(ShadyportPremiumStore::IsOpen(),TEXT("admin store"));
            }
            if (Step==4)
            {
                ShadyportPremiumStore::Close(PC);
                Key(EKeys::Escape);
                Check(!Admin.bOpen,TEXT("close"));
            }
            if (Step==5)
            {
                Key(EKeys::F6);
                Check(!ShadyportPremiumStore::IsOpen(),TEXT("no base shortcut"));
                ShadyportPremiumStore::Open(PC);
            }
            if (Step==6)
            {
                for (TObjectIterator<UShadyportPremiumStore> It;It;++It)
                    if (It->GetOwningPlayer()==Home && It->IsInViewport())
                    {
                        It->Activate(UShadyportPremiumStore::EAction::Item,1);
                        It->Activate(UShadyportPremiumStore::EAction::Trial);
                        return;
                    }
                Check(false,TEXT("trial entry"));
            }
        }),.75f,true,2.5f);
    }
};
void RunShadyportSCProbe(APlayerController& PC) { FShadyportSCProbe::Run(PC); }
#endif
