#include "ShadyportGuildPage.h"
#include "ShadyportBooking.h"
#include "ShadyportAlpha.h"
#include "ShadyportConnection.h"
#include "ShadyportNametags.h"
#include "ShadyportGallery.h"
#include "ShadyportGuildCabinet.h"
#include "ShadyportMenu.h"
#include "ShadyportSfx.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "ShadyportMaps.h"

using namespace ShadyportGuildPage;

namespace
{
    // Keeps the choice on the same key or paper when the lists change around it.
    FString Name(const UShadyportGuild& Guild,const FRow& Row)
    {
        const auto& S=Guild.State;
        FString Id=FString::FromInt(Row.Index);
        if (Row.Kind==ERow::Member && S.Members.IsValidIndex(Row.Index)) Id=S.Members[Row.Index].Id;
        else if (Row.Kind==ERow::Result && Guild.Found.IsValidIndex(Row.Index)) Id=Guild.Found[Row.Index].Id;
        else if (Row.Kind==ERow::BlockedPlayer && S.Blocked.IsValidIndex(Row.Index)) Id=S.Blocked[Row.Index].Player;
        else if (Row.Kind==ERow::RecentPlayer && Guild.Recent.IsValidIndex(Row.Index)) Id=Guild.Recent[Row.Index].Player;
        return FString::Printf(TEXT("%d %s"),int32(Row.Kind),*Id);
    }
    void FocusOn(FPage& Page,const TArray<FRow>& List,ERow Kind)
    {
        const int32 At=List.IndexOfByPredicate([Kind](const FRow& Row) { return Row.Kind==Kind; });
        if (At!=INDEX_NONE) Page.Focus=At;
        Page.Kept.Reset();
    }
    // Into the hand or to the cardboard, and back to what was chosen before.
    void Enter(FPage& Page,EStep Step)
    {
        if (Page.Step==EStep::Hub || Page.Step==EStep::Setup) Page.Return=Page.Focus;
        Page.Step=Step;
        Page.Focus=0;
        Page.Confirm=ERow::None;
        Page.Kept.Reset();
    }
    void Leave(UShadyportGuild& Guild,FPage& Page)
    {
        Guild.Recovery.Reset();
        Page.RecoveryCode.Reset();
        Page.Step=EStep::Hub;
        Page.Focus=Page.Return;
        Page.Spray=0;
        Page.bSaving=false;
        Page.Confirm=ERow::None;
        Page.Kept.Reset();
    }

    bool IsBlocked(const UShadyportGuild& Guild,const FString& Player)
    {
        return Guild.State.Blocked.ContainsByPredicate([&](const ShadyportGuild::FSocial& S){ return S.Player==Player; });
    }
}

TArray<int32> ShadyportGuildPage::Order(const UShadyportGuild& Guild)
{
    const auto& Members=Guild.State.Members;
    TArray<int32> Out;
    for (int32 I=0;I<Members.Num();++I) Out.Add(I);
    Out.StableSort([&Members](int32 A,int32 B){ return Members[A].bOnline>Members[B].bOnline; });
    return Out;
}

int32 ShadyportGuildPage::Panels(const UShadyportGuild& Guild)
{
    return Guild.State.bGuild ? FMath::Clamp(FMath::DivideAndRoundUp(Guild.State.Members.Num(),PanelKeys),1,3) : 1;
}

const ShadyportGuild::FMember* ShadyportGuildPage::Selected(const UShadyportGuild& Guild,const FPage& Page)
{
    return Guild.State.Find(Page.SelectedMember);
}

const ShadyportGuild::FMember* ShadyportGuildPage::Recruited(const UShadyportGuild& Guild,const FPage& Page)
{
    const auto Free=Recruits(Guild);
    return Free.IsEmpty() ? nullptr : Free[(Page.Recruit%Free.Num()+Free.Num())%Free.Num()];
}

