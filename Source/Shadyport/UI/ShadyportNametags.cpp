#include "ShadyportNametags.h"
#include "ShadyportSpeaker.h"
#include "ShadyportVoiceComponent.h"
#include "ShadyportHazeCanvas.h"
#include "ShadyportPlayerState.h"
#include "ShadyportCharacter.h"
#include "ShadyportPings.h"
#include "ShadyportShot.h"
#include "ShadyportText.h"
#include "ShadyportGuild.h"
#include "ShadyportCaldera.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/PlatformApplicationMisc.h"
#include "GameFramework/PlayerController.h"

namespace ShadyportNametags
{
const FColor FriendSwatches[4]={FColor(0xB8,0xF2,0x5A),FColor(0x4A,0xD8,0xE8),FColor(0x3F,0xA9,0xF5),FColor(0xFF,0xFF,0xFF)};
FFrame LastFrame;
const FColor EnemySwatches[4]={FColor(0xFF,0x3D,0x4D),FColor(0xFF,0x6B,0x3D),FColor(0xFF,0xC0,0x1A),FColor(0xFF,0x3D,0x9A)};

namespace
{
    const TCHAR* const Section=TEXT("Shadyport.Nametags");
    using FV=FVector2D;

    // Reference size: 22 px in a 1920 window, in the 1600-wide Haze units of the HUD.
    constexpr float Unit=22.f*1600.f/1920.f;
    constexpr float In=.16f, Linger=.3f, Out=.2f, DotRange=5000.f;
    const FLinearColor Ink(FColor(0x06,0x0D,0x18));
    const FLinearColor Night(FColor(0x0C,0x17,0x26));

    FPrefs Loaded;
    bool bLoaded=false;

    struct FTag
    {
        float P=0, Hold=0;
        bool bIn=false, bSeen=false;
        double NextSight=0;
    };

    // Smooth back-out ease of the stamp, as cubic-bezier(.34,1.56,.64,1) in the study.
    float Back(float P) { const float Q=P-1; return 1+2.7f*Q*Q*Q+1.7f*Q*Q; }

    void Fan(const ShadyportHUDCanvas::FHaze& B,FV Mid,const TArray<FV>& Rim,FLinearColor Inner,FLinearColor Outer)
    {
        if (Rim.Num()<3) return;
        FCanvasTriangleItem Item(Mid,Rim[0],Rim[1],GWhiteTexture);
        Item.BlendMode=SE_BLEND_Translucent;
        Item.TriangleList.Reset(Rim.Num());
        for (int32 I=0;I<Rim.Num();++I)
        {
            FCanvasUVTri T;
            T.V0_Pos=Mid; T.V1_Pos=Rim[I]; T.V2_Pos=Rim[(I+1)%Rim.Num()];
            T.V0_UV=T.V1_UV=T.V2_UV=FV::ZeroVector;
            T.V0_Color=Inner; T.V1_Color=T.V2_Color=Outer;
            Item.TriangleList.Add(T);
        }
        B.Canvas.DrawItem(Item);
    }
    // Ellipse in HUD units.
    void Disc(const ShadyportHUDCanvas::FHaze& B,FV At,float RX,float RY,FLinearColor Inner,FLinearColor Outer,int32 Sides=24)
    {
        TArray<FV> Rim;
        for (int32 I=0;I<Sides;++I)
        {
            const float A=2*UE_PI*I/Sides;
            Rim.Add((At+FV(RX*FMath::Cos(A),RY*FMath::Sin(A)))*B.Scale);
        }
        Fan(B,At*B.Scale,Rim,Inner,Outer);
    }

    float Measure(const ShadyportHUDCanvas::FHaze& B,const FString& Source,float Pixels,ShadyportType::EFace Face)
    {
        if (Source.IsEmpty() || !B.Canvas.Canvas) return 0;
        const FString Value=ShadyportText::Show(Source);
        const float DPI=B.Canvas.Canvas->GetDPIScale();
        const int32 Raster=FMath::Max(10,FMath::RoundToInt(Pixels*B.Scale*ShadyportType::Fit(Face)));
        FSlateFontInfo Font=ShadyportType::Font(Face,1.f);
        Font.Size=Raster*.75f/DPI;
        return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Value,Font,DPI).X/B.Scale;
    }

