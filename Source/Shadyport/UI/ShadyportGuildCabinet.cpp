#include "ShadyportGuildCabinet.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportMenu.h"
#include "ShadyportText.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

namespace ShadyportGuildCabinet
{
using namespace ShadyportGuildPage;
using ShadyportHaze::RGB;
using ShadyportGuild::FMember;
using ShadyportType::EFace;

const FSpot Spots[SpotCount]={
#define GUILD_SPOT(Name,Frame,X,Y,Z,Wide,High,Left,Top,PixelsWide,PixelsHigh) \
    {EFrame(Frame),FVector(X,Y,Z),FVector2D(Wide,High),FIntRect(Left,Top,Left+PixelsWide,Top+PixelsHigh)},
#include "ShadyportGuildSpots.inl"
#undef GUILD_SPOT
};
const FHook Hooks[HookCount]={
#define GUILD_HOOK(Name,Frame,X,Y,Z) {EFrame(Frame),FVector(X,Y,Z)},
#include "ShadyportGuildSpots.inl"
#undef GUILD_HOOK
};

namespace
{
    // Black is never printed: the material leaves out what the picture does not touch.
    const FLinearColor Tape=RGB(0x121315),Gold=RGB(0xFFC61E),Refusal=RGB(0xC2442A),Bone=RGB(0xE4DECB),Kraft=RGB(0xC38D4E),
        Cream=RGB(0xD8CEB4),Pencil=RGB(0x1B1B1E),Soft=RGB(0x55534D),Red=RGB(0x8E1F1A);
    constexpr float HandUnit=2, HandWide=392, HandHigh=470, LineHigh=35;
    constexpr int32 RecentShown=5, BlockedShown=9;

    FString Say(const TCHAR* Text) { return ShadyportText::Show(Text); }
    bool Officer(const UShadyportGuild& Guild) { return Guild.State.Role>=1; }
    bool Mate(const UShadyportGuild& Guild,const FString& Id) { return Guild.State.bSquad && Guild.State.SquadMembers.Contains(Id); }
    const TCHAR* SideName(int32 Side) { return Side==ShadyportGuild::Police ? TEXT("Police") : Side==ShadyportGuild::Civil ? TEXT("Civilian") : TEXT("Thieves"); }
    FString Doing(const UShadyportGuild& Guild,const FMember& M)
    {
        if (!Guild.bReached) return Say(TEXT("Unknown"));
        if (Mate(Guild,M.Id)) return Say(TEXT("Your squad"));
        if (!M.bOnline) return Say(TEXT("Offline"));
        return M.Activity.IsEmpty() ? Say(TEXT("Online")) : ShadyportText::Show(M.Activity);
    }
    // The same person always has the same key.
    EKey KeyOf(const FMember& M) { return M.Role==2 ? EKey::Leader : M.Role==1 ? EKey::Officer : EKey(GetTypeHash(M.Id)%4); }
    float Rest(const FMember& M) { return (GetTypeHash(M.Id)/7%100)/10.f-5; }

    ESpot SpotOf(const UShadyportGuild& Guild,const FPage& Page,const FRow& Row)
    {
        const auto& S=Guild.State;
        const bool bCreate=Page.Step==EStep::Create,bGuild=S.bGuild;
        switch (Row.Kind)
        {
        case ERow::Server: return X0;
        case ERow::Name: return X1;
        case ERow::Connect: return X2;
        case ERow::StartRestore: return X3;
        case ERow::GuildName: return E0;
        case ERow::GuildTag: return E1;
        case ERow::GuildOpen: return bCreate ? E2 : E0;
        case ERow::EmblemShape: return E4;
        case ERow::EmblemSymbol: return E5;
        case ERow::EmblemAccent: return E6;
        case ERow::EmblemColor: return E7;
        case ERow::Create:
        case ERow::SaveEdit: return Go;
        case ERow::Dissolve: return Bad;
        case ERow::StartCreate: return Start;
        case ERow::GuildInvite: return NoteN;
        case ERow::Search: return HeadL;
        case ERow::Result: return ESpot(M0+Row.Index);
        case ERow::StartEdit: return Paint;
        case ERow::GuildRequest: return Note;
        case ERow::StartSocial: return Invite;
        case ERow::GuildSent: return Sent;
        case ERow::StartRecovery: return bGuild ? Env : EnvN;
        case ERow::StartBlocked: return bGuild ? Blocked : BlockedN;
        case ERow::Enter: return Squad;
        case ERow::Recruit: return ESpot(S0+FMath::Min(2,S.SquadMembers.Num()+S.SquadPending.Num()));
        case ERow::Side: return S0;
        case ERow::NewSquad: return S1;
        case ERow::SquadInvite: return S2;
        case ERow::Panel: return ESpot(Leaf0+Row.Index);
        case ERow::Member:
        {
            const int32 At=Order(Guild).IndexOfByKey(Row.Index)-Page.Panel*PanelKeys;
            return At>=0 && At<PanelKeys ? ESpot(M0+At) : SpotCount;
        }
        default: return SpotCount;
        }
    }

    struct FSheet
    {
        const UShadyportGuild* Guild=nullptr;
        const FPage* Page=nullptr;
        const FCabinet* Cabinet=nullptr;
        FTold Told;
    };
    struct FTape
    {
        FString Sub, Cap;
        bool bOn=false,bError=false,bDim=false,bArrows=false,bLeft=false,bCaret=false;
        float Big=.56f;
        FLinearColor Back=Tape,Ink=RGB(0xF0EDE4);
    };
    struct FInk
    {
        FString Text;
        float Base,Px;
        EFace Face=EFace::Label;
        FLinearColor Colour=Pencil;
        float X=.07f;
        bool bCentre=false,bKey=false,bStruck=false;
    };

    // Writes on the areas of the one picture. Each area has its own origin and unit.
    struct FPress
    {
        const FGeometry& G;
        FSlateWindowElementList& Out;
        int32& Layer;
        FVector2f Origin=FVector2f::ZeroVector;
        float S=1,Wide=0,High=0;