TArray<FRow> ShadyportGuildPage::Rows(const UShadyportGuild& Guild,const FPage& Page)
{
    TArray<FRow> Out;
    const auto& S=Guild.State;
    const auto AddList=[&Out](ERow Kind,int32 Count)
    {
        for (int32 I=0;I<Count;++I) Out.Add({Kind,I});
    };
    if (Page.Step==EStep::Restore) return {{ERow::RecoveryCode},{ERow::RestoreIdentity}};
    if (Page.Step==EStep::Recovery) return {{ERow::GenerateRecovery},{ERow::RecoveryCode},{ERow::RestoreIdentity}};
    if (!Page.bInside || Page.Step==EStep::Setup) return {{ERow::Server},{ERow::Name},{ERow::Connect},{ERow::StartRestore}};
    if (Page.Step==EStep::Blocked)
    {
        AddList(ERow::BlockedPlayer,S.Blocked.Num());
        return Out;
    }
    if (Page.Step==EStep::Create)
        return {{ERow::GuildName},{ERow::GuildTag},{ERow::GuildOpen},{ERow::EmblemShape},{ERow::EmblemSymbol},{ERow::EmblemAccent},{ERow::EmblemColor},{ERow::Create}};
    if (Page.Step==EStep::Edit)
        return {{ERow::GuildOpen},{ERow::EmblemShape},{ERow::EmblemSymbol},{ERow::EmblemAccent},{ERow::EmblemColor},{ERow::SaveEdit},{ERow::Dissolve}};
    if (Page.Step==EStep::Social)
    {
        Out.Append({{ERow::DirectPlayer},{ERow::InvitePlayer}});
        AddList(ERow::RecentPlayer,Guild.Recent.Num());
        return Out;
    }
    if (Page.Step==EStep::Manage)
    {
        const auto* Target=Selected(Guild,Page);
        if (!Target) return Out;
        if (Target->Id==Guild.PlayerId) return {{ERow::Availability},{ERow::LeaveGuild}};
        if (S.bSquad && S.SquadLeader==Guild.PlayerId && S.SquadMembers.Num()+S.SquadPending.Num()<ShadyportGuild::MaxSquad && Recruits(Guild).Contains(Target))
            Out.Add({ERow::InviteSquad});
        if (S.Role==2 && Target->Role==0) Out.Add({ERow::Promote});
        if (S.Role==2 && Target->Role==1) Out.Add({ERow::Demote});
        if (S.Role==2) Out.Add({ERow::Transfer});
        if (S.Role==2 || (S.Role==1 && Target->Role==0)) Out.Add({ERow::Kick});
        Out.Add({IsBlocked(Guild,Target->Id) ? ERow::Unblock : ERow::Block});
        return Out;
    }
    if (!S.bGuild)
    {
        Out.Add({ERow::StartCreate});
        if (!S.Incoming.IsEmpty()) Out.Add({ERow::GuildInvite});
        Out.Append({{ERow::StartRecovery},{ERow::StartBlocked},{ERow::Search}});
        AddList(ERow::Result,FMath::Min(Guild.Found.Num(),MaxResults));
        return Out;
    }
    // The door first, then the panel of keys and its tabs.
    if (S.Role==2) Out.Add({ERow::StartEdit});
    if (S.Role>=1 && !S.Requests.IsEmpty()) Out.Add({ERow::GuildRequest});
    if (S.Role>=1) Out.Add({ERow::StartSocial});
    if (S.Role>=1 && !S.Sent.IsEmpty()) Out.Add({ERow::GuildSent});
    Out.Add({ERow::StartRecovery});
    if (S.bSquad)
    {
        Out.Add({ERow::Enter});
        if (S.SquadLeader==Guild.PlayerId && S.SquadMembers.Num()+S.SquadPending.Num()<ShadyportGuild::MaxSquad && !Recruits(Guild).IsEmpty())
            Out.Add({ERow::Recruit});
    }
    else
    {
        Out.Append({{ERow::Side},{ERow::NewSquad}});
        if (!S.Invites.IsEmpty()) Out.Add({ERow::SquadInvite});
    }
    Out.Add({ERow::StartBlocked});
    const auto Hung=Order(Guild);
    for (int32 I=Page.Panel*PanelKeys;I<FMath::Min((Page.Panel+1)*PanelKeys,Hung.Num());++I) Out.Add({ERow::Member,Hung[I]});
    if (Panels(Guild)>1) AddList(ERow::Panel,Panels(Guild));
    return Out;
}

