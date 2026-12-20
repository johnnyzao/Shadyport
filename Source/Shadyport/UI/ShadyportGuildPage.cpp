#include "ShadyportGuildPage.h"
#include "ShadyportFicha.h"
#include "ShadyportAlpha.h"
#include "ShadyportConnection.h"
#include "ShadyportNametags.h"
#include "ShadyportGallery.h"
#include "ShadyportMenu.h"
#include "ShadyportSfx.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "ShadyportMaps.h"

using namespace ShadyportGuildPage;

namespace
{
    bool IsBlocked(const UShadyportGuild& Guild,const FString& Player)
    {
        return Guild.State.Blocked.ContainsByPredicate([&](const ShadyportGuild::FSocial& S){ return S.Player==Player; });
    }
}

TArray<FRow> ShadyportGuildPage::Rows(const UShadyportGuild& Guild,const FPage& Page)
{
    TArray<FRow> Out;
    const auto& S=Guild.State;
    const auto AddList=[&Out](ERow Kind,int32 Count,int32 Limit)
    {
        for (int32 I=0;I<FMath::Min(Count,Limit);++I) Out.Add({Kind,I});
    };

    if (Page.Step==EStep::Setup)
    {
        Out.Append({{ERow::Server},{ERow::Name},{ERow::Connect},{ERow::StartRestore},{ERow::Back}});
        return Out;
    }
    if (Page.Step==EStep::Restore)
    {
        Out.Append({{ERow::RecoveryCode},{ERow::RestoreIdentity},{ERow::Cancel}});
        return Out;
    }
    if (Page.Step==EStep::Recovery)
    {
        Out.Append({{ERow::GenerateRecovery},{ERow::RecoveryCode},{ERow::RestoreIdentity},{ERow::Cancel}});
        return Out;
    }
    if (!Guild.Registered())
    {
        Out.Append({{ERow::Server},{ERow::Name},{ERow::Connect},{ERow::StartRestore},{ERow::Back}});
        return Out;
    }
    if (Page.Step==EStep::Blocked)
    {
        for (int32 I=0;I<S.Blocked.Num();++I) Out.Add({ERow::BlockedPlayer,I});
        Out.Add({ERow::Back});
        return Out;
    }
    if (!S.bGuild)
    {
        if (Page.Step==EStep::Create)
        {
            Out.Append({{ERow::GuildName},{ERow::GuildTag},{ERow::EmblemShape},{ERow::EmblemSymbol},
                {ERow::EmblemAccent},{ERow::EmblemColor},{ERow::GuildOpen},{ERow::Create},{ERow::Cancel}});
            return Out;
        }
        if (Page.Step==EStep::Find)
        {
            Out.Add({ERow::Search});
            AddList(ERow::Result,Guild.Found.Num(),MaxResults);
            Out.Add({ERow::Cancel});
            return Out;
        }
        for (int32 I=0;I<S.Incoming.Num();++I) Out.Add({ERow::GuildInvite,I});
        Out.Append({{ERow::StartCreate},{ERow::StartFind},{ERow::StartRecovery},{ERow::StartRestore},{ERow::StartBlocked},{ERow::Back}});
        return Out;
    }

    if (Page.Step==EStep::Edit)
    {
        Out.Append({{ERow::EmblemShape},{ERow::EmblemSymbol},{ERow::EmblemAccent},{ERow::EmblemColor},
            {ERow::GuildOpen},{ERow::SaveEdit},{ERow::Cancel}});
        return Out;
    }
    if (Page.Step==EStep::Social)
    {
        Out.Append({{ERow::DirectPlayer},{ERow::InvitePlayer}});
        AddList(ERow::RecentPlayer,Guild.Recent.Num(),50);
        Out.Add({ERow::Back});
        return Out;
    }
    if (Page.Step==EStep::Members)
    {
        TArray<int32> Order;
        for (int32 I=0;I<S.Members.Num();++I) Order.Add(I);
        Order.StableSort([&S](int32 A,int32 B){ return S.Members[A].bOnline>S.Members[B].bOnline; });
        for (int32 I:Order) Out.Add({ERow::Member,I});
        Out.Add({ERow::Back});
        return Out;
    }
    if (Page.Step==EStep::Manage)
    {
        const ShadyportGuild::FMember* Target=S.Members.FindByPredicate([&](const ShadyportGuild::FMember& M){ return M.Id==Page.SelectedMember; });
        if (Target)
        {
            if (S.Role==2 && Target->Id!=Guild.PlayerId)
            {
                if (Target->Role==0) Out.Add({ERow::Promote});
                if (Target->Role==1) Out.Add({ERow::Demote});
                Out.Append({{ERow::Kick},{ERow::Transfer}});
            }
            else if (S.Role==1 && Target->Role==0) Out.Add({ERow::Kick});
            if (Target->Id!=Guild.PlayerId) Out.Add({IsBlocked(Guild,Target->Id) ? ERow::Unblock : ERow::Block});
        }
        Out.Add({ERow::Back});
        return Out;
    }
    // Hub. Social activity and requests remain visible even when the member list is long.
    AddList(ERow::GuildInvite,S.Incoming.Num(),8);
    if (S.Role>=1) AddList(ERow::GuildRequest,S.Requests.Num(),S.Requests.Num());
    AddList(ERow::GuildSent,S.Sent.Num(),S.Sent.Num());
    if (!S.bSquad) Out.Append({{ERow::Side},{ERow::NewSquad}});
    else
    {
        if (S.SquadLeader==Guild.PlayerId && S.SquadMembers.Num()+S.SquadPending.Num()<ShadyportGuild::MaxSquad)
            Out.Add({ERow::Recruit});
        Out.Append({{ERow::Enter},{ERow::LeaveSquad}});
    }
    Out.Add({ERow::Availability});
    if (S.Role>=1) Out.Add({ERow::StartSocial});
    Out.Append({{ERow::StartMembers},{ERow::StartBlocked},{ERow::StartRecovery}});
    if (S.Role==2) Out.Add({ERow::StartEdit});
    if (S.Role==2) Out.Add({ERow::Dissolve});
    Out.Add({ERow::LeaveGuild});
    Out.Add({ERow::Back});
    return Out;
}