        void At(ESpot Spot,float Unit=1)
        {
            const FIntRect& Area=Spots[Spot].Area;
            Origin=FVector2f(Area.Min);
            S=Unit; Wide=Area.Width()/Unit; High=Area.Height()/Unit;
        }
        void Box(float X,float Y,float W,float H,FLinearColor C,float R=0) const
        {
            const FSlateRoundedBoxBrush Brush(FLinearColor::White,R);
            FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S)),&Brush,ESlateDrawEffect::None,C);
        }
        void Line(TArray<FVector2f> Points,FLinearColor C,float Thick) const
        {
            FSlateDrawElement::MakeLines(Out,++Layer,G.ToPaintGeometry(FVector2f(SheetWide,SheetHigh),FSlateLayoutTransform(S,Origin)),MoveTemp(Points),ESlateDrawEffect::None,C,true,Thick*S);
        }
        static FSlateFontInfo Font(EFace Face,float Px) { return ShadyportType::Font(Face,Px*.75f/ShadyportType::Fit(Face)); }
        static float Width(const FString& Text,EFace Face,float Px)
        {
            return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font(Face,Px)).X;
        }
        // Text already in the language of the player, on its baseline. Returns the width it took.
        float Ink(EFace Face,float X,float Base,float Px,const FString& Text,FLinearColor C,float Limit=0,bool bCentre=false) const
        {
            if (Text.IsEmpty()) return 0;
            const FSlateFontInfo Type=Font(Face,Px);
            const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            const float W=Measure->Measure(Text,Type).X,K=Limit>0 && W>Limit ? Limit/W : 1.f;
            const float Rise=Measure->GetMaxCharacterHeight(Type)+Measure->GetBaseline(Type);
            const FVector2f Place=Origin+FVector2f(X-(bCentre ? W*K*.5f : 0),Base-Rise*K)*S;
            FSlateDrawElement::MakeText(Out,++Layer,G.ToPaintGeometry(FVector2f(W+4,Px*2),FSlateLayoutTransform(S*K,Place)),Text,Type,ESlateDrawEffect::None,C);
            return W*K;
        }
        // The same, on the middle of the capitals.
        float Mid(EFace Face,float X,float Middle,float Px,const FString& Text,FLinearColor C,float Limit=0,bool bCentre=false) const
        {
            return Ink(Face,X,Middle+.35f*Px,Px,Text,C,Limit,bCentre);
        }
        void Chevron(float X,float Middle,float Side,float R,FLinearColor C) const
        {
            Line({{X-Side*R*.6f,Middle-R},{X+Side*R*.6f,Middle},{X-Side*R*.6f,Middle+R}},C,R*.55f);
        }

        void Label(ESpot Spot,const FString& Text,const FTape& T=FTape())
        {
            At(Spot);
            const float H=High;
            const FLinearColor Back=T.bOn ? Gold : T.bError ? Refusal : T.Back;
            const FLinearColor Fore=T.bOn ? RGB(0x0C0A06) : T.bDim ? RGB(0x77756F) : T.Ink;
            const FLinearColor Small=T.bOn ? RGB(0x1D1504) : T.bError ? RGB(0xFFE9DF) : T.bDim ? RGB(0x5D5B57) : RGB(0xA9A69C);
            Box(0,0,Wide,H,Back);
            const float X=T.bLeft ? H*.24f : Wide*.5f,Limit=Wide*(T.bArrows ? .8f : .92f);
            float W=0,Line=H*.54f,Tall=H*.66f;
            if (!T.Sub.IsEmpty())
            {
                W=Mid(EFace::Label,X,H*.35f,H*T.Big,Text,Fore,Limit,!T.bLeft);
                Mid(EFace::Label,X,H*.77f,H*.41f,T.Sub,Small,Limit,!T.bLeft);
            }
            else if (!T.Cap.IsEmpty())
            {
                Mid(EFace::Label,X,H*.24f,H*.36f,T.Cap,Small,Limit,!T.bLeft);
                W=Mid(EFace::Label,X,H*.67f,H*.52f,Text,Fore,Limit,!T.bLeft);
                Line=H*.67f; Tall=H*.46f;
            }
            else W=Mid(EFace::Label,X,Line,H*.72f,Text,Fore,Limit,!T.bLeft);
            if (T.bCaret) Box(X+(T.bLeft ? W : W*.5f)+4,Line-Tall*.5f,3,Tall,Fore);
            if (T.bArrows) for (const float Side : {-1.f,1.f}) Chevron(Side<0 ? H*.24f : Wide-H*.24f,H*.5f,Side,H*.15f,Fore);
        }
        void Paper(ESpot Spot,float Unit,TConstArrayView<FInk> Lines,bool bOn,FLinearColor Back)
        {
            At(Spot,Spots[Spot].Area.Width()/Unit);
            Box(0,0,Wide,High,Back);
            for (const FInk& L : Lines)
            {
                const float Limit=Wide*.86f,X=L.bCentre ? Wide*.5f : Wide*L.X,Base=L.Base*High;
                const float W=FMath::Min(Limit,Width(L.Text,L.Face,L.Px));
                if (bOn && L.bKey) Box((L.bCentre ? X-W*.5f : X)-Wide*.03f,Base-L.Px*.86f,W+Wide*.06f,L.Px*1.08f,Gold);
                Ink(L.Face,X,Base,L.Px,L.Text,L.Colour,Limit,L.bCentre);
                if (L.bStruck) Line({{X-8,Base-L.Px*.26f},{X+W+12,Base-L.Px*.4f}},Red,L.Px*.13f);
            }
        }
        // Letters of a cut stencil: every closed letter keeps its bridge.
        void Stencil(float X,float Base,float Px,const FString& Text,float Limit,FLinearColor C,FLinearColor Bridge) const
        {
            const FString Name=ShadyportType::Upper(Text);
            const float Gap=.02f,Full=Width(Name,EFace::Title,Px)+Name.Len()*Px*Gap;
            if (Full>Limit) Px*=Limit/Full;
            for (const TCHAR Letter : Name)
            {
                const FString One=FString::Chr(Letter);
                const float W=Width(One,EFace::Title,Px);
                Ink(EFace::Title,X,Base,Px,One,C);
                if (FCString::Strchr(TEXT("ABDOPQR0689"),Letter)) Box(X+W*.5f-Px*.03f,Base-Px*.86f,Px*.06f,Px*1.1f,Bridge);
                X+=W+Px*Gap;
            }
        }
        // The mark of the guild: painted on the door, or cut in the cardboard.
        void Mark(ESpot Spot,const ShadyportGuildEmblem::FDesign& D,bool bOpen,bool bCut,bool bOn,FLinearColor C)
        {
            At(Spot,Spots[Spot].Area.Width()/1680.f);
            const FLinearColor Bridge=bCut ? Kraft : FLinearColor::Black,Accent=bCut ? C : ShadyportGuildEmblem::AccentColor(D.Color);
            if (bCut) Box(0,0,Wide,High,Kraft);
            // A hole is black, and black is not printed.
            const float X=410,Y=bCut ? 440 : 420;
            Layer=ShadyportGuildEmblem::Paint(Out,Layer,G,S,Origin,D,X,Y,bCut ? 680 : 665,C,Accent);
            Stencil(814,bCut ? 500 : 464,bCut ? 360 : 350,D.Tag,bCut ? 780 : 830,C,Bridge);
            Stencil(819,bCut ? 640 : 588,bCut ? 104 : 98,D.Name,770,bOn ? Gold : C,Bridge);
            if (!bCut) Stencil(816,676,51,Say(bOpen ? TEXT("OPEN TO ALL") : TEXT("INVITE ONLY")),700,bOn ? Gold : C,Bridge);
            else for (const FVector4f& L : {FVector4f(410,60,410,200),FVector4f(410,640,410,800),FVector4f(90,420,230,420),FVector4f(590,420,730,420)})
                Line({{L.X,L.Y},{L.Z,L.W}},Kraft,24);
        }
        void Fob(ESpot Spot,const ShadyportGuildEmblem::FDesign& D)
        {
            At(Spot);
            Box(0,0,Wide,Wide,RGB(0x1B2530),Wide*.5f);
            Layer=ShadyportGuildEmblem::Paint(Out,Layer,G,S,Origin,D,Wide*.5f,Wide*.5f,Wide*.66f,RGB(0xF0EAD8),ShadyportGuildEmblem::AccentColor(D.Color));
        }
    };

    ShadyportGuildEmblem::FDesign DesignOf(const FString& Code,const FString& Name,const FString& Tag)
    {
        ShadyportGuildEmblem::FDesign D;
        ShadyportGuildEmblem::Decode(Code,D);
        D.Name=Name; D.Tag=Tag;
        return D;
    }

    // Everything written on the cabinet and on what is in the hand.
    class SWriting : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SWriting) {}
            SLATE_ARGUMENT(FSheet,Sheet)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args) { Written=Args._Sheet; }
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(SheetWide,SheetHigh); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const auto& Guild=*Written.Guild;
            const auto& Page=*Written.Page;
            const auto& View=Written.Cabinet->View;
            FPress Press{G,Out,Layer};
            const auto List=Rows(Guild,Page);
            const FRow Chosen=List.IsValidIndex(Page.Focus) && !InHand(Page.Step) ? List[Page.Focus] : FRow();
            const auto On=[&](ERow Kind,int32 Index=0) { return Chosen.Kind==Kind && Chosen.Index==Index; };
            const bool bInside=Page.bInside,bPainting=Page.Step==EStep::Create || Page.Step==EStep::Edit;
            if (!bInside) Service(Press,Guild,Page,On);
            else
            {
                Panel(Press,Guild,Page,On,bPainting);
                if (bPainting) Cardboard(Press,Page,On);
                else if (Guild.State.bGuild) Door(Press,Guild,Page,On);
                else Free(Press,Guild,Page,On);
                if (Guild.State.bGuild && !bPainting)
                    Press.Mark(ShadyportGuildCabinet::Paint,DesignOf(Guild.State.GuildEmblem,Guild.State.GuildName,Guild.State.GuildTag),Guild.State.bOpen,false,On(ERow::StartEdit),Bone);
            }
            if (Written.Cabinet->Held!=EStep::Hub) Hand(Press,Guild,Page);
            return Layer;
        }

    private:
        using FOn=TFunctionRef<bool(ERow,int32)>;
        template <class F> static bool Is(const F& On,ERow Kind,int32 Index=0) { return On(Kind,Index); }

        template <class F> void Service(FPress& Press,const UShadyportGuild& Guild,const FPage& Page,const F& On) const
        {
            FTape T;
            T.bError=Written.Told.bError;
            if (!Written.Told.Text.IsEmpty()) { T.Sub=Written.Told.Text; T.Big=.4f; }
            Press.Label(Service_(),Say(TEXT("GUILD SERVICE")),T);
            const auto Put=[&](ESpot Spot,ERow Kind,const TCHAR* Cap,const FString& Text)
            {
                FTape L;
                L.bLeft=true; L.bOn=On(Kind); L.bCaret=L.bOn && IsField(Kind);
                if (Cap) L.Cap=Say(Cap);
                Press.Label(Spot,Text.IsEmpty() ? FString(TEXT(" ")) : Text,L);
            };
            Put(X0,ERow::Server,TEXT("ADDRESS"),Page.Server);
            Put(X1,ERow::Name,TEXT("YOUR NAME"),Page.Name);
            Put(X2,ERow::Connect,nullptr,Say(TEXT("Try again")));
            Put(X3,ERow::StartRestore,nullptr,Say(TEXT("Restore identity with a code")));
        }
        static ESpot Service_() { return ShadyportGuildCabinet::Service; }

        template <class F> void Panel(FPress& Press,const UShadyportGuild& Guild,const FPage& Page,const F& On,bool bPainting) const
        {
            const auto& S=Guild.State;
            const bool bTold=!Written.Told.Text.IsEmpty();
            FTape News;
            News.bError=Written.Told.bError;
            // Close to the door only the first tape of the frame is in the picture.
            if (bPainting && bTold) Press.Label(HeadL,Written.Told.Text,News);
            else if (S.bGuild) Press.Label(HeadL,FString::Printf(TEXT("%s  %d / %d"),*Say(TEXT("MEMBERS")),S.Members.Num(),ShadyportGuild::MaxGuild));
            else
            {
                FTape T;
                T.bOn=T.bCaret=On(ERow::Search); T.bLeft=true; T.bDim=Page.Search.IsEmpty();
                Press.Label(HeadL,Page.Search.IsEmpty() ? (T.bOn ? FString(TEXT(" ")) : Say(TEXT("SEARCH A NAME OR TAG"))) : Page.Search,T);
            }
            if (bTold && !bPainting) Press.Label(ShadyportGuildCabinet::Notice,Written.Told.Text,News);
            int32 Online=0;
            for (const FMember& M : S.Members) Online+=M.bOnline;
            if (S.bGuild && Guild.bReached) Press.Label(HeadR,FString::Printf(TEXT("%d %s"),Online,*Say(TEXT("ONLINE##count"))));
            else if (!S.bGuild && Guild.bSearched) Press.Label(HeadR,FString::Printf(TEXT("%d %s"),Guild.Found.Num(),*Say(TEXT("GUILDS"))));
            if (!S.bGuild)
            {
                for (int32 I=0;I<FMath::Min(Guild.Found.Num(),MaxResults);++I)
                {
                    const auto& Found=Guild.Found[I];
                    Press.Fob(ESpot(F0+I),DesignOf(Found.Emblem,Found.Name,Found.Tag));
                    FTape T;
                    T.bOn=On(ERow::Result,I);
                    T.Sub=FString::Printf(TEXT("%s  %s  %s"),*Found.Tag,*(Found.Members>=ShadyportGuild::MaxGuild ? Say(TEXT("FULL")) :
                        FString::Printf(TEXT("%d/%d"),Found.Members,ShadyportGuild::MaxGuild)),*Say(Found.bOpen ? TEXT("Open") : TEXT("Ask")));
                    Press.Label(ESpot(M0+I),Found.Name,T);
                }
                return;
            }
            const auto Hung=Order(Guild);
            for (int32 I=0;I<PanelKeys && Hung.IsValidIndex(Page.Panel*PanelKeys+I);++I)
            {
                const int32 Index=Hung[Page.Panel*PanelKeys+I];
                const FMember& M=S.Members[Index];
                FTape T;
                T.bOn=On(ERow::Member,Index);
                T.bDim=!M.bOnline || !Guild.bReached;
                T.Sub=(M.Role ? Say(M.Role==2 ? TEXT("Leader") : TEXT("Officer##guild"))+TEXT("  ") : FString())+Doing(Guild,M);
                Press.Label(ESpot(M0+I),M.Alias,T);
            }
            if (const int32 Many=Panels(Guild);Many>1) for (int32 I=0;I<Many;++I)
            {
                FTape T;
                T.bOn=On(ERow::Panel,I);
                T.Back=RGB(I==Page.Panel ? 0xD8D2C0 : 0x8D897D); T.Ink=RGB(0x14120C);
                Press.Label(ESpot(Leaf0+I),FString::FromInt(I+1),T);
            }
        }

        static TArray<FInk> Spare()
        {
            return {{Say(TEXT("SPARE KEY")),.75f,88,EFace::Title,Pencil,0,true,true},{Say(TEXT("Recovery code")),.92f,66,EFace::Label,Pencil,0,true}};
        }
        static TArray<FInk> Struck(const UShadyportGuild& Guild)
        {
            TArray<FInk> Lines={{Say(TEXT("BLOCKED##list")),.2f,ShadyportText::Portuguese() ? 52.f : 62.f,EFace::Title,Pencil,.065f,false,true}};
            const auto& Names=Guild.State.Blocked;
            if (Names.IsEmpty()) Lines.Add({Say(TEXT("Nobody")),.4f,74,EFace::Label,Soft,.08f});
            for (int32 I=0;I<FMath::Min(3,Names.Num());++I) Lines.Add({Names[I].Name+TEXT("#")+Names[I].Tag,.4f+I*.2f,78,EFace::Label,Soft,.08f,false,false,true});
            return Lines;
        }

        template <class F> void Door(FPress& Press,const UShadyportGuild& Guild,const FPage& Page,const F& On) const
        {
            const auto& S=Guild.State;
            if (Officer(Guild) && !S.Requests.IsEmpty())
            {
                TArray<FInk> Lines={{ShadyportType::Upper(S.Requests[0].Name),.42f,104,EFace::Title,Pencil,.07f,false,true},{Say(TEXT("wants a key")),.62f,82}};
                if (S.Requests.Num()>1) Lines.Add({FString::Printf(TEXT("+%d"),S.Requests.Num()-1),.86f,70});
                Press.Paper(Note,720,Lines,On(ERow::GuildRequest),Cream);
            }
            if (Officer(Guild))
            {
                FTape T;
                T.bOn=On(ERow::StartSocial);
                Press.Label(Invite,Say(TEXT("INVITE")),T);
            }
            if (Officer(Guild) && !S.Sent.IsEmpty())
                Press.Paper(Sent,480,{{S.Sent[0].Name,.42f,98,EFace::Title,Pencil,.07f,false,true},{TEXT("#")+S.Sent[0].Tag,.62f,78},{Say(TEXT("invited")),.81f,78}},
                    On(ERow::GuildSent),Cream);
            Press.Paper(Env,720,Spare(),On(ERow::StartRecovery),Kraft);
            Press.Paper(Blocked,520,Struck(Guild),On(ERow::StartBlocked),Cream);

            FTape Head;
            Head.bOn=On(ERow::Enter); Head.bDim=!S.bSquad;
            const TCHAR* const Sides[]={TEXT("THIEVES"),TEXT("POLICE"),TEXT("CIVILIANS")};
            Press.Label(Squad,S.bSquad ? FString::Printf(TEXT("%s  %s  %d / %d"),*Say(TEXT("SQUAD##guild")),*Say(Sides[FMath::Clamp(S.SquadSide,0,2)]),
                S.SquadMembers.Num(),ShadyportGuild::MaxSquad) : Say(TEXT("NO SQUAD")),Head);
            const auto Alias=[&S](const FString& Id) { const auto* M=S.Find(Id); return M ? M->Alias : FString(TEXT("-")); };
            FTape Dim;
            Dim.bDim=true;
            if (S.bSquad) for (int32 I=0;I<ShadyportGuild::MaxSquad;++I)
            {
                const ESpot Spot=ESpot(S0+I);
                const int32 Asked=I-S.SquadMembers.Num();
                if (Asked<0) Press.Label(Spot,Alias(S.SquadMembers[I]));
                else if (S.SquadPending.IsValidIndex(Asked))
                {
                    FTape T=Dim;
                    T.Sub=Say(TEXT("invited"));
                    Press.Label(Spot,Alias(S.SquadPending[Asked]),T);
                }
                else if (const auto* Next=Recruited(Guild,Page);Next && Asked==S.SquadPending.Num() && On(ERow::Recruit))
                {
                    FTape T;
                    T.bOn=T.bArrows=true;
                    Press.Label(Spot,Next->Alias,T);
                }
                else Press.Label(Spot,Say(TEXT("Free##hook")),Dim);
            }
            else
            {
                FTape T;
                T.bOn=On(ERow::Side); T.bArrows=true;
                Press.Label(S0,Say(SideName(Page.Side)),T);
                FTape N;
                N.bOn=On(ERow::NewSquad);
                Press.Label(S1,Say(TEXT("Create squad")),N);
                if (S.Invites.IsEmpty()) Press.Label(S2,Say(TEXT("Free##hook")),Dim);
                else
                {
                    FTape I;
                    I.bOn=On(ERow::SquadInvite);
                    I.Sub=Say(TEXT("invites you"))+TEXT("  ")+Say(SideName(S.Invites[0].Side));
                    Press.Label(S2,S.Invites[0].From,I);
                }
            }
        }

        template <class F> void Free(FPress& Press,const UShadyportGuild& Guild,const FPage& Page,const F& On) const
        {
            Press.Mark(ShadyportGuildCabinet::Card,Page.Design,false,true,false,FLinearColor::Black);
            FTape T;
            T.bOn=On(ERow::StartCreate);
            Press.Label(Start,Say(TEXT("START A GUILD")),T);
            if (const auto& Asked=Guild.State.Incoming;!Asked.IsEmpty())
                Press.Paper(NoteN,760,{{ShadyportType::Upper(Asked[0].Name),.42f,104,EFace::Title,Pencil,.07f,false,true},{Say(TEXT("has a key for you")),.63f,82},
                    {Asked[0].From,.85f,68,EFace::Label,Soft}},On(ERow::GuildInvite),Cream);
            Press.Paper(EnvN,720,Spare(),On(ERow::StartRecovery),Kraft);
            Press.Paper(BlockedN,520,Struck(Guild),On(ERow::StartBlocked),Cream);
        }

        // The cardboard with its holes. The paint appears through them and stays on the door.
        template <class F> void Cardboard(FPress& Press,const FPage& Page,const F& On) const
        {
            auto D=Page.Design;
            D.Name=Page.GuildName; D.Tag=Page.GuildTag;
            const float Coats=FMath::Min(1.f,FMath::CeilToFloat(Page.Spray/Coat)/4);
            Press.Mark(ShadyportGuildCabinet::Card,D,false,true,false,Coats>0 ? FMath::Lerp(RGB(0x2A332E),Bone,Coats).CopyWithNewOpacity(1) : FLinearColor::Black);
            if (Page.Spray>0) { Press.Mark(ShadyportGuildCabinet::Paint,D,Page.bGuildOpen,false,false,Bone); return; }
            const auto Put=[&](ESpot Spot,ERow Kind,const TCHAR* Cap,const FString& Text)
            {
                FTape T;
                T.bOn=On(Kind); T.bArrows=Turns(Kind); T.bCaret=T.bOn && IsField(Kind);
                if (Cap) T.Cap=Say(Cap);
                if (Kind==ERow::Dissolve) T.Ink=RGB(0xE88B76);
                Press.Label(Spot,Text.IsEmpty() ? FString(TEXT(" ")) : Text,T);
            };
            const bool bCreate=Page.Step==EStep::Create;
            if (bCreate)
            {
                Put(E0,ERow::GuildName,TEXT("NAME"),Page.GuildName);
                Put(E1,ERow::GuildTag,TEXT("TAG"),Page.GuildTag);
            }
            Put(bCreate ? E2 : E0,ERow::GuildOpen,TEXT("ENTRY"),Say(Page.bGuildOpen ? TEXT("Open to all") : TEXT("On request")));
            const TCHAR* const Caps[]={TEXT("SHAPE"),TEXT("SYMBOL"),TEXT("ACCENT"),TEXT("COLOUR")};
            for (int32 I=0;I<4;++I)
            {
                const ERow Kind=ERow(int32(ERow::EmblemShape)+I);
                Put(ESpot(E4+I),Kind,Caps[I],ShadyportText::Show(DesignValue(Page,Kind)));
            }
            Put(Go,bCreate ? ERow::Create : ERow::SaveEdit,nullptr,Say(bCreate ? TEXT("Create guild") : TEXT("Save changes")));
            if (!bCreate) Put(Bad,ERow::Dissolve,nullptr,Say(Page.Confirm==ERow::Dissolve ? TEXT("Again to dissolve") : TEXT("Dissolve guild")));
        }

        // The tag of a key, or a letter. Units of 392 by 470.
        void Hand(FPress& Press,const UShadyportGuild& Guild,const FPage& Real) const
        {
            const auto& S=Guild.State;
            FPage Page=Real;
            const bool bLive=InHand(Real.Step);
            Page.Step=Written.Cabinet->Held;
            Press.At(ShadyportGuildCabinet::Hand,HandUnit);
            Press.Box(0,0,HandWide,HandHigh,Cream);
            const bool bTag=Page.Step==EStep::Manage || Page.Step==EStep::Social;
            if (bTag)
            {
                // Cut corners and the hole of the string.
                for (int32 I=0;I<48;++I)
                {
                    const float Cut=59*(1-I/48.f);
                    Press.Box(0,I,Cut,1.1f,FLinearColor::Black);
                    Press.Box(HandWide-Cut,I,Cut,1.1f,FLinearColor::Black);
                }
                Press.Box(196-21,16,42,42,RGB(0x6B5A3A),21);
                Press.Box(196-15,22,30,30,FLinearColor::Black,15);
            }
            constexpr float X=30, Inner=332;
            float Y=bTag ? 84 : 34;
            const auto Title=[&](const FString& Text,const FString& Small)
            {
                const float W=Press.Ink(EFace::Title,X,Y+27,33,Text,Pencil,Small.IsEmpty() ? Inner : Inner-70);
                if (!Small.IsEmpty()) Press.Ink(EFace::Label,X+W+6,Y+27,20,Small,Soft,60);
                Y+=36;
            };
            const auto Under=[&](const FString& Text)
            {
                Press.Ink(EFace::Label,X,Y+20,18,Text,RGB(0x3C382F),Inner);
                Y+=27;
            };
            if (Page.Step==EStep::Manage)
            {
                if (const FMember* M=Selected(Guild,Page))
                {
                    Title(M->Alias,TEXT("#")+M->Tag);
                    Under(Say(M->Role==2 ? TEXT("Leader") : M->Role==1 ? TEXT("Officer##guild") : TEXT("Member"))+TEXT("  ")+Doing(Guild,*M));
                }
            }
            else if (Page.Step==EStep::Social) Title(Say(TEXT("Invite players")),FString());
            else if (Page.Step==EStep::Blocked)
            {
                Title(Say(TEXT("Blocked players")),FString());
                if (S.Blocked.IsEmpty()) Under(Say(TEXT("Nobody")));
            }
            else
            {
                Title(Say(TEXT("Recovery code")),FString());
                Under(Say(Guild.Recovery.IsEmpty() ? TEXT("A code brings your identity back on another computer.") : TEXT("Keep this code somewhere safe.")));
                if (!Guild.Recovery.IsEmpty()) for (int32 I=0;I<2;++I)
                {
                    Press.Ink(EFace::Label,X,Y+34,24,I ? Guild.Recovery.Mid(22) : Guild.Recovery.Left(22),RGB(0x23314F),Inner);
                    Y+=31;
                }
                if (!Guild.Recovery.IsEmpty()) Y+=12;
            }
            Y+=16;
            const auto List=Rows(Guild,Page);
            auto& Lines=Written.Cabinet->Lines;
            Lines.Init(FVector2f(-1),List.Num());
            const int32 First=Written.Cabinet->FirstLine;
            for (int32 I=0;I<List.Num();++I)
            {
                const FRow Row=List[I];
                const bool bPlayer=Row.Kind==ERow::RecentPlayer || Row.Kind==ERow::BlockedPlayer;
                if (bPlayer && (Row.Index<First || Row.Index>=First+(Row.Kind==ERow::RecentPlayer ? RecentShown : BlockedShown))) continue;
                if ((Row.Kind==ERow::RecentPlayer && Row.Index==First) || (Row.Kind==ERow::RecoveryCode && I)) Y+=12;
                const bool bOn=bLive && I==Real.Focus;
                const float Base=Y+LineHigh*.5f+7.4f;
                if (bOn) Press.Box(X-9,Y,Inner+18,LineHigh,Gold);
                Lines[I]=FVector2f(Y,Y+LineHigh);
                const bool bSure=Page.Confirm==Row.Kind;
                const TCHAR* Text=TEXT("");
                bool bBad=false;
                switch (Row.Kind)
                {
                case ERow::Availability: Text=TEXT("Activity"); break;
                case ERow::LeaveGuild: Text=bSure ? TEXT("Again to leave") : TEXT("Leave guild"); bBad=true; break;
                case ERow::InviteSquad: Text=TEXT("Invite to squad"); break;
                case ERow::Promote: Text=TEXT("Promote to officer"); break;
                case ERow::Demote: Text=TEXT("Demote to member"); break;
                case ERow::Transfer: Text=bSure ? TEXT("Again to transfer") : TEXT("Transfer leadership"); break;
                case ERow::Kick: Text=bSure ? TEXT("Again to remove") : TEXT("Remove from guild"); bBad=true; break;
                case ERow::Block: Text=TEXT("Block player"); bBad=true; break;
                case ERow::Unblock: Text=TEXT("Unblock player"); break;
                case ERow::InvitePlayer: Text=TEXT("Send guild invite"); break;
                case ERow::GenerateRecovery: Text=TEXT("Generate a code"); break;
                case ERow::RestoreIdentity: Text=TEXT("Restore identity"); break;
                default: break;
                }
                float Right=X+Inner;
                if (bOn && Turns(Row.Kind))
                {
                    const FString Value=ShadyportText::Show(AvailabilityName(Guild.Availability));
                    const float W=FMath::Min(200.f,FPress::Width(Value,EFace::Label,21));
                    Press.Chevron(Right-4,Y+LineHigh*.5f,1,6,Pencil);
                    Press.Ink(EFace::Label,Right-16-W,Base,21,Value,Pencil,200);
                    Press.Chevron(Right-26-W,Y+LineHigh*.5f,-1,6,Pencil);
                    Right-=W+36;
                }
                else if (Turns(Row.Kind))
                {
                    const FString Value=ShadyportText::Show(AvailabilityName(Guild.Availability));
                    const float W=FMath::Min(200.f,FPress::Width(Value,EFace::Label,21));
                    Press.Ink(EFace::Label,Right-W,Base,21,Value,Pencil,200);
                    Right-=W+10;
                }
                else if (bOn)
                {
                    const FString Enter=Say(TEXT("Enter"));
                    const float W=FPress::Width(Enter,EFace::Label,15.5f)+14;
                    Press.Box(Right-W,Y+7,W,21,Pencil,3.4f);
                    Press.Ink(EFace::Label,Right-W+7,Y+23,15.5f,Enter,Gold);
                    Right-=W+10;
                }
                if (Row.Kind==ERow::DirectPlayer || Row.Kind==ERow::RecoveryCode)
                {
                    const FString Value=Row.Kind==ERow::DirectPlayer ? Page.DirectPlayer : FString::ChrN(FMath::Min(26,Page.RecoveryCode.Len()),TCHAR(0x2022));
                    const float W=Value.IsEmpty() ? 0 : Press.Ink(EFace::Label,X,Base,21,Value,Pencil,Right-X-8);
                    if (Value.IsEmpty()) Press.Ink(EFace::Label,X+(bOn ? 6 : 0),Base,18,Say(Row.Kind==ERow::DirectPlayer ? TEXT("Name#code") : TEXT("Paste a code")),Soft,Right-X-8);
                    if (bOn) Press.Box(X+W+2,Y+8,2,20,Pencil);
                    Press.Box(X,Y+LineHigh-5,Right-X-4,2,Pencil.CopyWithNewOpacity(.55f));
                }
                else if (bPlayer)
                {
                    const auto& From=Row.Kind==ERow::RecentPlayer ? Guild.Recent : S.Blocked;
                    if (From.IsValidIndex(Row.Index))
                    {
                        const float W=Press.Ink(EFace::Label,X,Base,21,From[Row.Index].Name,Pencil,Right-X-60);
                        Press.Ink(EFace::Label,X+W+5,Base,15,TEXT("#")+From[Row.Index].Tag,Soft);
                    }
                }
                else Press.Ink(EFace::Label,X,Base,21,Say(Text),bBad ? Red : Pencil,Right-X-4);
                Y+=LineHigh;
            }
            if (!Written.Told.Text.IsEmpty())
                Press.Ink(EFace::Label,X,FMath::Min(Y+28,HandHigh-10),18,Written.Told.Text,Written.Told.bError ? Red : RGB(0x2D5133),Inner);
        }
        FSheet Written;
    };

    // Changes when anything on the picture would change.
    uint32 Stamp(const FCabinet& C,const UShadyportGuild& Guild,const FPage& Page,const FTold& Told)
    {
        uint32 Sum=GetTypeHash(Guild.Revision);
        const auto Add=[&Sum](auto Value) { Sum=HashCombineFast(Sum,GetTypeHash(Value)); };
        for (const int32 Value : {int32(Page.Step),Page.Focus,Page.Panel,Page.Side,Page.Recruit,int32(Page.Confirm),int32(C.Held),C.FirstLine,
            Guild.Availability,Guild.Found.Num(),Guild.Recent.Num(),Guild.State.Members.Num(),
            int32(Page.bInside) | int32(Page.bGuildOpen)<<1 | int32(Told.bError)<<2 | int32(Guild.bReached)<<3 | int32(ShadyportText::Portuguese())<<4 | int32(Guild.bSearched)<<5,
            Page.Spray>0 ? 1+FMath::Min(4,FMath::CeilToInt32(Page.Spray/Coat)) : 0}) Add(Value);
        for (const FString* Text : {&Page.Server,&Page.Name,&Page.GuildName,&Page.GuildTag,&Page.Search,&Page.DirectPlayer,&Page.RecoveryCode,
            &Page.SelectedMember,&Guild.Recovery,&Told.Text}) Add(*Text);
        Add(ShadyportGuildEmblem::PackLook(Page.Design));
        // The beat of the social service changes these without a new revision.
        for (const FMember& M : Guild.State.Members) { Add(M.bOnline); Add(M.Activity); }
        return Sum;
    }
}

