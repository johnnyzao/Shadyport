#include "ShadyportGallery.h"
#include "ShadyportWardrobeSet.h"
#include "ShadyportGuildEmblem.h"
#include "ShadyportNametags.h"
#include "ShadyportKeys.h"
#include "ShadyportTrade.h"
#include "ShadyportHaze.h"
#include "ShadyportMenu.h"
#include "ShadyportMenuScene.h"
#include "ShadyportProfile.h"
#include "ShadyportPremiumStore.h"
#include "../Commerce/ShadyportLocalCommerce.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportCar.h"
#include "ShadyportConnection.h"
#include "ShadyportPlayTime.h"
#include "ShadyportSfx.h"
#include "ShadyportWorldMap.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "ShadyportText.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "ShadyportIntro.h"
#include "ShadyportBooking.h"
#include "Layout/Clipping.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"

namespace GalleryUI
{
    // Nine rows fit above the Back button. Longer garages use two columns.
    FBox2f GarageTile(int32 Row)
    {
        constexpr int32 Rows=9;
        const bool Pair=AShadyportCar::GarageCount>Rows;
        const FVector2f At(ShadyportMenu::Left+(Row/Rows)*192,192+(Row%Rows)*32);
        return FBox2f(At,At+FVector2f(Pair ? 186 : 378,29));
    }
    // The colours stand beside the Back button.
    FBox2f CoatTile(int32 Index)
    {
        const FVector2f At(ShadyportMenu::Left+168+Index*43,486);
        return FBox2f(At,At+FVector2f(34,34));
    }
    float Scale(const FGeometry& G)
    {
        const auto Size=G.GetLocalSize();
        return FMath::Max(.01f,float(FMath::Min(Size.X/1280.,Size.Y/720.)));
    }
    int32 Hit(const FGeometry& G,const FPointerEvent& E,EGalleryView View)
    {
        const float S=Scale(G);
        const FVector2D Pos=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/S+FVector2D(640,360);
        if (View==EGalleryView::Menu) return ShadyportMenu::Hit(Pos);
        return INDEX_NONE;
    }
}

TSharedRef<SWidget> UShadyportGalleryUI::RebuildWidget() { return SNew(SBox); }