    FColor ReadColor(const TCHAR* Key,FColor Fallback)
    {
        FString Hex;
        if (!GConfig->GetString(Section,Key,Hex,GGameUserSettingsIni) || Hex.Len()!=6) return Fallback;
        for (TCHAR C:Hex) if (!FChar::IsHexDigit(C)) return Fallback;
        return FColor::FromHex(Hex);
    }

    // The local player's guild tag and emblem reach the others through the player state.
    void SyncGuild(AShadyportCharacter& Self,double Now)
    {
        static double NextSend=0;
        auto* PS=Self.GetPlayerState<AShadyportPlayerState>();
        if (!PS || (Now<NextSend && Now>NextSend-5)) return;
        // The guild of the service wins; its emblem falls back to the local design when it has none.
        // Without one, the guild chosen in Settings shows (tests and solo play).
        const FPrefs& Own=Prefs();
        ShadyportGuildEmblem::FDesign Design=Own.Guild;
        bool bOn=Own.bGuild;
        const UGameInstance* Game=Self.GetGameInstance();
        const UShadyportGuild* Service=Game ? Game->GetSubsystem<UShadyportGuild>() : nullptr;
        if (Service && Service->State.bGuild && ShadyportGuildEmblem::ValidTag(Service->State.GuildTag))
        {
            ShadyportGuildEmblem::FDesign Signed;
            if (ShadyportGuildEmblem::Decode(Service->State.GuildEmblem,Signed)) Design=Signed;
            Design.Tag=Service->State.GuildTag;
            bOn=true;
        }
        bOn=bOn && ShadyportGuildEmblem::ValidTag(Design.Tag);
        const FString Tag=bOn ? Design.Tag : FString();
        const int32 Look=bOn ? int32(ShadyportGuildEmblem::PackLook(Design)) : -1;
        // Each value is sent once: a squad ticket signs the guild on the server and then the reply never matches.
        static FString SentTag=TEXT("-");
        static int32 SentLook=-2;
        static TWeakObjectPtr<AShadyportPlayerState> SentTo;
        if (PS->GuildTag==Tag && PS->GuildLook==Look) return;
        if (SentTo==PS && SentTag==Tag && SentLook==Look) return;
        NextSend=Now+2;
        SentTo=PS; SentTag=Tag; SentLook=Look;
        PS->ServerGuild(Tag,Look);
    }
}

FString CleanName(const FString& Wanted,int32 PlayerId)
{
    FString Name=Wanted.TrimStartAndEnd().Left(MaxName);
    bool bOk=Name.Len()>=MinName;
    for (TCHAR C:Name) bOk=bOk && (FChar::IsAlnum(C) || C=='_' || C=='-');
    // Nobody plays without a name: the fallback is unique per player and still fits the limit.
    return bOk ? Name : FString::Printf(TEXT("Player%04d"),FMath::Abs(PlayerId)%10000);
}

void DressBot(AShadyportPlayerState& Bot)
{
    static const TCHAR* Names[]={TEXT("Ruca"),TEXT("Tico"),TEXT("Manel"),TEXT("Vasco"),TEXT("Nando"),TEXT("Beto"),TEXT("Kiko"),
        TEXT("Zeca"),TEXT("Joca"),TEXT("Pipo"),TEXT("Rafa"),TEXT("Toni"),TEXT("Duda"),TEXT("Nuno"),TEXT("Chico"),TEXT("Lito")};
    // A shuffled deck: every bot gets a different name until the list runs out.
    static TArray<int32> Deck;
    if (Deck.IsEmpty())
    {
        for (int32 I=0;I<UE_ARRAY_COUNT(Names);++I) Deck.Insert(I,FMath::RandRange(0,Deck.Num()));
    }
    Bot.SetPlayerName(Names[Deck.Pop()]);
    if (FMath::RandRange(0,5)==0) { Bot.GuildTag.Reset(); Bot.GuildLook=-1; Bot.ForceNetUpdate(); return; }
    ShadyportGuildEmblem::FDesign D;
    const auto& Known=ShadyportGuildEmblem::Defaults();
    if (FMath::RandBool()) D=Known[FMath::RandRange(0,Known.Num()-1)];
    else
    {
        D.Tag.Reset();
        for (int32 I=0;I<3;++I) D.Tag.AppendChar(TCHAR('A'+FMath::RandRange(0,25)));
        D.Shape=FMath::RandRange(0,ShadyportGuildEmblem::ShapeCount-1);
        D.Symbol=FMath::RandRange(0,ShadyportGuildEmblem::SymbolCount-1);
        D.Accent=FMath::RandRange(0,ShadyportGuildEmblem::AccentCount-1);
        D.Color=FMath::RandRange(0,ShadyportGuildEmblem::ColorCount-1);
    }
    Bot.GuildTag=D.Tag;
    Bot.GuildLook=int32(ShadyportGuildEmblem::PackLook(D));
    Bot.bGuildSigned=true;
    Bot.ForceNetUpdate();
}

