#include "ShadyportFieldInventoryUI.h"
#include "ShadyportCombatKits.h"
#include "ShadyportBlockShop.h"
#include "ShadyportAlpha.h"
#include "ShadyportConnection.h"
#include "ShadyportNametags.h"
#include "ShadyportPlayerState.h"
#include "ShadyportCar.h"
#include "ShadyportStudio.h"
#include "Misc/PackageName.h"
#include "ShadyportText.h"
#include "ShadyportTide.h"
#include "ShadyportKeys.h"
#include "ShadyportDrumCanvas.h"
#include "ShadyportCaldera.h"
#include "ShadyportTradeRules.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportLootReveal.h"
#include "ShadyportShipyard.h"
#include "ShadyportSeats.h"
#include "Engine/Texture2D.h"

namespace ShadyportFieldInventoryUI
{
namespace
{
    using ShadyportHUDCanvas::EHazeIcon;
    using ShadyportHUDCanvas::FClay;
    using ShadyportHUDCanvas::Paint;
    using ShadyportType::EFace;

    constexpr int32 Columns=6, Rows=5, MaxKeys=6;
    constexpr float Gap=5.f;
    // Every cutout fills its room, so a short pistol would come out as wide as a rifle and taller.
    constexpr float PistolSize=.72f;
    constexpr float InventoryItemScale=.80f;
    const auto White=Paint(0xffffff), Gold=Paint(0xffc01a), Pale=Paint(0xa8bdd0), Night=Paint(0x0c1726);
    const auto Lime=Paint(0xb8f25a), Alert=Paint(0xff6b3d), Cyan=Paint(0x4ad8e8);
    const auto Deep=Paint(0x0c1726,.94f);
    // ShadyportFieldGrid::ERarity, worst to best: grey, green, blue, purple, red, gold (closed hotbar fallback).
    const FLinearColor Tints[]={Paint(0xbac9cf),Paint(0x85dcac),Paint(0x80c8ff),Paint(0xdcacff),Paint(0xff6b74),Paint(0xffcd62)};
    const TCHAR* const Levels[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Covert"),TEXT("Legendary")};
    // Rarity colours of inventory study 01, in the same order.
    const uint32 Rarities[]={0xa8bdd0,0xb8f25a,0x4ad8e8,0xa47cff,0xff4f6e,0xffc01a};
    static_assert(UE_ARRAY_COUNT(Tints)==ShadyportFieldGrid::RarityCount && UE_ARRAY_COUNT(Levels)==ShadyportFieldGrid::RarityCount);
    static_assert(UE_ARRAY_COUNT(Rarities)==ShadyportFieldGrid::RarityCount);

    // Inventory study 01 (.runtime/previews/shadyport-inventario-01), approved on 18 December 2026. Every size is
    // in pixels of its 1600x900 screen; the inventory is drawn at 82 % of them, against the left edge.
    namespace Study
    {
        constexpr float Zoom=.82f, Left=22, Pad=14, Head=56, TabH=40, TabGap=10, Foot=54, Space=10;
        constexpr float EquipW=330, GridW=480, Cell=72, CellGap=4, Mount=130, MountGap=8, SubH=45, QuickGap=8;
        constexpr float TipW=262, Top=53, PanelTop=70, PanelH=794;
        // Keys 1 and 2 belong to the weapon mounts; the Quick row shows keys 3 to 6.
        constexpr int32 QuickFirst=2, QuickCount=MaxKeys-QuickFirst;
        // The pouch under the Quick row: its mount, then three columns of two spaces.
        constexpr float PouchCell=54;
        constexpr int32 PouchColumns=ShadyportFieldGrid::PouchCapacity/2;
    }

    struct FArea
    {
        float X=0,Y=0,W=0,H=0;
        float CX() const { return X+.5f*W; }
        float CY() const { return Y+.5f*H; }
        bool Contains(FVector2D P) const { return P.X>=X && P.Y>=Y && P.X<X+W && P.Y<Y+H; }
    };

    const FItem* Find(const TArray<FItem>& Items,int32 Id)
    {
        return Id ? Items.FindByPredicate([Id](const FItem& I){return I.Id==Id;}) : nullptr;
    }

    const FItem* Visible(const FView& V,int32 Id)
    {
        if (const auto* Item=Find(V.Pack,Id)) return Item;
        if (const auto* Item=Find(V.Equipment,Id)) return Item;
        if (const auto* Item=Find(V.Pouch,Id)) return Item;
        if (V.Mode!=EMode::Player)
            if (const auto* Item=Find(V.External,Id)) return Item;
        return Find(V.Hotbar,Id);
    }

    const FItem* AtSlot(const TArray<FItem>& Items,int32 Index)
    {
        return Items.FindByPredicate([Index](const FItem& I){return I.Id && I.Cell==Index;});
    }

    const FItem* AtPouchCell(const TArray<FItem>& Items,int32 Index)
    {
        return Items.FindByPredicate([Index](const FItem& I){return I.Id && Index>=I.Cell && Index<I.Cell+I.Width*I.Height;});
    }

    const FItem* AtCell(const TArray<FItem>& Items,int32 Index)
    {
        return Items.FindByPredicate([Index](const FItem& I)
        {
            const int32 X=Index%Columns-I.Cell%Columns, Y=Index/Columns-I.Cell/Columns;
            return I.Id && X>=0 && X<I.Width && Y>=0 && Y<I.Height;
        });
    }

    // Adjacent cells share half the gutter. A large item has no dead seams between cells.
    int32 CellUnder(const FArea& Area,FVector2D Point,float G)
    {
        if (!Area.Contains(Point)) return INDEX_NONE;
        const int32 X=FMath::Clamp(int32((Point.X-Area.X+.5f*G)*Columns/(Area.W+G)),0,Columns-1);
        const int32 Y=FMath::Clamp(int32((Point.Y-Area.Y+.5f*G)*Rows/(Area.H+G)),0,Rows-1);
        return X+Y*Columns;
    }

    FArea CellArea(const FArea& Area,int32 Index,float G,int32 W=1,int32 H=1)
    {
        const float DX=(Area.W+G)/Columns,DY=(Area.H+G)/Rows;
        return {Area.X+(Index%Columns)*DX,Area.Y+(Index/Columns)*DY,DX*W-G,DY*H-G};
    }

    // One pixel of the 1600x900 reference screen on this canvas.
    float ClosedUnit(float Width,float Height) { return FMath::Min(Width/1600.f,Height/900.f); }

    FString Caps(const FString& Text) { return ShadyportText::Show(Text).ToUpper(); }

    // Rough width of a Barlow Condensed caption, to place right-aligned key captions.
    float Measure(const FString& Text,float Pixels) { return ShadyportText::Show(Text).Len()*Pixels*.6f; }

    FString Thousands(int32 Value)
    {
        FString Digits=FString::FromInt(FMath::Abs(Value));
        for (int32 I=Digits.Len()-3;I>0;I-=3) Digits.InsertAt(I,TEXT(','));
        return Value<0 ? TEXT("-")+Digits : Digits;
    }

    struct FLayout
    {
        // S: canvas units per study pixel. G: gutter between cells.
        float S=1, G=Gap, FootY=0, QuickY=0, PouchY=0;
        FArea Pack,External,Equipment,PackGrid,ExternalGrid,Tabs,Mounts[4],Keys[MaxKeys],Actions[2],Pouch,Spaces[ShadyportFieldGrid::PouchCapacity];

        FLayout(const FView& V,float Width,float Height)
        {
            if (V.Mode==EMode::Closed)
            {
                // The approved bar (hotbar study 01), measured on a 1600x900 screen: every slot is drawn,
                // the locked ones dimmed, then a divider and the backpack on the right.
                const float U=ClosedUnit(Width,Height);
                float Right=Width-(32+52+14+2+12)*U;
                for (int32 I=MaxKeys-1;I>=0;--I)
                {
                    const float Span=(I<2 ? 122.f : 52.f)*U;
                    Keys[I]={Right-Span,Height-(22+18+6+52)*U,Span,52*U};
                    Right-=Span+6*U;
                }
                return;
            }

            // Equipment, backpack and the open container, side by side from the left edge. With only the
            // backpack open there is no container panel, so the street stays in view on the right.
            using namespace Study;
            const bool Personal=V.Mode==EMode::Player;
            const float U=ClosedUnit(Width,Height);
            S=U*Zoom;
            G=CellGap*S;
            const float GridSide=Columns*Cell+(Columns-1)*CellGap, GridTall=Rows*Cell+(Rows-1)*CellGap;
            const float Inner=EquipW-2*Pad, QuickSide=(Inner-(QuickCount-1)*QuickGap)/QuickCount;
            // The study's panels run from 70 to 864 px of its screen, under a 53 px shift: nearly the full height.
            const float H=PanelH*S;
            const float X=Left*U, Y=(Top+PanelTop*Zoom)*U;
            FootY=Y+H-Foot*S;

            Equipment={X,Y,EquipW*S,H};
            Pack={X+(EquipW+Space)*S,Y,GridW*S,H};
            PackGrid={Pack.X+Pad*S,Y+Head*S,GridSide*S,GridTall*S};
            if (!Personal)
            {
                External={Pack.X+(GridW+Space)*S,Y,GridW*S,H};
                Tabs={External.X+Pad*S,Y+Head*S,GridSide*S,TabH*S};
                ExternalGrid={External.X+Pad*S,Tabs.Y+(TabH+TabGap)*S,GridSide*S,GridTall*S};
                const float Take=(26+9)*S+Measure(Caps(TEXT("Take all")),16*S);
                Actions[0]={External.X+External.W-Pad*S-Take,FootY,Take,Foot*S};
            }
            Actions[1]={X+Pad*S,FootY,(26+9)*S+Measure(Caps(TEXT("Close")),16*S),Foot*S};

            const float MX=X+Pad*S, MY=Y+Head*S, Half=(Inner-MountGap)*.5f;
            Mounts[0]={MX,MY,Inner*S,Mount*S};
            Mounts[1]={MX,MY+(Mount+MountGap)*S,Inner*S,Mount*S};
            Mounts[2]={MX,MY+2*(Mount+MountGap)*S,Half*S,Mount*S};
            Mounts[3]={MX+(Half+MountGap)*S,Mounts[2].Y,Half*S,Mount*S};
            QuickY=Mounts[2].Y+Mount*S;
            for (int32 I=QuickFirst;I<MaxKeys;++I)
                Keys[I]={MX+(I-QuickFirst)*(QuickSide+QuickGap)*S,QuickY+SubH*S,QuickSide*S,QuickSide*S};
            // Each rarity opens one more column, from left to right.
            PouchY=QuickY+(SubH+QuickSide)*S;
            const float Wide=PouchColumns*PouchCell+(PouchColumns-1)*CellGap, Tall=2*PouchCell+CellGap;
            Pouch={MX,PouchY+SubH*S,(Inner-Wide-MountGap)*S,Tall*S};
            for (int32 I=0;I<ShadyportFieldGrid::PouchCapacity;++I)
                Spaces[I]={MX+(Inner-Wide+(I/2)*(PouchCell+CellGap))*S,Pouch.Y+(I%2)*(PouchCell+CellGap)*S,PouchCell*S,PouchCell*S};
        }

        // Mounts[3] is the backpack worn, which is not an equipment slot.
        FArea PouchArea(int32 Cell,const FItem& I) const
        {
            const bool Pair=I.Width*I.Height==2;
            FArea A=Spaces[Pair ? Cell/2*2 : Cell];
            if (Pair) A.H=Pouch.H;
            return A;
        }

        const FArea& Slot(int32 Cell) const
        {
            return Cell==ShadyportFieldGrid::PouchMount ? Pouch : Mounts[FMath::Clamp(Cell,0,2)];
        }

        FHit Locate(const FView& V,FVector2D Point) const
        {
            for (int32 I=0;I<V.SlotCount;++I)
                if (Keys[I].Contains(Point))
                {
                    const auto* P=AtSlot(V.Hotbar,I);
                    return {EZone::Hotbar,I,P ? P->Id : 0};
                }
            if (V.Mode==EMode::Closed) return {};
            for (int32 I=0;I<2;++I)
                if (Actions[I].Contains(Point)) return {EZone::Action,I,0};
            for (int32 I=0;I<V.PouchSpaces && I<ShadyportFieldGrid::PouchCapacity;++I)
                if (Spaces[I].Contains(Point))
                {
                    const auto* P=AtPouchCell(V.Pouch,I);
                    return {EZone::Pouch,I,P ? P->Id : 0};
                }
            for (int32 I=0;I<=ShadyportFieldGrid::PouchMount;++I)
                if (Slot(I).Contains(Point))
                {
                    const auto* P=AtSlot(V.Equipment,I);
                    return {EZone::Equipment,I,P ? P->Id : 0};
                }
            const bool InPack=PackGrid.Contains(Point);
            if (!InPack && !ExternalGrid.Contains(Point))
            {
                if (Equipment.Contains(Point) || Pack.Contains(Point) || External.Contains(Point)) return {};
                return {EZone::Ground,INDEX_NONE,0};
            }
            const int32 Index=CellUnder(InPack ? PackGrid : ExternalGrid,Point,G);
            if (Index==INDEX_NONE || (!InPack && V.Mode==EMode::Vehicle && V.SourceName==TEXT("Underseat storage") && Index>=Columns)) return {};
            if (!InPack && !(V.ExternalMask & (1u<<Index))) return {};
            const auto* P=AtCell(InPack ? V.Pack : V.External,Index);
            return {InPack ? EZone::Pack : EZone::External,Index,P ? P->Id : 0};
        }

        // Where an item is drawn, for its information panel.
        FArea Place(const FView& V,const FItem& I) const
        {
            if (Find(V.Pack,I.Id)) return CellArea(PackGrid,I.Cell,G,I.Width,I.Height);
            if (V.Mode!=EMode::Player && Find(V.External,I.Id)) return CellArea(ExternalGrid,I.Cell,G,I.Width,I.Height);
            if (Find(V.Equipment,I.Id)) return Slot(I.Cell);
            if (Find(V.Pouch,I.Id)) return PouchArea(FMath::Clamp(I.Cell,0,ShadyportFieldGrid::PouchCapacity-1),I);
            return Keys[FMath::Clamp(I.Cell,0,MaxKeys-1)];
        }
    };

    void Fill(const FClay& B,const FArea& A,FLinearColor C,float Radius=7)
    {
        B.Panel(A.X,A.Y,A.W,A.H,C,Radius);
    }

    void Frame(const FClay& B,const FArea& A,FLinearColor Edge,FLinearColor Face,float Thickness=1,float Radius=7)
    {
        Fill(B,A,Edge,Radius);
        B.Panel(A.X+Thickness,A.Y+Thickness,A.W-2*Thickness,A.H-2*Thickness,Face,Radius-Thickness);
    }

    // Stroke only, following the same rounded corners as Panel, so a translucent face stays clean. Drawn as a band of
    // triangles: canvas lines ignore the colour's opacity, and the study's edges are faint.
    void Outline(const FClay& B,const FArea& A,FLinearColor C,float Thickness=2,float Radius=7)
    {
        if (A.W<=Thickness*2 || A.H<=Thickness*2 || Thickness<=0) return;
        const auto Ring=[&](float Inset)
        {
            const float X=A.X+Inset,Y=A.Y+Inset,W=A.W-2*Inset,H=A.H-2*Inset;
            const float R=FMath::Min3(FMath::Max(Radius-Inset,0.f),W*.5f,H*.5f);
            const FVector2D Centers[]={{X+W-R,Y+R},{X+W-R,Y+H-R},{X+R,Y+H-R},{X+R,Y+R}};
            constexpr int32 Steps=5;
            TArray<FVector2D,TInlineAllocator<4*(Steps+1)>> Points;
            for (int32 Corner=0;Corner<4;++Corner)
                for (int32 Step=0;Step<=Steps;++Step)
                {
                    const float Angle=(Corner-1+float(Step)/Steps)*(UE_PI*.5f);
                    Points.Add((Centers[Corner]+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*R)*B.Scale);
                }
            return Points;
        };
        const auto Outer=Ring(0), Inner=Ring(Thickness);
        const int32 N=Outer.Num();
        FCanvasTriangleItem Band(Outer[0],Outer[1],Inner[0],GWhiteTexture);
        Band.TriangleList.SetNum(2*N);
        Band.BlendMode=SE_BLEND_Translucent;
        for (int32 I=0;I<N;++I)
        {
            const int32 J=(I+1)%N;
            FCanvasUVTri& First=Band.TriangleList[2*I];
            First.V0_Pos=Outer[I]; First.V1_Pos=Outer[J]; First.V2_Pos=Inner[I];
            FCanvasUVTri& Second=Band.TriangleList[2*I+1];
            Second.V0_Pos=Outer[J]; Second.V1_Pos=Inner[J]; Second.V2_Pos=Inner[I];
            for (FCanvasUVTri* Tri : TArray<FCanvasUVTri*,TInlineAllocator<2>>{&First,&Second})
            {
                Tri->V0_UV=Tri->V1_UV=Tri->V2_UV=FVector2D::ZeroVector;
                Tri->V0_Color=Tri->V1_Color=Tri->V2_Color=C;
            }
        }
        B.Canvas.DrawItem(Band);
    }

    // Rounded box whose colour runs from Top to Bottom. The fan vertices take the colour of their height, so the
    // vertical gradient is exact inside each triangle.
    void FadePanel(const FClay& B,const FArea& A,FLinearColor Top,FLinearColor Bottom,float Radius)
    {
        if (A.W<=0.f || A.H<=0.f) return;
        const float R=FMath::Min3(Radius,A.W*.5f,A.H*.5f);
        const FVector2D Centers[]={{A.X+A.W-R,A.Y+R},{A.X+A.W-R,A.Y+A.H-R},{A.X+R,A.Y+A.H-R},{A.X+R,A.Y+R}};
        constexpr int32 Steps=4, Sides=4*(Steps+1);
        FVector2D Points[Sides];
        for (int32 Corner=0;Corner<4;++Corner)
            for (int32 Step=0;Step<=Steps;++Step)
            {
                const float Angle=(Corner-1+float(Step)/Steps)*(UE_PI*.5f);
                Points[Corner*(Steps+1)+Step]=Centers[Corner]+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*R;
            }
        const auto At=[&](const FVector2D& P){ return Top+(Bottom-Top)*FMath::Clamp((P.Y-A.Y)/A.H,0.f,1.f); };
        const FVector2D Center(A.CX(),A.CY());
        FCanvasTriangleItem Fan(Points[0]*B.Scale,Points[1]*B.Scale,Points[2]*B.Scale,GWhiteTexture);
        Fan.TriangleList.SetNum(Sides);
        Fan.BlendMode=SE_BLEND_Translucent;
        for (int32 I=0;I<Sides;++I)
        {
            FCanvasUVTri& Tri=Fan.TriangleList[I];
            const FVector2D& P=Points[I];
            const FVector2D& Q=Points[(I+1)%Sides];
            Tri.V0_Pos=Center*B.Scale; Tri.V1_Pos=P*B.Scale; Tri.V2_Pos=Q*B.Scale;
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=At(Center); Tri.V1_Color=At(P); Tri.V2_Color=At(Q);
        }
        B.Canvas.DrawItem(Fan);
    }

    // Plain polygon (convex, clockwise) in one colour.
    void Polygon(const FClay& B,TConstArrayView<FVector2D> Points,FLinearColor C)
    {
        if (Points.Num()<3) return;
        FCanvasTriangleItem Fan(Points[0]*B.Scale,Points[1]*B.Scale,Points[2]*B.Scale,GWhiteTexture);
        Fan.TriangleList.SetNum(Points.Num()-2);
        Fan.BlendMode=SE_BLEND_Translucent;
        for (int32 I=0;I<Points.Num()-2;++I)
        {
            FCanvasUVTri& Tri=Fan.TriangleList[I];
            Tri.V0_Pos=Points[0]*B.Scale; Tri.V1_Pos=Points[I+1]*B.Scale; Tri.V2_Pos=Points[I+2]*B.Scale;
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=C;
        }
        B.Canvas.DrawItem(Fan);
    }

    // Rectangle whose colour runs from Left to Right.
    void Sweep(const FClay& B,const FArea& A,FLinearColor Left,FLinearColor Right)
    {
        const FVector2D P[]={{A.X,A.Y},{A.X+A.W,A.Y},{A.X+A.W,A.Y+A.H},{A.X,A.Y+A.H}};
        const FLinearColor C[]={Left,Right,Right,Left};
        FCanvasTriangleItem Quad(P[0]*B.Scale,P[1]*B.Scale,P[2]*B.Scale,GWhiteTexture);
        Quad.TriangleList.SetNum(2);
        Quad.BlendMode=SE_BLEND_Translucent;
        const int32 Order[2][3]={{0,1,2},{0,2,3}};
        for (int32 T=0;T<2;++T)
        {
            FCanvasUVTri& Tri=Quad.TriangleList[T];
            Tri.V0_Pos=P[Order[T][0]]*B.Scale; Tri.V1_Pos=P[Order[T][1]]*B.Scale; Tri.V2_Pos=P[Order[T][2]]*B.Scale;
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=C[Order[T][0]]; Tri.V1_Color=C[Order[T][1]]; Tri.V2_Color=C[Order[T][2]];
        }
        B.Canvas.DrawItem(Quad);
    }

    int32 Rank(const FItem& I) { return FMath::Min(int32(I.Rarity),int32(ShadyportFieldGrid::Legendary)); }
    FLinearColor Shade(const FItem& I,float Alpha=1) { return Paint(Rarities[Rank(I)],Alpha); }

    // Draws a texture fitted into an area, keeping its proportions.
    void Fit(const FClay& B,UTexture2D* Texture,const FArea& A,FLinearColor Tint)
    {
        if (!Texture || Texture->GetSizeX()<=0 || Texture->GetSizeY()<=0) return;
        const float Scale=FMath::Min(A.W/Texture->GetSizeX(),A.H/Texture->GetSizeY());
        const float W=Scale*Texture->GetSizeX(),H=Scale*Texture->GetSizeY();
        B.HUD.DrawTexture(Texture,(A.CX()-W*.5f)*B.Scale,(A.CY()-H*.5f)*B.Scale,W*B.Scale,H*B.Scale,0,0,1,1,Tint,BLEND_Translucent);
    }

    // Fits the painted silhouette, leaving the V3 shadow outside its original bounds.
    FArea WeaponRoom(const UTexture2D& Texture,const FArea& A)
    {
        const float Aspect=float(Texture.GetSizeY())/FMath::Max(1,Texture.GetSizeX());
        const float Width=FMath::Min(A.W/.83f,A.H/FMath::Max(.1f,Aspect-.17f));
        const float Height=Width*Aspect;
        return {A.CX()-Width*.5f,A.CY()-Height*.5f+Width*.016f,Width,Height};
    }

    void FitWeapon(const FClay& B,UTexture2D* Texture,const FArea& A,FLinearColor Tint)
    {
        if (Texture && Texture->GetSizeX()>0) Fit(B,Texture,WeaponRoom(*Texture,A),Tint);
    }

    // Rectangle, plain or with a picture, turned around Pivot and cut at the edges of Clip. Crop cuts it before the
    // turn. The canvas has no clipping of its own. Tones are the corners from the top left, clockwise.
    void Cut(const FClay& B,UTexture2D* Texture,const FArea& A,const FArea& Crop,float Degrees,FVector2D Pivot,
        const FArea& Clip,const FLinearColor (&Tones)[4])
    {
        const FTexture* Skin=GWhiteTexture;
        if (Texture) Skin=Texture->GetResource();
        const float X0=FMath::Max(A.X,Crop.X),Y0=FMath::Max(A.Y,Crop.Y);
        const float X1=FMath::Min(A.X+A.W,Crop.X+Crop.W),Y1=FMath::Min(A.Y+A.H,Crop.Y+Crop.H);
        if (!Skin || X1<=X0 || Y1<=Y0) return;
        struct FCorner { FVector2D P,UV; FLinearColor C; };
        using FShape=TArray<FCorner,TInlineAllocator<12>>;
        FShape Shape;
        const FVector2D Corners[]={FVector2D(X0,Y0),FVector2D(X1,Y0),FVector2D(X1,Y1),FVector2D(X0,Y1)};
        for (int32 I=0;I<4;++I)
            Shape.Add({Pivot+(Corners[I]-Pivot).GetRotated(Degrees),
                FVector2D((Corners[I].X-A.X)/A.W,(Corners[I].Y-A.Y)/A.H),Tones[I]});
        const double Edges[]={Clip.X,Clip.Y,Clip.X+Clip.W,Clip.Y+Clip.H};
        for (int32 Side=0;Side<4;++Side)
        {
            const auto Inside=[&](const FCorner& Corner)
            {
                const double At=Side%2 ? Corner.P.Y : Corner.P.X;
                return Side<2 ? At-Edges[Side] : Edges[Side]-At;
            };
            FShape Kept;
            for (int32 I=0;I<Shape.Num();++I)
            {
                const auto& From=Shape[I];
                const auto& To=Shape[(I+1)%Shape.Num()];
                const double Here=Inside(From),There=Inside(To);
                if (Here>=0) Kept.Add(From);
                if ((Here>=0)==(There>=0)) continue;
                const double T=Here/(Here-There);
                Kept.Add({From.P+(To.P-From.P)*T,From.UV+(To.UV-From.UV)*T,From.C+(To.C-From.C)*float(T)});
            }
            Shape=MoveTemp(Kept);
        }
        if (Shape.Num()<3) return;
        FCanvasTriangleItem Fan(Shape[0].P*B.Scale,Shape[1].P*B.Scale,Shape[2].P*B.Scale,Skin);
        Fan.TriangleList.SetNum(Shape.Num()-2);
        Fan.BlendMode=SE_BLEND_Translucent;
        for (int32 I=0;I<Shape.Num()-2;++I)
        {
            FCanvasUVTri& Tri=Fan.TriangleList[I];
            Tri.V0_Pos=Shape[0].P*B.Scale; Tri.V1_Pos=Shape[I+1].P*B.Scale; Tri.V2_Pos=Shape[I+2].P*B.Scale;
            Tri.V0_UV=Shape[0].UV; Tri.V1_UV=Shape[I+1].UV; Tri.V2_UV=Shape[I+2].UV;
            Tri.V0_Color=Shape[0].C; Tri.V1_Color=Shape[I+1].C; Tri.V2_Color=Shape[I+2].C;
        }
        B.Canvas.DrawItem(Fan);
    }

    void Art(const FClay& B,const FItem& I,const FArea& A,bool bLetters=true)
    {
        if (I.bMissionCase && !I.Icon && B.HazeIcon(EHazeIcon::Luggage,A.CX(),A.CY(),FMath::Min(A.W,A.H))) return;
        if (I.Icon && I.Icon->GetSizeX()>0 && I.Icon->GetSizeY()>0)
        {
            Fit(B,I.Icon,A,FLinearColor::White);
            return;
        }

        if (I.UtilityIndex!=INDEX_NONE) return;

        // Stable fallback for an item whose texture is not available yet.
        const float R=FMath::Min(A.W,A.H)*.31f;
        const auto Tint=Tints[Rank(I)];
        B.Shape(A.CX(),A.CY(),R,true,Tint.CopyWithNewOpacity(.24f));
        if (bLetters) B.Label(I.Name.Left(2).ToUpper(),A.CX(),A.CY(),FMath::Min(25.f,R),Tint,A.W*.8f,true);
    }

    // While recharging: the slot darkens from the top as the wait runs out and shows the seconds left.
    void Cooldown(const FClay& B,const FArea& A,const FItem& Item)
    {
        const float Wait=Item.Wait;
        const float Share=FMath::Clamp(Wait/Item.WaitDuration,0.f,1.f);
        B.Panel(A.X+2,A.Y+2,A.W-4,(A.H-4)*Share,Paint(0x0c1726,.70f),3);
        B.Label(FString::Printf(TEXT("%d s"),FMath::CeilToInt32(Wait)),A.CX(),A.CY()-4,17,ShadyportHUDCanvas::Sand,A.W-6,true);
    }

    // White silhouettes from Tools/build_hotbar_ghosts.py. The one after the last slot is the backpack.
    UTexture2D* Ghost(int32 Slot)
    {
        static const TCHAR* const Names[]={TEXT("Rifle"),TEXT("Pistol"),nullptr,nullptr,TEXT("Frag"),TEXT("Medkit"),TEXT("Bag")};
        static_assert(UE_ARRAY_COUNT(Names)==MaxKeys+1);
        static TWeakObjectPtr<UTexture2D> Loaded[MaxKeys+1];
        if (Slot<0 || Slot>MaxKeys || !Names[Slot]) return nullptr;
        // A missing file is looked for once: asking again every frame stalls the loading of everything else.
        static bool Missing[MaxKeys+1]={};
        if (!Loaded[Slot].IsValid() && !Missing[Slot])
        {
            const FString Asset=FString::Printf(TEXT("T_Hotbar_Ghost_%s"),Names[Slot]);
            for (const TCHAR* Folder:{TEXT("V3Adaptive/"),TEXT("")})
            {
                const FString Package=FString::Printf(TEXT("/Game/Shadyport/Art/HUD/Hotbar/%s%s"),Folder,*Asset);
                if (!FPackageName::DoesPackageExist(Package)) continue;
                Loaded[Slot]=LoadObject<UTexture2D>(nullptr,*(Package+TEXT(".")+Asset),nullptr,LOAD_NoWarn|LOAD_Quiet);
                break;
            }
            Missing[Slot]=!Loaded[Slot].IsValid();
        }
        return Loaded[Slot].Get();
    }

    // Closed hotbar, approved study 01 (.runtime/previews/shadyport-hotbar-02): neutral translucent boxes, the item
    // in hand outlined in lime with its rounds in the corner, the key under each slot and the backpack after a divider.
    // Empty dedicated slots show the silhouette of what they take (rifle, pistol, grenade, medkit); free slots an X.
    void DrawClosedBar(const FClay& B,const FView& V,const FLayout& L)
    {
        const float U=L.Keys[0].H/52.f;
        const auto BarAccent=Paint(0xc9e35b);
        const auto Box=[&](const FArea& A,FLinearColor C){ B.Panel(A.X,A.Y,A.W,A.H,C,3*U); };
        const auto Key=[&](float CX,float Top,const FString& Name,FLinearColor C,float Alpha)
        {
            const float W=FMath::Max(18.f,8.f+7.f*ShadyportText::Show(Name).Len())*U;
            const FArea A{CX-W*.5f,Top,W,18*U};
            Box(A,Paint(0xffffff,.36f*Alpha));
            B.Panel(A.X+U,A.Y+U,A.W-2*U,A.H-2*U,Paint(0x0c1726,.85f*Alpha),2*U);
            B.Label(Name,A.CX(),A.CY(),12*U,C.CopyWithNewOpacity(Alpha),W-4*U,true);
        };
        const auto WeaponRoom=[](const FArea& A,bool bPistol)
        {
            const float Size=bPistol ? PistolSize : 1.f;
            return FArea{A.CX()-A.W*.42f*Size,A.CY()-A.H*.39f*Size,A.W*.84f*Size,A.H*.78f*Size};
        };
        // The square silhouettes carry their own margin and are already centred and matched in size.
        const auto IconRoom=[&](const FArea& A){ return FArea{A.CX()-20*U,A.CY()-20*U,40*U,40*U}; };
        const auto Slot=[&](const FArea& A,const FItem* I,int32 N,bool Open)
        {
            const bool Active=I && V.ActiveSlot==N;
            const bool Consuming=I && I->UseProgress>=0.f;
            // Keep selection separate from the rarity tint.
            Box(A,Paint(0x171514,I ? .50f : .40f));
            if (I) FadePanel(B,A,Shade(*I,0.f),Shade(*I,.20f),3*U);
            if (Consuming)
            {
                const float FillH=FMath::Clamp(I->UseProgress,0.f,1.f)*A.H;
                if (FillH>0.f) B.Panel(A.X,A.Y+A.H-FillH,A.W,FillH,Shade(*I,.62f),3*U);
            }
            if (Consuming) Outline(B,A,Shade(*I,1.f),2*U,3*U);
            else if (Active) Outline(B,A,BarAccent,2*U,3*U);
            if (I)
            {
                const bool Weapon=I->Ammo.Capacity>0 || N==-1 && I->Cutout;
                const float Alpha=Active || Consuming ? 1.f : I->Cutout ? .90f : .55f;
                if (I->Cutout)
                    FitWeapon(B,I->Cutout,WeaponRoom(A,I->bPistol),FLinearColor(1,1,1,Alpha));
                else
                    Art(B,*I,{A.CX()-A.W*.37f,A.CY()-A.H*.37f,A.W*.74f,A.H*.74f});
                if (Weapon && Active)
                {
                    const auto& Ammo=I->Ammo;
                    const auto Color=Ammo.Reload>=0 ? Paint(0xa8bdd0) : Ammo.Low() ? Paint(0xff6b3d) : White;
                    B.DrawLabel(FString::Printf(TEXT("%d|%d"),Ammo.Loaded,Ammo.Behind()),A.X+A.W-5*U,A.Y+A.H-11*U,13.5f*U,Color,
                        A.W-10*U,2,EFace::Label,0,Paint(0x000000,.85f));
                }
                if (Consuming)
                {
                    const float Secs=FMath::CeilToFloat(FMath::Max(0.f,I->UseRemaining)*10.f)/10.f;
                    B.DrawLabel(FString::Printf(TEXT("%.1fs"),Secs),A.CX(),A.Y+9*U,12.5f*U,White,
                        A.W-4*U,1,EFace::Label,0,Paint(0x000000,.90f));
                }
                if (I->Wait>0) Cooldown(B,A,*I);
                if (I->Count>1)
                    B.DrawLabel(FString::Printf(TEXT("×%d"),I->Count),A.X+A.W-5*U,A.Y+A.H-11*U,13.5f*U,White,
                        A.W-10*U,2,EFace::Label,0,Paint(0x000000,.85f));
            }
            else if (UTexture2D* Silhouette=N>=0 ? Ghost(N) : nullptr)
            {
                const float Alpha=Open ? .28f : .15f;
                const FArea Room=N<2 ? WeaponRoom(A,N==1) : IconRoom(A);
                Fit(B,Silhouette,Room,FLinearColor(1,1,1,Alpha));
            }
            else if (N>=0)
            {
                const auto C=Paint(0xffffff,Open ? .42f : .22f);
                B.Line(A.CX()-5*U,A.CY()-5*U,A.CX()+5*U,A.CY()+5*U,C,1.7f*U);
                B.Line(A.CX()+5*U,A.CY()-5*U,A.CX()-5*U,A.CY()+5*U,C,1.7f*U);
            }
            if (N>=0) Key(A.CX(),A.Y+A.H+6*U,ShadyportKeys::Name(ShadyportKeys::Slot(N)),
                Consuming ? Shade(*I,1.f) : Active ? BarAccent : White,Open ? 1.f : .45f);
        };

        // A weapon picked up with both weapon slots full waits to the left of the bar.
        float LeftEdge=L.Keys[0].X;
        if (V.Unbound.Id)
        {
            LeftEdge-=128*U;
            Slot({LeftEdge,L.Keys[0].Y,122*U,52*U},&V.Unbound,-1,true);
        }
        // A consumable used directly from the backpack or pouch shows its progress in a temporary slot to the left.
        if (V.UnboundUse.UseProgress>=0.f)
        {
            const FArea Temp{LeftEdge-58*U,L.Keys[0].Y,52*U,52*U};
            Slot(Temp,&V.UnboundUse,-1,true);
            Key(Temp.CX(),Temp.Y+Temp.H+6*U,ShadyportKeys::Name(EShadyportAction::Inventory),Shade(V.UnboundUse,1.f),1.f);
        }
        for (int32 N=0;N<MaxKeys;++N) Slot(L.Keys[N],N<V.SlotCount ? AtSlot(V.Hotbar,N) : nullptr,N,N<V.SlotCount);
        const auto& Last=L.Keys[MaxKeys-1];
        const float Divider=Last.X+Last.W+12*U;
        B.Panel(Divider,Last.Y,2*U,52*U,Paint(0xffffff,.70f),U);
        const FArea Bag{Divider+16*U,Last.Y,52*U,52*U};
        Box(Bag,Paint(0x3a3438,.65f));
        if (UTexture2D* Picture=Ghost(MaxKeys)) Fit(B,Picture,IconRoom(Bag),White);
        const float Total=Columns*Rows,Share=FMath::Clamp(V.UsedCells/Total,0.f,1.f);
        B.Panel(Bag.X+15*U,Bag.Y+Bag.H-7*U,22*U,3*U,Paint(0xffffff,.25f),1.5f*U);
        if (Share>0) B.Panel(Bag.X+15*U,Bag.Y+Bag.H-7*U,22*U*Share,3*U,Share>=1 ? Paint(0xff6b3d) : White,1.5f*U);
        if (V.ReturnProgress>=0)
        {
            const FItem* Bound=Find(V.Hotbar,V.ReturnedItem.Id);
            const FArea& A=Bound ? L.Keys[Bound->Cell] : Bag;
            const float T=V.ReturnProgress;
            const float Lift=FMath::Sin(PI*FMath::Pow(T,.65f));
            const float Size=(26+10*Lift)*U;
            const float Y=A.CY()-Lift*62*U;
            const float Alpha=FMath::Min(1.f,(1-T)*4);
            const auto Signal=Paint(0xff6b3d,Alpha);
            if (Bound) Outline(B,A,Signal,2*U,3*U);
            const float X=A.CX()+FMath::Sin(4*PI*T)*(1-T)*4*U;
            const FArea Badge{X-Size*.5f,Y-Size*.5f,Size,Size};
            Box(Badge,Paint(0x171514,.88f*Alpha));
            if (V.ReturnedItem.Icon) Fit(B,V.ReturnedItem.Icon,Badge,White.CopyWithNewOpacity(Alpha));
            B.Label(TEXT("×"),Badge.X+Size,Badge.Y+4*U,21*U,Signal,22*U,true);
        }

        Key(Bag.CX(),Bag.Y+Bag.H+6*U,ShadyportKeys::Name(EShadyportAction::Inventory),White,1.f);
    }

    // ---------- Open inventory: inventory study 01 ----------

    // The translucent veil behind each panel (Light), with its fine inner edge.
    void Veil(const FClay& B,const FLayout& L,const FArea& A)
    {
        FadePanel(B,A,Paint(0x0c1726,.70f),Paint(0x060d18,.80f),5*L.S);
        Outline(B,A,Paint(0xffffff,.07f),1,5*L.S);
    }

    // Shade over the street behind the panels, darkest at the left edge.
    void Backdrop(const FClay& B,float Width,float Height)
    {
        const auto Ink=[](float Alpha){ return Paint(0x060d18,Alpha); };
        Sweep(B,{0,0,Width*.40f,Height},Ink(.45f),Ink(.40f));
        Sweep(B,{Width*.40f,0,Width*.42f,Height},Ink(.40f),Ink(.20f));
        Sweep(B,{Width*.82f,0,Width*.18f,Height},Ink(.20f),Ink(0));
    }

    // Panel heading: the title in capitals and, on the right, the value in credits.
    void Heading(const FClay& B,const FLayout& L,const FArea& A,const FString& Title,int32 Value,bool bValue,bool bHelp,
        FVector2D Cursor=FVector2D(-1,-1))
    {
        const float S=L.S, MidY=A.Y+28*S;
        B.DrawLabel(Caps(Title),A.X+Study::Pad*S,MidY,22*S,White,A.W*.62f,0,EFace::Title,0,Paint(0x060d18,.5f));
        if (!bValue) return;
        float Right=A.X+A.W-Study::Pad*S;
        if (bHelp)
        {
            const FArea Ring{Right-19*S,MidY-9.5f*S,19*S,19*S};
            const bool bAsk=Ring.Contains(Cursor);
            Outline(B,Ring,bAsk ? Gold : Paint(0xa8bdd0,.6f),1.2f*S,9.5f*S);
            B.Label(TEXT("?"),Ring.CX(),Ring.CY(),13*S,bAsk ? Gold : Pale,0,true);
            if (bAsk)
            {
                // The study's help mark: what this figure means.
                const FString Text=ShadyportText::Show(TEXT("Value at the dock"));
                const float W=Measure(Text,14*S)+20*S;
                const FArea Tip{Ring.X+Ring.W-W,Ring.Y+Ring.H+6*S,W,26*S};
                B.Panel(Tip.X,Tip.Y,Tip.W,Tip.H,Paint(0x060d18,.92f),4*S);
                Outline(B,Tip,Paint(0xffffff,.14f),1,4*S);
                B.DrawLabel(Text,Tip.CX(),Tip.CY(),14*S,White,Tip.W,1,EFace::Label,20);
            }
            Right-=25*S;
        }
        B.DrawLabel(TEXT("cr"),Right,MidY,19*S,Pale,0,2,EFace::Label,0);
        B.DrawLabel(Thousands(Value),Right-25*S,MidY,19*S,White,0,2,EFace::Label,0);
    }

    // A key cap and its caption in a panel footer. Returns the caption's right edge.
    float KeyCap(const FClay& B,const FLayout& L,float X,const FString& Key,const FString& Caption,bool bHover)
    {
        const float S=L.S, MidY=L.FootY+Study::Foot*.5f*S;
        const FArea Cap{X,MidY-13*S,FMath::Max(26.f,10.f+Measure(Key,15)*1.f)*S,26*S};
        B.Panel(Cap.X,Cap.Y+2*S,Cap.W,Cap.H,Paint(0x000000,.25f),4*S);
        Frame(B,Cap,Paint(0xffffff,.33f),Paint(0x060d18,.62f),1.5f*S,4*S);
        B.Label(Key,Cap.CX(),Cap.CY(),15*S,White,Cap.W-4*S,true);
        const auto C=bHover ? Gold : White;
        B.DrawLabel(Caps(Caption),Cap.X+Cap.W+9*S,MidY,16*S,C,0,0,EFace::Label,60);
        return Cap.X+Cap.W+9*S+Measure(Caps(Caption),16*S);
    }

    // Item tile: the rarity colour rises from the bottom edge, the picture in the middle and the rounds (or the vest's
    // protection, or a count) in the corner.
    void Tile(const FClay& B,const FView& V,const FLayout& L,const FArea& A,const FItem& I,bool bHover,bool bSlot,
        const FString& Key=FString(),const FString& Count=FString())
    {
        const float S=L.S;
        const auto C=Shade(I);
        B.Panel(A.X,A.Y,A.W,A.H,Paint(0x262525,.90f),3*S);
        FadePanel(B,A,C.CopyWithNewOpacity(0),C.CopyWithNewOpacity(.20f),3*S);
        Outline(B,A,C.CopyWithNewOpacity(.22f),1,3*S);
        B.Panel(A.X+1.5f*S,A.Y+A.H-2*S,A.W-3*S,2*S,C.CopyWithNewOpacity(.80f),S);
        const bool Chosen=V.Selected==I.Id;
        if (bHover || Chosen)
        {
            B.Panel(A.X,A.Y,A.W,A.H,Paint(0xffffff,.07f),3*S);
            Outline(B,A,Gold,2*S,3*S);
        }
        const int32 Cells=I.Width*I.Height;
        const float ItemScale=InventoryItemScale+FMath::Min(.20f,Cells>1 ? .05f*Cells : 0.f);
        const float Size=I.bPistol ? PistolSize : (I.Cutout ? 1.f : ItemScale);
        const float WShare=(bSlot ? .82f : .84f)*Size, HShare=(bSlot ? .70f : .80f)*Size;
        const FArea Room{A.CX()-A.W*WShare*.5f,A.CY()-A.H*HShare*.52f,A.W*WShare,A.H*HShare};
        // The reel has just stopped: the picture drops into place, always inside its tile.
        const bool bLocks=I.Arrival>=0 && I.Arrival<ShadyportLootReveal::Lock;
        const auto Drop=[&](UTexture2D* Picture,FArea At,float Angle)
        {
            At.Y+=At.H*float(ShadyportLootReveal::SlipAt(I.Arrival));
            Cut(B,Picture,At,At,Angle,FVector2D(At.CX(),At.CY()),A,
                {FLinearColor::White,FLinearColor::White,FLinearColor::White,FLinearColor::White});
        };
        if (I.Cutout && bLocks) Drop(I.Cutout,WeaponRoom(*I.Cutout,Room),0);
        else if (I.Cutout) FitWeapon(B,I.Cutout,Room,FLinearColor::White);
        else if (I.Icon && I.IconAxis>0.f && A.W>0.f && A.H>0.f)
        {
            const float Angle=I.IconAxis-FMath::RadiansToDegrees(FMath::Atan2(A.H,A.W));
            // Narrow drawings have transparent corners. Fit their rotated silhouette, not the square PNG.
            const float ShortSide=FMath::Min(A.W,A.H);
            const float LongSide=FMath::Max(A.W,A.H);
            const float Fill=I.IconAxis>55.f ? 1.40f : I.IconAxis>45.f ? 1.22f : .91f*ItemScale;
            const float Side=FMath::Min(ShortSide*Fill,LongSide*.94f);
            if (bLocks) Drop(I.Icon,{A.CX()-Side*.5f,A.CY()-Side*.5f,Side,Side},Angle);
            else B.HUD.DrawTexture(I.Icon,(A.CX()-Side*.5f)*B.Scale,(A.CY()-Side*.5f)*B.Scale,
                Side*B.Scale,Side*B.Scale,0,0,1,1,FLinearColor::White,BLEND_Translucent,
                1.f,false,Angle,FVector2D(.5f,.5f));
        }
        else if (I.Icon && bLocks && I.Icon->GetSizeX()>0 && I.Icon->GetSizeY()>0)
        {
            const float Share=FMath::Min(Room.W/I.Icon->GetSizeX(),Room.H/I.Icon->GetSizeY());
            const float W=Share*I.Icon->GetSizeX(),H=Share*I.Icon->GetSizeY();
            Drop(I.Icon,{Room.CX()-W*.5f,Room.CY()-H*.5f,W,H},0);
        }
        else Art(B,I,Room,false);

        const float Right=A.X+A.W-6*S, MidY=A.Y+A.H-4*S-8*S;
        const auto Shadow=Paint(0x060d18,.9f);
        if (!Count.IsEmpty())
            B.DrawLabel(Count,Right,MidY,17*S,White,A.W-10*S,2,EFace::Label,20,Shadow);
        else if (I.Ammo.Capacity>0)
        {
            B.Panel(Right-4*S,MidY-5.5f*S,4*S,11*S,White.CopyWithNewOpacity(.9f),S);
            B.DrawLabel(FString::FromInt(I.Ammo.Loaded),Right-7*S,MidY,17*S,White,A.W-14*S,2,EFace::Label,20,Shadow);
        }
        else if (I.Armor>=0)
        {
            const FArea Track{A.X+A.W*.1f,A.Y+A.H-10*S,A.W*.8f,3*S};
            B.Panel(Track.X,Track.Y,Track.W,Track.H,Paint(0xffffff,.15f),1.5f*S);
            const float Share=FMath::Clamp(I.Armor/100.f,0.f,1.f);
            if (Share>0) B.Panel(Track.X,Track.Y,Track.W*Share,Track.H,Cyan,1.5f*S);
        }
        if (I.Wait>0) Cooldown(B,A,I);
        if ((I.Count>1 || I.bCash) && Count.IsEmpty())
            B.DrawLabel(I.bCash ? Thousands(I.Count) : FString::Printf(TEXT("×%d"),I.Count),Right,MidY,17*S,White,A.W-10*S,2,EFace::Label,20,Shadow);
        if (!Key.IsEmpty())
        {
            const FArea Badge{A.X+5*S,A.Y+5*S,FMath::Max(17.f,8.f+Measure(Key,13))*S,17*S};
            B.Panel(Badge.X,Badge.Y,Badge.W,Badge.H,Paint(0x060d18,.69f),3*S);
            B.Label(Key,Badge.CX(),Badge.CY(),13*S,Pale,Badge.W,true);
        }
        if (const float* Pulse=V.Pulses.Find(I.Id))
        {
            const bool Accepted=*Pulse>0;
            const float Left=FMath::Abs(*Pulse);
            const float Wave=FMath::Sin((1-Left)*PI);
            const auto Signal=Accepted ? Lime : Alert;
            const float Offset=Accepted ? 0.f : 3*S*Left*FMath::Sin((1-Left)*6*PI);
            const float Inset=Accepted ? 3*S*Wave : 0.f;
            const FArea Edge{A.X+Inset+Offset,A.Y+Inset,A.W-2*Inset,A.H-2*Inset};
            B.Panel(A.X,A.Y,A.W,A.H,Signal.CopyWithNewOpacity(.22f*Left),3*S);
            Outline(B,Edge,Signal.CopyWithNewOpacity(FMath::Min(1.f,2*Left)),2*S,3*S);
            if (!Accepted)
            {
                const float X=A.X+A.W-10*S+Offset,Y=A.Y+(11-4*Wave)*S;
                B.Panel(X-9*S,Y-9*S,18*S,18*S,Deep.CopyWithNewOpacity(.9f*Left),4*S);
                B.Label(TEXT("\u00d7"),X,Y,20*S,Alert.CopyWithNewOpacity(FMath::Min(1.f,2*Left)),18*S,true);
            }
        }
        if (V.Dragged==I.Id) B.Panel(A.X,A.Y,A.W,A.H,Paint(0x060d18,.62f),3*S);
        else if (V.Queued.Contains(I.Id))
        {
            B.Panel(A.X,A.Y,A.W,A.H,Paint(0x060d18,.38f),3*S);
            Outline(B,A,Lime,1.5f*S,3*S);
        }
    }

    void EmptyCell(const FClay& B,const FLayout& L,const FArea& A,bool bHover)
    {
        B.Panel(A.X,A.Y,A.W,A.H,Paint(0xffffff,bHover ? .09f : .043f),3*L.S);
        Outline(B,A,Paint(0xffffff,bHover ? .22f : .05f),1,3*L.S);
    }

    // Two colours mixed in sRGB, as in the approved study. Share is how much of First is left.
    FLinearColor Blend(uint32 First,uint32 Second,float Share)
    {
        uint32 Mixed=0;
        for (int32 Shift=0;Shift<24;Shift+=8)
            Mixed|=uint32(FMath::RoundToInt32(FMath::Lerp(float((Second>>Shift)&255),float((First>>Shift)&255),Share)))<<Shift;
        return Paint(Mixed);
    }

    // Price at the foot of a tile, dark all around so it reads over any picture.
    void DrawPrice(const FClay& B,const FArea& A,float S,int32 Price,float Grow,float Rise,float Alpha)
    {
        const FString Text=Thousands(Price);
        const float Y=A.Y+A.H-(5+10*Grow+Rise)*S;
        const auto Dark=Paint(0x060d18,.75f*Alpha);
        for (const float Side:{-1.5f,1.5f})
            B.DrawLabel(Text,A.CX()+Side*S,Y,20*Grow*S,Dark,A.W,1,EFace::Label,0);
        B.DrawLabel(Text,A.CX(),Y,20*Grow*S,White.CopyWithNewOpacity(Alpha),A.W,1,EFace::Label,0,Dark);
    }

    // A closed item: it falls into its cell, spins, and climbs colour by colour to its rarity while its price grows.
    void DrawReel(const FClay& B,const FView& V,const FLayout& L,const FReel& R)
    {
        if (R.Fall<0) return;
        const float S=L.S;
        const auto& Grid=L.ExternalGrid;
        FArea A=CellArea(Grid,R.Cell,L.G,FMath::Clamp<int32>(R.Width,1,Columns-R.Cell%Columns),
            FMath::Clamp<int32>(R.Height,1,Rows-R.Cell/Columns));
        // The bounce is measured on a longer way than the fall, so it shows on the top row too.
        const float Way=A.Y-Grid.Y+A.H+(R.Fall<ShadyportLootReveal::Fall ? 40 : 420)*S;
        A.Y+=Way*float(ShadyportLootReveal::FallAt(R.Fall));
        const float Lean=float(ShadyportLootReveal::LeanAt(R.Fall))*((R.Cell+R.Cell/Columns)%2 ? 1 : -1);
        const FVector2D Middle(A.CX(),A.CY());
        const auto Piece=[&](const FArea& At,FLinearColor C0,FLinearColor C1,FLinearColor C2,FLinearColor C3,UTexture2D* Picture=nullptr)
        {
            Cut(B,Picture,At,A,Lean,Middle,Grid,{C0,C1,C2,C3});
        };
        const bool bCounts=R.Step>=0;
        const uint32 Tone=Rarities[FMath::Clamp(R.Step,0,int32(ShadyportFieldGrid::Legendary))];
        if (bCounts)
        {
            const auto High=Blend(Tone,0x0c1726,.16f),Low=Blend(Tone,0x0c1726,.58f);
            Piece({A.X,A.Y,A.W,A.H*.15f},High,High,High,High);
            Piece({A.X,A.Y+A.H*.15f,A.W,A.H*.85f},High,High,Low,Low);
        }
        else
        {
            const auto Rim=Paint(0x0a1422),Mid=Paint(0x1b2c42);
            Piece({A.X,A.Y,A.W,A.H*.5f},Rim,Rim,Mid,Mid);
            Piece({A.X,A.Y+A.H*.5f,A.W,A.H*.5f},Mid,Mid,Rim,Rim);
        }
        // Two pictures are in sight at any time, one leaving through the bottom and one coming in from the top.
        const int32 First=FMath::FloorToInt32(R.Turn);
        const float Part=R.Turn-First, Side=FMath::Min(A.W*.84f,A.H*.80f);
        const auto Faint=White.CopyWithNewOpacity(.62f);
        for (int32 N=0;N<2;++N)
            if (auto* Picture=V.ReelArt[((-First-N)%ReelPictures+ReelPictures)%ReelPictures])
                Piece({A.CX()-Side*.5f,A.CY()+(Part-N)*A.H-Side*.56f,Side,Side*1.12f},Faint,Faint,Faint,Faint,Picture);
        const auto Line=bCounts ? Paint(Tone) : Paint(0xa8bdd0,.18f);
        if (bCounts)
        {
            // Light from the edges inwards, strong at each new step.
            const float Inset=FMath::Min(FMath::Min(A.W,A.H)*.5f,(8+26*(1-R.Ease))*S);
            const auto Lit=Line.CopyWithNewOpacity(.50f),None=Line.CopyWithNewOpacity(0);
            Piece({A.X,A.Y,A.W,Inset},Lit,Lit,None,None);
            Piece({A.X,A.Y+A.H-Inset,A.W,Inset},None,None,Lit,Lit);
            Piece({A.X,A.Y,Inset,A.H},Lit,None,None,Lit);
            Piece({A.X+A.W-Inset,A.Y,Inset,A.H},None,Lit,Lit,None);
        }
        const float Thick=bCounts ? 2*S : 1;
        Piece({A.X,A.Y,A.W,Thick},Line,Line,Line,Line);
        Piece({A.X,A.Y+A.H-Thick,A.W,Thick},Line,Line,Line,Line);
        Piece({A.X,A.Y+Thick,Thick,A.H-2*Thick},Line,Line,Line,Line);
        Piece({A.X+A.W-Thick,A.Y+Thick,Thick,A.H-2*Thick},Line,Line,Line,Line);
        if (bCounts && R.Price>0) DrawPrice(B,A,S,R.Price,1+.3f*(1-R.Ease),0,1);
    }

    int32 Worth(const TArray<FItem>& Items)
    {
        int32 Total=0;
        for (const auto& I:Items) if (I.Id) Total+=I.Value*I.Count;
        return Total;
    }

    int32 Occupied(const TArray<FItem>& Items,bool bCells=false)
    {
        int32 Count=0;
        for (const auto& I:Items) if (I.Id) Count+=bCells ? I.Width*I.Height : 1;
        return Count;
    }

    // The compartment tab above the container grid: gold while open, with the number of objects inside.
    void DrawTabs(const FClay& B,const FView& V,const FLayout& L)
    {
        const float S=L.S;
        const auto& A=L.Tabs;
        const float Cut=9*S;
        const FVector2D Corners[]={{A.X+Cut,A.Y},{A.X+A.W,A.Y},{A.X+A.W-Cut,A.Y+A.H},{A.X,A.Y+A.H}};
        Polygon(B,Corners,Gold);
        const FString Name=V.Mode==EMode::Vehicle ? V.SourceName : V.SourceDetail;
        B.DrawLabel(Caps(Name.IsEmpty() ? FString(TEXT("Trunk")) : Name),A.X+18*S,A.CY(),20*S,Night,A.W*.7f,0,EFace::Label,40);
        B.DrawLabel(FString::FromInt(Occupied(V.External)),A.X+A.W-16*S,A.CY(),22*S,Night,0,2,EFace::Label,0);
    }

    void DrawGrid(const FClay& B,const FView& V,const FLayout& L,EZone Zone,const FHit& Over)
    {
        const bool Personal=Zone==EZone::Pack;
        const auto& Items=Personal ? V.Pack : V.External;
        const auto& Panel=Personal ? L.Pack : L.External;
        const auto& Grid=Personal ? L.PackGrid : L.ExternalGrid;
        const float S=L.S;
        Veil(B,L,Panel);
        FString Title=TEXT("Backpack");
        if (!Personal)
        {
            Title=V.Mode==EMode::Vehicle ? V.SourceDetail : V.SourceName;
            if (Title.IsEmpty()) Title=V.Mode==EMode::Vehicle ? TEXT("Trunk") : TEXT("Loot");
        }
        Heading(B,L,Panel,Title,Worth(Items),true,Personal,V.Cursor);
        if (!Personal) DrawTabs(B,V,L);

        const int32 VisibleRows=!Personal && V.Mode==EMode::Vehicle && V.SourceName==TEXT("Underseat storage") ? 1 : Rows;
        for (int32 N=0;N<Columns*VisibleRows;++N)
        {
            if (!Personal && !(V.ExternalMask & (1u<<N))) continue;
            const auto* I=AtCell(Items,N);
            if (!I) EmptyCell(B,L,CellArea(Grid,N,L.G),false);
            else if (N==I->Cell)
            {
                const int32 W=FMath::Clamp(int32(I->Width),1,Columns-N%Columns);
                const int32 H=FMath::Clamp(int32(I->Height),1,Rows-N/Columns);
                Tile(B,V,L,CellArea(Grid,N,L.G,W,H),*I,!V.Dragged && Over.Zone==Zone && Over.Id==I->Id,false);
            }
        }
        if (!Personal)
        {
            for (const auto& Reel:V.Reels) DrawReel(B,V,L,Reel);
            // The final price lifts off the item and fades.
            for (const auto& I:Items)
            {
                if (!I.Id || I.Price<=0 || I.Arrival<0 || I.Arrival>=ShadyportLootReveal::Paid) continue;
                const float T=FMath::Square(I.Arrival/float(ShadyportLootReveal::Paid));
                DrawPrice(B,CellArea(Grid,I.Cell,L.G,I.Width,I.Height),S,I.Price,1,40*T,1-T);
            }
        }

        // Below the real grid the study keeps drawing rows, crossed out: room this panel has that the grid does not.
        {
            const float Pitch=(Study::Cell+Study::CellGap)*S, Side=Study::Cell*S;
            const auto Cross=Paint(0xa8bdd0,.30f);
            for (float Y=Grid.Y+Pitch*VisibleRows;Y+Side<=L.FootY-4*S;Y+=Pitch)
                for (int32 X=0;X<Columns;++X)
                {
                    const FArea A{Grid.X+X*Pitch,Y,Side,Side};
                    B.Panel(A.X,A.Y,A.W,A.H,Paint(0x060d18,.22f),3*S);
                    const float Arm=5*S;
                    B.Line(A.CX()-Arm,A.CY()-Arm,A.CX()+Arm,A.CY()+Arm,Cross,1.4f*S);
                    B.Line(A.CX()+Arm,A.CY()-Arm,A.CX()-Arm,A.CY()+Arm,Cross,1.4f*S);
                }
        }
        const float MidY=L.FootY+Study::Foot*.5f*S, Left=Panel.X+Study::Pad*S, Right=Panel.X+Panel.W-Study::Pad*S;
        if (Personal)
        {
            KeyCap(B,L,Left,TEXT("1×"),TEXT("Click transfer"),false);
            B.DrawLabel(Caps(V.PackName),Right,MidY,16*S,Pale,Panel.W*.4f,2,EFace::Label,60);
            return;
        }
        // Whose source this is: the owner's guild tag and name, as on the nametag.
        float X=Left;
        if (!V.SourceOwner.IsEmpty())
        {
            const auto Mark=Pale;
            B.Shape(X+7.5f*S,MidY-2.5f*S,2.7f*S,true,Mark);
            B.Panel(X+2.5f*S,MidY+.5f*S,10*S,6*S,Mark,3*S);
            X+=23*S;
            if (!V.SourceOwnerTag.IsEmpty())
            {
                B.DrawLabel(V.SourceOwnerTag,X,MidY,17*S,Pale,0,0,EFace::Label,20);
                X+=Measure(V.SourceOwnerTag,17*S)+6*S;
            }
            B.DrawLabel(V.SourceOwner,X,MidY,17*S,White,L.Actions[0].X-X-8*S,0,EFace::Label,20);
        }
        const bool Hover=V.bTakingAll || (Over.Zone==EZone::Action && Over.Cell==0);
        KeyCap(B,L,L.Actions[0].X,TEXT("1×"),TEXT("Take all"),Hover);
    }

    void DrawEquipment(const FClay& B,const FView& V,const FLayout& L,const FHit& Over)
    {
        using namespace Study;
        const float S=L.S;
        Veil(B,L,L.Equipment);
        Heading(B,L,L.Equipment,TEXT("Equipment"),0,false,false);
        static const TCHAR* const Names[]={TEXT("Primary"),TEXT("Secondary##weapon"),TEXT("Vest"),TEXT("Backpack")};
        const auto Plain=[&](const FArea& A,bool bHover)
        {
            B.Panel(A.X,A.Y,A.W,A.H,Paint(0xffffff,bHover ? .09f : .043f),3*S);
            Outline(B,A,Paint(0xffffff,bHover ? .22f : .05f),1,3*S);
        };
        const auto Empty=[&](const FArea& A,const FString& Caption,bool bHover)
        {
            Plain(A,bHover);
            B.DrawLabel(Caption,A.CX(),A.CY(),15*S,Paint(0xa8bdd0,.44f),A.W-10*S,1,EFace::Label,100);
        };
        for (int32 N=0;N<3;++N)
        {
            const auto& A=L.Mounts[N];
            const bool Hover=!V.Dragged && Over.Zone==EZone::Equipment && Over.Cell==N;
            const FString Key=N<2 ? ShadyportKeys::Name(ShadyportKeys::Slot(N)) : FString();
            if (const auto* I=AtSlot(V.Equipment,N)) Tile(B,V,L,A,*I,Hover,true,Key);
            else Empty(A,(Key.IsEmpty() ? FString() : Key+TEXT(" · "))+Caps(Names[N]),Hover);
        }
        // The backpack worn, with how much of the grid is in use.
        if (V.PackItem.Id) Tile(B,V,L,L.Mounts[3],V.PackItem,false,true,FString(),
            FString::Printf(TEXT("%d / %d"),V.UsedCells,Columns*Rows));
        else Empty(L.Mounts[3],Caps(Names[3]),false);

        const auto Locked=[&](const FArea& A)
        {
            B.Panel(A.X,A.Y,A.W,A.H,Paint(0x060d18,.25f),3*S);
            const auto C=Paint(0xa8bdd0,.42f);
            const float Arm=5.4f*S;
            B.Line(A.CX()-Arm,A.CY()-Arm,A.CX()+Arm,A.CY()+Arm,C,1.7f*S);
            B.Line(A.CX()+Arm,A.CY()-Arm,A.CX()-Arm,A.CY()+Arm,C,1.7f*S);
        };

        // Quick row: keys 3 to 6. Those the backpack has not unlocked are crossed out.
        const float SubY=L.QuickY+18*S+8.5f*S;
        B.DrawLabel(Caps(TEXT("Quick")),L.Mounts[0].X,SubY,17*S,White,L.Mounts[0].W*.6f,0,EFace::Title,0);
        const int32 Open=FMath::Clamp(V.SlotCount-QuickFirst,0,QuickCount);
        B.DrawLabel(FString::Printf(TEXT("%d / %d"),Open,QuickCount),L.Mounts[0].X+L.Mounts[0].W,SubY,15*S,Pale,0,2,EFace::Label,60);
        for (int32 N=QuickFirst;N<MaxKeys;++N)
        {
            const auto& A=L.Keys[N];
            const bool Hover=!V.Dragged && Over.Zone==EZone::Hotbar && Over.Cell==N;
            if (N>=V.SlotCount) Locked(A);
            else if (const auto* I=AtSlot(V.Hotbar,N)) Tile(B,V,L,A,*I,Hover,true);
            else Plain(A,Hover);
            B.Label(ShadyportKeys::Name(ShadyportKeys::Slot(N)),A.X+6*S,A.Y+13.5f*S,13*S,Paint(0xa8bdd0,.6f),A.W*.5f);
        }

        // The pouch worn and what it protects. The spaces this pouch does not have are crossed out.
        const float PouchSub=L.PouchY+18*S+8.5f*S;
        B.DrawLabel(Caps(TEXT("Pouch")),L.Mounts[0].X,PouchSub,17*S,White,L.Mounts[0].W*.6f,0,EFace::Title,0);
        B.DrawLabel(FString::Printf(TEXT("%d / %d"),Occupied(V.Pouch,true),V.PouchSpaces),L.Mounts[0].X+L.Mounts[0].W,PouchSub,
            15*S,Pale,0,2,EFace::Label,60);
        const bool PouchHover=!V.Dragged && Over.Zone==EZone::Equipment && Over.Cell==ShadyportFieldGrid::PouchMount;
        if (const auto* I=AtSlot(V.Equipment,ShadyportFieldGrid::PouchMount)) Tile(B,V,L,L.Pouch,*I,PouchHover,true);
        else Empty(L.Pouch,Caps(TEXT("Empty")),PouchHover);
        for (int32 N=0;N<ShadyportFieldGrid::PouchCapacity;++N)
        {
            const bool SpaceHover=!V.Dragged && Over.Zone==EZone::Pouch && Over.Cell==N;
            if (N>=V.PouchSpaces) Locked(L.Spaces[N]);
            else if (const auto* I=AtPouchCell(V.Pouch,N))
            {
                if (I->Cell==N) Tile(B,V,L,L.PouchArea(N,*I),*I,!V.Dragged && Over.Zone==EZone::Pouch && Over.Id==I->Id,true);
            }
            else Plain(L.Spaces[N],SpaceHover);
        }

        const bool Hover=Over.Zone==EZone::Action && Over.Cell==1;
        KeyCap(B,L,L.Actions[1].X,ShadyportKeys::Name(EKeys::Escape),TEXT("Close"),Hover);
    }

    // Information panel beside the object under the pointer: name, rarity, description, the figures that matter
    // and how to move it.
    void DrawTip(const FClay& B,const FView& V,const FLayout& L,const FHit& Over,float Width,float Height)
    {
        // As in the study, the panel fades in while rising 4 px over 0.12 s, and fades out the same way. Moving from
        // one object to the next keeps it shown.
        constexpr double Ease=.12;
        static int32 Shown=0;
        static double Changed=0;
        static bool bOn=false;
        const double Now=FPlatformTime::Seconds();
        // The hovered destination can cover the source that just refused a move.
        if (!V.Pulses.IsEmpty())
        {
            Shown=0;
            bOn=false;
            Changed=Now-Ease;
            return;
        }
        const int32 Want=!V.Dragged && Over.Id && Visible(V,Over.Id) ? Over.Id : 0;
        if ((Want!=0)!=bOn)
        {
            const float Done=FMath::Clamp(float((Now-Changed)/Ease),0.f,1.f);
            Changed=Now-(1.f-Done)*Ease;
            bOn=Want!=0;
        }
        if (Want) Shown=Want;
        const float Step=FMath::Clamp(float((Now-Changed)/Ease),0.f,1.f);
        const float Fade=bOn ? Step : 1.f-Step;
        if (Fade<=0.f || !Shown) return;
        const auto* I=Visible(V,Shown);
        if (!I || V.Dragged) return;
        const auto F=[Fade](FLinearColor C){ return C.CopyWithNewOpacity(C.A*Fade); };

        const float S=L.S, W=Study::TipW*S, Inner=W-32*S;
        const bool HasDetail=!I->Detail.IsEmpty() && I->Detail!=I->Name;
        const float H=(14+24+6+14+10+(HasDetail ? 29 : 0)+25+9+13+13)*S;
        const FArea At=L.Place(V,*I);
        float X=At.X+At.W+10*S;
        if (X+W>Width-6*S) X=At.X-W-10*S;
        const float Y=FMath::Clamp(At.Y,6.f,Height-H-6*S)+4*S*(1.f-Fade);
        const FArea A{X,Y,W,H};
        const auto C=Shade(*I);
        B.Panel(A.X,A.Y,A.W,A.H,F(Paint(0x060d18,.91f)),5*S);
        Outline(B,A,F(C),1,5*S);

        float Row=A.Y+14*S+12*S;
        B.DrawLabel(Caps(I->Name),A.X+16*S,Row,24*S,F(White),Inner,0,EFace::Label,20);
        Row+=12*S+6*S+7*S;
        B.DrawLabel(Caps(Levels[Rank(*I)]),A.X+16*S,Row,14*S,F(C),Inner,0,EFace::Label,100);
        Row+=7*S+10*S;
        if (HasDetail)
        {
            B.Note(I->Detail,A.X+16*S,Row+9.5f*S,14*S,F(Paint(0xd9e3ec)),Inner);
            Row+=29*S;
        }
        B.Panel(A.X+16*S,Row,Inner,1,F(Paint(0xffffff,.08f)),0);
        Row+=9*S+8*S;
        FString Figure;
        if (I->Ammo.Capacity>0) Figure=FString::Printf(TEXT("%s %d / %d"),*ShadyportText::Show(TEXT("Mag")),I->Ammo.Loaded,I->Ammo.Capacity);
        else if (I->Armor>=0) Figure=FString::Printf(TEXT("%s %d / 100"),*ShadyportText::Show(TEXT("Armor")),I->Armor);
        else Figure=FString::Printf(TEXT("%s %d × %d"),*ShadyportText::Show(TEXT("Size")),int32(I->Width),int32(I->Height));
        B.DrawLabel(Figure,A.X+16*S,Row,16*S,F(Pale),Inner*.6f,0,EFace::Label,30);
        B.DrawLabel(TEXT("cr"),A.X+A.W-16*S,Row,16*S,F(Pale),0,2,EFace::Label,0);
        B.DrawLabel(Thousands(I->Value*I->Count),A.X+A.W-16*S-22*S,Row,16*S,F(White),0,2,EFace::Label,0);
        Row+=8*S+9*S+6.5f*S;
        FString Hint=Caps(TEXT("Click transfer"));
        if (I->Ammo.Capacity>0 || I->Armor>=0 || I->Cutout) Hint+=TEXT(" · ")+Caps(TEXT("Drag to equip"));
        B.DrawLabel(Hint,A.X+16*S,Row,13*S,F(Paint(0xa8bdd0,.73f)),Inner,0,EFace::Label,50);
    }

    void Highlight(const FClay& B,const FLayout& L,const FArea& A,bool bOk)
    {
        const auto C=bOk ? Lime : Alert;
        B.Panel(A.X,A.Y,A.W,A.H,C.CopyWithNewOpacity(.2f),3*L.S);
        Outline(B,A,C.CopyWithNewOpacity(.6f),1,3*L.S);
    }

    // While dragging: the cells it would take light up (lime when it fits, orange when it does not) and the object
    // follows the pointer from the point where it was picked up.
    void DrawDrag(const FClay& B,const FView& V,const FLayout& L,const FHit& Over)
    {
        const auto* I=Visible(V,V.Dragged);
        if (!I) return;
        if (Over.Zone==EZone::Hotbar) Highlight(B,L,L.Keys[Over.Cell],V.bCanDrop);
        else if (Over.Zone==EZone::Equipment) Highlight(B,L,L.Slot(Over.Cell),V.bCanDrop);
        else if (Over.Zone==EZone::Pouch) Highlight(B,L,L.PouchArea(Over.Cell,*I),V.bCanDrop);
        else if (Over.Zone==EZone::Pack || Over.Zone==EZone::External)
        {
            const auto& Grid=Over.Zone==EZone::Pack ? L.PackGrid : L.ExternalGrid;
            const int32 Left=Over.Cell%Columns-V.GrabOffset.X,Top=Over.Cell/Columns-V.GrabOffset.Y;
            for (int32 Y=FMath::Max(0,Top);Y<FMath::Min(Rows,Top+I->Height);++Y)
                for (int32 X=FMath::Max(0,Left);X<FMath::Min(Columns,Left+I->Width);++X)
                    Highlight(B,L,CellArea(Grid,Y*Columns+X,L.G),V.bCanDrop);
        }
        const float Step=(Study::Cell+Study::CellGap)*L.S;
        const float W=I->Width*Step-L.G, H=I->Height*Step-L.G;
        const float X=float(V.Cursor.X)-(V.GrabOffset.X*Step+Step*.5f-2*L.S);
        const float Y=float(V.Cursor.Y)-(V.GrabOffset.Y*Step+Step*.5f-2*L.S);
        B.Panel(X+2*L.S,Y+8*L.S,W,H,Paint(0x060d18,.35f),4*L.S);
        FView Floating=V;
        Floating.Dragged=0;
        Floating.Selected=0;
        Tile(B,Floating,L,{X,Y,W,H},*I,false,false);
    }
}

FLinearColor RarityColour(int32 Rarity)
{
    return Paint(Rarities[FMath::Clamp(Rarity,0,int32(ShadyportFieldGrid::Legendary))]);
}

FHit Hit(const FView& View,float Width,float Height,FVector2D Position)
{
    if (Width<=0 || Height<=0) return {};
    return FLayout(View,Width,Height).Locate(View,Position);
}

void DrawCarDraw(const ShadyportHUDCanvas::FClay& B,float Width,float Height,const FShadyportBlockShop& Shop)
{
    const float X=Width*.5f,Y=Height*.5f;
    const float Position=Shop.ReelPosition();
    const int32 Centre=FMath::RoundToInt(Position);
    const int32 Count=Shop.DrawCars.Num();
    if (!Count) return;
    const bool Locked=Shop.DrawTime>=Shop.SpinSeconds;
    B.Panel(0,0,Width,Height,Paint(0x060d18,.68f),0);
    B.Panel(X-359,Y-147,718,294,Paint(0x141414,.97f),4);
    B.DrawLabel(Caps(Locked ? TEXT("Your car") : TEXT("Car draw")),X-340,Y-116,22,White,460,0,EFace::Title,0);
    B.DrawLabel(TEXT("TESTZONE"),X+340,Y-116,16,Gold,190,2,EFace::Label,0);
    const FArea Window{X-345,Y-74,690,148};
    for (int32 I=Centre-2;I<=Centre+2;++I)
    {
        const float Offset=(I-Position)*232.f;
        const int32 Model=Shop.DrawCars[(I%Count+Count)%Count];
        const FArea Card{X+Offset-112,Y-70,224,140};
        const float Left=FMath::Max(X-345,Card.X),Right=FMath::Min(X+345,Card.X+Card.W);
        if (Right<=Left) continue;
        B.Panel(Left,Card.Y,Right-Left,Card.H,Paint(0x242424),0);
        UTexture* Image=nullptr;
        ShadyportStudio::Photo(ShadyportStudio::Car(Model+1),Image);
        const float Light=1.f-.55f*FMath::Min(1.f,FMath::Abs(Offset)/232.f);
        if (Image)
            B.HUD.DrawTexture(Image,Left*B.Scale,Card.Y*B.Scale,(Right-Left)*B.Scale,Card.H*B.Scale,
                (Left-Card.X)/Card.W,0,(Right-Left)/Card.W,1,FLinearColor(Light,Light,Light),BLEND_Translucent);
        else if (I==Centre)
            B.DrawLabel(AShadyportCar::FleetName(Model),X+Offset,Y,17,White,210,1,EFace::Label,0);
    }
    Outline(B,{X-114,Window.Y,228,Window.H},Gold,Locked ? 4 : 2,3);
    B.Panel(X-3,Y-82,6,18,Gold,1);
    B.DrawLabel(AShadyportCar::FleetName(Shop.DrawCars[Centre%Count]),X,Y+115,24,Locked ? Gold : White,670,1,EFace::Title,0);
}

void DrawRoomTeams(const ShadyportHUDCanvas::FClay& B,float Width,float Height,int32 Row,const AShadyportPlayerController& PC)
{
    namespace Kits=ShadyportCombatKits;
    const float X=Width*.5f+Kits::Left,Start=Height*.5f+Kits::TeamTop;
    const TCHAR* Names[]={TEXT("Team 1"),TEXT("Team 2"),TEXT("Team 3"),TEXT("Team 4"),TEXT("Solo"),TEXT("Continue")};
    static_assert(UE_ARRAY_COUNT(Names)==Kits::TeamRows && Kits::ContinueRow==ShadyportAlpha::SoloChoice+1);
    B.Panel(0,0,Width,Height,Paint(0x060d18,.58f),0);
    B.Panel(X-14,Start-56,Kits::Width+28,68+Kits::TeamRows*Kits::Pitch,Paint(0x141414,.94f),4);
    B.DrawLabel(Caps(TEXT("Team")),X,Start-28,22,White,460,0,EFace::Title,0);
    B.DrawLabel(TEXT("TESTZONE"),X+Kits::Width,Start-28,16,Gold,190,2,EFace::Label,0);
    for (int32 I=0;I<Kits::TeamRows;++I)
    {
        const FArea Area{X,Start+I*Kits::Pitch,Kits::Width,Kits::Height};
        B.Panel(Area.X,Area.Y,Area.W,Area.H,Paint(Row==I ? 0x40392c : 0x242424),3);
        B.DrawLabel(Caps(Names[I]),X+20,Area.CY(),20,Row==I ? Gold : White,130,0,EFace::Label,0);
        if (I!=Kits::ContinueRow)
        {
            // Room for the four players of a room in the same row. The player's own name is gold.
            float At=X+165;
            const auto Players=ShadyportAlpha::Members(PC.GetWorld(),I);
            for (const auto* Player : Players)
            {
                B.DrawLabel(Player->GetPlayerName().TrimStartAndEnd().Left(ShadyportNametags::MaxName),At,Area.CY(),17,
                    Player==PC.PlayerState ? Gold : White,122,0,EFace::Text,0);
                At+=129;
            }
            if (Players.IsEmpty() && I!=ShadyportAlpha::SoloChoice) B.DrawLabel(TEXT("Empty"),At,Area.CY(),17,Pale,122,0,EFace::Text,0);
        }
        if (Row==I) Outline(B,Area,Gold,2,3);
    }
}

void DrawCombatKits(const ShadyportHUDCanvas::FClay& B,float Width,float Height,int32 Row)
{
    namespace Kits=ShadyportCombatKits;
    const FView V{};
    const FLayout L(V,Width,Height);
    const float X=Width*.5f+Kits::Left,Y=Height*.5f+Kits::Top;
    B.Panel(0,0,Width,Height,Paint(0x060d18,.58f),0);
    B.Panel(X-14,Y-56,Kits::Width+28,Kits::PanelHeight,Paint(0x141414,.94f),4);
    B.DrawLabel(Caps(TEXT("Combat kits")),X,Y-28,22,White,460,0,EFace::Title,0);
    B.DrawLabel(TEXT("TESTZONE"),X+Kits::Width,Y-28,16,Gold,190,2,EFace::Label,0);
    for (int32 I=0;I<Kits::Count;++I)
    {
        const auto Pair=Kits::Choices[I];
        const float Top=Y+I*Kits::Pitch;
        const FArea Area{X,Top,Kits::Width,Kits::Height};
        const bool Active=Row==I;
        B.Panel(X,Top,Area.W,Area.H,Paint(Active ? 0x40392c : 0x242424),3);
        for (int32 Slot=0;Slot<2;++Slot)
        {
            const int32 Design=Slot ? Pair.Sidearm : Pair.Primary;
            const float Start=X+8+Slot*340;
            const auto Gun=KitCard(uint8(ShadyportFieldGrid::WeaponBase+Design),1);
            Tile(B,V,L,{Start,Top+4,164,52},Gun,false,false);
            B.DrawLabel(Shipyard::Designs[Design].Name,Start+176,Area.CY(),18,White,105,0,EFace::Label,0);
            B.DrawLabel(FString::Printf(TEXT("×%d"),Kits::Reserve(Design)),Start+326,Area.CY(),16,Pale,44,2,EFace::Label,0);
        }
        if (Active) Outline(B,Area,Gold,2,3);
    }
    const float Footer=Y+Kits::ListHeight;
    B.DrawLabel(Caps(TEXT("Included in every kit")),X,Footer+20,16,Pale,660,0,EFace::Label,0);
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Kits::Supplies));++I)
    {
        const uint8 Kind=Kits::Supplies[I];
        const int32 Amount=Kits::SupplyCount(Kind);
        const auto Item=KitCard(Kind,Amount);
        const float Start=X+116*I;
        Tile(B,V,L,{Start,Footer+38,110,66},Item,false,false,FString(),FString::FromInt(Amount));
        B.DrawLabel(ShadyportText::Show(Item.Name),Start+55,Footer+119,14,White,110,1,EFace::Label,0);
    }
}