class FPad
{
public:
    FPad() :Renderer(false,true),Target(NewObject<UTextureRenderTarget2D>())
    {
        Target->ClearColor=FLinearColor::Black;
        Target->InitCustomFormat(SheetWide,SheetHigh,PF_B8G8R8A8,true);
        Target->UpdateResourceImmediate(true);
    }
    void Write(const FSheet& Sheet)
    {
        Renderer.DrawWidget(Target.Get(),SNew(SWriting).Sheet(Sheet),FVector2D(SheetWide,SheetHigh),0.f);
    }
    UTexture* Picture() const { return Target.Get(); }
private:
    FWidgetRenderer Renderer;
    TStrongObjectPtr<UTextureRenderTarget2D> Target;
};

UTexture* FCabinet::Paper() const { return Pad ? Pad->Picture() : nullptr; }

void FCabinet::Cue(ECue Sound)
{
    // Three takes of each, one after the other.
    static constexpr FCue Sounds[]={{TEXT("Cave_GuildKey"),0,.19f},{TEXT("Cave_GuildBunch"),0,.19f},{TEXT("Cave_GuildLatch"),0,.25f},
        {TEXT("Cave_GuildDoor"),0,.27f},{TEXT("Cave_GuildBrush"),0,.225f},{TEXT("Cave_GuildCard"),0,.19f}};
    FCue Next=Sounds[int32(Sound)];
    Next.Take=Take=(Take+1)%3;
    Cues.Add(Next);
}