FString ShadyportGuildPage::DefaultName()
{
    const FString Signed=FShadyportFicha::StoredName();
    if (!Signed.IsEmpty()) return Signed;
    FString Name;
    for (TCHAR C : FString(FPlatformProcess::UserName()))
        if (FChar::IsAlnum(C) && C<128) Name.AppendChar(C);
    return ShadyportNametags::CleanName(Name,FMath::Rand());
}

bool ShadyportGuildPage::IsField(ERow Kind)
{
    return Kind==ERow::Server || Kind==ERow::Name || Kind==ERow::GuildName || Kind==ERow::GuildTag ||
        Kind==ERow::Search || Kind==ERow::DirectPlayer || Kind==ERow::RecoveryCode;
}

FString* ShadyportGuildPage::Field(FPage& Page,ERow Kind)
{
    switch (Kind)
    {
    case ERow::Server: return &Page.Server;
    case ERow::Name: return &Page.Name;
    case ERow::GuildName: return &Page.GuildName;
    case ERow::GuildTag: return &Page.GuildTag;
    case ERow::Search: return &Page.Search;
    case ERow::DirectPlayer: return &Page.DirectPlayer;
    case ERow::RecoveryCode: return &Page.RecoveryCode;
    default: return nullptr;
    }
}

bool ShadyportGuildPage::Accepts(ERow Kind,TCHAR C,int32 Length)
{
    const bool bAlnum=(C>='0' && C<='9') || (C>='a' && C<='z') || (C>='A' && C<='Z');
    switch (Kind)
    {
    case ERow::Server: return Length<64 && (bAlnum || C=='.' || C==':' || C=='/' || C=='-');
    case ERow::Name: return Length<10 && (bAlnum || C=='_' || C=='-');
    case ERow::GuildName: return Length<20 && (bAlnum || C==' ' || C=='\'' || C=='.' || C=='-');
    case ERow::GuildTag: return Length<3 && ((C>='a' && C<='z') || (C>='A' && C<='Z'));
    case ERow::Search: return Length<28 && (bAlnum || C==' ' || C=='#' || C=='-' || C=='_');
    case ERow::DirectPlayer: return Length<32 && (bAlnum || C=='#' || C=='_' || C=='-');
    case ERow::RecoveryCode: return Length<43 && (bAlnum || C=='-' || C=='_');
    default: return false;
    }
}