FString ShadyportGuildPage::DefaultName()
{
    const FString Signed=FShadyportBooking::StoredName();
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

bool ShadyportGuildPage::Turns(ERow Kind)
{
    return Kind==ERow::Side || Kind==ERow::Recruit || Kind==ERow::Availability || Kind==ERow::GuildOpen ||
        (Kind>=ERow::EmblemShape && Kind<=ERow::EmblemColor);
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
    bMap=bBase=false;
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    // Turning back before the door closed: it does not close first.
    const bool bAjar=GuildPage.bInside && Cabinet.View.Door>0;
    GuildPage=FPage();
    GuildPage.bOpen=true;
    GuildPage.bInside=bAjar;
    GuildPage.Server=Guild->Url;
    GuildPage.Name=Guild->Registered() ? Guild->Alias : DefaultName();
    GuildPage.Design=ShadyportNametags::Prefs().Guild;
    GuildPage.GuildName=GuildPage.Design.Name;
    GuildPage.GuildTag=GuildPage.Design.Tag;
    Status.Reset();
    Guild->Error.Reset();
    if (Guild->Registered()) Guild->Refresh();
    else
    {
        Guild->Register(GuildPage.Name);
        GuildPage.bTried=true;
    }
    GuildPage.bAsked=true;
    ShadyportGuildCabinet::Open(Cabinet);
}

void AShadyportGallery::GuildType(const FString& Typed)
{
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    const auto List=Rows(*Guild,GuildPage);
    if (!List.IsValidIndex(GuildPage.Focus)) return;
    const ERow Kind=List[GuildPage.Focus].Kind;
    FString* Text=Field(GuildPage,Kind);
    if (!Text || !Cabinet.View.There()) return;
    const int32 Before=Text->Len();
    for (TCHAR C : Typed)
        if (Accepts(Kind,C,Text->Len())) Text->AppendChar(Kind==ERow::GuildTag ? FChar::ToUpper(C) : C);
    if (Text->Len()!=Before) ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Value);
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
    GuildPage.bAsked=false;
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
    if (bBase || View!=EGalleryView::Menu || Booking || IsMenuLoading()) return;
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    Guild->Poll(Dt,GuildPage.bOpen);
    if (GuildPage.bOpen) GuildFollow(Dt);
    ShadyportGuildCabinet::Tick(Cabinet,*Guild,GuildPage,Status,Dt);
    if (ShadyportSfx::CanPlay(GetWorld()))
        for (const auto& Cue : Cabinet.Cues)
            if (auto* Wave=ShadyportSfx::Load(*(Cue.Take==INDEX_NONE ? FString(Cue.Name) : FString::Printf(TEXT("%s%d"),Cue.Name,Cue.Take+1))))
                UGameplayStatics::PlaySound2D(this,Wave,Cue.Gain);
    Cabinet.Cues.Reset();
}

void AShadyportGallery::GuildPoint(FVector2D At,FKey Button)
{
    using namespace ShadyportGuildCabinet;
    auto& Page=GuildPage;
    const bool bLeft=Button==EKeys::LeftMouseButton,bRight=Button==EKeys::RightMouseButton;
    if (bLeft && OnBack(At)) { GuildAction(EKeys::Escape); return; }
    if (Button.IsValid() && !bLeft && !bRight) return;
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    int32 Side=0;
    const int32 Row=Under(Cabinet,*Guild,Page,At,Side);
    if (Row==INDEX_NONE)
    {
        // Anywhere else puts back what is in the hand.
        if (bLeft && Cabinet.View.There() && InHand(Page.Step) && !Cabinet.Box[Hand].IsInside(At)) GuildAction(EKeys::Escape);
        return;
    }
    const auto List=Rows(*Guild,Page);
    if (!List.IsValidIndex(Row)) return;
    if (Row!=Page.Focus)
    {
        Page.Focus=Row;
        Page.Confirm=ERow::None;
        Page.Waiting=FKey();
        Page.Kept=Name(*Guild,List[Row]);
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
    }
    if (bRight) GuildAction(EKeys::Delete);
    else if (bLeft && Side) GuildAction(Side<0 ? EKeys::Left : EKeys::Right);
    else if (bLeft && !IsField(List[Row].Kind)) GuildAction(EKeys::Enter);
}