FTold Told(const UShadyportGuild& Guild,const FPage& Page,const FString& Status)
{
    const bool bRecent=Guild.AlertUntil>FPlatformTime::Seconds();
    if (Page.bAsked && (Guild.bBusy || Page.bGo)) return {Say(TEXT("Waiting for the guild service…"))};
    if (!Guild.Error.IsEmpty() && (bRecent || !Page.bInside)) return {ShadyportText::Show(Guild.Error),true};
    if (!Status.IsEmpty()) return {ShadyportText::Show(Status)};
    if (bRecent) return {Guild.Notice};
    if (Page.bInside && !Guild.State.bGuild && Guild.bSearched && Guild.Found.IsEmpty() && Page.Step==EStep::Hub) return {Say(TEXT("No guild matches. Try another name or tag."))};
    return {};
}

void Open(FCabinet& C)
{
    if (!C.Pad) C.Pad=MakeShared<FPad>();
    C.Written=0;
    C.Held=EStep::Hub;
    C.Swung=INDEX_NONE;
    C.Squad.Reset();
    C.Mates.Reset();
    C.Flight=1;
}

void Tick(FCabinet& C,const UShadyportGuild& Guild,const FPage& Page,const FString& Status,float Dt)
{
    using namespace ShadyportWorldMap;
    FView& V=C.View;
    const auto& S=Guild.State;
    // A long frame must not swallow the shot.
    const float Step=FMath::Min(Dt,.05f),Before=V.Fly;
    V.Fly=FMath::Clamp(V.Fly+(Page.bOpen ? Step : -1.2f*Step),0.f,Length);
    const auto Ease=[Dt](float& Value,bool bIn,float In,float Out) { Value=FMath::Clamp(Value+(bIn ? Dt/In : -Dt/Out),0.f,1.f); };
    Ease(C.Rows,!Page.bOpen && V.Fly<NearMenu,.42f,.31f);
    Ease(C.Back,Page.bOpen && V.Fly>=LampAt,.3f,.14f);
    if (V.Fly<=0)
    {
        if (C.Pad) { C.Pad.Reset(); C.Written=0; }
        V=FView();
        return;
    }
    if (Page.bOpen && Before<LampAt && V.Fly>=LampAt) C.Cues.Add({TEXT("Cave_Lamp"),INDEX_NONE,.225f});

    // The latch, and the door against its frame.
    const float Was=V.Door;
    const bool bOpen=Page.bOpen && Page.bInside && V.Fly>=DoorAt*Length;
    V.Door=FMath::Clamp(V.Door+(bOpen ? Step : -1.2f*Step)/DoorLength,0.f,1.f);
    if (Was<=0 && V.Door>0) C.Cue(ECue::Latch);
    if (Was>.1f && V.Door<=.1f) C.Cue(ECue::Door);

    const bool bPainting=Page.Step==EStep::Create || Page.Step==EStep::Edit;
    Ease(V.Near,Page.bOpen && bPainting && Page.Spray<Fallen,.52f,.52f);
    const bool bHolds=Page.bOpen && InHand(Page.Step) && V.There();
    if (bHolds && C.Held!=Page.Step) { C.Held=Page.Step; V.Hand=0; C.FirstLine=0; }
    Ease(V.Hand,bHolds,.36f,.22f);
    if (!bHolds && V.Hand<=0) C.Held=EStep::Hub;
    if (bHolds)
    {
        // The long lists follow the choice.
        const auto List=Rows(Guild,Page);
        const int32 Shown=Page.Step==EStep::Social ? RecentShown : BlockedShown;
        if (const FRow Row=List.IsValidIndex(Page.Focus) ? List[Page.Focus] : FRow();Row.Kind==ERow::RecentPlayer || Row.Kind==ERow::BlockedPlayer)
            C.FirstLine=FMath::Clamp(C.FirstLine,Row.Index-Shown+1,Row.Index);
        else C.FirstLine=0;
    }
    V.Fall=FMath::Clamp((Page.Spray-Painted)/(Fallen-Painted),0.f,1.f);
    V.bString=C.Held==EStep::Social;
    V.Parts=!Page.bInside ? (V.Door<=0 ? PartShut : 0) : V.Door<=0 ? 0 :
        PartPanel | (bPainting ? PartCard | (Page.Spray>0 ? 0 : PartEdit) : S.bGuild ? PartHub : PartFree | PartCard);

    // Keys. Someone who joins the squad takes the key from the panel to the rail.
    V.Keys.Reset();
    if (Page.bInside && S.bGuild)
    {
        const auto Hung=Order(Guild);
        const auto Slot=[&](const FString& Id)
        {
            const int32 At=Hung.IndexOfByPredicate([&](int32 I) { return S.Members[I].Id==Id; })-Page.Panel*PanelKeys;
            return At>=0 && At<PanelKeys ? At : INDEX_NONE;
        };
        if (C.Squad==S.SquadId && S.bSquad)
        {
            for (const FString& Id : S.SquadMembers) if (!C.Mates.Contains(Id) && S.Find(Id))
            {
                C.Flying=Id;
                C.FlightFrom=Slot(Id);
                C.Flight=C.FlightFrom==INDEX_NONE ? 1 : 0;
            }
        }
        C.Squad=S.bSquad ? S.SquadId : FString();
        C.Mates=S.SquadMembers;
        if (C.Flight<1)
        {
            C.Flight=FMath::Min(1.f,C.Flight+Step/.52f);
            if (C.Flight>=1) C.Cue(ECue::Key);
        }
        const auto List=Rows(Guild,Page);
        const bool bMember=Page.Step==EStep::Hub && List.IsValidIndex(Page.Focus) && List[Page.Focus].Kind==ERow::Member;
        const int32 Focused=bMember ? List[Page.Focus].Index : INDEX_NONE;
        if (Focused!=C.Swung) { C.Swung=Focused; C.Swing=0; }
        C.Swing+=Dt;
        const float Swing=C.Swing<1.6f ? 7.4f*FMath::Exp(-4.2f*C.Swing)*FMath::Sin(13*C.Swing) : 0;
        for (int32 I=0;I<PanelKeys && Hung.IsValidIndex(Page.Panel*PanelKeys+I);++I)
        {
            const int32 Index=Hung[Page.Panel*PanelKeys+I];
            const FMember& M=S.Members[Index];
            if (!M.bOnline || Mate(Guild,M.Id) || (C.Held==EStep::Manage && M.Id==Page.SelectedMember)) continue;
            const EKey Key=KeyOf(M);
            V.Keys.Add({Key,H0+I,INDEX_NONE,1,Rest(M)+(Index==C.Swung ? Swing : 0),Key==EKey::Leader ? .95f : 1.1f});
        }
        if (!bPainting)
        {
            if (S.bSquad) for (int32 I=0;I<FMath::Min(S.SquadMembers.Num(),ShadyportGuild::MaxSquad);++I)
                if (const FMember* M=S.Find(S.SquadMembers[I]);M && !(C.Held==EStep::Manage && M->Id==Page.SelectedMember))
                {
                    const EKey Key=KeyOf(*M);
                    const bool bFlies=C.Flight<1 && C.Flying==M->Id;
                    V.Keys.Add({Key,R0+I,bFlies ? H0+C.FlightFrom : INDEX_NONE,bFlies ? C.Flight : 1.f,Rest(*M)*.6f,Key==EKey::Leader ? .86f : 1.f});
                }
            if (Officer(Guild) && C.Held!=EStep::Social) for (int32 I=0;I<3;++I) V.Keys.Add({EKey::Blank,B0+I,INDEX_NONE,1,I==0 ? -9.f : I==1 ? 2.f : 11.f});
            if (Officer(Guild) && !S.Sent.IsEmpty()) V.Keys.Add({EKey::Blank,SentKey,INDEX_NONE,1,-4});
        }
    }
    else if (Page.bInside)
    {
        for (int32 I=0;I<FMath::Min(Guild.Found.Num(),MaxResults);++I) V.Keys.Add({EKey::Fob,H0+I});
        if (!S.Incoming.IsEmpty() && !bPainting) V.Keys.Add({EKey::Key0,OfferKey,INDEX_NONE,1,3,1.25f});
    }
    if (C.Held==EStep::Manage)
    {
        // Someone offline has only the tag.
        if (const FMember* M=Selected(Guild,Page);M && M->bOnline)
        {
            V.Keys.Add({KeyOf(*M),HeldKey,INDEX_NONE,1,-5,1.21f});
            V.bString=true;
        }
    }
    else if (C.Held==EStep::Social) V.Keys.Add({EKey::Blank,HeldKey,INDEX_NONE,1,-5,1.21f});

    if (!C.Pad || !Page.bOpen) return;
    const FTold News=Told(Guild,Page,Status);
    if (const uint32 Now=Stamp(C,Guild,Page,News);Now!=C.Written)
    {
        C.Written=Now;
        C.Pad->Write({&Guild,&Page,&C,News});
    }
}