void Draw(const ShadyportHUDCanvas::FClay& Board,const FView& View,float Width,float Height)
{
    if (Width<=0 || Height<=0) return;
    const FLayout Layout(View,Width,Height);
    const FHit Over=Layout.Locate(View,View.Cursor);
    static ShadyportTide::FEntrance Entrance;
    const float Entry=Entrance.Update(View.PendingDelete);
    if (View.Mode==EMode::Closed) DrawClosedBar(Board,View,Layout);
    else
    {
        Backdrop(Board,Width,Height);
        DrawEquipment(Board,View,Layout,Over);
        DrawGrid(Board,View,Layout,EZone::Pack,Over);
        if (View.Mode!=EMode::Player) DrawGrid(Board,View,Layout,EZone::External,Over);
        if (View.PendingDelete)
        {
            const auto* Item=Visible(View,View.PendingDelete);
            if (!Item) return;
            auto Modal=ShadyportTide::Centered(Width,Height);
            Modal.Entry=Entry;
            const float X=Modal.X,Y=Modal.Y,S=Modal.Scale;
            const auto Box=[&](float Left,float Top,float W,float H,FLinearColor Color,float Radius)
            {
                Board.Panel(Left,Top,W,H,Color,Radius);
            };
            const auto Text=[&](float Center,float Middle,float Size,const FString& Label,FLinearColor Color,bool bTitle)
            {
                Board.DrawLabel(ShadyportType::Upper(Caps(Label)),Center,Middle,Size,Color,(bTitle ? 820.f : Size<20*S ? 86.f : 302.f)*S,1,
                    bTitle ? EFace::Title : EFace::Label,0);
            };
            Board.Panel(0,0,Width,Height,ShadyportTide::Dim,0);
            const FArea IconRoom{X-30*S,Y-94*S+17*S*(1-Entry),60*S,60*S};
            if (Item->Cutout) FitWeapon(Board,Item->Cutout,IconRoom,FLinearColor::White.CopyWithNewOpacity(Entry));
            else Art(Board,*Item,IconRoom,false);
            ShadyportTide::Heading(Modal,TEXT("Permanently delete this item?"),
                Caps(Item->Name)+FString::Printf(TEXT(" × %d"),Item->Count),true,Box,Text);
            ShadyportTide::Action(Modal,TEXT("E  Delete"),true,Modal.Button(true).Contains(View.Cursor),Box,Text);
            ShadyportTide::Action(Modal,TEXT("Esc  Cancel"),false,Modal.Button(false).Contains(View.Cursor),Box,Text);
            return;
        }
        DrawTip(Board,View,Layout,Over,Width,Height);
        if (View.Dragged) DrawDrag(Board,View,Layout,Over);
    }
}

