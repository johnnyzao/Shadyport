#include "FugaGallery.h"
#include "FugaBruma.h"
#include "FugaPeople.h"
#include "FugaLook.h"
#include "FugaWardrobe.h"

namespace BrumaCloset
{
    constexpr float Grid=76, Top=167, Step=81, Row=89, W=75, H=83;
    constexpr int32 Shoe=FugaPeople::Shoes;
    constexpr int32 Garments[]={0,4,5}, Accessories[]={1,2,3};
    constexpr int32 SkinOrder[]={0,1,2,3,4,5};
    static const TCHAR* Groups[]={TEXT("Rosto"),TEXT("Cabelo"),TEXT("Vestuário"),TEXT("Acessórios"),TEXT("Conjuntos")};
    static const TCHAR* Names[]={TEXT("Roupa"),TEXT("Cabeça"),TEXT("Extras"),TEXT("Mochilas"),TEXT("Luvas"),TEXT("Calçado")};
    static const TCHAR* Legacy[]={TEXT("Rosto"),TEXT("Pele"),TEXT("Cabelo"),TEXT("Cor"),TEXT("Barba"),TEXT("Marcas")};
    float Scale(const FGeometry& G)
    {
        const auto Size=G.GetLocalSize();
        return FMath::Max(.01f,float(FMath::Min(Size.X/1280.,Size.Y/720.)));
    }
    int32 Group(bool Face,bool Sets,int32 Slot,int32 Field,bool Human)
    {
        if (Sets) return 4;
        if (Face) return Human ? int32(Field==3) : int32(Field==2 || Field==3 || Field==4);
        return (Slot>=1 && Slot<=3) ? 3 : 2;
    }
    int32 Tile(int32 Slot,int32 J,bool Leonor)
    {
        if (Slot>=1 && Slot<=3 && !J) return 56;
        return (Slot==0 && Leonor ? 48 : Slot*8)+J-(Slot>=1 && Slot<=3 ? 1 : 0);
    }
    int32 Option(int32 Slot,int32 Card)
    {
        return Slot==1 || Slot==2 ? Card+1 : Slot==3 ? (Card+1)%6 : Card;
    }
    FString Piece(int32 Slot,int32 J)
    {
        if (Slot==Shoe) return FugaPeople::ShoeNames[J];
        if (Slot>=1 && Slot<=3)
        {
            static const TCHAR* Captions[][7]={
                {TEXT("Sem adereço"),TEXT("Boné Docamar"),TEXT("Capacete"),TEXT("Capuz da Doca"),TEXT("Gorro da lota"),TEXT("Viseira"),TEXT("Integral")},
                {TEXT("Sem acessório"),TEXT("Rádio do cais"),TEXT("Auscultadores"),TEXT("Ferramentas"),TEXT("Óculos"),TEXT("Carteira da lota"),TEXT("Cruz do cais")},
                {TEXT("Sem mochila"),TEXT("Saco estanque"),TEXT("Ferramentas"),TEXT("Estafeta"),TEXT("Tiracolo"),TEXT("Lona"),TEXT("")}
            };
            return Captions[Slot-1][J];
        }
        return FugaWardrobe::Choice(Slot,J);
    }
    struct FSwatch {int32 Field,Value; float X,Y,Side;};
    template<class F> void Swatches(bool Hair,F Paint)
    {
        if (Hair)
        {
            for (int32 I=0;I<30;++I) Paint(FSwatch{3,FugaPeople::Pigment[I],90.f+(I%6)*49,206.f+(I/6)*47,42});
            return;
        }
        for (int32 I=0;I<6;++I)
        {
            Paint(FSwatch{1,SkinOrder[I],437.f+I*21,197,18});
            Paint(FSwatch{0,I,437.f+I*21,248,18});
        }
        for (int32 I=0;I<30;++I) Paint(FSwatch{2,FugaPeople::Pigment[I],437.f+(I%6)*21,300.f+(I/6)*21,18});
    }
}
int32 UFugaGalleryUI::PaintWardrobe(const AFugaGallery& P,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
    using namespace FugaBruma;
    using namespace BrumaCloset;
    const FPaper D(G,Out,Layer,Scale(G),P.ClothingArt);
    const auto& T=P.Items[P.Selected];
    const bool Human=FugaPeople::Supports(T.Name),Leonor=T.Name==TEXT("Leonor");
    const bool Dirty=P.Outfit!=P.SavedOutfit || P.FaceDraft!=P.SavedFace;
    const int32 Section=Group(P.bFaceMode,P.bSets,P.Slot,P.FaceSlot,Human);
    const float Ex=D.Origin.X/D.S,Ey=D.Origin.Y/D.S;
    const auto Clear=Night.CopyWithNewOpacity(0),Glass=Night.CopyWithNewOpacity(.92f),Line=Ivory.CopyWithNewOpacity(.12f);
    const auto Hot=[&](float X,float Y,float Width,float Height){return In(HoverPos,X,Y,Width,Height);};
    D.Shade(-Ex,-Ey,755+Ex,720+2*Ey,RGB(0x060D18,.84f),Clear,true);
    D.Shade(-Ex,-Ey,1280+2*Ex,132+Ey,RGB(0x08111E,.65f),Clear);
    D.Shade(-Ex,565,1280+2*Ex,155+Ey,Clear,RGB(0x060D18,.83f));
    D.Chevron(37,54,-1,Hot(20,30,169,45)?Gold:Ivory);
    D.Label(56,54,17,TEXT("VOLTAR"),Hot(20,30,169,45)?Gold:Ivory,147);
    D.Label(26,113,29,FString(Groups[Section]).ToUpper(),Ivory,265);
    D.Box(26,144,544,1,Line);
    D.Box(26,142,38,3,Gold);
    D.Box(16,Top+2,1,172,Line);
    D.Box(15,Top+Section*36+4,3,24,Gold,1.5f);
    const auto Panel=[&](float X,float Y,float Width,float Height,bool Active=false)
    {
        D.Box(X,Y,Width,Height,Active ? Gold : Line,4);
        D.Box(X+1,Y+1,Width-2,Height-2,Night,3);
        D.Shade(X+1,Y+1,Width-2,Height-2,Gold.CopyWithNewOpacity(Active ? .17f : .045f),Clear);
    };
    if (Human)
    {
        D.Box(1162,80,90,36,Glass,5);
        for (int32 I=0;I<2;++I)
        {
            const float X=1162+I*45;
            const bool On=I!=int32(Leonor);
            if (On || Hot(X,80,45,36)) D.Box(X,80,45,36,On?Gold:RGB(0x21405A),5);
            D.Sprite(P.CategoryArt,(On?8:0)+5+I,2,X+11,86,24,24);
        }
        D.Label(1207,53,16,T.Name,Ivory,105,true,true);
    }
    for (int32 I=0;I<5;++I)
    {
        const float Y=Top+I*36;
        const bool On=I==Section,Over=Hot(25,Y,32,32);
        D.Box(25,Y,32,32,On?Gold:Over?RGB(0x21405A):Glass,4);
        D.Sprite(P.CategoryArt,I+(On?8:0),2,29,Y+4,24,24);
        if (Over && !On) D.Label(302,113,14,Groups[I],Gold,170);
    }
    const auto Card=[&](float X,float Y,bool On)
    {
        const bool Over=Hot(X,Y,W,H);
        Panel(X-1,Y-1,W+2,H+2,On);
        if (Over && !On) D.Box(X,Y,W,H,Gold.CopyWithNewOpacity(.12f),3);
        if (On) D.Box(X,Y+5,3,H-10,Gold,1.5f);
    };
    const auto Mark=[&](float X,float Y)
    {
        D.Box(X+4,Y+4,14,14,Gold,7);
        D.Line({{X+7.5f,Y+10.5f},{X+10.5f,Y+13.5f},{X+15.f,Y+8.5f}},Night,1.8f);
    };
    if (P.bFaceMode && Human)
    {
        if (!Section)
        {
            for (int32 I=0;I<8;++I)
            {
                const float X=Grid+I%4*Step,Y=Top+I/4*Row;
                const bool On=P.FaceDraft[FugaPeople::Shape]==I;
                Card(X,Y,On);
                D.Sprite(P.Portraits,I+(Leonor?8:0),2,X,Y,W,H);
                if (On) Mark(X,Y);
            }
            Panel(427,167,143,249);
            D.Label(437,183,12,TEXT("PELE"),Ivory);
            D.Label(437,234,12,TEXT("OLHOS"),Ivory);
            D.Label(437,286,12,TEXT("SOBRANCELHAS"),Ivory,125);
        }
        else
        {
            Panel(76,167,317,284);
            D.Label(90,185,13,TEXT("COR DO CABELO"),Ivory);
        }
        Swatches(Section==1,[&](FSwatch S)
        {
            const bool On=P.FaceDraft[S.Field]==S.Value;
            if (On || Hot(S.X,S.Y,S.Side,S.Side))
                D.Box(S.X-1.5f,S.Y-1.5f,S.Side+3,S.Side+3,On?Gold:Ivory,3);
            const float Pad=On?1.f:0.f;
            D.Box(S.X+Pad,S.Y+Pad,S.Side-2*Pad,S.Side-2*Pad,FugaPeople::Color(S.Field,S.Value),1.4f);
        });
    }
    else if (P.bSets)
    {
        for (int32 I=0;I<FugaWardrobe::PresetCount();++I)
        {
            const auto Set=FugaWardrobe::Preset(I);
            const float Y=Top+75*I;
            const bool On=P.Outfit==Set;
            Panel(Grid,Y,485,67,On);
            if (Hot(Grid,Y,485,67)) D.Box(Grid,Y,485,67,Gold.CopyWithNewOpacity(.09f),4);
            if (On) D.Box(Grid,Y,3,67,Gold);
            D.Label(Grid+15,Y+34,16,FugaWardrobe::PresetName(I),On?Gold:Ivory,161);
            for (int32 J=0;J<5;++J) D.Tile(Tile(J,Set[J],Leonor),Grid+204+J*62,Y+34,52);
        }
    }
    else
    {
        const bool Face=P.bFaceMode;
        const int32 Count=Face ? 6 : (Section==2 && !Human ? 2 : 3);
        const int32 Field=Face ? P.FaceSlot : P.Slot;
        const int32 Pick=Face?P.FaceDraft[Field]:P.DressValue(Field);
        for (int32 I=0;I<Count;++I)
        {
            const int32 Id=Face ? I : (Section==2?Garments[I]:Accessories[I]);
            const float X=Grid+I*(Face?79:109),Length=Face?76:102;
            const bool On=Id==Field;
            D.Label(X+Length*.5f,Top+14,15,Face?Legacy[Id]:Names[Id],On||Hot(X,Top,Length,32)?Gold:Ivory,Length-5,true);
            D.Box(X,Top+30,Length,On?2:1,On?Gold:Line);
        }
        for (int32 I=0;I<6;++I)
        {
            const float X=Grid+I%3*Step,Y=211+I/3*Row;
            const int32 Value=Face?I:Option(Field,I);
            Card(X,Y,Pick==Value);
            if (!Face) D.Tile(Tile(Field,Value,Leonor),X+W*.5f,Y+H*.5f,66);
            else
            {
                const auto Tint=FugaLook::FaceColor(Field,Value);
                if (Tint.A>0) D.Box(X+14,Y+18,47,47,Tint,24);
                else D.Label(X+W*.5f,Y+H*.5f,14,FugaLook::FaceChoice(Field,Value),Ivory,W-6,true);
            }
            if (Pick==Value) Mark(X,Y);
        }
        D.Label(338,233,17,Face ? FugaLook::FaceChoice(Field,Pick) : Piece(Field,Pick),Ivory,219,false,true);
        if (Pick) D.Label(338,266,15,Section==3?TEXT("Retirar"):TEXT("Repor original"),Hot(335,245,162,43)?Ivory:Gold,157);
    }
    FString Note=P.Status;
    if (Note.Contains(TEXT("_"))) Note=TEXT("Em movimento");
    if (Note.IsEmpty() && !P.bFaceMode && FugaWardrobe::HidesAccessory(P.Outfit[1],P.Outfit[2]))
        Note=TEXT("O capacete integral oculta este acessório");
    if (Note.IsEmpty() && !P.bFaceMode && (P.Slot==3 || P.Outfit[3]))
        Note=TEXT("A mochila é para experimentar. Na Baía usas a do inventário.");
    if (!Note.IsEmpty()) D.Label(27,595,16,Note,Gold,530,false,true);
    else if (Dirty) D.Label(27,595,15,TEXT("Alterações por guardar"),Ivory,410,false,true);
    D.Box(27,612,386,1,Line);
    D.Box(27,624,174,44,Hot(27,624,174,44)?Ivory:Gold,4);
    D.Label(114,646,17,TEXT("Guardar e usar"),Night,159,true);
    D.Sprite(P.CategoryArt,7,2,219,637,18,18,P.DressHistory.IsEmpty()?Fog:Ivory);
    D.Label(276,646,16,TEXT("Desfazer"),P.DressHistory.IsEmpty()?Fog:Hot(219,624,96,44)?Gold:Ivory,75,true);
    D.Label(370,646,16,TEXT("Repor"),Hot(327,624,86,44)?Gold:Ivory,81,true);
    D.Label(1163,645,15,TEXT("Rodar"),Hot(1125,624,75,43)?Gold:Ivory,70,true,true);
    D.Label(1234,645,15,TEXT("Animar"),Hot(1200,624,74,43)?Gold:Ivory,72,true,true);
    return Layer;
}
bool UFugaGalleryUI::WardrobeClick(AFugaGallery& P,FVector2D V)
{
    using namespace FugaBruma;
    using namespace BrumaCloset;
    const auto& T=P.Items[P.Selected];
    const bool Human=FugaPeople::Supports(T.Name),Leonor=T.Name==TEXT("Leonor");
    const int32 Section=Group(P.bFaceMode,P.bSets,P.Slot,P.FaceSlot,Human);
    const auto Hit=[&](float X,float Y,float Width,float Height){return In(V,X,Y,Width,Height);};
    if (Hit(20,30,169,45)) P.Action(EKeys::Escape);
    else if (Hit(27,624,174,44)) P.Action(EKeys::Enter);
    else if (Hit(219,624,96,44)) P.UndoLook();
    else if (Hit(327,624,86,44)) P.Action(EKeys::BackSpace);
    else if (Hit(1125,624,75,43)) P.Yaw=FMath::UnwindDegrees(P.Yaw+45.);
    else if (Hit(1200,624,74,43)) P.Action(EKeys::SpaceBar);
    else if (Human && Hit(1162,80,90,36))
    {
        if ((V.X<1207)!=Leonor) P.Action(EKeys::PageDown);
    }
    else
    {
        for (int32 I=0;I<5;++I)
            if (Hit(25,Top+I*36,32,32))
            {
                P.OpenCollection(I<2 ? 1 : I==4 ? 2 : 0);
                if (I!=4) P.DressCategory(I==0 ? (Human?FugaPeople::Shape:0) : I==1 ? (Human?3:2) : I==2 ? 0 : 1);
                return true;
            }
        if (P.bFaceMode && Human)
        {
            if (!Section)
                for (int32 I=0;I<8;++I)
                    if (Hit(Grid+I%4*Step,Top+I/4*Row,W,H)) { P.ChooseFace(FugaPeople::Shape,I); return true; }
            bool Found=false;
            Swatches(Section==1,[&](FSwatch S)
            {
                if (Hit(S.X-1,S.Y-1,S.Side+2,S.Side+2)) {P.ChooseFace(S.Field,S.Value); Found=true;}
            });
            if (Found) return true;
        }
        else if (P.bSets)
        {
            for (int32 I=0;I<FugaWardrobe::PresetCount();++I)
                if (Hit(Grid,Top+75*I,485,67)) {P.DressPreset(I);return true;}
        }
        else
        {
            const bool Face=P.bFaceMode;
            const int32 Count=Face ? 6 : (Section==2 && !Human ? 2 : 3);
            for (int32 I=0;I<Count;++I)
                if (Hit(Grid+I*(Face?79:109),Top,Face?76:102,32))
                {
                    P.DressCategory(Face?I:Section==2?Garments[I]:Accessories[I]);return true;
                }
            if (Hit(335,245,162,43))
            {
                if (Face) P.ChooseFace(P.FaceSlot,0);
                else P.DressChoice(P.Slot,0);
                return true;
            }
            for (int32 I=0;I<6;++I)
                if (Hit(Grid+I%3*Step,211+I/3*Row,W,H))
                {
                    if (Face) P.ChooseFace(P.FaceSlot,I);
                    else
                    {
                        const int32 Value=Option(P.Slot,I);
                        P.DressChoice(P.Slot,Section==3 && Value==P.DressValue(P.Slot)?0:Value);
                    }
                    return true;
                }
        }
        return V.X<580;
    }
    return true;
}
