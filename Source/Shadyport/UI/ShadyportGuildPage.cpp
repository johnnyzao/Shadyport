#include "ShadyportGuildPage.h"
#include "ShadyportFicha.h"

#include "ShadyportAlpha.h"
#include "ShadyportConnection.h"
#include "ShadyportGuildEmblem.h"
#include "ShadyportNametags.h"
#include "ShadyportGallery.h"
#include "ShadyportMenu.h"
#include "ShadyportSfx.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

using namespace ShadyportGuildPage;

TArray<FRow> ShadyportGuildPage::Rows(const UShadyportGuild& Guild,const FPage& Page)
{
    TArray<FRow> Out;
    const auto& S=Guild.State;
    if (!Guild.Registered())
    {
        // Signing in happens by itself; the fields only show when it fails.
        if (Page.Step==EStep::Setup) Out.Append({{ERow::Server},{ERow::Name},{ERow::Connect}});
    }
    else if (!S.bGuild)
    {
        switch (Page.Step)
        {
        case EStep::Create: Out.Append({{ERow::GuildName},{ERow::GuildTag},{ERow::Create},{ERow::Cancel}}); return Out;
        case EStep::Find:
            Out.Add({ERow::Search});
            for (int32 I=0;I<FMath::Min(MaxResults,Guild.Found.Num());++I) Out.Add({ERow::Result,I});
            Out.Add({ERow::Cancel});
            return Out;
        default: Out.Append({{ERow::StartCreate},{ERow::StartFind}}); break;
        }
    }
    else
    {
        // At most two invites at a time keep the page on screen.
        for (int32 I=0;I<FMath::Min(2,S.Invites.Num());++I) Out.Add({ERow::Invite,I});
        if (!S.bSquad) Out.Append({{ERow::Side},{ERow::NewSquad}});
        else
        {
            if (S.SquadLeader==Guild.PlayerId && S.SquadMembers.Num()+S.SquadPending.Num()<ShadyportGuild::MaxSquad)
                Out.Add({ERow::Recruit});
            Out.Append({{ERow::Enter},{ERow::LeaveSquad}});
        }
        Out.Add({ERow::LeaveGuild});
    }
    Out.Add({ERow::Back});
    return Out;
}

FString ShadyportGuildPage::DefaultName()
{
    // The name signed on the board of the first-entry cinematic comes first.
    const FString Signed=FShadyportFicha::StoredName();
    if (!Signed.IsEmpty()) return Signed;
    FString Name;
    for (TCHAR C : FString(FPlatformProcess::UserName()))
        if (FChar::IsAlnum(C) && C<128) Name.AppendChar(C);
    return ShadyportNametags::CleanName(Name,FMath::Rand());
}

bool ShadyportGuildPage::IsField(ERow Kind)
{
    return Kind==ERow::Server || Kind==ERow::Name || Kind==ERow::GuildName || Kind==ERow::GuildTag || Kind==ERow::Search;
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
    default: return nullptr;
    }
}

bool ShadyportGuildPage::Accepts(ERow Kind,TCHAR C,int32 Length)
{
    const bool bAlnum=(C>='0' && C<='9') || (C>='a' && C<='z') || (C>='A' && C<='Z');
    switch (Kind)
    {
    case ERow::Server: return Length<64 && (bAlnum || C=='.' || C==':' || C=='/' || C=='-');
    // The name travels as ?ShadyportName=, which the game server cuts to 10 characters.
    case ERow::Name: return Length<10 && (bAlnum || C=='_' || C=='-');
    // The rules of ShadyportGuildEmblem: names of 3 to 20, tags of exactly three letters.
    case ERow::GuildName: return Length<20 && (bAlnum || C==' ' || C=='\'' || C=='.' || C=='-');
    case ERow::GuildTag: return Length<3 && ((C>='a' && C<='z') || (C>='A' && C<='Z'));
    case ERow::Search: return Length<20 && (bAlnum || C==' ');
    default: return false;
    }
}

