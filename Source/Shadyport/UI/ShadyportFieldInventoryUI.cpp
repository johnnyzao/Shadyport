#include "ShadyportFieldInventoryUI.h"
#include "ShadyportText.h"
#include "ShadyportKeys.h"
#include "ShadyportTamborCanvas.h"
#include "ShadyportCaldeira.h"
#include "ShadyportTradeRules.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportEstaleiro.h"
#include "Engine/Texture2D.h"

namespace ShadyportFieldInventoryUI
{
namespace
{
    using ShadyportHUDCanvas::EBrumaIcon;
    using ShadyportHUDCanvas::FClay;
    using ShadyportHUDCanvas::Paint;

    constexpr int32 Columns=6, Rows=5, MaxKeys=6;
    constexpr float Gap=5.f, Padding=12.f, Header=46.f;
    const auto White=Paint(0xfffdf8), Gold=Paint(0xffc01a), Teal=Paint(0xfffdf8), Pale=Paint(0xa8bdd0);
    const auto Deep=Paint(0x0c1726,.94f);
    // ShadyportFieldGrid::ERarity, worst to best: grey, green, blue, purple, red, gold.
    const FLinearColor Tints[]={Paint(0xbac9cf),Paint(0x85dcac),Paint(0x80c8ff),Paint(0xdcacff),Paint(0xff6b74),Paint(0xffcd62)};
    const TCHAR* const Levels[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Covert"),TEXT("Legendary")};
    static_assert(UE_ARRAY_COUNT(Tints)==ShadyportFieldGrid::RarityCount && UE_ARRAY_COUNT(Levels)==ShadyportFieldGrid::RarityCount);

    struct FArea
    {
        float X=0,Y=0,W=0,H=0;
        float CX() const { return X+.5f*W; }
        float CY() const { return Y+.5f*H; }
        bool Contains(FVector2D P) const { return P.X>=X && P.Y>=Y && P.X<X+W && P.Y<Y+H; }
        FArea Inside() const { return {X+Padding,Y+Header,W-2*Padding,H-Header-Padding}; }
    };

    const FItem* Find(const TArray<FItem>& Items,int32 Id)
    {
        return Id ? Items.FindByPredicate([Id](const FItem& I){return I.Id==Id;}) : nullptr;
    }

    const FItem* Visible(const FView& V,int32 Id)
    {
        if (const auto* Item=Find(V.Pack,Id)) return Item;
        if (V.Mode!=EMode::Player) return Find(V.External,Id);
        if (const auto* Item=Find(V.Equipment,Id)) return Item;
        return Find(V.Hotbar,Id);
    }

    const FItem* AtSlot(const TArray<FItem>& Items,int32 Index)
    {
        return Items.FindByPredicate([Index](const FItem& I){return I.Id && I.Cell==Index;});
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
    int32 CellUnder(const FArea& Area,FVector2D Point)
    {
        if (!Area.Contains(Point)) return INDEX_NONE;
        const int32 X=int32((Point.X-Area.X+.5f*Gap)*Columns/(Area.W+Gap));
        const int32 Y=int32((Point.Y-Area.Y+.5f*Gap)*Rows/(Area.H+Gap));
        return X+Y*Columns;
    }

    FArea CellArea(const FArea& Area,int32 Index,int32 W=1,int32 H=1)
    {
        const float DX=(Area.W+Gap)/Columns,DY=(Area.H+Gap)/Rows;
        return {Area.X+(Index%Columns)*DX,Area.Y+(Index/Columns)*DY,DX*W-Gap,DY*H-Gap};
    }

    // One pixel of the 1600x900 reference screen on this canvas.
    float ClosedUnit(float Width,float Height) { return FMath::Min(Width/1600.f,Height/900.f); }

    struct FLayout
    {
        FArea Pack,External,Equipment,Quick,Mounts[3],Keys[MaxKeys],Detail,Actions[2];
        FString Labels[2];

        FLayout(const FView& V,float Width,float Height)
        {
            const bool Personal=V.Mode==EMode::Player;
            FArea Belt;
            if (V.Mode==EMode::Closed)
            {
                // The approved bar (hotbar study 01), measured on a 1600x900 screen: every slot is drawn,
                // the locked ones dimmed, then a divider and the backpack on the right.
                const float U=ClosedUnit(Width,Height);
                float Right=Width-(32+40+14+2+12)*U;
                for (int32 I=MaxKeys-1;I>=0;--I)
                {
                    const float Span=(I<2 ? 122.f : 52.f)*U;
                    Keys[I]={Right-Span,Height-(22+18+6+52)*U,Span,52*U};
                    Right-=Span+6*U;
                }
            }
            else
            {
                const float W=FMath::Min(1450.f,.954f*Width),H=FMath::Min(610.f,.75f*Height);
                const float X=(Width-W)*.5f,Y=(Height-H)*.5f-.025f*Height;
                const float RightW=W*(Personal ? .49f : .45f);
                Pack={X+W-RightW,Y,RightW,H};
                if (Personal)
                {
                    Equipment={X,Y,.4f*W,.65f*H-6};
                    Quick={X,Y+.65f*H+6,.4f*W,.35f*H-6};
                    Belt=Quick.Inside();
                    const auto A=Equipment.Inside();
                    const float ArmW=(A.W-Gap)*2/3,ArmH=(A.H-Gap)*.5f;
                    Mounts[0]={A.X,A.Y,ArmW,ArmH};
                    Mounts[1]={A.X,A.Y+ArmH+Gap,ArmW,ArmH};
                    Mounts[2]={A.X+ArmW+Gap,A.Y,A.W-Gap-ArmW,A.H};
                }
                else External={X,Y,RightW,H};

                if (const auto* Chosen=Visible(V,V.Selected))
                {
                    Labels[0]=V.PrimaryAction;
                    Labels[1]=V.SecondaryAction;
                    if (Labels[0].IsEmpty() && Labels[1].IsEmpty())
                    {
                        const bool InPack=Find(V.Pack,Chosen->Id)!=nullptr;
                        if (Personal)
                        {
                            if (!InPack) Labels[0]=TEXT("Store");
                            else if (V.bSelectedEquippable) Labels[0]=TEXT("Equip");
                            Labels[1]=V.bSelectedBound ? TEXT("Remove shortcut") : TEXT("Create shortcut");
                        }
                        else if (V.Mode==EMode::Loot) Labels[0]=InPack ? TEXT("Return") : TEXT("Take");
                        else Labels[0]=InPack ? TEXT("Load") : TEXT("Remove");
                    }
                }
                float Total=338;
                for (int32 I=0;I<2;++I)
                {
                    if (Labels[I].IsEmpty()) continue;
                    Actions[I]={Total,Y+H+25,I ? 137.f : 113.f,44};
                    Total+=Actions[I].W+8;
                }
                Detail={(Width-Total)*.5f,Y+H+14,Total,66};
                for (auto& A:Actions) A.X+=Detail.X;
            }
            if (Belt.W>0)
            {
                const float Step=(Belt.W+Gap)/V.SlotCount;
                for (int32 I=0;I<V.SlotCount;++I) Keys[I]={Belt.X+I*Step,Belt.Y,Step-Gap,Belt.H};
            }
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
                if (Actions[I].Contains(Point)) return {EZone::Action,I,V.Selected};
            if (V.Mode==EMode::Player)
            {
                for (int32 I=0;I<3;++I)
                    if (Mounts[I].Contains(Point))
                    {
                        const auto* P=AtSlot(V.Equipment,I);
                        return {EZone::Equipment,I,P ? P->Id : 0};
                    }
            }
            const bool InPack=Pack.Contains(Point);
            if (!InPack && !External.Contains(Point)) return {};
            const int32 Index=CellUnder((InPack ? Pack : External).Inside(),Point);
            if (Index==INDEX_NONE) return {};
            const auto* P=AtCell(InPack ? V.Pack : V.External,Index);
            return {InPack ? EZone::Pack : EZone::External,Index,P ? P->Id : 0};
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

    // Stroke only, following the same rounded corners as Panel, so a translucent face stays clean.
    void Outline(const FClay& B,const FArea& A,FLinearColor C,float Thickness=2,float Radius=7)
    {
        const float Inset=Thickness*.5f;
        const float X=A.X+Inset,Y=A.Y+Inset,W=A.W-Thickness,H=A.H-Thickness;
        if (W<=0 || H<=0) return;
        const float R=FMath::Min3(FMath::Max(Radius-Inset,0.f),W*.5f,H*.5f);
        const FVector2D Centers[]={{X+W-R,Y+R},{X+W-R,Y+H-R},{X+R,Y+H-R},{X+R,Y+R}};
        constexpr int32 Steps=6;
        TArray<FVector2D,TInlineAllocator<4*(Steps+1)>> Points;
        for (int32 Corner=0;Corner<4;++Corner)
            for (int32 Step=0;Step<=Steps;++Step)
            {
                const float Angle=(Corner-1+float(Step)/Steps)*(UE_PI*.5f);
                Points.Add(Centers[Corner]+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*R);
            }
        for (int32 I=0;I<Points.Num();++I)
        {
            const auto& P=Points[I];
            const auto& Q=Points[(I+1)%Points.Num()];
            B.Line(P.X,P.Y,Q.X,Q.Y,C,Thickness);
        }
    }

    int32 Rank(const FItem& I) { return FMath::Min(int32(I.Rarity),int32(ShadyportFieldGrid::Legendary)); }
    FString Size(const FItem& I) { return FString::Printf(TEXT("%d×%d"),int32(I.Width),int32(I.Height)); }

    void Art(const FClay& B,const FItem& I,const FArea& A)
    {
        if (I.bMissionCase && B.BrumaIcon(EBrumaIcon::Luggage,A.CX(),A.CY(),FMath::Min(A.W,A.H))) return;
        if (I.Icon && I.Icon->GetSizeX()>0 && I.Icon->GetSizeY()>0)
        {
            const float Scale=FMath::Min(A.W/I.Icon->GetSizeX(),A.H/I.Icon->GetSizeY());
            const float W=Scale*I.Icon->GetSizeX(),H=Scale*I.Icon->GetSizeY();
            B.HUD.DrawTexture(I.Icon,(A.CX()-W*.5f)*B.Scale,(A.CY()-H*.5f)*B.Scale,
                W*B.Scale,H*B.Scale,0,0,1,1,FLinearColor::White,BLEND_Translucent);
            return;
        }

        if (I.UtilityIndex!=INDEX_NONE)
        {
            static const TCHAR* const Tags[]={TEXT("SM"),TEXT("HE"),TEXT("FL"),TEXT("FI"),TEXT("SI"),TEXT("GA"),TEXT("DE")};
            const float S=FMath::Min(A.W,A.H)/32.f;
            const float X=A.CX(),Y=A.CY();
            const auto Tint=Caldeira::Color(I.UtilityIndex);
            B.Panel(X-5*S,Y-14*S,10*S,6*S,Tint,2*S);
            B.Line(X,Y-14*S,X+10*S,Y-14*S,Tint,2*S);
            B.Line(X+10*S,Y-14*S,X+13*S,Y-2*S,Tint,2*S);
            B.Panel(X-10*S,Y-9*S,20*S,23*S,Tint,7*S);
            if (I.UtilityIndex<int32(UE_ARRAY_COUNT(Tags)))
                B.Label(Tags[I.UtilityIndex],X,Y+2*S,10*S,Deep,18*S,true);
            return;
        }

        // Stable fallback for an item whose texture is not available yet.
        const float R=FMath::Min(A.W,A.H)*.31f;
        const auto Tint=Tints[Rank(I)];
        B.Shape(A.CX(),A.CY(),R,true,Tint.CopyWithNewOpacity(.24f));
        B.Label(I.Name.Left(2).ToUpper(),A.CX(),A.CY(),FMath::Min(25.f,R),Tint,A.W*.8f,true);
    }

    void Badge(const FClay& B,float X,float Y,int32 Key,bool Active=false)
    {
        B.Panel(X,Y,19,18,Active ? White : Gold,4);
        B.Label(ShadyportKeys::Name(ShadyportKeys::Slot(Key)),X+9.5f,Y+9,13,Deep,17,true);
    }

    void Plus(const FClay& B,const FArea& A,bool Hover)
    {
        const auto Color=Hover ? Gold : Paint(0xa8bdd0,.4f);
        B.Line(A.CX()-4,A.CY(),A.CX()+4,A.CY(),Color,1.6f);
        B.Line(A.CX(),A.CY()-4,A.CX(),A.CY()+4,Color,1.6f);
    }


    void HeadingMark(const FClay& B,EZone Zone,float X,float Y,FLinearColor C)
    {
        const auto Stroke=[&](float X1,float Y1,float X2,float Y2)
        {
            B.Line(X+X1,Y+Y1,X+X2,Y+Y2,C,1.8f);
        };
        if (Zone==EZone::Hotbar)
        {
            Stroke(2,-10,-7,2); Stroke(-7,2,0,2); Stroke(0,2,-1,10);
            Stroke(-1,10,8,-2); Stroke(8,-2,1,-2); Stroke(1,-2,2,-10);
        }
        else if (Zone==EZone::Equipment)
        {
            for (float D : {-1.f,1.f})
            {
                Stroke(0,-5,4*D,-9); Stroke(4*D,-9,8*D,-9); Stroke(8*D,-9,10*D,-3);
                Stroke(10*D,-3,7*D,-1); Stroke(7*D,-1,7*D,9);
            }
            Stroke(-7,9,7,9); Stroke(-4,1,4,1); Stroke(-4,5,4,5);
        }
        else
        {
            const bool Pack=Zone==EZone::Pack;
            Frame(B,{X-8,Y-6,16,15},C,Deep,1.6f,Pack ? 5 : 2);
            if (Pack)
            {
                Stroke(-3,-6,-3,-9); Stroke(-3,-9,3,-9); Stroke(3,-9,3,-6);
                Stroke(-4,2,4,2); Stroke(-3,5,3,5);
            }
            else
            {
                Stroke(-10,-8,10,-8); Stroke(-8,-4,8,-4); Stroke(-3,0,3,0);
            }
        }
    }

    void Heading(const FClay& B,const FArea& A,EZone Zone,const FString& Title,
        const FString& Caption,int32 Used,int32 Capacity,EBrumaIcon Icon=EBrumaIcon::None)
    {
        const auto Accent=Zone==EZone::Pack || Zone==EZone::Hotbar ? Gold : Teal;
        Frame(B,A,Paint(0x4d627c,.55f),Paint(0x0f1c2e,.93f),1,12);
        const float Y=A.Y+Header*.5f;
        if (!B.BrumaIcon(Icon,A.X+23,Y,22)) HeadingMark(B,Zone,A.X+23,Y,Accent);
        const float Room=A.W-137;
        const float TitleWidth=FMath::Min(Room*.65f,FMath::Max(67.f,ShadyportText::Show(Title).Len()*13.f));
        B.Title(Title,A.X+42,Y,24,White,TitleWidth);
        B.Label(Caption,A.X+52+TitleWidth,Y+1,15,Pale,Room-TitleWidth);
        B.Label(FString::Printf(TEXT("%d / %d"),Used,Capacity),A.X+A.W-44,Y,17,Accent,73,true);
    }

    void DrawCard(const FClay& B,const FView& V,const FArea& A,const FItem& I,bool Hover,bool Mounted)
    {
        const auto Tint=Tints[Rank(I)];
        const bool Chosen=V.Selected==I.Id;
        const auto Edge=Chosen ? Gold : Hover ? White : Paint(0xa8bdd0,.20f);
        const auto Face=Chosen ? Paint(0x24364f) : Hover ? Paint(0x2a3f5c) :
            Rank(I)==ShadyportFieldGrid::Legendary ? Paint(0x3a3424,.93f) : Paint(0x1b2c44,.88f);
        Frame(B,A,Edge,Face,Chosen || Hover ? 2 : 1);
        if (!Chosen)
            B.Line(A.X+4,A.Y+A.H-1.4f,A.X+A.W-4,A.Y+A.H-1.4f,Tint,2);
        const float Top=Mounted ? 14.f : 3.f;
        Art(B,I,{A.X+4,A.Y+Top,A.W-8,A.H-Top-23});
        const float Mid=Mounted ? A.X+A.W-6 : A.CX();
        if (Mounted)
            B.Label(I.Name,Mid-A.W*.35f,A.Y+A.H-15,16,White,A.W*.67f,true);
        else
            B.Label(I.Name,Mid,A.Y+A.H-14,15,White,A.W-6,true);

        if (!Mounted && (I.Width>1 || I.Height>1))
        {
            B.Panel(A.X+A.W-37,A.Y+5,32,17,Paint(0x060d18,.86f),4);
            B.Label(Size(I),A.X+A.W-21,A.Y+13.5f,12,Tint,29,true);
        }
        if (const auto* Key=Find(V.Hotbar,I.Id))
            Badge(B,Mounted ? A.X+A.W-24 : A.X+5,A.Y+5,Key->Cell);
        if (V.Dragged==I.Id) Fill(B,A,Paint(0x060d18,.58f));
    }

    void DrawGrid(const FClay& B,const FView& V,const FArea& A,EZone Zone,const FHit& Over)
    {
        const bool Personal=Zone==EZone::Pack;
        const auto& Items=Personal ? V.Pack : V.External;
        int32 Used=0,Count=0;
        for (const auto& I:Items)
        {
            if (!I.Id) continue;
            Used+=I.Width*I.Height;
            ++Count;
        }
        FString Title=Personal ? TEXT("Backpack") : V.SourceName;
        if (Title.IsEmpty()) Title=V.Mode==EMode::Vehicle ? TEXT("Trunk") : TEXT("Loot");
        FString Caption=TEXT("On you");
        if (!Personal)
        {
            Caption=V.SourceDetail;
            if (!Caption.IsEmpty()) Caption+=TEXT(" · ");
            Caption+=FString::Printf(TEXT("%d %s"),Count,Count==1 ? TEXT("item") : TEXT("items"));
        }
        const auto Icon=!Personal && V.Mode==EMode::Vehicle ? EBrumaIcon::Car : EBrumaIcon::None;
        Heading(B,A,Zone,Title,Caption,Used,Columns*Rows,Icon);
        const auto Area=A.Inside();
        for (int32 N=0;N<Columns*Rows;++N)
        {
            const auto* I=AtCell(Items,N);
            const bool Hover=!V.Dragged && Over.Zone==Zone && Over.Cell==N;
            if (!I)
            {
                const auto R=CellArea(Area,N);
                Frame(B,R,Hover ? White : Paint(0xa8bdd0,.13f),Paint(0x0a1524,Hover ? .95f : .68f));
                Plus(B,R,Hover);
            }
            else if (N==I->Cell)
            {
                const int32 W=FMath::Clamp(int32(I->Width),1,Columns-N%Columns);
                const int32 H=FMath::Clamp(int32(I->Height),1,Rows-N/Columns);
                DrawCard(B,V,CellArea(Area,N,W,H),*I,!V.Dragged && Over.Zone==Zone && Over.Id==I->Id,false);
            }
        }
    }

    int32 Occupied(const TArray<FItem>& Items)
    {
        int32 Count=0;
        for (const auto& I:Items) if (I.Id) ++Count;
        return Count;
    }

    void DrawEquipment(const FClay& B,const FView& V,const FLayout& L,const FHit& Over)
    {
        Heading(B,L.Equipment,EZone::Equipment,TEXT("Equipment"),TEXT("Weapons and vest"),Occupied(V.Equipment),3);
        static const TCHAR* const MountNames[]={TEXT("PRIMARY"),TEXT("SECONDARY##weapon"),TEXT("VEST")};
        for (int32 N=0;N<3;++N)
        {
            const auto& A=L.Mounts[N];
            const bool Hover=!V.Dragged && Over.Zone==EZone::Equipment && Over.Cell==N;
            if (const auto* I=AtSlot(V.Equipment,N)) DrawCard(B,V,A,*I,Hover,true);
            else
            {
                Frame(B,A,Hover ? White : Paint(0xa8bdd0,.2f),Paint(0x0a1524,.94f));
                Plus(B,A,Hover);
            }
            B.Label(MountNames[N],A.X+10,A.Y+14,12,Pale,A.W-40);
        }
    }

    // A dose still waiting: the slot darkens from the top as the wait runs out and shows the seconds left.
    void Cooldown(const FClay& B,const FArea& A,float Wait)
    {
        const float Share=FMath::Clamp(Wait/float(ShadyportTrade::CocaineWait),0.f,1.f);
        B.Panel(A.X+2,A.Y+2,A.W-4,(A.H-4)*Share,Paint(0x0c1726,.70f),3);
        B.Label(FString::Printf(TEXT("%d s"),FMath::CeilToInt32(Wait)),A.CX(),A.CY()-4,17,ShadyportHUDCanvas::Sand,A.W-6,true);
    }

    // Draws a texture fitted into an area, keeping its proportions.
    void Fit(const FClay& B,UTexture2D* Texture,const FArea& A,FLinearColor Tint)
    {
        if (!Texture || Texture->GetSizeX()<=0 || Texture->GetSizeY()<=0) return;
        const float Scale=FMath::Min(A.W/Texture->GetSizeX(),A.H/Texture->GetSizeY());
        const float W=Scale*Texture->GetSizeX(),H=Scale*Texture->GetSizeY();
        B.HUD.DrawTexture(Texture,(A.CX()-W*.5f)*B.Scale,(A.CY()-H*.5f)*B.Scale,W*B.Scale,H*B.Scale,0,0,1,1,Tint,BLEND_Translucent);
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

    UTexture2D* Ghost(int32 Slot)
    {
        static const TCHAR* const Names[]={TEXT("Rifle"),TEXT("Pistol"),nullptr,nullptr,TEXT("Grenade"),TEXT("Heal")};
        static TWeakObjectPtr<UTexture2D> Loaded[MaxKeys];
        if (Slot<0 || Slot>=MaxKeys || !Names[Slot]) return nullptr;
        if (!Loaded[Slot].IsValid())
        {
            const FString Asset=FString::Printf(TEXT("T_Hotbar_Ghost_%s"),Names[Slot]);
            Loaded[Slot]=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/HUD/Hotbar/%s.%s"),*Asset,*Asset),
                nullptr,LOAD_NoWarn|LOAD_Quiet);
        }
        return Loaded[Slot].Get();
    }

    // Closed hotbar, approved study 01 (.runtime/previews/shadyport-hotbar-02): neutral translucent boxes, the item
    // in hand outlined in lime with its rounds in the corner, the key under each slot and the backpack after a divider.
    // Empty dedicated slots show the silhouette of what they take (rifle, pistol, grenade, medkit); free slots an X.
    void DrawClosedBar(const FClay& B,const FView& V,const FLayout& L)
    {
        const float U=L.Keys[0].H/52.f;
        const auto Lime=Paint(0xc9e35b);
        const auto Box=[&](const FArea& A,FLinearColor C){ B.Panel(A.X,A.Y,A.W,A.H,C,3*U); };
        const auto Key=[&](float CX,float Top,const FString& Name,FLinearColor C,float Alpha)
        {
            const float W=FMath::Max(18.f,8.f+7.f*ShadyportText::Show(Name).Len())*U;
            const FArea A{CX-W*.5f,Top,W,18*U};
            Box(A,Paint(0xffffff,.36f*Alpha));
            B.Panel(A.X+U,A.Y+U,A.W-2*U,A.H-2*U,Paint(0x0c1726,.85f*Alpha),2*U);
            B.Label(Name,A.CX(),A.CY(),12*U,C.CopyWithNewOpacity(Alpha),W-4*U,true);
        };
        const auto Slot=[&](const FArea& A,const FItem* I,int32 N,bool Open)
        {
            const bool Active=I && V.ActiveSlot==N;
            // An occupied slot fades from the neutral box at the top to the colour of its rarity card
            // (T_Weapon_<Name>_<Rarity>) at the bottom, keeping the opacity of the neutral box.
            static const uint32 Shades[]={0x707d88,0x1f8a3e,0x1f5fc4,0x7a3cc8,0xc0202e,0xd09a1a};
            static_assert(UE_ARRAY_COUNT(Shades)==ShadyportFieldGrid::RarityCount);
            const float Opacity=Active ? .70f : Open ? .65f : .40f;
            const auto Neutral=Active ? Paint(0x7c7a74,Opacity) : Paint(0x3a3438,Opacity);
            if (I) FadePanel(B,A,Neutral,Paint(Shades[Rank(*I)],Opacity),3*U);
            else Box(A,Neutral);
            if (Active) Outline(B,A,Lime,2*U,3*U);
            if (I)
            {
                const bool Weapon=I->Ammo.Capacity>0 || N==-1 && I->Cutout;
                const float Alpha=Active ? 1.f : .55f;
                if (I->Cutout)
                    Fit(B,I->Cutout,{A.CX()-A.W*.42f,A.CY()-A.H*.39f,A.W*.84f,A.H*.78f},FLinearColor(1,1,1,Alpha));
                else
                    Art(B,*I,{A.CX()-A.W*.37f,A.CY()-A.H*.37f,A.W*.74f,A.H*.74f});
                if (Weapon && Active)
                {
                    const auto& Ammo=I->Ammo;
                    const auto Color=Ammo.Reload>=0 ? Paint(0xa8bdd0) : Ammo.Loaded<=3 ? Paint(0xff6b3d) : White;
                    B.DrawLabel(FString::Printf(TEXT("%d|%d"),Ammo.Loaded,Ammo.Capacity),A.X+A.W-5*U,A.Y+A.H-11*U,13.5f*U,Color,
                        A.W-10*U,2,ShadyportType::EFace::Label,0,Paint(0x000000,.85f));
                }
                if (I->Wait>0) Cooldown(B,A,I->Wait);
            }
            else if (UTexture2D* Silhouette=N>=0 ? Ghost(N) : nullptr)
            {
                const float Alpha=Open ? (N<2 ? .26f : .30f) : .15f;
                const FArea Room=N<2 ? FArea{A.CX()-A.W*.42f,A.CY()-A.H*.39f,A.W*.84f,A.H*.78f} : FArea{A.CX()-17*U,A.CY()-17*U,34*U,34*U};
                Fit(B,Silhouette,Room,FLinearColor(1,1,1,Alpha));
            }
            else if (N>=0)
            {
                const auto C=Paint(0xffffff,Open ? .42f : .22f);
                B.Line(A.CX()-5*U,A.CY()-5*U,A.CX()+5*U,A.CY()+5*U,C,1.7f*U);
                B.Line(A.CX()+5*U,A.CY()-5*U,A.CX()-5*U,A.CY()+5*U,C,1.7f*U);
            }
            if (N>=0) Key(A.CX(),A.Y+A.H+6*U,ShadyportKeys::Name(ShadyportKeys::Slot(N)),Active ? Lime : White,Open ? 1.f : .45f);
        };

        // A weapon picked up with both weapon slots full waits to the left of the bar.
        if (V.Unbound.Id) Slot({L.Keys[0].X-128*U,L.Keys[0].Y,122*U,52*U},&V.Unbound,-1,true);
        for (int32 N=0;N<MaxKeys;++N) Slot(L.Keys[N],N<V.SlotCount ? AtSlot(V.Hotbar,N) : nullptr,N,N<V.SlotCount);

        const auto& Last=L.Keys[MaxKeys-1];
        const float Divider=Last.X+Last.W+12*U;
        B.Panel(Divider,Last.Y,2*U,52*U,Paint(0xffffff,.70f),U);
        const FArea Bag{Divider+16*U,Last.Y,40*U,52*U};
        Box(Bag,Paint(0x3a3438,.65f));
        HeadingMark(B,EZone::Pack,Bag.CX(),Bag.CY()-3*U,White);
        const float Total=Columns*Rows,Share=FMath::Clamp(V.UsedCells/Total,0.f,1.f);
        B.Panel(Bag.X+9*U,Bag.Y+Bag.H-9*U,22*U,3*U,Paint(0xffffff,.25f),1.5f*U);
        if (Share>0) B.Panel(Bag.X+9*U,Bag.Y+Bag.H-9*U,22*U*Share,3*U,Share>=1 ? Paint(0xff6b3d) : White,1.5f*U);
        Key(Bag.CX(),Bag.Y+Bag.H+6*U,ShadyportKeys::Name(EShadyportAction::Inventory),White,1.f);
    }

    void DrawHotbar(const FClay& B,const FView& V,const FLayout& L,const FHit& Over)
    {
        if (V.Mode==EMode::Closed) { DrawClosedBar(B,V,L); return; }
        Heading(B,L.Quick,EZone::Hotbar,TEXT("Hotbar"),FString::Printf(TEXT("Utilities %d/%d"),V.UtilityCount,V.UtilityCapacity),Occupied(V.Hotbar),V.SlotCount);
        for (int32 N=0;N<V.SlotCount;++N)
        {
            const FArea A=L.Keys[N];
            const auto* I=AtSlot(V.Hotbar,N);
            const bool Active=I && V.ActiveSlot==N;
            const bool Hover=!V.Dragged && Over.Zone==EZone::Hotbar && Over.Cell==N;
            const auto Edge=Hover ? White : Paint(0xa8bdd0,.23f);
            const auto Face=Hover ? Paint(0x2a3f5c) : I ? Paint(0x1b2c44,.90f) : Paint(0x0a1524,.67f);
            Frame(B,A,Edge,Face,Active || Hover ? 2 : 1);
            if (I)
            {
                Art(B,*I,{A.X+5,A.Y+6,A.W-10,A.H-30});
                if (I->Ammo.Capacity) I->Ammo.Draw(B,I->Name,A.X,A.Y+A.H,A.W,Active);
                else B.Label(I->Name,A.CX(),A.Y+A.H-14,15,White,A.W-7,true);
                if (I->Wait>0) Cooldown(B,A,I->Wait);
            }
            else if (N>=4) B.Label(N==4 ? TEXT("Grenades") : TEXT("Healing"),A.CX(),A.CY(),14,White,A.W-8,true);
            else Plus(B,A,Hover);
            Badge(B,A.X+A.W-24,A.Y+5,N,Active);
        }
    }


    void DrawDetail(const FClay& B,const FView& V,const FLayout& L,const FHit& Over)
    {
        const auto& A=L.Detail;
        Frame(B,A,Paint(0x4d627c,.55f),Deep,1,10);
        const int32 Inspect=V.Dragged ? V.Dragged : Over.Id ? Over.Id : V.Selected;
        if (const auto* I=Visible(V,Inspect))
        {
            Art(B,*I,{A.X+8,A.Y+5,64,A.H-10});
            const FString Title=I->Detail.IsEmpty() || I->Name==I->Detail ? I->Name : I->Name+TEXT("  ·  ")+I->Detail;
            B.Label(Title,A.X+80,A.CY()-11,17,White,248);
            const FString Info=FString::Printf(TEXT("%s  ·  %s  ·  %d cr"),Levels[Rank(*I)],*Size(*I),I->Value);
            B.Label(Info,A.X+80,A.CY()+11,15,Tints[Rank(*I)],248);
        }
        else B.Note(TEXT("Select an item"),A.CX(),A.CY(),17,Pale,A.W-24,true);

        // Only the selection owns actions. Hovering another item previews its details.
        if (Inspect!=V.Selected || V.Dragged) return;
        for (int32 N=0;N<2;++N)
        {
            if (L.Labels[N].IsEmpty()) continue;
            const auto& Button=L.Actions[N];
            const bool Hover=Over.Zone==EZone::Action && Over.Cell==N;
            const bool Primary=N==0 || L.Labels[0].IsEmpty();
            if (Primary) ShadyportHUDCanvas::FTambor{{B}}.Round(Button.X+(Hover ? 3 : 0),Button.Y+3,Button.W,Button.H-6);
            else Frame(B,Button,Hover ? Gold : Pale,Paint(0x24364f),1.5f,6);
            B.Label(L.Labels[N],Button.CX()-(Primary ? 10 : 0),Button.CY(),16,Primary ? Deep : Hover ? Gold : White,Button.W-(Primary ? 34 : 12),true);
        }
    }

    void Highlight(const FClay& B,const FArea& A,FLinearColor Color)
    {
        Fill(B,A,Color.CopyWithNewOpacity(.24f));
        Outline(B,A,Color);
    }

    void DrawDrag(const FClay& B,const FView& V,const FLayout& L,const FHit& Over,float Width,float Height)
    {
        const auto* I=Visible(V,V.Dragged);
        if (!I) return;
        const auto Color=V.bCanDrop ? Paint(0x89ffca) : Paint(0xff8a72);
        if (Over.Zone==EZone::Hotbar) Highlight(B,L.Keys[Over.Cell],Color);
        else if (Over.Zone==EZone::Equipment) Highlight(B,L.Mounts[Over.Cell],Color);
        else if (Over.Zone==EZone::Pack || Over.Zone==EZone::External)
        {
            const auto Area=(Over.Zone==EZone::Pack ? L.Pack : L.External).Inside();
            const int32 Left=Over.Cell%Columns-V.GrabOffset.X,Top=Over.Cell/Columns-V.GrabOffset.Y;
            for (int32 Y=FMath::Max(0,Top);Y<FMath::Min(Rows,Top+I->Height);++Y)
                for (int32 X=FMath::Max(0,Left);X<FMath::Min(Columns,Left+I->Width);++X)
                    Highlight(B,CellArea(Area,Y*Columns+X),Color);
        }

        const float MouseX=float(V.Cursor.X),MouseY=float(V.Cursor.Y);
        const float X=FMath::Clamp(MouseX+194>Width ? MouseX-190 : MouseX+12,4.f,Width-182);
        const float Y=FMath::Clamp(MouseY<65 ? MouseY+12 : MouseY-62,4.f,Height-54);
        Frame(B,{X,Y,178,50},Color,Deep,1.5f);
        Art(B,*I,{X+5,Y+4,55,42});
        B.Label(I->Name,X+65,Y+15,16,White,107);
        B.Label(Size(*I),X+65,Y+35,14,Color,107);
    }
}

FHit Hit(const FView& View,float Width,float Height,FVector2D Position)
{
    if (Width<=0 || Height<=0) return {};
    return FLayout(View,Width,Height).Locate(View,Position);
}

void Draw(const ShadyportHUDCanvas::FClay& Board,const FView& View,float Width,float Height)
{
    if (Width<=0 || Height<=0) return;
    const FLayout Layout(View,Width,Height);
    const FHit Over=Layout.Locate(View,View.Cursor);
    if (View.Mode==EMode::Closed || View.Mode==EMode::Player)
        DrawHotbar(Board,View,Layout,Over);
    if (View.Mode!=EMode::Closed)
    {
        DrawGrid(Board,View,Layout.Pack,EZone::Pack,Over);
        if (View.Mode==EMode::Player) DrawEquipment(Board,View,Layout,Over);
        else DrawGrid(Board,View,Layout.External,EZone::External,Over);
        DrawDetail(Board,View,Layout,Over);
        if (View.Dragged) DrawDrag(Board,View,Layout,Over,Width,Height);
    }
    if (!View.Notice.IsEmpty())
    {
        const bool Closed=View.Mode==EMode::Closed;
        const float X=Closed ? Layout.Keys[View.SlotCount/2].CX() : Width*.5f;
        const float Y=Closed ? Layout.Keys[0].Y-41-62*ClosedUnit(Width,Height) : Layout.Pack.Y-41;
        Frame(Board,{X-182,Y,364,34},Paint(0xffc01a,.75f),Deep,1,6);
        Board.Note(View.Notice,X,Y+17,16,White,344,true);
    }
}

UTexture2D* WeaponCard(int32 Design,uint8 Rarity)
{
    if (Design<0 || Design>=Estaleiro::Count) return nullptr;
    Rarity=ShadyportFieldGrid::ClampRarity(Design,Rarity);
    static TMap<int32,TWeakObjectPtr<UTexture2D>> Cards;
    auto& Entry=Cards.FindOrAdd(Design*ShadyportFieldGrid::RarityCount+Rarity);
    if (!Entry.IsValid())
    {
        const FString Asset=FString::Printf(TEXT("T_Weapon_%s_%d"),Estaleiro::Designs[Design].Name,int32(Rarity));
        Entry=LoadObject<UTexture2D>(nullptr,
            *FString::Printf(TEXT("/Game/Shadyport/Art/Barro/HUD/Inventario/Armas/%s.%s"),*Asset,*Asset),nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    return Entry.Get();
}

UTexture2D* HotbarCutout(int32 Design)
{
    if (Design<0 || Design>=Estaleiro::Count) return nullptr;
    static TMap<int32,TWeakObjectPtr<UTexture2D>> Cutouts;
    auto& Entry=Cutouts.FindOrAdd(Design);
    if (!Entry.IsValid())
    {
        const FString Asset=FString::Printf(TEXT("T_Hotbar_%s"),Estaleiro::Designs[Design].Name);
        Entry=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/HUD/Hotbar/%s.%s"),*Asset,*Asset),
            nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    return Entry.Get();
}
}