void DrawSeats(const ShadyportHUDCanvas::FClay& B,const TArray<FSeat>& Seats,float X,float Y)
{
    // Pictures by seat: /Game/Shadyport/Art/HUD/Seats, rendered by Assets/Interface/HUD/Seats/model_seats.py.
    static const TCHAR* const Names[]={TEXT("Wheel"),TEXT("Front"),TEXT("Back")};
    static TWeakObjectPtr<UTexture2D> Pictures[UE_ARRAY_COUNT(Names)];
    const float S=Study::Zoom, High=ShadyportSeats::Height(Seats.Num());
    FLayout L{FView(),1600,900};
    L.S=S;
    L.FootY=Y+High-ShadyportSeats::Foot;
    const FArea Panel{X,Y,ShadyportSeats::Width,High};
    const float Left=X+ShadyportSeats::Pad, Right=X+Panel.W-ShadyportSeats::Pad;
    Veil(B,L,Panel);

    int32 Taken=0;
    for (const auto& Seat:Seats) Taken+=!Seat.bFree;
    const float HeadY=Y+ShadyportSeats::Head*.5f;
    B.DrawLabel(Caps(TEXT("Change seat")),Left,HeadY,22*S,White,Panel.W*.7f,0,EFace::Title,0,Paint(0x060d18,.5f));
    B.DrawLabel(FString::Printf(TEXT("%d / %d"),Taken,Seats.Num()),Right,HeadY,19*S,Pale,0,2,EFace::Label,60);

    const int32 Under=ShadyportSeats::Pointed(Seats.Num());
    const auto Shadow=Paint(0x060d18,.9f);
    for (int32 N=0;N<Seats.Num() && N<int32(UE_ARRAY_COUNT(Names));++N)
    {
        const auto& Seat=Seats[N];
        const FBox2D Box=ShadyportSeats::Tile(N);
        const FArea A{X+float(Box.Min.X),Y+float(Box.Min.Y),float(Box.GetSize().X),float(Box.GetSize().Y)};
        const bool bOpen=Seat.bFree || Seat.bMine, bHover=Seat.bFree && Under==N;
        const auto C=Seat.bMine ? Gold : Lime;
        if (bOpen)
        {
            // As an inventory tile: the colour rises from the bottom edge.
            B.Panel(A.X,A.Y,A.W,A.H,C.CopyWithNewOpacity(.16f),3*S);
            FadePanel(B,{A.X,A.Y+A.H*.28f,A.W,A.H*.72f},C.CopyWithNewOpacity(0),C.CopyWithNewOpacity(.42f),3*S);
            Outline(B,A,C.CopyWithNewOpacity(.34f),1,3*S);
            B.Panel(A.X+1.5f*S,A.Y+A.H-2*S,A.W-3*S,2*S,C,S);
        }
        else EmptyCell(B,L,A,false);
        if (bHover)
        {
            B.Panel(A.X,A.Y,A.W,A.H,Paint(0xffffff,.07f),3*S);
            Outline(B,A,Gold,2*S,3*S);
        }

        if (!Pictures[N].IsValid())
        {
            const FString Asset=FString::Printf(TEXT("T_Seat_%s"),Names[N]);
            Pictures[N]=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/HUD/Seats/%s.%s"),*Asset,*Asset),
                nullptr,LOAD_NoWarn|LOAD_Quiet);
        }
        Fit(B,Pictures[N].Get(),{A.X+8*S,A.Y+A.H*.17f,A.W-16*S,A.H*.64f},FLinearColor(1,1,1,bOpen ? 1.f : .32f));

        const FArea Badge{A.X+5*S,A.Y+5*S,FMath::Max(19.f,8.f+Measure(Seat.Key,15))*S,19*S};
        B.Panel(Badge.X,Badge.Y,Badge.W,Badge.H,Paint(0x060d18,.69f),3*S);
        B.Label(Seat.Key,Badge.CX(),Badge.CY(),15*S,bOpen ? White : Pale,Badge.W,true);
        B.DrawLabel(Caps(Seat.Place),A.X+A.W-7*S,Badge.CY(),14*S,bOpen ? White : Pale,A.W-Badge.W-18*S,2,EFace::Label,60,Shadow);
        B.DrawLabel(bOpen ? Caps(Seat.Rider) : Seat.Rider,A.CX(),A.Y+A.H-12*S,16*S,bOpen ? C : White,A.W-12*S,1,EFace::Label,40,Shadow);
    }

    KeyCap(B,L,Left,ShadyportKeys::Name(EShadyportAction::Swap),TEXT("Close"),false);
    const FString Pick=TEXT("Choose");
    KeyCap(B,L,Right-(26+9)*S-Measure(Caps(Pick),16*S)-4*S,TEXT("1×"),Pick,Under!=INDEX_NONE && Seats.IsValidIndex(Under) && Seats[Under].bFree);

    const FVector2D Cursor=ShadyportSeats::Pointer();
    B.Shape(X+float(Cursor.X),Y+float(Cursor.Y),5.5f,false,Night);
    B.Shape(X+float(Cursor.X),Y+float(Cursor.Y),4,false,White);
}