TArray<const ShadyportGuild::FMember*> ShadyportGuildPage::Recruits(const UShadyportGuild& Guild)
{
    TArray<const ShadyportGuild::FMember*> Out;
    for (const auto& M : Guild.State.Members)
        if (M.Id!=Guild.PlayerId && M.Squad.IsEmpty() && !Guild.State.SquadPending.Contains(M.Id)) Out.Add(&M);
    Out.StableSort([](const ShadyportGuild::FMember& A,const ShadyportGuild::FMember& B){ return A.bOnline>B.bOnline; });
    return Out;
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
    Status.Reset();
    Guild->Error.Reset();
    if (Guild->Registered()) Guild->Refresh();
    else
    {
        // No form to fill: the player is signed in with the Windows name.
        Guild->Register(GuildPage.Name);
        GuildPage.bTried=true;
    }
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GUILD page registered=%d url=%s"),int32(Guild->Registered()),*Guild->Url);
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
    GuildPage.bGo=false;
    auto* Link=GetGameInstance()->GetSubsystem<UShadyportConnection>();
    Link->bAlpha=false;
    Link->Notice.Reset();
    Link->LastProfile=S.SquadSide;
    const FString Options=Guild->TravelOptions()+FString::Printf(TEXT("?Garagem=%d"),GarageCarIndex);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GUILD go squad=%s leader=%d address=%s"),*S.SquadId,int32(S.SquadLeader==Guild->PlayerId),*S.Launch.Address);
    ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Fire,true);
    if (S.SquadLeader==Guild->PlayerId)
    {
        // The leader opens the room that the ticket points the others to.
        Status=TEXT("Opening the Bay for your squad…");
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Baia"),true,TEXT("listen")+Options);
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
    // A failed automatic sign-in opens the fields to fix the address or the name.
    if (!Guild->Registered() && GuildPage.bTried && !Guild->bBusy && !Guild->Error.IsEmpty()) GuildPage.Step=EStep::Setup;
    // Joining or creating a guild, or leaving one, returns the page to its start.
    if ((Guild->State.bGuild && GuildPage.Step!=EStep::Hub) || (Guild->Registered() && GuildPage.Step==EStep::Setup))
        GuildPage.Step=EStep::Hub;
    const int32 Count=Rows(*Guild,GuildPage).Num();
    GuildPage.Focus=FMath::Clamp(GuildPage.Focus,0,Count-1);
    // The leader waits for the ticket of a fresh launch before opening the room.
    if (GuildPage.bGo && !Guild->bBusy && Guild->State.bLaunch && Guild->State.Launch.Address==HostAddress()) GuildGo();
    else if (GuildPage.bGo && !Guild->bBusy && !Guild->Error.IsEmpty()) GuildPage.bGo=false;
}