// The page follows what the service answers.
void AShadyportGallery::GuildFollow(float Dt)
{
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    auto& Page=GuildPage;
    const auto& S=Guild->State;
    if (!Page.bInside && Guild->Registered() && Guild->bReached && (!Guild->bBusy || S.bGuild))
    {
        Page.bInside=true;
        Page.bAsked=false;
        if (Page.Step==EStep::Setup) Page.Step=EStep::Hub;
        Page.Focus=0;
        // What the player most likely came for: the squad, or the first key.
        if (Page.Step==EStep::Hub && S.bGuild) FocusOn(Page,Rows(*Guild,Page),S.bSquad ? ERow::Enter : ERow::Member);
    }
    if (Page.bInside && !Guild->Registered()) { Page.bInside=false; Page.Step=EStep::Hub; }
    if (Page.bInside && !S.bGuild && !Page.bBrowsed && !Guild->bBusy)
    {
        Page.bBrowsed=true;
        Guild->Browse(Page.Search);
    }
    if (!Guild->bBusy)
    {
        Page.bAsked=Page.bGo;
        if (Page.bSaving)
        {
            Page.bSaving=false;
            if (Guild->Error.IsEmpty() && S.bGuild)
            {
                Page.Spray=.001f;
                Page.Confirm=ERow::None;
            }
        }
        if (const FKey Key=Page.Waiting;Key.IsValid())
        {
            Page.Waiting=FKey();
            GuildAction(Key);
            if (!Page.bOpen) return;
        }
    }
    if (Page.Spray>0)
    {
        const float Before=Page.Spray;
        Page.Spray+=FMath::Min(Dt,.05f);
        const auto Coats=[](float Time) { return FMath::Min(4,FMath::CeilToInt32(Time/Coat)); };
        if (Before<.002f || Coats(Before)!=Coats(Page.Spray)) Cabinet.Cue(ShadyportGuildCabinet::ECue::Brush);
        if (Before<Painted && Page.Spray>=Painted) Cabinet.Cue(ShadyportGuildCabinet::ECue::Card);
        if (Page.Spray>=Fallen)
        {
            Leave(*Guild,Page);
            Page.Panel=0;
            FocusOn(Page,Rows(*Guild,Page),ERow::StartEdit);
        }
    }
    // The person or the guild may be gone while the paper is in the hand.
    else if ((Page.Step==EStep::Manage && !Selected(*Guild,Page)) || (Page.Step==EStep::Edit && S.Role!=2) ||
        (Page.Step==EStep::Social && S.Role<1) || (Page.Step==EStep::Create && S.bGuild && !Page.bSaving))
        Leave(*Guild,Page);
    Page.Panel=FMath::Clamp(Page.Panel,0,Panels(*Guild)-1);
    const auto List=Rows(*Guild,Page);
    if (List.IsEmpty()) Page.Focus=0;
    else
    {
        Page.Focus=FMath::Clamp(Page.Focus,0,List.Num()-1);
        if (!Page.Kept.IsEmpty() && Name(*Guild,List[Page.Focus])!=Page.Kept)
        {
            const int32 At=List.IndexOfByPredicate([&](const FRow& Row) { return Name(*Guild,Row)==Page.Kept; });
            if (At!=INDEX_NONE) Page.Focus=At;
        }
        Page.Kept=Name(*Guild,List[Page.Focus]);
    }
    if (Page.bGo && S.bLaunch && !S.Launch.Address.IsEmpty())
    {
        Page.bFetchRequested=false;
        GuildGo();
    }
    else if (Page.bGo && !Guild->bBusy && !Guild->Error.IsEmpty())
    {
        Page.bGo=false;
        Page.bFetchRequested=false;
    }
    else if (Page.bGo && S.bLaunch && S.Launch.Address.IsEmpty() && !Guild->bBusy && !Page.bFetchRequested)
    {
        Guild->FetchLaunch();
        Page.bFetchRequested=true;
    }
}