int32 UShadyportGalleryUI::PaintMenu(const AShadyportGallery& Player,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
    const FVector2f ViewSize(G.GetLocalSize());
    const float S=GalleryUI::Scale(G);
    const FVector2f Origin=(ViewSize-FVector2f(1280,720)*S)*.5f;
    const auto Color=[](uint8 R,uint8 Green,uint8 B,float Alpha=1.f)
    {
        FLinearColor Value=FLinearColor::FromSRGBColor(FColor(R,Green,B));
        Value.A=Alpha;
        return Value;
    };
    const auto Smooth=[](float A,float B,float X)
    {
        const float T=FMath::Clamp((X-A)/FMath::Max(.0001f,B-A),0.f,1.f);
        return T*T*(3.f-2.f*T);
    };
    const auto EaseOut=[](float A,float B,float X)
    {
        const float T=FMath::Clamp((X-A)/FMath::Max(.0001f,B-A),0.f,1.f);
        return 1.f-FMath::Pow(1.f-T,3.f);
    };

    // Approved Sal & Cobalto palette
    const auto Cobalt=Color(12,23,38);
    const auto CobaltDeep=Color(6,13,24);
    const auto Gold=ShadyportDrumMenu::Gold;
    const auto Lime=Color(184,242,90);
    const auto White=Color(255,255,255);
    const auto Fog=Color(168,189,208);

    const auto Geo=[&](float X,float Y,float W,float H)
    {
        return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S));
    };
    const auto Round=[&](float X,float Y,float W,float H,float Radius,FLinearColor Fill,FLinearColor Outline=FLinearColor::Transparent,float Border=0.f)
    {
        const FSlateRoundedBoxBrush Brush(FLinearColor::White,Radius,Outline,Border);
        FSlateDrawElement::MakeBox(Out,++Layer,Geo(X,Y,W,H),&Brush,ESlateDrawEffect::None,Fill);
    };
    const auto Text=[&](float X,float Y,float Size,const TCHAR* Label,FLinearColor Tint,const FName Typeface=FName("Regular"))
    {
        if (Tint.A<=.005f) return;
        const auto Face=ShadyportType::Face(Typeface);
        const auto Font=ShadyportType::Font(Face,Size);
        Y-=ShadyportType::Lift(Face,Size);
        FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,680,165),ShadyportText::Show(Label),Font,ESlateDrawEffect::None,Tint);
    };
    const ShadyportDrumMenu::FPen Pen(G,Out,Layer,S,nullptr);

    const float T=Player.MenuTime;
    const float NormX=HoverPos.X>=0.f ? FMath::Clamp((float(HoverPos.X)-640.f)/640.f,-1.f,1.f) : 0.f;
    const float NormY=HoverPos.Y>=0.f ? FMath::Clamp((float(HoverPos.Y)-360.f)/360.f,-1.f,1.f) : 0.f;

    Out.PushClip(FSlateClippingZone(G));
    const auto WholeView=G.ToPaintGeometry(ViewSize,FSlateLayoutTransform());

    // The opening plays in the 3D scene behind this panel until its name is complete.
    const bool bShowBoot=Player.Intro && Player.IsMenuLoading();
    const float RevealT=bShowBoot ? FMath::Max(0.f,Player.Intro->Reveal()) : 10.f;
    if (RevealT<=0.f)
    {
        // Covers the first frames, before the camera reaches the stage.
        const float Veil=1.f-Smooth(.06f,.26f,Player.Intro->Elapsed());
        if (Veil>.005f) FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,CobaltDeep.CopyWithNewOpacity(Veil));
        Out.PopClip();
        return Layer;
    }
    const float SceneA=bShowBoot ? Smooth(.02f,.62f,RevealT) : 1.f;

    // 1. The basement is rendered behind this panel. Until it is ready the picture stays black.
    const bool bScene=!Player.bBase;
    if (bScene)
    {
        const bool bReady=Player.Basement && Player.Basement->Shown();
        const float Black=bShowBoot && !bReady ? Smooth(0.f,ShadyportMenu::SceneAt,RevealT) :
            !bReady ? 1.f : bShowBoot ? 1.f-Smooth(ShadyportMenu::SceneAt+.05f,1.25f,RevealT) : 0.f;
        if (Black>.005f) FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,FLinearColor(0,0,0,Black));
    }
    // The bay stays behind My Base.
    else if (Player.MenuArt)
    {
        FSlateBrush BgBrush;
        BgBrush.SetResourceObject(Player.MenuArt);
        const float ImgW=FMath::Max(1.f,float(Player.MenuArt->GetSizeX()));
        const float ImgH=FMath::Max(1.f,float(Player.MenuArt->GetSizeY()));
        const float Cover=FMath::Max(ViewSize.X/ImgW,ViewSize.Y/ImgH);
        const float Zoom=1.035f+0.008f*FMath::Sin(T*.24f);
        const float DrawW=ImgW*Cover*Zoom, DrawH=ImgH*Cover*Zoom;
        const float SwayX=NormX*12.f*S+FMath::Sin(T*.32f)*6.f*S;
        const float SwayY=NormY*7.f*S+FMath::Cos(T*.23f)*3.5f*S;
        const FVector2f Pos((ViewSize.X-DrawW)*.5f+SwayX,(ViewSize.Y-DrawH)*.5f+SwayY);
        FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(FVector2f(DrawW,DrawH),FSlateLayoutTransform(Pos)),
            &BgBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(SceneA));
    }
    else
    {
        FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,CobaltDeep.CopyWithNewOpacity(SceneA));
    }

    if (const UShadyportGuild* GuildAlert=Player.GetGameInstance()->GetSubsystem<UShadyportGuild>();
        GuildAlert && !GuildAlert->Notice.IsEmpty() && GuildAlert->AlertUntil>FPlatformTime::Seconds())
    {
        const auto AlertFill=Color(12,23,38,.96f);
        const float W=ShadyportDrumMenu::FPen::Width(GuildAlert->Notice,13/.75f)+44;
        Round(ShadyportMenu::Right-W,162,W,44,8,AlertFill,Gold.CopyWithNewOpacity(.55f),1.f);
        Text(ShadyportMenu::Right-W+22,172,13,*GuildAlert->Notice,White,FName("Bold"));
    }

    const float MenuMaster=bShowBoot ? EaseOut(.15f,1.05f,RevealT) : 1.f;

    // Dark towards the text. The pages cover more of the picture than the menu.
    const bool bPage=Player.bBase || Player.bSettings || Player.GuildPage.bOpen;
    if (MenuMaster>.005f || bPage)
    {
        const float GA=bPage ? 1.f : MenuMaster;
        const auto Shade=[&](float Alpha) { return Color(6,10,18,Alpha*GA); };
        // The map has no text on the left: the bench stays in view.
        const float Side=bPage ? 1.f : Player.WorldMap.Rows;
        if (bPage && bScene) FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,Shade(.5f));
        FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
            {FVector2f::ZeroVector,Shade(.88f*Side)},
            {FVector2f(Origin.X+307*S,0),Shade(.6f*Side)},
            {FVector2f(Origin.X+(bPage ? 900 : 614)*S,0),Shade(0)},
            {FVector2f(ViewSize.X,0),Shade(0)}
        },Orient_Vertical);
        FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
            {FVector2f::ZeroVector,Shade(0)},
            {FVector2f(0,ViewSize.Y*.74f),Shade(0)},
            {FVector2f(0,ViewSize.Y),Shade(.7f)}
        },Orient_Horizontal);
    }

    const float X=ShadyportMenu::Left;
    if (bPage) Player.Stage.Page=1;
    if (Player.bSettings)
    {
        Layer=ShadyportSettingsPanel::Paint({Player.SettingsPanel,Player.Prefs},G,Out,Layer);
        Out.PopClip();
        return Layer;
    }
    if (Player.GuildPage.bOpen)
    {
        using namespace ShadyportGuildPage;
        const auto* Guild=Player.GetGameInstance()->GetSubsystem<UShadyportGuild>();
        const auto& St=Guild->State;
        const auto& Page=Player.GuildPage;
        const auto Dark=Color(12,23,38,.92f);
        Pen.Heading(TEXT("Guild"),T*.12f,1,108);
        const FString Who=Guild->Alias+TEXT("#")+Guild->Tag;
        if (!Guild->Registered())
            Text(X,172,13,Page.Step==EStep::Setup ? TEXT("GUILD SERVICE") : TEXT("SIGNING IN…"),Fog,FName("Bold"));
        else if (!St.bGuild)
        {
            const TCHAR* Where=Page.Step==EStep::Create ? TEXT("NEW GUILD") : Page.Step==EStep::Find ? TEXT("FIND A GUILD") :
                Page.Step==EStep::Restore ? TEXT("RESTORE IDENTITY") : TEXT("NOT IN A GUILD");
            Text(X,172,13,Where,Fog,FName("Bold"));
            Text(X+260,172,13,*Who,White,FName("Bold"));
        }
        else
        {
            const FString Title=FString::Printf(TEXT("[%s] %s"),*St.GuildTag,*St.GuildName);
            ShadyportGuildEmblem::FDesign Emblem;
            const bool bEmblem=ShadyportGuildEmblem::Decode(St.GuildEmblem,Emblem);
            if (bEmblem)
                Layer=ShadyportGuildEmblem::Paint(Out,Layer,G,S,Origin,Emblem,X+14,180,28,FLinearColor::White,
                    ShadyportGuildEmblem::AccentColor(Emblem.Color));
            Text(X+(bEmblem ? 38 : 0),172,13,*Title,Gold,FName("Bold"));
            Text(X+300,172,13,*Who,White,FName("Bold"));
        }
        const auto List=Rows(*Guild,Page);
        const auto Free=Recruits(*Guild,St.bSquad ? St.SquadSide : Page.Side);
        const bool bLeader=St.bSquad && St.SquadLeader==Guild->PlayerId;
        const int32 First=FMath::Clamp(Page.Scroll,0,FMath::Max(0,List.Num()-VisibleRows));
        const int32 VisibleCount=FMath::Min(VisibleRows,List.Num()-First);
        for (int32 I=0;I<VisibleCount;++I)
        {
            const int32 Index=First+I;
            const FRow Row=List[Index];
            const float Y=RowTop(I),Middle=Y+Height*.5f;
            const bool Focus=Page.Focus==Index;
            if (Focus) Pen.Round(X,Y,Width+Height*.6f,Height);
            else Round(X,Y,Width,Height,4,Dark,Color(255,255,255,.14f),1.f);
            const auto Ink=Focus ? Cobalt : White;
            const auto Note=Focus ? Cobalt : Fog;
            const TCHAR* Label=nullptr;
            const TCHAR* Caption=nullptr;
            FString Value;
            switch (Row.Kind)
            {
            case ERow::Server: Caption=TEXT("ADDRESS"); Value=Page.Server; break;
            case ERow::Name: Caption=TEXT("YOUR NAME"); Value=Page.Name; break;
            case ERow::Connect: Label=TEXT("Try again"); break;
            case ERow::StartRestore: Label=TEXT("Restore identity with a code"); break;
            case ERow::StartCreate: Label=TEXT("Create a guild"); break;
            case ERow::StartFind: Label=TEXT("Find a guild"); break;
            case ERow::GuildName: Caption=TEXT("GUILD NAME"); Value=Page.GuildName; break;
            case ERow::GuildTag: Caption=TEXT("TAG"); Value=Page.GuildTag; break;
            case ERow::EmblemShape: Caption=TEXT("SHAPE"); Value=DesignValue(Page,Row.Kind); break;
            case ERow::EmblemSymbol: Caption=TEXT("SYMBOL"); Value=DesignValue(Page,Row.Kind); break;
            case ERow::EmblemAccent: Caption=TEXT("ACCENT"); Value=DesignValue(Page,Row.Kind); break;
            case ERow::EmblemColor: Caption=TEXT("COLOUR"); Value=DesignValue(Page,Row.Kind); break;
            case ERow::GuildOpen: Caption=TEXT("MEMBERSHIP"); Value=Page.bGuildOpen ? TEXT("Open") : TEXT("Closed · request to join"); break;
            case ERow::Create: Label=TEXT("Create guild"); break;
            case ERow::Search: Caption=TEXT("SEARCH"); Value=Page.Search; break;
            case ERow::Result:
            {
                const auto& Hit=Guild->Found[Row.Index];
                Caption=Hit.bOpen ? TEXT("OPEN") : TEXT("CLOSED");
                Value=FString::Printf(TEXT("[%s] %s"),*Hit.Tag,*Hit.Name);
                const FString Count=Hit.Members>=ShadyportGuild::MaxGuild ? FString(TEXT("FULL"))
                    : FString::Printf(TEXT("%d/%d"),Hit.Members,ShadyportGuild::MaxGuild);
                Text(X+Width-70,Middle-8,12,*Count,Note,FName("Bold"));
                break;
            }
            case ERow::Cancel: Label=TEXT("Cancel"); break;
            case ERow::GuildInvite:
                if (St.Incoming.IsValidIndex(Row.Index))
                {
                    const auto& Invite=St.Incoming[Row.Index];
                    Caption=TEXT("GUILD INVITE");
                    Value=FString::Printf(TEXT("%s · %s"),*Invite.From,*Invite.Name);
                }
                break;
            case ERow::GuildRequest:
                if (St.Requests.IsValidIndex(Row.Index))
                {
                    const auto& Request=St.Requests[Row.Index]; Caption=TEXT("JOIN REQUEST");
                    Value=Request.Name+TEXT("#")+Request.Tag;
                }
                break;
            case ERow::GuildSent:
                if (St.Sent.IsValidIndex(Row.Index))
                {
                    const auto& Invite=St.Sent[Row.Index]; Caption=TEXT("INVITE SENT");
                    Value=Invite.Name+TEXT("#")+Invite.Tag;
                }
                break;
            case ERow::SquadInvite:
                if (St.Invites.IsValidIndex(Row.Index))
                {
                    Caption=St.Invites[Row.Index].Side==ShadyportGuild::Police ? TEXT("POLICE SQUAD") :
                        St.Invites[Row.Index].Side==ShadyportGuild::Civil ? TEXT("CIVILIAN SQUAD") : TEXT("THIEF SQUAD");
                    Value=St.Invites[Row.Index].From;
                }
                break;
            case ERow::Side: Caption=TEXT("SIDE"); Value=Page.Side==ShadyportGuild::Police ? TEXT("Police") :
                Page.Side==ShadyportGuild::Civil ? TEXT("Civilian") : TEXT("Thieves"); break;
            case ERow::NewSquad: Label=TEXT("Create squad"); break;
            case ERow::Recruit:
                Caption=TEXT("INVITE");
                if (Free.IsEmpty()) Label=TEXT("Nobody is free");
                else
                {
                    const auto& M=*Free[((Page.Recruit%Free.Num())+Free.Num())%Free.Num()];
                    Value=M.Alias+TEXT("#")+M.Tag;
                }
                break;
            case ERow::Enter:
                Label=bLeader ? TEXT("Enter the city") : St.bLaunch ? TEXT("Join your squad") : TEXT("Waiting for the leader");
                break;
            case ERow::LeaveSquad: Label=TEXT("Leave squad"); break;
            case ERow::Availability: Caption=TEXT("ACTIVITY"); Value=AvailabilityName(Guild->Availability); break;
            case ERow::StartSocial: Label=TEXT("Invite players"); break;
            case ERow::DirectPlayer: Caption=TEXT("PLAYER NAME#CODE"); Value=Page.DirectPlayer; break;
            case ERow::InvitePlayer: Label=TEXT("Send guild invite"); break;
            case ERow::RecentPlayer:
                if (Guild->Recent.IsValidIndex(Row.Index))
                {
                    const auto& Recent=Guild->Recent[Row.Index];
                    Caption=TEXT("RECENT PLAYER"); Value=Recent.Name+TEXT("#")+Recent.Tag;
                }
                break;
            case ERow::StartEdit: Label=TEXT("Edit guild identity"); break;
            case ERow::SaveEdit: Label=TEXT("Save guild changes"); break;
            case ERow::StartMembers: Label=TEXT("Manage members"); break;
            case ERow::StartBlocked: Label=TEXT("Blocked players"); break;
            case ERow::BlockedPlayer:
                if (St.Blocked.IsValidIndex(Row.Index)) { Caption=TEXT("BLOCKED"); Value=St.Blocked[Row.Index].Name+TEXT("#")+St.Blocked[Row.Index].Tag; }
                break;
            case ERow::Member:
                if (St.Members.IsValidIndex(Row.Index))
                {
                    const auto& M=St.Members[Row.Index]; Caption=!Guild->bReached ? TEXT("UNKNOWN") : M.bOnline ? TEXT("ONLINE") : TEXT("OFFLINE");
                    Value=M.Alias+TEXT("#")+M.Tag;
                }
                break;
            case ERow::Promote: Label=TEXT("Promote to officer"); break;
            case ERow::Demote: Label=TEXT("Demote to member"); break;
            case ERow::Kick: Label=Page.bConfirmManage && Page.ConfirmAction==ERow::Kick ? TEXT("Press Enter again to remove") : TEXT("Remove from guild"); break;
            case ERow::Transfer: Label=Page.bConfirmManage && Page.ConfirmAction==ERow::Transfer ? TEXT("Press Enter again to transfer") : TEXT("Transfer leadership"); break;
            case ERow::Block: Label=TEXT("Block player"); break;
            case ERow::Unblock: Label=TEXT("Unblock player"); break;
            case ERow::StartRecovery: Label=TEXT("Recovery code"); break;
            case ERow::RecoveryCode: Caption=TEXT("RECOVERY CODE"); Value=FString::ChrN(Page.RecoveryCode.Len(),TCHAR(0x2022)); break;
            case ERow::GenerateRecovery: Label=TEXT("Generate recovery code"); break;
            case ERow::RestoreIdentity: Label=TEXT("Restore Shadyport identity"); break;
            case ERow::Dissolve: Label=Page.bConfirmDissolve ? TEXT("Press Enter again to dissolve") : TEXT("Dissolve guild"); break;
            case ERow::LeaveGuild: Label=Page.bConfirmLeave ? TEXT("Press Enter again to leave") : TEXT("Leave guild"); break;
            case ERow::Back: Label=TEXT("Back"); break;
            }
            const float Left=X+(Caption ? 150.f : 26.f);
            if (Caption) Text(X+26,Middle-9,11,Caption,Note,FName("Bold"));
            if (Label) Text(Left,Middle-11,15,Label,Ink,FName("Bold"));
            else Text(Left,Middle-11,15,*Value,Ink,FName("Bold"));
            if (IsField(Row.Kind) && Focus && FMath::Fmod(Player.MenuTime,1.f)<.55f)
            {
                const float Caret=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()
                    ->Measure(Value,ShadyportType::Font(ShadyportType::Face(FName("Bold")),15)).X;
                Round(Left+3+Caret,Middle-9,2,18,0,Cobalt);
            }
            if (Focus && (Row.Kind==ERow::Side || Row.Kind==ERow::Availability || Row.Kind==ERow::GuildOpen ||
                Row.Kind==ERow::EmblemShape || Row.Kind==ERow::EmblemSymbol || Row.Kind==ERow::EmblemAccent ||
                Row.Kind==ERow::EmblemColor || (Row.Kind==ERow::Recruit && Free.Num()>1)))
                Text(X+Width-40,Middle-11,15,TEXT("← →"),Cobalt,FName("Bold"));
            if (Focus && (Row.Kind==ERow::GuildInvite || Row.Kind==ERow::GuildRequest || Row.Kind==ERow::GuildSent || Row.Kind==ERow::SquadInvite))
                Text(X+Width-112,Middle-9,10,TEXT("ENTER / DEL"),Note,FName("Bold"));
        }
        const float Below=RowTop(VisibleCount)+6;
        if (Guild->bBusy || Page.bGo) Text(X,Below,13,TEXT("Waiting for the guild service…"),White);
        else if (!Guild->Error.IsEmpty()) Text(X,Below,13,*Guild->Error,Color(255,154,61));
        else if (!Player.Status.IsEmpty()) Text(X,Below,13,*Player.Status,White);
        else if (Page.Step==EStep::Find && Guild->bSearched && Guild->Found.IsEmpty()) Text(X,Below,13,TEXT("No guild matches. Try another name or tag."),White);
        else if (Page.Step==EStep::Find) Text(X,Below,12,TEXT("Open guilds can be joined. Closed guilds accept requests."),Fog);
        else if (Page.Step==EStep::Create || Page.Step==EStep::Edit) Text(X,Below,12,TEXT("Choose an emblem and set guild access with the arrow keys."),Fog);
        else if (Page.Step==EStep::Social) Text(X,Below,12,TEXT("Invite with a player name and code, or choose someone you recently met."),Fog);
        else if (Page.Step==EStep::Recovery) Text(X,Below,12,TEXT("Keep this code somewhere safe."),Fog);
        else if (St.bSquad)
        {
            const FString SideLabel=ShadyportText::Show(St.SquadSide==2 ? TEXT("CIVILIAN SQUAD") :
                St.SquadSide==1 ? TEXT("POLICE SQUAD") : TEXT("THIEF SQUAD"));
            Text(X,Below,13,*FString::Printf(TEXT("%s   %d/3"),*SideLabel,St.SquadMembers.Num()),Gold,FName("Bold"));
        }
        else if (St.bGuild) Text(X,Below,12,TEXT("Up to three players with the same role."),Fog);
        else if (Guild->Registered()) Text(X,Below,12,TEXT("Guilds hold up to 50 players. Members form squads of three to enter the city together."),Fog);
        if ((Page.Step==EStep::Create || Page.Step==EStep::Edit) && (!St.bGuild || Page.Step==EStep::Edit))
        {
            constexpr float CardX=640,CardW=400;
            Round(CardX,200,CardW,300,6,Dark,Color(255,255,255,.10f),1.f);
            ShadyportGuildEmblem::FDesign Design=Page.Design;
            Design.Name=Page.Step==EStep::Create ? Page.GuildName : St.GuildName;
            Design.Tag=Page.Step==EStep::Create ? Page.GuildTag : St.GuildTag;
            Layer=ShadyportGuildEmblem::Paint(Out,Layer,G,S,Origin,Design,CardX+96,300,112,FLinearColor::White,
                ShadyportGuildEmblem::AccentColor(Design.Color));
            Text(CardX+178,260,25,*FString::Printf(TEXT("[%s]"),*Design.Tag),Gold,FName("Bold"));
            Text(CardX+178,300,17,Design.Name.IsEmpty() ? TEXT("Guild name") : *Design.Name,White,FName("Bold"));
            Text(CardX+178,334,11,Page.bGuildOpen ? TEXT("OPEN GUILD") : TEXT("CLOSED · REQUEST TO JOIN"),Fog,FName("Bold"));
        }
        if (St.bGuild && Page.Step!=EStep::Edit && Page.Step!=EStep::Recovery && Page.Step!=EStep::Blocked)
        {
            constexpr float ListX=640,ListW=400;
            Round(ListX,200,ListW,440,6,Dark,Color(255,255,255,.10f),1.f);
            Text(ListX+20,214,11,Page.Step==EStep::Manage ? TEXT("MEMBER DETAILS") :
                Page.Step==EStep::Recovery ? TEXT("ACCOUNT RECOVERY") : TEXT("MEMBERS · ONLINE FIRST"),Fog,FName("Bold"));
            const FString Count=FString::Printf(TEXT("%d/%d"),St.Members.Num(),ShadyportGuild::MaxGuild);
            Text(ListX+ListW-70,214,11,*Count,White,FName("Bold"));
            TArray<const ShadyportGuild::FMember*> Order;
            for (const auto& M : St.Members) Order.Add(&M);
            Order.StableSort([](const ShadyportGuild::FMember& A,const ShadyportGuild::FMember& B){ return A.bOnline>B.bOnline; });
            constexpr int32 MemberRowsShown=7;
            for (int32 I=0;I<FMath::Min(MemberRowsShown,Order.Num());++I)
            {
                const auto& M=*Order[I];
                const float Y=244+I*43;
                Round(ListX+20,Y+5,8,8,4,Guild->bReached && M.bOnline ? Lime : Color(255,255,255,.22f));
                const FString Name=M.Alias+TEXT("#")+M.Tag;
                Text(ListX+38,Y-2,13,*Name,M.Id==Guild->PlayerId ? Gold : White,FName("Bold"));
                if (M.Role==2) Text(ListX+278,Y,10,TEXT("LEADER"),Gold,FName("Bold"));
                else if (M.Role==1) Text(ListX+278,Y,10,TEXT("OFFICER"),Fog,FName("Bold"));
                const FString Presence=Guild->bReached && !M.Activity.IsEmpty() ? M.Activity : FString(TEXT("Unknown activity"));
                Text(ListX+38,Y+17,10,*Presence,M.bOnline ? Fog : Color(120,140,159));
            }
            if (Page.Step==EStep::Members || Page.Step==EStep::Manage)
            {
                const ShadyportGuild::FMember* Member=St.Members.FindByPredicate([&](const ShadyportGuild::FMember& M){ return M.Id==Page.SelectedMember; });
                if (Member)
                {
                    Text(ListX+24,552,12,*(Member->Alias+TEXT("#")+Member->Tag),White,FName("Bold"));
                    const FString Presence=Guild->bReached && !Member->Activity.IsEmpty() ? Member->Activity : FString(TEXT("Unknown activity"));
                    Text(ListX+24,579,11,*Presence,Fog);
                }
            }
            else if (Order.Num()>MemberRowsShown)
            {
                const FString More=FString::Printf(TEXT("+%d more members"),Order.Num()-MemberRowsShown);
                Text(ListX+38,244+MemberRowsShown*43,12,*More,Fog,FName("Bold"));
            }
        }
        if (Page.Step==EStep::Recovery)
        {
            constexpr float CardX=640,CardW=400;
            Round(CardX,200,CardW,180,6,Dark,Color(255,255,255,.10f),1.f);
            Text(CardX+24,220,12,TEXT("Keep this code somewhere safe."),Fog);
            Text(CardX+24,260,14,*Guild->Recovery.Left(22),Gold,FName("Bold"));
            Text(CardX+24,286,14,*Guild->Recovery.Mid(22),Gold,FName("Bold"));
        }
        if (Page.Step==EStep::Blocked)
        {
            constexpr float CardX=640,CardW=400;
            Round(CardX,200,CardW,180,6,Dark,Color(255,255,255,.10f),1.f);
            Text(CardX+24,220,11,TEXT("BLOCKED PLAYERS"),Fog,FName("Bold"));
            Text(CardX+24,254,13,TEXT("Select a name and press Enter to unblock."),White);
            Text(CardX+24,292,12,*FString::Printf(TEXT("%d blocked"),St.Blocked.Num()),Fog);
        }
        Out.PopClip();
        return Layer;
    }
    if (Player.bBase)
    {
        const auto Dark=Color(12,23,38,.92f);
        if (Player.bGarageMenu)
        {
            Pen.Heading(TEXT("Garage"),T*.12f,1,108);
            Text(X,161,13,TEXT("CHANGE VEHICLE"),Lime,FName("Bold"));
            for (int32 GarageRow=0;GarageRow<AShadyportCar::GarageCount;++GarageRow)
            {
                const int32 Variant=AShadyportCar::GarageCars[GarageRow];
                const FBox2f Tile=GalleryUI::GarageTile(GarageRow);
                const float Left=Tile.Min.X,Y=Tile.Min.Y,Wide=Tile.Max.X-Left;
                const bool Focus=Player.GarageFocus==Variant,Active=Player.GarageCarIndex==Variant;
                Round(Left,Y,Wide,29,8,Focus ? Gold : Dark,Active ? Lime : Dark,Active ? 2 : 0);
                Text(Left+20,Y+1,16,AShadyportCar::FleetName(Variant),Focus ? Cobalt : White,FName("Bold"));
                // A dot fits beside the longest name, the word does not.
                if (Active) Round(Left+Wide-15,Y+11.5f,6,6,3,Focus ? Cobalt : Lime);
            }
            Round(X,483,146,40,6,Dark);
            Text(X+18,491,14,TEXT("Back"),White,FName("Bold"));
            const int32 Coat=Player.GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCoat;
            for (int32 I=0;I<AShadyportCar::Coats().Num();++I)
            {
                const auto At=GalleryUI::CoatTile(I).Min;
                const FColor Swatch=AShadyportCar::Coats()[I].Swatch;
                Round(At.X,At.Y,34,34,17,Color(Swatch.R,Swatch.G,Swatch.B),I==Coat ? Lime : Color(255,255,255,.3f),I==Coat ? 3.f : 1.f);
            }
            Text(X,530,12,AShadyportCar::Coats()[Coat].Name,White,FName("Bold"));
            Text(X,552,12,TEXT("Your selection comes with you to the city."),Fog);
            if (!Player.Status.IsEmpty()) Text(X,582,12,*Player.Status,White);
            Out.PopClip();
            return Layer;
        }
        Pen.Heading(TEXT("My Base"),T*.12f,1,108);
        Text(X,172,13,TEXT("CHOOSE A ROLE"),Fog,FName("Bold"));
        const TCHAR* Descriptions[]={
            TEXT("Search the city for crates and sell at the dock."),
            TEXT("Respond to reports and arrest suspects."),
            TEXT("Deliver packages and report robberies.")
        };
        for (int32 I=0;I<3;++I)
        {
            const float Y=205+I*79;
            const bool Focus=Player.BaseRow==I,Chosen=Player.BaseProfile==I;
            Round(X,Y,474,71,8,Focus ? Gold : Dark,Chosen ? Lime : Color(255,255,255,.14f),Chosen ? 2.f : 1.f);
            Text(X+20,Y+8,17,ShadyportCity::Name(I),Focus ? Cobalt : White,FName("Bold"));
            Text(X+20,Y+39,12,Descriptions[I],Focus ? Cobalt : Fog);
            if (Chosen) Text(X+375,Y+11,10,TEXT("ACTIVE"),Focus ? Cobalt : Lime,FName("Bold"));
        }
        const TCHAR* Actions[]={TEXT("Play solo"),*Player.Address,TEXT("Join server"),TEXT("Join as Admin (K)"),TEXT("Back")};
        for (int32 I=0;I<5;++I)
        {
            const float Y=447+I*43;
            const bool Focus=Player.BaseRow==3+I;
            Round(X,Y,474,38,6,Focus ? Gold : Dark,I==3 && !Focus ? Lime : Color(255,255,255,.12f),1.f);
            if (I==1) Text(X+20,Y+10,11,TEXT("IP AND PORT"),Focus ? Cobalt : Fog,FName("Bold"));
            Text(X+(I==1 ? 142 : 20),Y+7,14,Actions[I],Focus ? Cobalt : I==3 ? Lime : White,FName("Bold"));
        }
        Round(810,80,394,270,12,Dark,Gold.CopyWithNewOpacity(.35f),1.f);
        Text(838,103,12,TEXT("VAULT    /    ON THIS PC"),Gold,FName("Bold"));
        Text(836,133,32,*FString::Printf(TEXT("%d credits"),Player.Home.Credits),White,FName("Bold"));
        Round(838,201,338,1,0,Color(168,189,208,.28f));
        const int32 Counts[]={Player.Home.Hauls,Player.Home.Arrests,Player.Home.Deliveries};
        const TCHAR* Titles[]={TEXT("Bags extracted"),TEXT("Arrests"),TEXT("Deliveries")};
        for (int32 I=0;I<3;++I)
        {
            Text(838,220+I*36,13,Titles[I],Fog);
            Text(1108,220+I*36,14,*FString::FromInt(Counts[I]),White,FName("Bold"));
        }
        if (const auto* PlayTime=Player.GetGameInstance()->GetSubsystem<UShadyportPlayTime>())
        {
            Text(838,324,13,TEXT("Play time"),Fog);
            Text(1036,324,14,*PlayTime->DisplayTotal(),White,FName("Bold"));
        }
        Round(810,366,394,80,10,Dark,Lime,1.f);
        Text(838,380,16,TEXT("TESTZONE    /    ADMIN"),Lime,FName("Bold"));
        Text(838,414,12,TEXT("TestZone · Free practice"),White);
        const bool GarageFocus=Player.BaseRow==8;
        Round(810,462,394,65,12,GarageFocus ? Gold : Dark,Lime,1);
        Text(838,470,11,TEXT("GARAGE"),GarageFocus ? Cobalt : Lime,FName("Bold"));
        Text(838,490,18,AShadyportCar::FleetName(Player.GarageCarIndex),GarageFocus ? Cobalt : White,FName("Bold"));
        Text(1054,495,12,TEXT("Change vehicle"),GarageFocus ? Cobalt : Fog);
        Round(810,541,394,107,12,Dark);
        Text(838,550,12,TEXT("TIDE HOUSE    /    WEST"),Lime,FName("Bold"));
        Text(838,573,18,*FString::Printf(TEXT("%s   ·   %d/%d slots"),ShadyportTrade::ItemName(Player.Home.Pack),
            Player.Home.Used(),Player.Home.Capacity()),White,FName("Bold"));
        Text(838,606,13,Player.Home.Vest ? ShadyportTrade::ItemName(Player.Home.Vest) : TEXT("No vest"),Fog);

        Text(X,664,12,Player.Status.IsEmpty() ? TEXT("Your vault stays with you when you change servers.") : *Player.Status,White);
        Out.PopClip();
        return Layer;
    }

    // 2. The rows, what the chosen one does and the player's own data.
    using ShadyportType::EFace;
    auto& Stage=Player.Stage;
    const float Dt=Stage.Clock.Tick();
    if (Stage.Page!=0) { Stage.Page=0; Stage.Entered=0; }
    // The first entry follows the name.
    Stage.Entered=bShowBoot ? FMath::Max(0.f,(RevealT-.8f)*.8f) : Stage.Entered+Dt;
    const float Enter=Stage.Entered;
    const int32 Row=FMath::Clamp(Player.MenuRow,0,ShadyportMenu::Count-1);
    // PLAY: the rows go back to the edge from the bottom up while the camera leaves for the map.
    const float Leaving=(1.f-Player.WorldMap.Rows)*.31f,Stay=1.f-ShadyportDrumMenu::Part(Leaving,0,.2f);
    for (int32 I=0;I<ShadyportMenu::Count;++I)
    {
        const float Gone=ShadyportDrumMenu::Part(Leaving,(ShadyportMenu::Count-1-I)*.022f,(ShadyportMenu::Count-1-I)*.022f+.2f);
        const float A=ShadyportDrumMenu::Out(Enter,I*.04f,.32f+I*.04f)*(1.f-Gone);
        if (A<=.005f) continue;
        const float Start=ShadyportMenu::Edge-16.f*(1.f-A)-46.f*Gone*Gone,Middle=ShadyportMenu::RowMiddle(I);
        const auto Ink=(I==Row ? Gold : White).CopyWithNewOpacity((I==Row || I==0 ? 1.f : .72f)*A);
        // Nominal sizes. The condensed face is drawn 12 % larger, which gives the approved height.
        if (I==0) Pen.Title(Start,Middle,74.7f,ShadyportMenu::Names[I],Ink);
        else Pen.Label(Start,Middle,27.4f,ShadyportMenu::Names[I],Ink);
    }
    const float Late=ShadyportDrumMenu::Out(Enter,.3f,.7f)*Stay;
    Pen.Note(ShadyportMenu::Edge,667,15.2f,ShadyportMenu::Hints[Row],White.CopyWithNewOpacity(.82f*Late));

    const auto RightLabel=[&](float Middle,float Px,const FString& Value,FLinearColor Tint)
    {
        // Measured at the size on screen, so the three lines end on the same edge.
        const float W=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,ShadyportType::Font(EFace::Label,Px*.75f),S).X/S;
        Pen.Label(ShadyportMenu::Right-W,Middle,Px,Value,Tint.CopyWithNewOpacity(Late),0,false,true);
    };
    const auto* Guild=Player.GetGameInstance()->GetSubsystem<UShadyportGuild>();
    if (Guild && !Guild->Alias.IsEmpty()) RightLabel(60,23.8f,Guild->Alias,White);
    FString Money=FString::FromInt(ShadyportProfile::Local().Credits);
    for (int32 At=Money.Len()-3;At>0;At-=3) Money.InsertAt(At,TEXT(" "));
    RightLabel(92,23.8f,TEXT("$ ")+Money,Gold);
    RightLabel(ShadyportMenu::WalletY+ShadyportMenu::WalletH*.5f,17.f,FString::Printf(TEXT("%d SC   +"),ShadyportSC::Get().Balance()),White);

    // 3. The finished name, with the Lookout coin as its O, lands from the opening and stays as the title.
    if (Player.NameArt)
    {
        const float Glide=bShowBoot ? Smooth(.18f,1.02f,RevealT) : 1.f;
        const float W=FMath::Lerp(AShadyportIntro::NameWidth,330.f,Glide), H=W*AShadyportIntro::NameHeight/AShadyportIntro::NameWidth;
        const float NameX=FMath::Lerp(640.f-AShadyportIntro::NameWidth*.5f,ShadyportMenu::Edge,Glide);
        const float NameY=FMath::Lerp(360.f,66.f,Glide)-H*.5f;
        const float NameA=bShowBoot ? Smooth(0.f,.14f,RevealT) : Stay;
        FSlateBrush NameBrush;
        NameBrush.SetResourceObject(Player.NameArt);
        if (NameA>.005f)
            FSlateDrawElement::MakeBox(Out,++Layer,Geo(NameX,NameY,W,H),&NameBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(NameA));
    }

    // Leaving for another level: the picture goes dark while the choice is heard.
    if (const float Gone=Player.GetWorldTimerManager().GetTimerElapsed(Player.Leaving);Gone>0.f)
        FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,FLinearColor(0,0,0,Smooth(0.f,.28f,Gone)));

    Out.PopClip();
    return Layer;
}