void AShadyportGallery::GuildAction(FKey Key)
{
    auto* Guild=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    const auto List=Rows(*Guild,GuildPage);
    GuildPage.Focus=FMath::Clamp(GuildPage.Focus,0,List.Num()-1);
    const FRow Row=List[GuildPage.Focus];
    const bool bSub=GuildPage.Step==EStep::Create || GuildPage.Step==EStep::Find;
    if (bSub && Guild->Registered() && (Key==EKeys::Escape || (Key==EKeys::Enter && Row.Kind==ERow::Cancel)))
    {
        GuildPage.Step=EStep::Hub;
        GuildPage.Focus=0;
        Guild->Error.Reset();
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
        return;
    }
    if (Key==EKeys::Escape || (Key==EKeys::Enter && Row.Kind==ERow::Back))
    {
        GuildPage.bOpen=false;
        MenuRow=ShadyportMenu::Guild;
        Status.Reset();
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
        return;
    }
    if (Key==EKeys::Down || Key==EKeys::Up || Key==EKeys::Tab)
    {
        GuildPage.Focus=(GuildPage.Focus+(Key==EKeys::Up ? List.Num()-1 : 1))%List.Num();
        GuildPage.bConfirmLeave=false;
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
        return;
    }
    if (Key==EKeys::BackSpace)
    {
        if (FString* Text=Field(GuildPage,Row.Kind); Text && !Text->IsEmpty()) Text->LeftChopInline(1);
        return;
    }
    if ((Key==EKeys::Left || Key==EKeys::Right) && (Row.Kind==ERow::Side || Row.Kind==ERow::Recruit))
    {
        if (Row.Kind==ERow::Side) GuildPage.Side=1-GuildPage.Side;
        else GuildPage.Recruit+=Key==EKeys::Right ? 1 : -1;
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Value);
        return;
    }
    if (Key==EKeys::Delete && Row.Kind==ERow::Invite && Guild->State.Invites.IsValidIndex(Row.Index))
    {
        Guild->Decline(Guild->State.Invites[Row.Index].Squad);
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
        return;
    }
    if (Key!=EKeys::Enter) return;
    if (Row.Kind==ERow::Search)
    {
        Guild->Browse(GuildPage.Search);
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
        return;
    }
    if (IsField(Row.Kind))
    {
        GuildPage.Focus=FMath::Min(GuildPage.Focus+1,List.Num()-1);
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
        return;
    }
    if (Guild->bBusy) return;
    Guild->Error.Reset();
    Status.Reset();
    ShadyportSfx::MenuCue(this,true);
    const auto& S=Guild->State;
    switch (Row.Kind)
    {
    case ERow::Connect:
        Guild->SetUrl(GuildPage.Server);
        Guild->Register(GuildPage.Name);
        GuildPage.bTried=true;
        break;
    case ERow::StartCreate:
        GuildPage.Step=EStep::Create;
        GuildPage.Focus=0;
        break;
    case ERow::StartFind:
        GuildPage.Step=EStep::Find;
        GuildPage.Focus=0;
        // The biggest guilds show at once; typing narrows the list.
        Guild->Browse(GuildPage.Search);
        break;
    case ERow::Create:
    {
        // The emblem drawn in Settings → General goes with the new guild, under the name and tag typed here.
        ShadyportGuildEmblem::FDesign Design=ShadyportNametags::Prefs().Guild;
        Design.Name=GuildPage.GuildName;
        Design.Tag=GuildPage.GuildTag;
        Guild->CreateGuild(GuildPage.GuildName,GuildPage.GuildTag,
            ShadyportGuildEmblem::Valid(Design) ? ShadyportGuildEmblem::Encode(Design) : FString());
        break;
    }
    case ERow::Result:
        if (Guild->Found.IsValidIndex(Row.Index)) Guild->JoinGuild(Guild->Found[Row.Index].Id);
        break;
    case ERow::Invite:
        if (S.Invites.IsValidIndex(Row.Index)) Guild->Accept(S.Invites[Row.Index].Squad);
        break;
    case ERow::Side: GuildPage.Side=1-GuildPage.Side; break;
    case ERow::NewSquad: Guild->CreateSquad(GuildPage.Side); break;
    case ERow::Recruit:
    {
        const auto Free=Recruits(*Guild);
        if (!Free.IsEmpty()) Guild->Invite(Free[((GuildPage.Recruit%Free.Num())+Free.Num())%Free.Num()]->Id);
        break;
    }
    case ERow::Enter:
        if (S.SquadLeader==Guild->PlayerId)
        {
            // A new launch signs a ticket with the current members and this computer's address.
            Guild->Launch(HostAddress());
            GuildPage.bGo=true;
        }
        else if (S.bLaunch) GuildGo();
        break;
    case ERow::LeaveSquad: Guild->LeaveSquad(); break;
    case ERow::LeaveGuild:
        if (!GuildPage.bConfirmLeave) { GuildPage.bConfirmLeave=true; break; }
        GuildPage.bConfirmLeave=false;
        Guild->LeaveGuild();
        break;
    default: break;
    }
}