void AShadyportGallery::GuildAction(FKey Key)
{
    using ShadyportGuildCabinet::ECue;
    using EMenu=ShadyportSfx::EMenu;
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    auto& Page=GuildPage;
    const auto& S=Guild->State;
    if (!Cabinet.View.There())
    {
        // On the way there: Esc turns back, a second press skips the shot.
        if (Key==EKeys::Enter || Key==EKeys::SpaceBar) { Cabinet.View.Fly=ShadyportGuildCabinet::Length; return; }
        if (Key!=EKeys::Escape) return;
    }
    if (Key==EKeys::Escape)
    {
        Page.Waiting=FKey();
        if (Page.Spray>0) return;
        if (Page.Step!=EStep::Hub && Page.Step!=EStep::Setup)
        {
            const EStep Was=Page.Step;
            Leave(*Guild,Page);
            if (!InHand(Was)) Cabinet.Cue(ECue::Card);
            else if (Was==EStep::Manage || Was==EStep::Social) Cabinet.Cue(ECue::Key);
            else ShadyportSfx::Menu(this,EMenu::Back);
        }
        else
        {
            Page.bOpen=false;
            Page.bGo=false;
            MenuRow=ShadyportMenu::Guild;
            Status.Reset();
            ShadyportSfx::Menu(this,EMenu::Back);
        }
        return;
    }
    const auto List=Rows(*Guild,Page);
    if (List.IsEmpty() || Page.Spray>0 || Page.bSaving) return;
    Page.Focus=FMath::Clamp(Page.Focus,0,List.Num()-1);
    const FRow Row=List[Page.Focus];
    const auto Move=[&](int32 To)
    {
        if (To==Page.Focus || !List.IsValidIndex(To)) return;
        Page.Focus=To;
        Page.Confirm=ERow::None;
        Page.Waiting=FKey();
        Page.Kept=Name(*Guild,List[To]);
        ShadyportSfx::Menu(this,EMenu::Move);
    };
    const auto Turn=[&](int32 To)
    {
        if (Page.Step!=EStep::Hub || To<0 || To>=Panels(*Guild) || To==Page.Panel) return;
        Page.Panel=To;
        if (Row.Kind==ERow::Member) FocusOn(Page,Rows(*Guild,Page),ERow::Member);
        else Page.Kept=Name(*Guild,Row);
        Cabinet.Cue(ECue::Bunch);
    };
    const bool bHub=Page.Step==EStep::Hub && Page.bInside,bUp=Key==EKeys::Up || Key==EKeys::MouseScrollUp;
    if (Key==EKeys::PageUp || Key==EKeys::PageDown || (bHub && (Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown)))
    {
        Turn(Page.Panel+(Key==EKeys::PageUp || bUp ? -1 : 1));
        return;
    }
    const bool bSide=Key==EKeys::Left || Key==EKeys::Right;
    if (bSide && Turns(Row.Kind))
    {
        const int32 Way=Key==EKeys::Right ? 1 : -1;
        if (Row.Kind==ERow::Side) Page.Side=(Page.Side+3+Way)%3;
        else if (Row.Kind==ERow::Recruit) Page.Recruit+=Way;
        else if (Row.Kind==ERow::Availability) Guild->SetAvailability((Guild->Availability+5+Way)%5);
        else if (Row.Kind==ERow::GuildOpen) Page.bGuildOpen=!Page.bGuildOpen;
        else CycleDesign(Page,Row.Kind,Way);
        ShadyportSfx::Menu(this,EMenu::Value);
        return;
    }
    if (Key==EKeys::Tab || !bHub)
    {
        // In the hand, on the cardboard and on the shut door the choices are one line.
        const bool bBack=bUp || Key==EKeys::Left;
        if (bUp || bSide || Key==EKeys::Down || Key==EKeys::Tab || Key==EKeys::MouseScrollDown)
        {
            Move((Page.Focus+(bBack ? List.Num()-1 : 1))%List.Num());
            return;
        }
    }
    else if (bSide || bUp || Key==EKeys::Down)
    {
        const int32 X=bSide ? (Key==EKeys::Right ? 1 : -1) : 0,Y=bSide ? 0 : bUp ? -1 : 1;
        const int32 To=ShadyportGuildCabinet::Beside(*Guild,Page,List,X,Y);
        if (To!=INDEX_NONE) Move(To);
        else if (Row.Kind==ERow::Member && X>=0) Turn(Page.Panel+X+Y);
        return;
    }
    if (Key==EKeys::BackSpace)
    {
        if (FString* Text=Field(Page,Row.Kind); Text && !Text->IsEmpty()) Text->LeftChopInline(1);
        return;
    }
    if (Key!=EKeys::Enter && Key!=EKeys::Delete) return;
    // The page asks for news every few seconds. A key pressed meanwhile waits for that answer.
    const auto Busy=[&]
    {
        if (Guild->bBusy) { Page.Waiting=Key; Page.bAsked=true; }
        return Guild->bBusy;
    };
    const auto Asked=[&](ECue Cue)
    {
        Page.bAsked=Guild->bBusy;
        Cabinet.Cue(Cue);
    };
    if (Key==EKeys::Delete)
    {
        const bool bRefuses=(Row.Kind==ERow::GuildInvite && !S.Incoming.IsEmpty()) || (Row.Kind==ERow::SquadInvite && !S.Invites.IsEmpty()) ||
            (Row.Kind==ERow::GuildRequest && !S.Requests.IsEmpty()) || Row.Kind==ERow::Enter;
        if (!bRefuses || Busy()) return;
        Guild->Error.Reset();
        if (Row.Kind==ERow::GuildInvite) Guild->ReplyGuild(S.Incoming[0].Id,false);
        else if (Row.Kind==ERow::SquadInvite) Guild->Decline(S.Invites[0].Squad);
        else if (Row.Kind==ERow::GuildRequest) Guild->ReplyRequest(S.Requests[0].Player,false);
        else { Page.bGo=false; Guild->LeaveSquad(); }
        Page.bAsked=Guild->bBusy;
        if (Row.Kind==ERow::Enter) Cabinet.Cue(ECue::Key);
        else ShadyportSfx::Menu(this,EMenu::Back);
        return;
    }
    if (IsField(Row.Kind) && Row.Kind!=ERow::Search && Row.Kind!=ERow::DirectPlayer) { Move((Page.Focus+1)%List.Num()); return; }
    // What only changes the cabinet does not wait for the service.
    switch (Row.Kind)
    {
    case ERow::StartRestore: Enter(Page,EStep::Restore); Cabinet.Cue(ECue::Card); return;
    case ERow::StartRecovery: Enter(Page,EStep::Recovery); Cabinet.Cue(ECue::Card); return;
    case ERow::StartBlocked: Enter(Page,EStep::Blocked); Cabinet.Cue(ECue::Card); return;
    case ERow::StartSocial: Enter(Page,EStep::Social); Cabinet.Cue(ECue::Bunch); return;
    case ERow::Panel: Turn(Row.Index); return;
    case ERow::Member:
        if (!S.Members.IsValidIndex(Row.Index)) return;
        Page.SelectedMember=S.Members[Row.Index].Id;
        Enter(Page,EStep::Manage);
        Cabinet.Cue(ECue::Key);
        return;
    case ERow::StartCreate:
        Page.Design=ShadyportNametags::Prefs().Guild;
        Page.GuildName=Page.Design.Name; Page.GuildTag=Page.Design.Tag; Page.bGuildOpen=false;
        Enter(Page,EStep::Create);
        Cabinet.Cue(ECue::Card);
        return;
    case ERow::StartEdit:
        if (!ShadyportGuildEmblem::Decode(S.GuildEmblem,Page.Design)) Page.Design=ShadyportNametags::Prefs().Guild;
        Page.GuildName=S.GuildName; Page.GuildTag=S.GuildTag; Page.bGuildOpen=S.bOpen;
        Enter(Page,EStep::Edit);
        Cabinet.Cue(ECue::Card);
        return;
    case ERow::Side:
    case ERow::Availability:
    case ERow::GuildOpen:
    case ERow::EmblemShape:
    case ERow::EmblemSymbol:
    case ERow::EmblemAccent:
    case ERow::EmblemColor: GuildAction(EKeys::Right); return;
    case ERow::Transfer:
    case ERow::Kick:
    case ERow::LeaveGuild:
    case ERow::Dissolve:
        if (Page.Confirm!=Row.Kind)
        {
            Page.Confirm=Row.Kind;
            ShadyportSfx::Menu(this,EMenu::Back);
            return;
        }
        break;
    default: break;
    }
    if (Busy()) return;
    Page.Confirm=ERow::None;
    Guild->Error.Reset();
    Guild->AlertUntil=0;
    Status.Reset();
    ECue Cue=ECue::Key;
    switch (Row.Kind)
    {
    case ERow::Connect:
        Guild->SetUrl(Page.Server);
        if (Guild->Registered()) Guild->Refresh(); else Guild->Register(Page.Name);
        Page.bTried=true;
        break;
    case ERow::RestoreIdentity: Guild->Restore(Page.RecoveryCode); Page.RecoveryCode.Reset(); break;
    case ERow::GenerateRecovery: Guild->GenerateRecovery(); Cue=ECue::Card; break;
    case ERow::Search: Guild->Browse(Page.Search); Cue=ECue::Bunch; break;
    case ERow::Result: if (Guild->Found.IsValidIndex(Row.Index)) Guild->JoinGuild(Guild->Found[Row.Index].Id); break;
    case ERow::GuildInvite: if (!S.Incoming.IsEmpty()) Guild->ReplyGuild(S.Incoming[0].Id,true); break;
    case ERow::GuildRequest: if (!S.Requests.IsEmpty()) Guild->ReplyRequest(S.Requests[0].Player,true); break;
    case ERow::GuildSent: if (!S.Sent.IsEmpty()) Guild->CancelInvite(S.Sent[0].Id); break;
    case ERow::SquadInvite: if (!S.Invites.IsEmpty()) Guild->Accept(S.Invites[0].Squad); break;
    case ERow::Create:
    case ERow::SaveEdit:
        Page.Design.Name=Page.GuildName.TrimStartAndEnd();
        Page.Design.Tag=Page.GuildTag;
        if (!ShadyportGuildEmblem::Valid(Page.Design))
        {
            Guild->Error=TEXT("Check the guild name, tag and emblem.");
            Guild->Alert(Guild->Error);
            ShadyportSfx::Menu(this,EMenu::Back);
            return;
        }
        if (Row.Kind==ERow::Create) Guild->CreateGuild(Page.Design.Name,Page.Design.Tag,ShadyportGuildEmblem::Encode(Page.Design),Page.bGuildOpen);
        else Guild->EditGuild(ShadyportGuildEmblem::Encode(Page.Design),Page.bGuildOpen);
        Page.bSaving=Page.bAsked=Guild->bBusy;
        return;
    case ERow::Dissolve: Guild->Dissolve(); break;
    case ERow::LeaveGuild: Guild->LeaveGuild(); break;
    case ERow::NewSquad: Guild->CreateSquad(Page.Side); break;
    case ERow::Recruit: if (const auto* Mate=Recruited(*Guild,Page)) Guild->Invite(Mate->Id); break;
    case ERow::InviteSquad:
        Guild->Invite(Page.SelectedMember);
        Leave(*Guild,Page);
        break;
    case ERow::Enter:
        if (S.SquadLeader==Guild->PlayerId) { Guild->Launch(HostAddress()); Page.bGo=true; Page.bFetchRequested=false; }
        else if (S.bLaunch) GuildGo();
        else { ShadyportSfx::Menu(this,EMenu::Back); return; }
        break;
    case ERow::DirectPlayer:
    case ERow::InvitePlayer:
        if (Page.DirectPlayer.IsEmpty()) return;
        Guild->InviteGuild(Page.DirectPlayer);
        Page.DirectPlayer.Reset();
        break;
    case ERow::RecentPlayer: if (Guild->Recent.IsValidIndex(Row.Index)) Guild->InviteGuild(Guild->Recent[Row.Index].Player); break;
    case ERow::BlockedPlayer: if (S.Blocked.IsValidIndex(Row.Index)) Guild->Block(S.Blocked[Row.Index].Player,false); break;
    case ERow::Promote: Guild->Manage(Page.SelectedMember,TEXT("promote")); break;
    case ERow::Demote: Guild->Manage(Page.SelectedMember,TEXT("demote")); break;
    case ERow::Transfer: Guild->Manage(Page.SelectedMember,TEXT("transfer")); break;
    case ERow::Kick: Guild->Manage(Page.SelectedMember,TEXT("kick")); break;
    case ERow::Block: Guild->Block(Page.SelectedMember,true); break;
    case ERow::Unblock: Guild->Block(Page.SelectedMember,false); break;
    default: return;
    }
    Asked(Cue);
}