namespace
{
    constexpr float KeyPx=15.5f, ActionPx=17.5f, EscMid=676;
    struct FHints
    {
        bool bArrows=false;
        FString Enter,Delete;
        FVector2D At=FVector2D(.5,1.05);    // on the box of the piece
        float Shift=0;
    };
    FHints HintsOf(const UShadyportGuild& Guild,const FPage& Page,const FRow& Row)
    {
        const auto& S=Guild.State;
        FHints H;
        H.bArrows=Turns(Row.Kind);
        const auto Enter=[&H](const TCHAR* Text) { H.Enter=Say(Text); };
        switch (Row.Kind)
        {
        case ERow::Server:
        case ERow::Name: Enter(TEXT("Next")); break;
        case ERow::Connect: Enter(TEXT("Connect")); break;
        case ERow::StartRestore:
        case ERow::StartRecovery:
        case ERow::StartBlocked: Enter(TEXT("Open##open")); break;
        case ERow::StartCreate:
        case ERow::Create: Enter(TEXT("Create")); break;
        case ERow::SaveEdit: Enter(TEXT("Save")); break;
        case ERow::Dissolve: Enter(Page.Confirm==ERow::Dissolve ? TEXT("Again to dissolve") : TEXT("Dissolve guild")); break;
        case ERow::Search: Enter(TEXT("Search")); break;
        case ERow::Result: Enter(Guild.Found.IsValidIndex(Row.Index) && Guild.Found[Row.Index].bOpen ? TEXT("Join") : TEXT("Ask to join")); break;
        case ERow::GuildInvite:
        case ERow::GuildRequest:
        case ERow::SquadInvite: Enter(TEXT("Accept")); H.Delete=Say(TEXT("Refuse")); break;
        case ERow::StartEdit: Enter(TEXT("Edit")); H.At=FVector2D(.71,.93); break;
        case ERow::StartSocial: Enter(TEXT("Invite")); break;
        case ERow::GuildSent: Enter(TEXT("Cancel invite")); break;
        case ERow::Enter:
            Enter(S.SquadLeader==Guild.PlayerId ? TEXT("Enter the city") : S.bLaunch ? TEXT("Join your squad") : TEXT("Waiting for the leader"));
            H.Delete=Say(TEXT("Leave squad")); H.At=FVector2D(.5,0); H.Shift=-34;
            break;
        case ERow::Recruit: Enter(TEXT("Invite to squad")); break;
        case ERow::NewSquad: Enter(TEXT("Create squad")); break;
        case ERow::Member: Enter(TEXT("Options")); break;
        case ERow::Panel: H.Enter=Say(TEXT("Page"))+FString::Printf(TEXT(" %d"),Row.Index+1); break;
        default: break;
        }
        return H;
    }
}