TArray<const ShadyportGuild::FMember*> ShadyportGuildPage::Recruits(const UShadyportGuild& Guild,int32 RequestedSide)
{
    TArray<const ShadyportGuild::FMember*> Out;
    const int32 Side=Guild.State.bSquad ? Guild.State.SquadSide :
        (RequestedSide>=0 ? RequestedSide : ShadyportGuild::Thief);
    for (const auto& M : Guild.State.Members)
        if (M.Id!=Guild.PlayerId && (M.Side<0 || M.Side==Side) && M.Size==0 && !IsBlocked(Guild,M.Id) && M.Squad.IsEmpty() && !Guild.State.SquadPending.Contains(M.Id)) Out.Add(&M);
    Out.StableSort([](const ShadyportGuild::FMember& A,const ShadyportGuild::FMember& B){ return A.bOnline>B.bOnline; });
    return Out;
}

void ShadyportGuildPage::CycleDesign(FPage& Page,ERow Kind,int32 Direction)
{
    uint8* Value=nullptr;
    int32 Count=0;
    switch (Kind)
    {
    case ERow::EmblemShape: Value=&Page.Design.Shape; Count=ShadyportGuildEmblem::ShapeCount; break;
    case ERow::EmblemSymbol: Value=&Page.Design.Symbol; Count=ShadyportGuildEmblem::SymbolCount; break;
    case ERow::EmblemAccent: Value=&Page.Design.Accent; Count=ShadyportGuildEmblem::AccentCount; break;
    case ERow::EmblemColor: Value=&Page.Design.Color; Count=ShadyportGuildEmblem::ColorCount; break;
    default: return;
    }
    *Value=uint8((*Value+Count+(Direction<0 ? -1 : 1))%Count);
}

FString ShadyportGuildPage::DesignValue(const FPage& Page,ERow Kind)
{
    switch (Kind)
    {
    case ERow::EmblemShape: return ShadyportGuildEmblem::ShapeName(Page.Design.Shape);
    case ERow::EmblemSymbol: return ShadyportGuildEmblem::SymbolName(Page.Design.Symbol);
    case ERow::EmblemAccent: return ShadyportGuildEmblem::AccentName(Page.Design.Accent);
    case ERow::EmblemColor: return ShadyportGuildEmblem::ColorName(Page.Design.Color);
    default: return FString();
    }
}

FString ShadyportGuildPage::AvailabilityName(int32 Value)
{
    static const TCHAR* Names[]={TEXT("Available"),TEXT("Ready for loot"),TEXT("Ready for patrol"),TEXT("Busy"),TEXT("Do not disturb")};
    return Names[FMath::Clamp(Value,0,4)];
}

FString ShadyportGuildPage::HostAddress()
{
    const auto& Found=ShadyportAlpha::HostAddresses();
    return (Found.IsEmpty() ? FString(TEXT("127.0.0.1")) : Found[0])+TEXT(":7777");
}

void AShadyportGallery::OpenGuild()
{
    bMenuBootDone=true;
    bMap=bBase=bAlphaPage=false;
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    GuildPage=FPage();
    GuildPage.bOpen=true;
    GuildPage.Server=Guild->Url;
    GuildPage.Name=Guild->Registered() ? Guild->Alias : DefaultName();
    GuildPage.Design=ShadyportNametags::Prefs().Guild;
    GuildPage.GuildName=GuildPage.Design.Name;
    GuildPage.GuildTag=GuildPage.Design.Tag;
    GuildPage.bGuildOpen=false;
    if (Guild->Registered()) Guild->Refresh();
    else
    {
        Guild->Register(GuildPage.Name);
        GuildPage.bTried=true;
    }
    Status.Reset();
    Guild->Error.Reset();
}