const FPrefs& Prefs()
{
    if (bLoaded) return Loaded;
    bLoaded=true;
    FPrefs P;
    int32 Vision=0;
    if (GConfig->GetInt(Section,TEXT("Vision"),Vision,GGameUserSettingsIni)) P.Vision=FMath::Clamp(Vision,0,VisionCount-1);
    Preset(P.Vision,P.Friend,P.Enemy);
    P.Friend=ReadColor(TEXT("Friend"),P.Friend);
    P.Enemy=ReadColor(TEXT("Enemy"),P.Enemy);
    GConfig->GetBool(Section,TEXT("Names"),P.bNames,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Guild"),P.bGuild,GGameUserSettingsIni);
    FString Code;
    if (GConfig->GetString(Section,TEXT("GuildCode"),Code,GGameUserSettingsIni)) ShadyportGuildEmblem::Decode(Code,P.Guild);
    Loaded=P;
    return Loaded;
}

void Save(const FPrefs& Next)
{
    Loaded=Next;
    bLoaded=true;
    GConfig->SetInt(Section,TEXT("Vision"),Next.Vision,GGameUserSettingsIni);
    GConfig->SetString(Section,TEXT("Friend"),*Next.Friend.ToHex().Left(6),GGameUserSettingsIni);
    GConfig->SetString(Section,TEXT("Enemy"),*Next.Enemy.ToHex().Left(6),GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Names"),Next.bNames,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Guild"),Next.bGuild,GGameUserSettingsIni);
    if (ShadyportGuildEmblem::Valid(Next.Guild))
        GConfig->SetString(Section,TEXT("GuildCode"),*ShadyportGuildEmblem::Encode(Next.Guild),GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void Preset(int32 Vision,FColor& Friend,FColor& Enemy)
{
    switch (Vision)
    {
    case Protanopia: Friend=FColor(0x3F,0xA9,0xF5); Enemy=FColor(0xFF,0xC0,0x1A); break;
    case Deuteranopia: Friend=FColor(0x3F,0xA9,0xF5); Enemy=FColor(0xFF,0x9E,0x1F); break;
    case Tritanopia: Friend=FColor(0x4A,0xD8,0xE8); Enemy=FColor(0xFF,0x3D,0x7F); break;
    default: Friend=FriendSwatches[0]; Enemy=EnemySwatches[0]; break;
    }
}

const TCHAR* VisionName(int32 Vision)
{
    static const TCHAR* const Names[VisionCount]={TEXT("Off"),TEXT("Protanopia"),TEXT("Deuteranopia"),TEXT("Tritanopia")};
    return Names[FMath::Clamp(Vision,0,VisionCount-1)];
}

namespace
{
    struct FSwatch { FColor Color; const TCHAR* Name; };
    const FSwatch Friends[]={{FColor(0xB8,0xF2,0x5A),TEXT("Lime")},{FColor(0x4A,0xD8,0xE8),TEXT("Cyan")},
        {FColor(0x3F,0xA9,0xF5),TEXT("Blue")},{FColor(0xFF,0xFF,0xFF),TEXT("White")}};
    const FSwatch Enemies[]={{FColor(0xFF,0x3D,0x4D),TEXT("Red")},{FColor(0xFF,0x6B,0x3D),TEXT("Orange")},
        {FColor(0xFF,0xC0,0x1A),TEXT("Gold")},{FColor(0xFF,0x9E,0x1F),TEXT("Amber")},
        {FColor(0xFF,0x3D,0x7F),TEXT("Rose")},{FColor(0xFF,0x3D,0x9A),TEXT("Pink")}};

    TConstArrayView<FSwatch> Swatches(EShadyportSetting S)
    {
        return S==EShadyportSetting::FriendColor ? TConstArrayView<FSwatch>(Friends) : TConstArrayView<FSwatch>(Enemies);
    }
    int32 SwatchIndex(EShadyportSetting S)
    {
        const FColor C=S==EShadyportSetting::FriendColor ? Prefs().Friend : Prefs().Enemy;
        const auto List=Swatches(S);
        for (int32 I=0;I<List.Num();++I) if (List[I].Color==C) return I;
        return INDEX_NONE;
    }

    // The last edited or pasted emblem stays in the list as "Custom".
    ShadyportGuildEmblem::FDesign& Custom()
    {
        static ShadyportGuildEmblem::FDesign Design;
        static bool bRead=false;
        if (!bRead)
        {
            bRead=true;
            FString Code;
            if (!GConfig->GetString(Section,TEXT("GuildCustom"),Code,GGameUserSettingsIni) || !ShadyportGuildEmblem::Decode(Code,Design))
                Design=ShadyportGuildEmblem::FDesign();
        }
        return Design;
    }
    bool HasCustom()
    {
        if (!ShadyportGuildEmblem::Valid(Custom())) return false;
        for (const auto& D:ShadyportGuildEmblem::Defaults()) if (D==Custom()) return false;
        return true;
    }
    // 0 is Off, 1..6 the default guilds and 7 the custom emblem.
    int32 GuildIndex()
    {
        const FPrefs& P=Prefs();
        if (!P.bGuild) return 0;
        const auto& List=ShadyportGuildEmblem::Defaults();
        for (int32 I=0;I<List.Num();++I) if (List[I]==P.Guild) return I+1;
        return List.Num()+1;
    }
    int32 GuildLast() { return ShadyportGuildEmblem::Defaults().Num()+(HasCustom() ? 1 : 0); }
    void SetCustom(const ShadyportGuildEmblem::FDesign& D)
    {
        Custom()=D;
        GConfig->SetString(Section,TEXT("GuildCustom"),*ShadyportGuildEmblem::Encode(D),GGameUserSettingsIni);
    }
}

const TCHAR* Label(EShadyportSetting S)
{
    switch (S)
    {
    case EShadyportSetting::NametagNames: return TEXT("Names on aim");
    case EShadyportSetting::ColorVision: return TEXT("Colour vision");
    case EShadyportSetting::FriendColor: return TEXT("Friend colour");
    case EShadyportSetting::EnemyColor: return TEXT("Enemy colour");
    case EShadyportSetting::Guild: return TEXT("Guild");
    case EShadyportSetting::GuildShape: return TEXT("Emblem shape");
    case EShadyportSetting::GuildSymbol: return TEXT("Emblem symbol");
    case EShadyportSetting::GuildAccent: return TEXT("Emblem accent");
    case EShadyportSetting::GuildColor: return TEXT("Accent colour");
    default: return TEXT("");
    }
}

bool Enabled(EShadyportSetting S)
{
    return S==EShadyportSetting::NametagNames && Prefs().bNames;
}

FString Text(EShadyportSetting S)
{
    const FPrefs& P=Prefs();
    switch (S)
    {
    case EShadyportSetting::NametagNames: return P.bNames ? TEXT("On") : TEXT("Off");
    case EShadyportSetting::ColorVision: return VisionName(P.Vision);
    case EShadyportSetting::FriendColor:
    case EShadyportSetting::EnemyColor:
    {
        const int32 I=SwatchIndex(S);
        return I==INDEX_NONE ? TEXT("Custom") : Swatches(S)[I].Name;
    }
    case EShadyportSetting::Guild:
        return P.bGuild ? FString::Printf(TEXT("%s · %s"),*P.Guild.Tag,*P.Guild.Name) : FString(TEXT("Off"));
    case EShadyportSetting::GuildShape: return ShadyportGuildEmblem::ShapeName(P.Guild.Shape);
    case EShadyportSetting::GuildSymbol: return ShadyportGuildEmblem::SymbolName(P.Guild.Symbol);
    case EShadyportSetting::GuildAccent: return ShadyportGuildEmblem::AccentName(P.Guild.Accent);
    case EShadyportSetting::GuildColor: return ShadyportGuildEmblem::ColorName(P.Guild.Color);
    default: return FString();
    }
}

bool AtLimit(EShadyportSetting S,int32 Direction)
{
    const FPrefs& P=Prefs();
    const auto Edge=[Direction](int32 Value,int32 Last){ return Direction<0 ? Value<=0 : Value>=Last; };
    switch (S)
    {
    case EShadyportSetting::ColorVision: return Edge(P.Vision,VisionCount-1);
    case EShadyportSetting::FriendColor:
    case EShadyportSetting::EnemyColor: return SwatchIndex(S)!=INDEX_NONE && Edge(SwatchIndex(S),Swatches(S).Num()-1);
    case EShadyportSetting::Guild: return Edge(GuildIndex(),GuildLast());
    case EShadyportSetting::GuildShape: return Edge(P.Guild.Shape,ShadyportGuildEmblem::ShapeCount-1);
    case EShadyportSetting::GuildSymbol: return Edge(P.Guild.Symbol,ShadyportGuildEmblem::SymbolCount-1);
    case EShadyportSetting::GuildAccent: return Edge(P.Guild.Accent,ShadyportGuildEmblem::AccentCount-1);
    case EShadyportSetting::GuildColor: return Edge(P.Guild.Color,ShadyportGuildEmblem::ColorCount-1);
    default: return false;
    }
}

bool Range(EShadyportSetting S,int32& Index,int32& Last)
{
    using namespace ShadyportGuildEmblem;
    const FPrefs& P=Prefs();
    const auto Give=[&](int32 Value,int32 Count) { Index=Value; Last=Count-1; return true; };
    switch (S)
    {
    case EShadyportSetting::ColorVision: return Give(P.Vision,VisionCount);
    case EShadyportSetting::FriendColor:
    case EShadyportSetting::EnemyColor: return Give(SwatchIndex(S),Swatches(S).Num());
    case EShadyportSetting::Guild: return Give(GuildIndex(),GuildLast()+1);
    case EShadyportSetting::GuildShape: return Give(P.Guild.Shape,ShapeCount);
    case EShadyportSetting::GuildSymbol: return Give(P.Guild.Symbol,SymbolCount);
    case EShadyportSetting::GuildAccent: return Give(P.Guild.Accent,AccentCount);
    case EShadyportSetting::GuildColor: return Give(P.Guild.Color,ColorCount);
    default: return false;
    }
}

bool Step(EShadyportSetting S,int32 Direction)
{
    FPrefs P=Prefs();
    const auto Move=[Direction](int32 Value,int32 Last){ return FMath::Clamp(Value+FMath::Sign(Direction),0,Last); };
    switch (S)
    {
    case EShadyportSetting::NametagNames: P.bNames=!P.bNames; break;
    case EShadyportSetting::ColorVision:
    {
        const int32 Next=Move(P.Vision,VisionCount-1);
        if (Next==P.Vision) return false;
        // A colour vision preset also resets both colours.
        P.Vision=Next;
        Preset(P.Vision,P.Friend,P.Enemy);
        break;
    }
    case EShadyportSetting::FriendColor:
    case EShadyportSetting::EnemyColor:
    {
        const auto List=Swatches(S);
        const int32 Now=SwatchIndex(S);
        const int32 Next=Now==INDEX_NONE ? 0 : Move(Now,List.Num()-1);
        if (Next==Now) return false;
        (S==EShadyportSetting::FriendColor ? P.Friend : P.Enemy)=List[Next].Color;
        break;
    }
    case EShadyportSetting::Guild:
    {
        if (!Direction)
        {
            FString Code;
            FPlatformApplicationMisc::ClipboardPaste(Code);
            ShadyportGuildEmblem::FDesign D;
            if (!ShadyportGuildEmblem::Decode(Code,D)) return false;
            SetCustom(D);
            P.Guild=D;
            P.bGuild=true;
            break;
        }
        const int32 Now=GuildIndex(),Next=Move(Now,GuildLast());
        if (Next==Now) return false;
        const auto& List=ShadyportGuildEmblem::Defaults();
        P.bGuild=Next>0;
        if (Next>0) P.Guild=Next<=List.Num() ? List[Next-1] : Custom();
        break;
    }
    case EShadyportSetting::GuildShape:
    case EShadyportSetting::GuildSymbol:
    case EShadyportSetting::GuildAccent:
    case EShadyportSetting::GuildColor:
    {
        using namespace ShadyportGuildEmblem;
        uint8& Field=S==EShadyportSetting::GuildShape ? P.Guild.Shape : S==EShadyportSetting::GuildSymbol ? P.Guild.Symbol :
            S==EShadyportSetting::GuildAccent ? P.Guild.Accent : P.Guild.Color;
        const int32 Last=(S==EShadyportSetting::GuildShape ? ShapeCount : S==EShadyportSetting::GuildSymbol ? SymbolCount :
            S==EShadyportSetting::GuildAccent ? AccentCount : ColorCount)-1;
        const int32 Next=Move(Field,Last);
        if (Next==Field) return false;
        Field=uint8(Next);
        P.bGuild=true;
        SetCustom(P.Guild);
        break;
    }
    default: return false;
    }
    Save(P);
    return true;
}

FLinearColor Swatch(EShadyportSetting S)
{
    return FLinearColor(S==EShadyportSetting::FriendColor ? Prefs().Friend : Prefs().Enemy);
}

void Draw(const ShadyportHUDCanvas::FHaze& B,APlayerController& PC,AShadyportCharacter& Self)
{
    UWorld* World=Self.GetWorld();
    if (!World || !B.Canvas.Canvas) return;
    const double Now=World->GetTimeSeconds();
    const float Dt=FMath::Min(World->GetDeltaSeconds(),.1f);
    SyncGuild(Self,Now);
    TestTick(PC,Self);
    LastFrame=FFrame();
    const FPrefs& Own=Prefs();

    FVector Eye;
    FRotator Look;
    PC.GetPlayerViewPoint(Eye,Look);

    // One trace a frame with the crosshair's own resolver, so the name answers to what the shot would hit.
    AShadyportCharacter* Aimed=nullptr;
    FVector AimPoint;
    {
        FHitResult Hit;
        uint8 Kind=0;
        uint64 Address=0;
        ShadyportShot::Resolve(World,Eye,Eye+Look.Vector()*20000.,
            FCollisionQueryParams(SCENE_QUERY_STAT(ShadyportNametag),false,&Self),Hit,Kind,Address);
        Aimed=Cast<AShadyportCharacter>(Hit.GetActor());
        AimPoint=Hit.ImpactPoint;
    }
    // Only a player in sight carries a tag: walls, smoke and a flash blind hide dot and name at once.
    const bool bBlind=Self.BlindUntil>Self.Clock();
    const auto Sees=[&](const AShadyportCharacter& Other,const FVector& Point)
    {
        FCollisionQueryParams Sight(SCENE_QUERY_STAT(ShadyportNametagSight),true,&Self);
        Sight.AddIgnoredActor(&Other);
        return !World->LineTraceTestByChannel(Eye,Point,ECC_Visibility,Sight) && !Caldera::Obscured(World,Eye,Point);
    };
    // The body itself must be in sight of the camera. The top of the capsule may clear a container
    // that hides the whole player, and a lone hand or foot does not give the player away.
    const auto Visible=[&](const AShadyportCharacter& Other)
    {
        if (bBlind) return false;
        for (const FVector& Point:ShadyportShot::SightPoints(Other).Points)
            if (Sees(Other,Point)) return true;
        return false;
    };
    const auto HeadOf=[](const AShadyportCharacter& Other)
    {
        return Other.GetActorLocation()+FVector(0,0,Other.GetSimpleCollisionHalfHeight()+10);
    };

    if (Aimed==&Self || (Aimed && (Aimed->Out() || Aimed->Ride)) || !Own.bNames) Aimed=nullptr;
    // The shot may cross smoke or a thin wall; the name never does.
    if (Aimed && (bBlind || !Sees(*Aimed,AimPoint))) Aimed=nullptr;

    static TMap<TWeakObjectPtr<AShadyportCharacter>,FTag> Tags;
    for (auto It=Tags.CreateIterator();It;++It) if (!It.Key().IsValid()) It.RemoveCurrent();

    const bool bShapes=Own.Vision!=Normal;
    const FLinearColor FriendC(Own.Friend),EnemyC(Own.Enemy);
    struct FShown { AShadyportCharacter* Who; FV At; float K,P; bool bIn,bFriend; };
    TOptional<FShown> Shown;

    const auto* Voice=PC.FindComponentByClass<UShadyportVoiceComponent>();
    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
    {
        AShadyportCharacter* Other=*It;
        if (Other==&Self || Other->Out() || Other->Ride) continue;
        FTag& T=Tags.FindOrAdd(Other);
        const FVector Head=HeadOf(*Other);
        const float Dist=FVector::Dist(Eye,Head);
        if (Dist>DotRange && T.P<=0 && Other!=Aimed) { T.bSeen=false; continue; }

        // The aimed player was checked this frame. One in sight is checked every frame, so the dot never
        // follows it behind cover, and a hidden one every .12 s.
        if (Other==Aimed) T.bSeen=true;
        else if (T.bSeen || Now>=T.NextSight || Now<T.NextSight-1)
        {
            T.NextSight=Now+.12;
            T.bSeen=Visible(*Other);
        }
        if (!T.bSeen)
        {
            T.P=T.Hold=0; T.bIn=false;
            continue;
        }

        // Reveal: in .16 s, held .3 s after the aim leaves, out .2 s. A new aim cuts every other hold.
        if (Other==Aimed)
        {
            T.Hold=Linger; T.bIn=true;
            T.P=FMath::Min(1.f,T.P+Dt/In);
        }
        else
        {
            if (Aimed) T.Hold=0;
            if (T.Hold>0) T.Hold-=Dt;
            else { T.bIn=false; T.P=FMath::Max(0.f,T.P-Dt/Out); }
        }
        const bool bFriend=ShadyportPings::AreAllies(Self,*Other);
        FV Screen;
        if (!PC.ProjectWorldLocationToScreen(Head,Screen,true)) continue;
        const FV At=Screen/B.Scale;
        const float K=FMath::Clamp(1.15f-Dist*.00012f,.6f,1.1f);
        const float U=Unit*K;
        const FLinearColor C=bFriend ? FriendC : EnemyC;

        // Reuse the visible tag only. Never reveal a hidden speaker through cover.
        if (Voice && Voice->Speaking(Other->GetPlayerState<AShadyportPlayerState>()))
            ShadyportHUDCanvas::SpeakerIcon(B,At.X-11,At.Y-U*2.6f,C);

        // The dot gives way to the name.
        const float DotA=1-FMath::Clamp(T.P*2.5f,0.f,1.f);
        if (DotA>0 && Dist<=DotRange)
        {
            LastFrame.Dots.Add(Other,DotA);
            const FV Mid=At-FV(0,U*.45f);
            if (bShapes && !bFriend)
            {
                // Colour vision mode: an enemy is also a downward triangle.
                const FV A=(Mid+FV(-U*.36f,-U*.31f))*B.Scale,Z=(Mid+FV(U*.36f,-U*.31f))*B.Scale,V=(Mid+FV(0,U*.31f))*B.Scale;
                const FV Pad=FV(0,U*.06f)*B.Scale;
                TArray<FV> Shadow{A-Pad*1.2f+FV(-U*.08f,0)*B.Scale,Z-Pad*1.2f+FV(U*.08f,0)*B.Scale,V+Pad*1.6f};
                Fan(B,(Shadow[0]+Shadow[1]+Shadow[2])/3,Shadow,Ink.CopyWithNewOpacity(.67f*DotA),Ink.CopyWithNewOpacity(.67f*DotA));
                TArray<FV> Tri{A,Z,V};
                Fan(B,(A+Z+V)/3,Tri,C.CopyWithNewOpacity(DotA),C.CopyWithNewOpacity(DotA));
            }
            else
            {
                Disc(B,Mid,U*.4f,U*.4f,Ink.CopyWithNewOpacity(.67f*DotA),Ink.CopyWithNewOpacity(.67f*DotA),20);
                Disc(B,Mid,U*.3f,U*.3f,C.CopyWithNewOpacity(DotA),C.CopyWithNewOpacity(DotA),20);
                // A friend becomes a ring.
                if (bShapes) Disc(B,Mid,U*.13f,U*.13f,Ink.CopyWithNewOpacity(DotA),Ink.CopyWithNewOpacity(DotA),14);
            }
        }
        if (T.P>0 && (!Shown || Other==Aimed)) Shown=FShown{Other,At,K,T.P,T.bIn,bFriend};
    }
    if (!Shown) return;

    // Carimbo: the stamp lands from 1.4 times and settles with a small overshoot; it leaves by fading.
    const FShown& N=*Shown;
    LastFrame.Named=N.Who;
    const float Scale=N.bIn ? 1+.4f*(1-Back(N.P)) : 1.f;
    const float Alpha=N.bIn ? FMath::Min(1.f,N.P*6) : N.P;
    const FLinearColor C=(N.bFriend ? FriendC : EnemyC).CopyWithNewOpacity(Alpha);
    const FLinearColor Shade=Ink.CopyWithNewOpacity(Alpha);
    const float U=Unit*N.K;
    float F=U*.92f*Scale;
    const float Base=N.At.Y-U*.25f;

    const auto* PS=N.Who->GetPlayerState<AShadyportPlayerState>();
    FString Name=PS ? PS->GetPlayerName() : FString(TEXT("Bot"));
    // Names are 3 to 14 characters (server login and guild service); anything longer is cut here too.
    Name=Name.Left(MaxName).ToUpper();
    ShadyportGuildEmblem::FDesign Emblem;
    const bool bGuild=PS && PS->GuildLook>=0 && ShadyportGuildEmblem::ValidTag(PS->GuildTag);
    if (bGuild)
    {
        ShadyportGuildEmblem::UnpackLook(uint32(PS->GuildLook),Emblem);
        Emblem.Tag=PS->GuildTag;
    }
    float TagW=bGuild ? Measure(B,Emblem.Tag,F*.82f,ShadyportType::EFace::Label) : 0;
    float NameW=Measure(B,Name,F,ShadyportType::EFace::Title);
    float Wide=(bGuild ? F*(1.15f+.28f*2)+TagW : 0)+NameW;
    // Width cap: a wide name (WWWWWWWWWW) shrinks the whole stamp instead of growing past 9 letters' height.
    if (const float Cap=F*9.f; Wide>Cap)
    {
        const float Fit=Cap/Wide;
        F*=Fit; TagW*=Fit; NameW*=Fit; Wide=Cap;
    }
    const float Gap=F*.28f,Icon=F*1.15f;
    const float Mid=Base-F*.22f-F*.62f;
    float X=N.At.X-Wide*.5f;

    // Dark halo so the spray reads on any wall.
    Disc(B,FV(N.At.X,Mid),Wide*.5f+F*.9f,F*1.05f,Night.CopyWithNewOpacity(.75f*Alpha),Night.CopyWithNewOpacity(0),28);
    if (bGuild)
    {
        const FV Off(F*.05f,F*.05f);
        ShadyportGuildEmblem::Draw(B,Emblem,X+Icon*.5f+Off.X,Mid+Off.Y,Icon,Shade,Shade,true);
        ShadyportGuildEmblem::Draw(B,Emblem,X+Icon*.5f,Mid,Icon,C,C,true);
        X+=Icon+Gap;
        B.DrawLabel(Emblem.Tag,X,Mid+F*.04f,F*.82f,C.CopyWithNewOpacity(.9f*Alpha),0,0,ShadyportType::EFace::Label,0,Shade);
        X+=TagW+Gap;
    }
    B.DrawLabel(Name,X,Mid,F,C,0,0,ShadyportType::EFace::Title,0,Shade);

    // Paint drips under the name.
    const float From=X+NameW*.3f,Span=NameW*.5f,Top=Mid+F*.42f;
    const float Spots[4][3]={{.06f,.07f,.7f},{.38f,.06f,.45f},{.71f,.08f,.85f},{.93f,.05f,.35f}};
    for (const auto& S:Spots)
        B.Box(From+Span*S[0],Top,FMath::Max(1.f/B.Scale,F*S[1]),F*.5f*S[2],C.CopyWithNewOpacity(.8f*Alpha));
}
}

void AShadyportPlayerState::ServerGuild_Implementation(const FString& Tag,int32 Look)
{
    // A guild signed by the squad ticket (JoinGuildSquad) is never replaced by the client.
    if (bGuildSigned || GetNetMode()!=NM_Standalone) return;
    // Only three letters and the packed emblem cross the network; anything else clears the tag.
    if (Tag.IsEmpty() || Look<0)
    {
        GuildTag.Reset();
        GuildLook=-1;
    }
    else
    {
        if (!ShadyportGuildEmblem::ValidTag(Tag) || Look>0xFFFF) return;
        ShadyportGuildEmblem::FDesign D;
        ShadyportGuildEmblem::UnpackLook(uint32(Look),D);
        GuildTag=Tag;
        GuildLook=int32(ShadyportGuildEmblem::PackLook(D));
    }
    ForceNetUpdate();
}