int32 UShadyportGalleryUI::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    using namespace GalleryUI;
    const auto* P=GetOwningPlayer<AShadyportGallery>();
    if (!P) return Layer;
    if (P->bFitting) return PaintStreet(*P,G,Out,Layer);
    if (P->Booking) return P->Booking->Paint(G,Out,Layer);
    if (P->View==EGalleryView::Menu)
    {
        Layer=PaintMenu(*P,G,Out,Layer);
        if (!P->bBase && !P->bSettings && !P->GuildPage.bOpen && P->WorldMap.Fly>0)
        {
            const auto& Map=P->WorldMap;
            Map.bSpots=P->Basement!=nullptr;
            for (int32 I=0;I<ShadyportWorldMap::PlaceCount && Map.bSpots;++I) Map.bSpots=P->Basement->Where(I,Map.Spot[I]);
            Layer=ShadyportWorldMap::Paint(Map,G,Out,Layer);
        }
        return Layer;
    }
    return Layer;
}

FReply UShadyportGalleryUI::NativeOnKeyChar(const FGeometry&,const FCharacterEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && P->Booking)
    {
        P->Booking->Type(E.GetCharacter());
        return FReply::Handled();
    }
    if (P && P->GuildPage.bOpen)
    {
        P->GuildType(FString::Chr(E.GetCharacter()));
        return FReply::Handled();
    }
    if (P && P->bBase && !P->bGarageMenu && P->BaseRow==4)
    {
        const TCHAR C=E.GetCharacter();
        if (P->Address.Len()<21 && (FChar::IsDigit(C) || C=='.' || C==':')) P->Address.AppendChar(C);
        return FReply::Handled();
    }
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && P->Booking)
    {
        if (!E.IsRepeat() || E.GetKey()==EKeys::BackSpace) P->Booking->Key(E.GetKey());
        return FReply::Handled();
    }
    if (!P || !P->bShowMouseCursor) return FReply::Unhandled();
    if (P->bSettings && E.IsRepeat() && (P->SettingsPanel.Keys.bCapture ||
        (E.GetKey()!=EKeys::Up && E.GetKey()!=EKeys::Down && E.GetKey()!=EKeys::Left && E.GetKey()!=EKeys::Right)))
        return FReply::Handled();
    if (P->GuildPage.bOpen)
    {
        if (E.IsControlDown() && E.GetKey()==EKeys::V && !E.IsRepeat())
        {
            FString Pasted;
            FPlatformApplicationMisc::ClipboardPaste(Pasted);
            P->GuildType(Pasted.TrimStartAndEnd());
            return FReply::Handled();
        }
        if (E.GetKey()==EKeys::BackSpace) { P->Action(E.GetKey()); return FReply::Handled(); }
    }
    if (!E.IsRepeat()) P->Action(E.GetKey());
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    HoverPos=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360);
    if (P && P->IsMenuLoading()) return FReply::Handled();
    if (P && P->bFitting && bSpinning && E.IsMouseButtonDown(EKeys::LeftMouseButton))
    {
        P->Yaw+=E.GetCursorDelta().X*.34;
    }
    else if (P && P->bFitting) P->StreetHover=P->WardrobeSet ? P->WardrobeSet->PhotoAt(HoverPos) : INDEX_NONE;
    else if (P && P->bSettings && P->View==EGalleryView::Menu)
    {
        if (!E.IsMouseButtonDown(EKeys::LeftMouseButton)) P->SettingsRelease();
        P->SettingsPoint(HoverPos,false);
    }
    else if (P && P->bMap && !P->bBase && P->View==EGalleryView::Menu)
        ShadyportWorldMap::MouseMove(P->WorldMap,HoverPos);
    else if (P && !P->bBase && !P->GuildPage.bOpen && P->View==EGalleryView::Menu && P->WorldMap.Fly<ShadyportWorldMap::NearMenu)
    {
        const int32 I=GalleryUI::Hit(G,E,P->View);
        if (I>=0 && I!=P->MenuRow)
        {
            P->MenuRow=I;
            ShadyportSfx::Menu(P,ShadyportSfx::EMenu::Move);
        }
    }
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && P->Booking)
    {
        if (E.GetEffectingButton()==EKeys::LeftMouseButton)
            P->Booking->Click((G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360));
        return FReply::Handled();
    }
    if (P && P->IsMenuLoading()) { P->Action(E.GetEffectingButton()); return FReply::Handled(); }
    if (P && P->bSettings && P->View==EGalleryView::Menu)
    {
        // While a key is being captured any mouse button becomes the new key.
        if (P->SettingsPanel.Keys.bCapture && !P->SettingsPanel.Keys.bConfirm) P->SettingsAction(E.GetEffectingButton());
        else if (E.GetEffectingButton()==EKeys::LeftMouseButton)
            P->SettingsPoint((G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360),true);
        // The drag continues outside the bar and the window.
        return P->SettingsPanel.Dragging() ? FReply::Handled().CaptureMouse(TakeWidget()) : FReply::Handled();
    }
    if (!P || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
    const FVector2D V=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360);
    if (P->GuildPage.bOpen && P->View==EGalleryView::Menu)
    {
        const auto List=ShadyportGuildPage::Rows(*P->GetGameInstance()->GetSubsystem<UShadyportGuild>(),P->GuildPage);
        const int32 First=FMath::Clamp(P->GuildPage.Scroll,0,FMath::Max(0,List.Num()-ShadyportGuildPage::VisibleRows));
        const int32 Shown=FMath::Min(ShadyportGuildPage::VisibleRows,List.Num()-First);
        for (int32 Visible=0;Visible<Shown;++Visible)
        {
            if (!ShadyportHaze::In(V,ShadyportMenu::Left,ShadyportGuildPage::RowTop(Visible),ShadyportGuildPage::Width,ShadyportGuildPage::Height)) continue;
            P->GuildPage.Focus=First+Visible;
            if (P->GuildPage.Step==ShadyportGuildPage::EStep::Members && List.IsValidIndex(P->GuildPage.Focus) &&
                List[P->GuildPage.Focus].Kind==ShadyportGuildPage::ERow::Member &&
                P->GetGameInstance()->GetSubsystem<UShadyportGuild>()->State.Members.IsValidIndex(List[P->GuildPage.Focus].Index))
                P->GuildPage.SelectedMember=P->GetGameInstance()->GetSubsystem<UShadyportGuild>()->State.Members[List[P->GuildPage.Focus].Index].Id;
            if (!ShadyportGuildPage::IsField(List[P->GuildPage.Focus].Kind)) P->Action(EKeys::Enter);
            break;
        }
        return FReply::Handled();
    }
    if (P->bBase)
    {
        if (P->bGarageMenu)
        {
            for (int32 GarageRow=0;GarageRow<AShadyportCar::GarageCount;++GarageRow)
            {
                const int32 Variant=AShadyportCar::GarageCars[GarageRow];
                const FBox2f Tile=GalleryUI::GarageTile(GarageRow);
                if (!ShadyportHaze::In(V,Tile.Min.X,Tile.Min.Y,Tile.Max.X-Tile.Min.X,29)) continue;
                P->GarageFocus=Variant;
                P->BaseAction(EKeys::Enter);
                return FReply::Handled();
            }
            const int32 Coat=P->GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCoat,Coats=AShadyportCar::Coats().Num();
            for (int32 I=0;I<Coats;++I)
            {
                const FBox2f Tile=GalleryUI::CoatTile(I);
                if (!ShadyportHaze::In(V,Tile.Min.X,Tile.Min.Y,34,34)) continue;
                for (int32 Step=(I-Coat+Coats)%Coats;Step>0;--Step) P->BaseAction(EKeys::Right);
                return FReply::Handled();
            }
            if (ShadyportHaze::In(V,ShadyportMenu::Left,483,146,40)) P->BaseAction(EKeys::Escape);
            return FReply::Handled();
        }
        if (ShadyportHaze::In(V,810,462,394,65))
        {
            P->BaseRow=8;
            P->BaseAction(EKeys::Enter);
            return FReply::Handled();
        }
        if (V.X>=810 && V.X<1204 && V.Y>=366 && V.Y<446)
        {
            P->LeaveGarage();
            P->bMap=false;
            P->MapResult(ShadyportWorldMap::EResult::EnterTestZone);
            return FReply::Handled();
        }
        if (V.X>=ShadyportMenu::Left && V.X<ShadyportMenu::Left+474)
        {
            for (int32 Row=0;Row<8;++Row)
            {
                const float Top=Row<3 ? 205+79*Row : 447+43*(Row-3);
                if (V.Y<Top || V.Y>=Top+(Row<3 ? 71 : 38)) continue;
                P->BaseRow=Row;
                if (Row!=4) P->Action(EKeys::Enter);
                break;
            }
        }
        return FReply::Handled();
    }
    if (P->bMap && P->View==EGalleryView::Menu)
    {
        P->MapResult(ShadyportWorldMap::MouseDown(P->WorldMap,V));
        return FReply::Handled();
    }
    if (P->bFitting)
    {
        bSpinning=!StreetClick(*P,V);
        return FReply::Handled();
    }
    if (P->View==EGalleryView::Menu && P->WorldMap.Fly>=ShadyportWorldMap::NearMenu) return FReply::Handled();
    if (P->View==EGalleryView::Menu && ShadyportHaze::In(V,ShadyportMenu::WalletX,ShadyportMenu::WalletY,ShadyportMenu::WalletW,ShadyportMenu::WalletH))
    {
        ShadyportPremiumStore::Open(*P,6);
        return FReply::Handled();
    }
    const int32 I=GalleryUI::Hit(G,E,P->View);
    if (I<0 || P->View!=EGalleryView::Menu) return FReply::Handled();
    P->MenuRow=I;
    P->Action(EKeys::Enter);
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && E.GetEffectingButton()==EKeys::LeftMouseButton) P->SettingsRelease();
    return FReply::Handled().ReleaseMouseCapture();
}

FReply UShadyportGalleryUI::NativeOnMouseWheel(const FGeometry&,const FPointerEvent& E)
{
    if (auto* P=GetOwningPlayer<AShadyportGallery>(); P && (!(P->bSettings && P->View==EGalleryView::Menu) || P->SettingsPanel.OnKeys()))
    {
        if (P->GuildPage.bOpen && P->View==EGalleryView::Menu) P->GuildAction(E.GetWheelDelta()>0 ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
        else P->Action(E.GetWheelDelta()>0 ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
    }
    return FReply::Handled();
}