void AShadyportGallery::GuildType(const FString& Typed)
{
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    const auto List=Rows(*Guild,GuildPage);
    if (!List.IsValidIndex(GuildPage.Focus)) return;
    const ERow Kind=List[GuildPage.Focus].Kind;
    FString* Text=Field(GuildPage,Kind);
    if (!Text) return;
    for (TCHAR C : Typed)
        if (Accepts(Kind,C,Text->Len())) Text->AppendChar(Kind==ERow::GuildTag ? FChar::ToUpper(C) : C);
}

void AShadyportGallery::GuildGo()
{
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    const auto& S=Guild->State;
    if (!S.bLaunch) return;
    if (S.Launch.Address.IsEmpty())
    {
        if (!GuildPage.bFetchRequested) Guild->FetchLaunch();
        GuildPage.bFetchRequested=true;
        GuildPage.bGo=true;
        return;
    }
    GuildPage.bGo=false;
    auto* Link=GetGameInstance()->GetSubsystem<UShadyportConnection>();
    Link->bAlpha=false;
    Link->Notice.Reset();
    Link->LastProfile=S.SquadSide;
    const FString Options=Guild->TravelOptions()+FString::Printf(TEXT("?Garagem=%d"),GarageCarIndex);
    ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Fire,true);
    if (S.SquadLeader==Guild->PlayerId)
    {
        Status=TEXT("Opening Porto/Gaia for your squad…");
        UGameplayStatics::OpenLevel(this,FName(ShadyportMaps::TwinPath),true,TEXT("listen")+Options);
    }
    else
    {
        Link->LastAddress=S.Launch.Address;
        Status=TEXT("Joining your squad…");
        ClientTravel(S.Launch.Address+Options,TRAVEL_Absolute);
    }
}

void AShadyportGallery::GuildTick(float Dt)
{
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    Guild->Poll(Dt,GuildPage.bOpen);
    if (!GuildPage.bOpen) return;
    if (!Guild->Registered() && GuildPage.bTried && !Guild->bBusy && !Guild->Error.IsEmpty() && GuildPage.Step!=EStep::Restore)
        GuildPage.Step=EStep::Setup;
    if (Guild->State.bGuild && (GuildPage.Step==EStep::Create || GuildPage.Step==EStep::Find || GuildPage.Step==EStep::Setup))
        GuildPage.Step=EStep::Hub;
    if (Guild->Registered() && GuildPage.Step==EStep::Setup) GuildPage.Step=EStep::Hub;
    const int32 Count=Rows(*Guild,GuildPage).Num();
    GuildPage.Focus=FMath::Clamp(GuildPage.Focus,0,FMath::Max(0,Count-1));
    GuildPage.Scroll=FMath::Clamp(GuildPage.Scroll,0,FMath::Max(0,Count-VisibleRows));
    if (GuildPage.Focus<GuildPage.Scroll) GuildPage.Scroll=GuildPage.Focus;
    if (GuildPage.Focus>=GuildPage.Scroll+VisibleRows) GuildPage.Scroll=GuildPage.Focus-VisibleRows+1;
    if (GuildPage.Step==EStep::Members)
    {
        const auto MemberRows=Rows(*Guild,GuildPage);
        if (MemberRows.IsValidIndex(GuildPage.Focus) && MemberRows[GuildPage.Focus].Kind==ERow::Member &&
            Guild->State.Members.IsValidIndex(MemberRows[GuildPage.Focus].Index))
            GuildPage.SelectedMember=Guild->State.Members[MemberRows[GuildPage.Focus].Index].Id;
    }
    if (GuildPage.bGo && Guild->State.bLaunch && !Guild->State.Launch.Address.IsEmpty())
    {
        GuildPage.bFetchRequested=false;
        GuildGo();
    }
    else if (GuildPage.bGo && !Guild->bBusy && !Guild->Error.IsEmpty())
    {
        GuildPage.bGo=false;
        GuildPage.bFetchRequested=false;
    }
    else if (GuildPage.bGo && Guild->State.bLaunch && Guild->State.Launch.Address.IsEmpty() &&
        !Guild->bBusy && !GuildPage.bFetchRequested)
    {
        Guild->FetchLaunch();
        GuildPage.bFetchRequested=true;
    }
}

