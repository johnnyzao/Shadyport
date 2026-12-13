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
    const auto Clear=RGB(0x0C1922,0),Glass=RGB(0x12212B,.53f),Line=RGB(0xD6E0E2,.32f);
    const auto Hot=[&](float X,float Y,float Width,float Height){return In(HoverPos,X,Y,Width,Height);};
    D.Shade(-Ex,-Ey,735+Ex,720+2*Ey,RGB(0x091721,.66f),Clear,true);
    D.Shade(-Ex,-Ey,1280+2*Ex,132+Ey,RGB(0x0A161F,.50f),Clear);
    D.Shade(-Ex,565,1280+2*Ex,155+Ey,Clear,RGB(0x07121C,.64f));
    D.Chevron(37,54,-1,Hot(20,30,169,45)?Gold:Ivory);
    D.Label(56,54,17,TEXT("PERSONAGEM"),Hot(20,30,169,45)?Gold:Ivory,147);
    D.Label(26,113,29,Groups[Section],Gold,265,false,true);
    if (Human)
    {
        D.Box(1162,80,90,36,Glass,18);
        for (int32 I=0;I<2;++I)
        {
            const float X=1162+I*45;
            const bool On=I!=int32(Leonor);
            if (On || Hot(X,80,45,36)) D.Box(X,80,45,36,On?Gold:Glass,18);
            D.Sprite(P.CategoryArt,I?5:6,1,X+11,86,24,24,On?Night:Ivory);
        }
        D.Label(1207,53,16,T.Name,Ivory,105,true,true);
    }
    for (int32 I=0;I<5;++I)
    {
        const float Y=Top+I*36;
        const bool On=I==Section,Over=Hot(25,Y,32,32);
        D.Box(25,Y,32,32,On?Gold:Over?Ivory:RGB(0x10212C,.77f),3);
        D.Sprite(P.CategoryArt,I,1,30,Y+5,22,22,On||Over?Night:Ivory);
        if (Over && !On) D.Label(76,136,14,Groups[I],Ivory,170,false,true);
    }
    const auto Card=[&](float X,float Y,bool On)
    {
        const bool Over=Hot(X,Y,W,H);
        if (On || Over) D.Box(X-1.6f,Y-1.6f,W+3.2f,H+3.2f,On?Gold:Ivory,3);
        D.Box(X,Y,W,H,On ? RGB(0x48545B) : Over ? RGB(0x425966) : RGB(0x1C2C36,.72f),2);
        D.Shade(X,Y,W,H,RGB(0xF5EEE4,.10f),Clear);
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
            D.Box(427,167,143,249,Glass,3);
            D.Label(437,183,12,TEXT("PELE"),Ivory);
            D.Label(437,234,12,TEXT("OLHOS"),Ivory);
            D.Label(437,286,12,TEXT("SOBRANCELHAS"),Ivory,125);
        }
        else
        {
            D.Box(76,167,317,284,Glass,3);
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
            D.Box(Grid,Y,485,67,Hot(Grid,Y,485,67)?RGB(0x233440,.83f):Glass,3);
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
    D.Box(27,624,174,44,Hot(27,624,174,44)?Ivory:Gold,4);
    D.Label(114,646,17,TEXT("Guardar e usar"),Night,159,true);
    D.Label(267,646,16,TEXT("Desfazer"),P.DressHistory.IsEmpty()?Fog:Hot(219,624,96,44)?Gold:Ivory,92,true);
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