UTexture2D* WeaponCard(int32 Design,uint8 Rarity)
{
    if (Design<0 || Design>=Shipyard::Count) return nullptr;
    Rarity=ShadyportFieldGrid::ClampRarity(Design,Rarity);
    static TMap<int32,TWeakObjectPtr<UTexture2D>> Cards;
    auto& Entry=Cards.FindOrAdd(Design*ShadyportFieldGrid::RarityCount+Rarity);
    if (!Entry.IsValid())
    {
        const FString Asset=FString::Printf(TEXT("T_Weapon_%s_%d"),Shipyard::Designs[Design].Id,int32(Rarity));
        Entry=LoadObject<UTexture2D>(nullptr,
            *FString::Printf(TEXT("/Game/Shadyport/Art/Clay/HUD/Inventory/Weapons/V3Adaptive/%s.%s"),*Asset,*Asset),nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    return Entry.Get();
}

UTexture2D* PouchPicture(int32 CardRarity)
{
    static TMap<int32,TWeakObjectPtr<UTexture2D>> Pictures;
    auto& Entry=Pictures.FindOrAdd(CardRarity);
    if (!Entry.IsValid())
    {
        const FString Asset=CardRarity==INDEX_NONE ? FString(TEXT("T_Pouch")) : FString::Printf(TEXT("T_Pouch_%d"),CardRarity);
        Entry=LoadObject<UTexture2D>(nullptr,
            *FString::Printf(TEXT("/Game/Shadyport/Art/Clay/HUD/Inventory/Pouch/%s.%s"),*Asset,*Asset),
            nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    return Entry.Get();
}

UTexture2D* CashPicture(int32 Count)
{
    static const TCHAR* const Names[]={TEXT("5k"),TEXT("10k"),TEXT("25k"),TEXT("50k")};
    static TWeakObjectPtr<UTexture2D> Pictures[UE_ARRAY_COUNT(Names)];
    const int32 Tier=ShadyportFieldGrid::CashTier(Count);
    auto& Entry=Pictures[Tier];
    if (!Entry.IsValid())
    {
        const FString Asset=FString::Printf(TEXT("T_Cash_%s"),Names[Tier]);
        Entry=LoadObject<UTexture2D>(nullptr,
            *FString::Printf(TEXT("/Game/Shadyport/Art/Clay/HUD/Inventory/Cash/%s.%s"),*Asset,*Asset),
            nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    return Entry.Get();
}

FString GrenadePicturePath(int32 Kind,bool bCard)
{
    const TCHAR* Name=nullptr;
    switch (Kind)
    {
        case Caldera::Mist: Name=TEXT("Mist"); break;
        case Caldera::Shock: Name=TEXT("Tremor"); break;
        case Caldera::Light: Name=TEXT("Glare"); break;
        case Caldera::Gas: Name=TEXT("Kelp"); break;
        default: return {};
    }
    const FString Asset=FString::Printf(TEXT("T_Grenade_%s%s"),Name,bCard ? TEXT("_Card") : TEXT(""));
    return FString::Printf(TEXT("/Game/Shadyport/Caldera/Icons2D/%s.%s"),*Asset,*Asset);
}

UTexture2D* GrenadePicture(int32 Kind)
{
    if (!Caldera::IsActive(Kind)) return nullptr;
    static TWeakObjectPtr<UTexture2D> Pictures[Caldera::Count];
    auto& Entry=Pictures[Kind];
    if (!Entry.IsValid())
        Entry=LoadObject<UTexture2D>(nullptr,*GrenadePicturePath(Kind,false),nullptr,LOAD_NoWarn|LOAD_Quiet);
    return Entry.Get();
}

UTexture2D* AmmoPicture(int32 Ammo,bool bCard)
{
    static const TCHAR* const Names[]={TEXT("Pistol"),TEXT("SMG"),TEXT("Rifle"),TEXT("Sniper"),TEXT("Shotgun")};
    static_assert(UE_ARRAY_COUNT(Names)==ShadyportFieldGrid::AmmoCount);
    static TWeakObjectPtr<UTexture2D> Pictures[UE_ARRAY_COUNT(Names)][2];
    if (Ammo<0 || Ammo>=ShadyportFieldGrid::AmmoCount) return nullptr;
    auto& Entry=Pictures[Ammo][bCard];
    if (!Entry.IsValid())
    {
        const FString Asset=FString::Printf(TEXT("T_Ammo_%s%s"),Names[Ammo],bCard ? TEXT("_Card") : TEXT(""));
        Entry=LoadObject<UTexture2D>(nullptr,
            *FString::Printf(TEXT("/Game/Shadyport/Equipment/Ammo/Icons2D/%s.%s"),*Asset,*Asset),
            nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    return Entry.Get();
}

UTexture2D* HotbarCutout(int32 Design)
{
    if (Design<0 || Design>=Shipyard::Count) return nullptr;
    static TMap<int32,TWeakObjectPtr<UTexture2D>> Cutouts;
    auto& Entry=Cutouts.FindOrAdd(Design);
    if (!Entry.IsValid())
    {
        const FString Asset=FString::Printf(TEXT("T_Hotbar_%s"),Shipyard::Designs[Design].Id);
        Entry=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/HUD/Hotbar/V3Adaptive/%s.%s"),*Asset,*Asset),
            nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    return Entry.Get();
}
}