void AShadyportGallery::GuildAction(FKey Key)
{
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    auto List=Rows(*Guild,GuildPage);
    if (List.IsEmpty()) return;
    GuildPage.Focus=FMath::Clamp(GuildPage.Focus,0,List.Num()-1);
    const FRow Row=List[GuildPage.Focus];
    const bool bBack=Key==EKeys::Escape || (Key==EKeys::Enter && Row.Kind==ERow::Back);
    if (bBack)
    {
        if (GuildPage.Step==EStep::Create || GuildPage.Step==EStep::Find || GuildPage.Step==EStep::Setup ||
            GuildPage.Step==EStep::Social || GuildPage.Step==EStep::Edit || GuildPage.Step==EStep::Members ||
            GuildPage.Step==EStep::Manage || GuildPage.Step==EStep::Blocked || GuildPage.Step==EStep::Recovery || GuildPage.Step==EStep::Restore)
        {
            Guild->Recovery.Reset(); GuildPage.RecoveryCode.Reset();
            GuildPage.Step=EStep::Hub;
            GuildPage.Focus=GuildPage.Scroll=0;
            GuildPage.bConfirmLeave=GuildPage.bConfirmDissolve=GuildPage.bConfirmManage=false;
        }
        else
        {
            GuildPage.bOpen=false;
            MenuRow=ShadyportMenu::Guild;
            Status.Reset();
        }
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
        return;
    }
    if (Key==EKeys::Down || Key==EKeys::Up || Key==EKeys::Tab || Key==EKeys::MouseScrollDown || Key==EKeys::MouseScrollUp)
    {
        const bool bUp=Key==EKeys::Up || Key==EKeys::MouseScrollUp;
        GuildPage.Focus=(GuildPage.Focus+(bUp ? List.Num()-1 : 1))%List.Num();
        GuildPage.bConfirmLeave=GuildPage.bConfirmDissolve=GuildPage.bConfirmManage=false;
        if (GuildPage.Step==EStep::Members && List.IsValidIndex(GuildPage.Focus) && List[GuildPage.Focus].Kind==ERow::Member &&
            Guild->State.Members.IsValidIndex(List[GuildPage.Focus].Index))
            GuildPage.SelectedMember=Guild->State.Members[List[GuildPage.Focus].Index].Id;
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
        return;
    }
    if (Key==EKeys::BackSpace)
    {
        if (FString* Text=Field(GuildPage,Row.Kind); Text && !Text->IsEmpty()) Text->LeftChopInline(1);
        return;
    }
    if (Key==EKeys::Left || Key==EKeys::Right)
    {
        const int32 Direction=Key==EKeys::Right ? 1 : -1;
        if (Row.Kind==ERow::Side) GuildPage.Side=(GuildPage.Side+3+Direction)%3;
        else if (Row.Kind==ERow::Recruit) GuildPage.Recruit+=Direction;
        else if (Row.Kind==ERow::Availability) Guild->SetAvailability((Guild->Availability+5+Direction)%5);
        else if (Row.Kind==ERow::GuildOpen) GuildPage.bGuildOpen=!GuildPage.bGuildOpen;
        else { CycleDesign(GuildPage,Row.Kind,Direction); }
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Value);
        return;
    }
    if (Key==EKeys::Delete)
    {
        if (Row.Kind==ERow::GuildInvite && Guild->State.Incoming.IsValidIndex(Row.Index)) Guild->ReplyGuild(Guild->State.Incoming[Row.Index].Id,false);
        else if (Row.Kind==ERow::SquadInvite && Guild->State.Invites.IsValidIndex(Row.Index)) Guild->Decline(Guild->State.Invites[Row.Index].Squad);
        else if (Row.Kind==ERow::GuildRequest && Guild->State.Requests.IsValidIndex(Row.Index)) Guild->ReplyRequest(Guild->State.Requests[Row.Index].Player,false);
        else if (Row.Kind==ERow::GuildSent && Guild->State.Sent.IsValidIndex(Row.Index)) Guild->CancelInvite(Guild->State.Sent[Row.Index].Id);
        else return;
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
        return;
    }
    if (Key!=EKeys::Enter) return;
    if (Row.Kind==ERow::Search) { Guild->Browse(GuildPage.Search); return; }
    if (IsField(Row.Kind)) { GuildPage.Focus=FMath::Min(GuildPage.Focus+1,List.Num()-1); return; }
    if (Row.Kind==ERow::GuildInvite && Guild->State.Incoming.IsValidIndex(Row.Index))
    {
        Guild->ReplyGuild(Guild->State.Incoming[Row.Index].Id,true); return;
    }
    if (Row.Kind==ERow::SquadInvite && Guild->State.Invites.IsValidIndex(Row.Index))
    {
        Guild->Accept(Guild->State.Invites[Row.Index].Squad); return;
    }
    if (Row.Kind==ERow::GuildRequest && Guild->State.Requests.IsValidIndex(Row.Index))
    {
        Guild->ReplyRequest(Guild->State.Requests[Row.Index].Player,true); return;
    }
    if (Row.Kind==ERow::GuildSent && Guild->State.Sent.IsValidIndex(Row.Index))
    {
        Guild->CancelInvite(Guild->State.Sent[Row.Index].Id); return;
    }
    if (Guild->bBusy) return;
    Guild->Error.Reset();
    const auto& S=Guild->State;
    switch (Row.Kind)
    {
    case ERow::Connect:
        Guild->SetUrl(GuildPage.Server);
        if (Guild->Registered()) Guild->Refresh(); else Guild->Register(GuildPage.Name);
        GuildPage.bTried=true;
        break;
    case ERow::StartRestore: GuildPage.Step=EStep::Restore; GuildPage.Focus=GuildPage.Scroll=0; break;
    case ERow::StartCreate:
        GuildPage.Step=EStep::Create; GuildPage.Focus=GuildPage.Scroll=0;
        GuildPage.Design=ShadyportNametags::Prefs().Guild;
        GuildPage.GuildName=GuildPage.Design.Name; GuildPage.GuildTag=GuildPage.Design.Tag;
        GuildPage.bGuildOpen=false; break;
    case ERow::StartFind: GuildPage.Step=EStep::Find; GuildPage.Focus=GuildPage.Scroll=0; Guild->Browse(GuildPage.Search); break;
    case ERow::Create:
        GuildPage.Design.Name=GuildPage.GuildName; GuildPage.Design.Tag=GuildPage.GuildTag;
        if (ShadyportGuildEmblem::Valid(GuildPage.Design))
            Guild->CreateGuild(GuildPage.GuildName,GuildPage.GuildTag,ShadyportGuildEmblem::Encode(GuildPage.Design),GuildPage.bGuildOpen);
        else Guild->Error=TEXT("Check the guild name, tag and emblem.");
        break;
    case ERow::Result:
        if (Guild->Found.IsValidIndex(Row.Index)) Guild->JoinGuild(Guild->Found[Row.Index].Id); break;
    case ERow::Cancel:
        if (GuildPage.Step==EStep::Recovery) Guild->Recovery.Reset();
        GuildPage.Step=EStep::Hub; GuildPage.Focus=GuildPage.Scroll=0; break;
    case ERow::Side: GuildPage.Side=(GuildPage.Side+1)%3; break;
    case ERow::GuildOpen: GuildPage.bGuildOpen=!GuildPage.bGuildOpen; break;
    case ERow::EmblemShape:
    case ERow::EmblemSymbol:
    case ERow::EmblemAccent:
    case ERow::EmblemColor: CycleDesign(GuildPage,Row.Kind,1); break;
    case ERow::NewSquad: Guild->CreateSquad(GuildPage.Side); break;
    case ERow::Recruit:
    {
        const auto Free=Recruits(*Guild,S.bSquad ? S.SquadSide : GuildPage.Side);
        if (!Free.IsEmpty()) Guild->Invite(Free[((GuildPage.Recruit%Free.Num())+Free.Num())%Free.Num()]->Id);
        break;
    }
    case ERow::Enter:
        if (S.SquadLeader==Guild->PlayerId) { Guild->Launch(HostAddress()); GuildPage.bGo=true; GuildPage.bFetchRequested=false; }
        else if (S.bLaunch) GuildGo();
        break;
    case ERow::LeaveSquad: Guild->LeaveSquad(); break;
    case ERow::Availability: Guild->SetAvailability((Guild->Availability+1)%5); break;
    case ERow::StartSocial: GuildPage.Step=EStep::Social; GuildPage.Focus=GuildPage.Scroll=0; break;
    case ERow::InvitePlayer:
        if (!GuildPage.DirectPlayer.IsEmpty()) Guild->InviteGuild(GuildPage.DirectPlayer);
        break;
    case ERow::RecentPlayer:
        if (Guild->Recent.IsValidIndex(Row.Index)) Guild->InviteGuild(Guild->Recent[Row.Index].Player);
        break;
    case ERow::StartEdit:
        GuildPage.Step=EStep::Edit; GuildPage.Focus=GuildPage.Scroll=0; GuildPage.bGuildOpen=S.bOpen;
        if (!ShadyportGuildEmblem::Decode(S.GuildEmblem,GuildPage.Design)) GuildPage.Design=ShadyportNametags::Prefs().Guild;
        GuildPage.Design.Name=S.GuildName; GuildPage.Design.Tag=S.GuildTag;
        break;
    case ERow::SaveEdit:
        GuildPage.Design.Name=S.GuildName; GuildPage.Design.Tag=S.GuildTag;
        Guild->EditGuild(ShadyportGuildEmblem::Encode(GuildPage.Design),GuildPage.bGuildOpen);
        break;
    case ERow::StartMembers:
        GuildPage.Step=EStep::Members; GuildPage.Focus=GuildPage.Scroll=0;
        if (!S.Members.IsEmpty())
        {
            const auto MemberRows=Rows(*Guild,GuildPage);
            if (!MemberRows.IsEmpty() && S.Members.IsValidIndex(MemberRows[0].Index))
                GuildPage.SelectedMember=S.Members[MemberRows[0].Index].Id;
        }
        break;
    case ERow::StartBlocked: GuildPage.Step=EStep::Blocked; GuildPage.Focus=GuildPage.Scroll=0; break;
    case ERow::BlockedPlayer:
        if (S.Blocked.IsValidIndex(Row.Index)) Guild->Block(S.Blocked[Row.Index].Player,false);
        break;
    case ERow::Member:
        if (S.Members.IsValidIndex(Row.Index)) { GuildPage.SelectedMember=S.Members[Row.Index].Id; GuildPage.Step=EStep::Manage; GuildPage.Focus=GuildPage.Scroll=0; }
        break;
    case ERow::Promote: Guild->Manage(GuildPage.SelectedMember,TEXT("promote")); break;
    case ERow::Demote: Guild->Manage(GuildPage.SelectedMember,TEXT("demote")); break;
    case ERow::Kick:
    case ERow::Transfer:
        if (!GuildPage.bConfirmManage || GuildPage.ConfirmAction!=Row.Kind)
        {
            GuildPage.bConfirmManage=true; GuildPage.ConfirmAction=Row.Kind; break;
        }
        Guild->Manage(GuildPage.SelectedMember,Row.Kind==ERow::Kick ? TEXT("kick") : TEXT("transfer"));
        GuildPage.bConfirmManage=false;
        break;
    case ERow::Block: Guild->Block(GuildPage.SelectedMember,true); break;
    case ERow::Unblock: Guild->Block(GuildPage.SelectedMember,false); break;
    case ERow::StartRecovery: GuildPage.Step=EStep::Recovery; GuildPage.Focus=GuildPage.Scroll=0; break;
    case ERow::GenerateRecovery: Guild->GenerateRecovery(); break;
    case ERow::RestoreIdentity: Guild->Restore(GuildPage.RecoveryCode); GuildPage.RecoveryCode.Reset(); break;
    case ERow::Dissolve:
        if (!GuildPage.bConfirmDissolve) GuildPage.bConfirmDissolve=true;
        else { Guild->Dissolve(); GuildPage.bConfirmDissolve=false; }
        break;
    case ERow::LeaveGuild:
        if (!GuildPage.bConfirmLeave) GuildPage.bConfirmLeave=true;
        else { Guild->LeaveGuild(); GuildPage.bConfirmLeave=false; }
        break;
    default: break;
    }
    ShadyportSfx::MenuCue(this,true);
}
