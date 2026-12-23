#include "ShadyportGuild.h"
#include "ShadyportGallery.h"
#include "ShadyportMenu.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void UShadyportGuild::TestGuildMenu(AShadyportGallery& Gallery)
{
    using namespace ShadyportGuildPage;
    if (MenuTestStep<0 || bBusy || Gallery.IsMenuLoading() || !Registered()) return;
    auto& Page=Gallery.GuildPage;
    // The camera and the door take their time.
    if (Page.bOpen && (!Gallery.Cabinet.View.There() || Page.Spray>0 || Page.bSaving)) return;
    const auto Focus=[&](ERow Kind)
    {
        const auto Items=Rows(*this,Page);
        for (int32 I=0;I<Items.Num() && Items.IsValidIndex(Page.Focus);++I)
        {
            if (Items[Page.Focus].Kind==Kind) return true;
            Gallery.Action(EKeys::Tab);
        }
        return false;
    };
    const auto Choose=[&](ERow Kind)
    {
        if (!Focus(Kind)) return false;
        Gallery.Action(EKeys::Enter);
        return true;
    };
    const auto Shot=[&](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::GetPath(IdentityFile()),Name),true,false);
    };
    bool Ok=false;
    switch (MenuTestStep)
    {
    case 0:
        for (int32 I=0;I<ShadyportMenu::Count && Gallery.MenuRow!=ShadyportMenu::Guild;++I) Gallery.Action(EKeys::Down);
        Gallery.Action(EKeys::Enter);
        Ok=Page.bOpen;
        break;
    case 1:
        Ok=Choose(ERow::StartCreate) && Page.Step==EStep::Create;
        break;
    case 2:
        if (!Focus(ERow::GuildName)) break;
        for (int32 I=0;I<20;++I) Gallery.Action(EKeys::BackSpace);
        Gallery.GuildType(TEXT("TestZoneCrew"));
        if (!Focus(ERow::GuildTag)) break;
        for (int32 I=0;I<3;++I) Gallery.Action(EKeys::BackSpace);
        Gallery.GuildType(TEXT("PTC"));
        if (!Focus(ERow::EmblemShape)) break;
        Gallery.Action(EKeys::Right);
        Shot(TEXT("create.png"));
        Ok=Page.GuildTag==TEXT("PTC") && Page.GuildName==TEXT("TestZoneCrew");
        break;
    case 3: Ok=Choose(ERow::Create); break;
    case 4:
        if (!State.bGuild || State.GuildTag!=TEXT("PTC") || State.bOpen || !Focus(ERow::Side)) break;
        Gallery.Action(EKeys::Left);
        Ok=Page.Side==ShadyportGuild::Civil && Choose(ERow::NewSquad);
        break;
    case 5:
        Ok=State.bSquad && State.SquadSide==2 && State.SquadMembers.Num()==1;
        Shot(TEXT("civil.png"));
        break;
    case 6: Ok=Choose(ERow::StartEdit) && Focus(ERow::GuildOpen); break;
    case 7:
        Gallery.Action(EKeys::Right);
        Ok=Choose(ERow::SaveEdit);
        break;
    case 8:
        if (!State.bOpen) break;
        if (Page.Step!=EStep::Hub) Gallery.Action(EKeys::Escape);
        Ok=Choose(ERow::Member) && Page.Step==EStep::Manage;
        Shot(TEXT("members.png"));
        break;
    case 9:
        Gallery.Action(EKeys::Escape);
        Ok=Choose(ERow::StartRecovery) && Choose(ERow::GenerateRecovery);
        break;
    case 10:
        Ok=Recovery.Len()==43;
        Gallery.Action(EKeys::Escape);
        Ok=Ok && Recovery.IsEmpty();
        break;
    case 11:
        Gallery.Action(EKeys::Escape);
        Ok=!Page.bOpen;
        break;
    default: return;
    }
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GUILD_MENU step=%d ok=%d"),MenuTestStep,int32(Ok));
    MenuTestStep=Ok ? MenuTestStep+1 : -1;
}
#endif