int32 Draw(const FCabinet& C,const UShadyportGuild& Guild,const FPage& Page,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
{
    using ShadyportHaze::Ivory;
    using ShadyportDrumMenu::FPen;
    const FVector2f View(G.GetLocalSize());
    const float S=FMath::Max(.01f,FMath::Min(View.X/1280.f,View.Y/720.f));
    const FPen Pen(G,Out,Layer,S,nullptr);
    constexpr float Px=KeyPx/1.12f,Act=ActionPx/1.12f,Pad=7,Gap=6,Between=13;
    const auto Wide=[&](const FString& Key,const FString& Action) { return FPen::Width(Key,Px)+Pad*2+(Action.IsEmpty() ? 0 : Gap+FPen::Width(Action,Act)); };
    const auto Put=[&](float X,float Mid,const FString& Key,const FString& Action,float A)
    {
        const float W=FPen::Width(Key,Px)+Pad*2;
        Pen.Box(X,Mid-10.5f,W,21,ShadyportDrumMenu::Gold.CopyWithNewOpacity(A),3.4f);
        Pen.Label(X+Pad,Mid,Px,Key,RGB(0x0F0F0F,A));
        Pen.Label(X+W+Gap,Mid,Act,Action,Ivory.CopyWithNewOpacity(A),0,false,true);
        return X+Wide(Key,Action)+Between;
    };
    if (C.Back>.005f) Put(ShadyportMenu::Edge,EscMid,Say(TEXT("Esc")),Say(TEXT("Back")),C.Back);
    if (!Page.bOpen || !C.View.There() || !C.bBoxes || InHand(Page.Step) || C.View.Hand>0 || Page.Spray>0 || Page.bSaving || Page.bAsked ||
        (Page.bInside && C.View.Door<1)) return Layer;
    const auto List=Rows(Guild,Page);
    if (!List.IsValidIndex(Page.Focus)) return Layer;
    const FRow Row=List[Page.Focus];
    const bool bPainting=Page.Step==EStep::Create || Page.Step==EStep::Edit;
    // The tapes of the cardboard have their own arrows.
    if (bPainting && Row.Kind!=ERow::Create && Row.Kind!=ERow::SaveEdit && Row.Kind!=ERow::Dissolve) return Layer;
    const ESpot Spot=SpotOf(Guild,Page,Row);
    if (Spot==SpotCount) return Layer;
    const FHints H=HintsOf(Guild,Page,Row);
    TArray<TPair<FString,FString>,TInlineAllocator<3>> Words;
    if (H.bArrows) Words.Emplace(TEXT("← →"),H.Enter.IsEmpty() ? Say(TEXT("Change")) : FString());
    if (!H.Enter.IsEmpty()) Words.Emplace(Say(TEXT("Enter")),H.Enter);
    if (!H.Delete.IsEmpty()) Words.Emplace(Say(TEXT("Del")),H.Delete);
    float Full=-Between;
    for (const auto& Word : Words) Full+=Wide(Word.Key,Word.Value)+Between;
    const FBox2D& Box=C.Box[Spot];
    const FVector2D Size=Box.GetSize();
    float X=Box.Min.X+Size.X*H.At.X-Full*.5f,Mid=Box.Min.Y+Size.Y*H.At.Y+(H.Shift ? H.Shift*.5f : H.At.Y>1 ? 12.f : 0.f);
    if (!Page.bInside) { X=Box.Min.X-Full-16; Mid=Box.GetCenter().Y; }
    X=FMath::Clamp(X,12.f,1268.f-Full);
    Mid=FMath::Clamp(Mid,14.f,704.f);
    for (const auto& Word : Words) X=Put(X,Mid,Word.Key,Word.Value,1);
    return Layer;
}

int32 Beside(const UShadyportGuild& Guild,const FPage& Page,const TArray<FRow>& List,int32 X,int32 Y)
{
    const auto Place=[&](const FRow& Row)
    {
        const ESpot Spot=SpotOf(Guild,Page,Row);
        return Spot==SpotCount ? FVector2D(1.e6) : FVector2D(Spots[Spot].Place.Y,-Spots[Spot].Place.Z);
    };
    if (!List.IsValidIndex(Page.Focus)) return INDEX_NONE;
    const FVector2D From=Place(List[Page.Focus]);
    int32 Best=INDEX_NONE;
    double Least=1.e5;
    for (int32 I=0;I<List.Num();++I)
    {
        if (I==Page.Focus) continue;
        const FVector2D Way=Place(List[I])-From;
        const double Ahead=X ? Way.X*X : Way.Y*Y,Aside=FMath::Abs(X ? Way.Y : Way.X);
        if (Ahead<1.3 || Ahead+Aside*2.6>=Least) continue;
        Least=Ahead+Aside*2.6;
        Best=I;
    }
    return Best;
}

int32 Under(const FCabinet& C,const UShadyportGuild& Guild,const FPage& Page,FVector2D At,int32& Side)
{
    Side=0;
    if (!C.View.There() || !C.bBoxes || Page.Spray>0) return INDEX_NONE;
    const auto List=Rows(Guild,Page);
    if (InHand(Page.Step))
    {
        const FBox2D& Paper=C.Box[Hand];
        if (C.View.Hand<1 || !Paper.IsInside(At)) return INDEX_NONE;
        const FVector2D Part=(At-Paper.Min)/Paper.GetSize();
        for (int32 I=0;I<FMath::Min(List.Num(),C.Lines.Num());++I)
            if (Part.Y*HandHigh>=C.Lines[I].X && Part.Y*HandHigh<C.Lines[I].Y)
            {
                if (Turns(List[I].Kind)) Side=Part.X<.55 ? -1 : 1;
                return I;
            }
        return INDEX_NONE;
    }
    if (Page.bInside && C.View.Door<1) return INDEX_NONE;
    for (int32 I=0;I<List.Num();++I)
    {
        const ESpot Spot=SpotOf(Guild,Page,List[I]);
        if (Spot==SpotCount) continue;
        FBox2D Box=C.Box[Spot].ExpandBy(2);
        // The key belongs to its name, and the spare bunch to its tape.
        if (List[I].Kind==ERow::Member || List[I].Kind==ERow::Result || List[I].Kind==ERow::StartSocial) Box.Min.Y-=Box.GetSize().Y*3;
        if (!Box.IsInside(At)) continue;
        const double Part=(At.X-Box.Min.X)/Box.GetSize().X;
        if (Turns(List[I].Kind)) Side=Part<.22 ? -1 : Part>.78 ? 1 : List[I].Kind==ERow::Recruit ? 0 : 1;
        return I;
    }
    return INDEX_NONE;
}

bool OnBack(FVector2D At) { return ShadyportHaze::In(At,ShadyportMenu::Edge-12,EscMid-16,140,32); }
}
