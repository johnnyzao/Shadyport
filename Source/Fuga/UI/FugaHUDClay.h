#pragma once
#include "FugaHUDCanvas.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"

namespace FugaHUDCanvas
{
    // Same tile order as Tools/hud_barro.py. All dimensions below are reference canvas units.
    enum ReliefTile : int32
    {
        Petrol, Smoke, Porcelain, Terra, Jade, Recess, Cobalt, Ochre,
        Luggage, Lighthouse, WestLife, EastLife, Compass, Pointer, Motor, Azulejo,
        Ferry, Mixer, WestMedal, EastMedal, WestPip, EastPip, WhitePip, EmptyPip, SeaPip
    };
    // Row-major order in the 4 × 2 BrumaIcons texture.
    enum class EBrumaIcon : uint8 { Luggage, Car, Ferry, Lighthouse, Compass, None };

    struct FClay : FBoard
    {
        UTexture2D* Atlas;
        UTexture2D* BrumaAtlas=nullptr;

        bool BrumaIcon(EBrumaIcon Icon,float X,float Y,float Size,bool bBacked=false,float Angle=0) const
        {
            if (!BrumaAtlas || Icon==EBrumaIcon::None || Size<=0) return false;
            if (bBacked)
            {
                const float Plate=Size+4;
                Panel(X-Plate*.5f,Y-Plate*.5f,Plate,Plate,Paint(0x0C1726,.94f),Plate*.22f);
            }
            const int32 Cell=static_cast<int32>(Icon);
            HUD.DrawTexture(BrumaAtlas,(X-Size*.5f)*Scale,(Y-Size*.5f)*Scale,Size*Scale,Size*Scale,
                (Cell%4)*.25f,(Cell/4)*.5f,.25f,.5f,FLinearColor::White,BLEND_Translucent,
                1,false,Angle,FVector2D(.5,.5));
            return true;
        }

        void Stamp(ReliefTile Tile,float X,float Y,float W,float H,float Angle=0,
            float U=0,float V=0,float UW=128,float VH=128) const
        {
            if (!Atlas || W<=0 || H<=0) return;
            HUD.DrawTexture(Atlas,X*Scale,Y*Scale,W*Scale,H*Scale,((Tile%5)*128+U)/640.f,
                ((Tile/5)*128+V)/640.f,UW/640.f,VH/640.f,FLinearColor::White,BLEND_Translucent,
                1,false,Angle,FVector2D(.5,.5));
        }
        void Icon(ReliefTile Tile,float X,float Y,float Size,float Angle=0) const
        {
            Stamp(Tile,X-Size*.5f,Y-Size*.5f,Size,Size,Angle);
        }
        void Slab(float X,float Y,float W,float H,ReliefTile Tile=Petrol,float Edge=16) const
        {
            if (!Atlas) { Panel(X,Y,W,H,Ink,Edge); return; }
            const float E=FMath::Min3(Edge,W*.5f,H*.5f);
            const float P[]={0,E,W-E,W}, Q[]={0,E,H-E,H}, UV[]={0,32,96,128};
            for (int32 J=0;J<3;++J)
                for (int32 I=0;I<3;++I)
                    Stamp(Tile,X+P[I],Y+Q[J],P[I+1]-P[I],Q[J+1]-Q[J],0,
                        UV[I],UV[J],UV[I+1]-UV[I],UV[J+1]-UV[J]);
        }
        // Centre vertically on the requested baseline band at the actual viewport resolution.
        void Label(const FString& Value,float X,float MidY,float Pixels,FLinearColor Color=Ivory,
            float MaxWidth=0,bool Center=false,bool Heavy=false) const
        {
            if (Value.IsEmpty()) return;
            static const auto Body=MakeShared<FCompositeFont>(NAME_None,
                FPaths::ProjectContentDir()/TEXT("Slate/Fonts/Bricolage-SemiBold.ttf"),
                EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
            static const auto Title=MakeShared<FCompositeFont>(NAME_None,
                FPaths::ProjectContentDir()/TEXT("Slate/Fonts/ArchivoBlack.ttf"),
                EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
            const FSlateFontInfo Font(Heavy ? Title : Body,FMath::Max(7.f,Pixels*.75f*Scale));
            const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            const FVector2D Extent=Measure->Measure(Value,Font);
            const float FitScale=MaxWidth>0 && Extent.X>MaxWidth*Scale ? MaxWidth*Scale/Extent.X : 1.f;
            const FVector2D Pos(FMath::RoundToFloat(X*Scale-(Center ? Extent.X*.5f*FitScale : 0)),
                FMath::RoundToFloat(MidY*Scale-Extent.Y*.5f*FitScale));
            // UE 5.9 checks UFont for validity/cache type even with a custom Slate face.
            FCanvasTextStringViewItem Item(Pos,FStringView(Value),UEngine::GetMediumFont(),Color);
            Item.SlateFontInfo=Font;
            Item.Scale=FVector2D(FitScale,FitScale);
            Canvas.DrawItem(Item);
        }
        void Text(const FString& Value,float X,float Y,FLinearColor Color=Ivory,float Size=1.f,
            float MaxWidth=0.f,bool Center=false) const
        {
            Label(Value,X,Y+11*Size,17*Size,Color,MaxWidth,Center,Size>1.3f);
        }
        void Shade() const
        {
            HUD.DrawRect(Paint(0x071923,.68f),0,0,Canvas.SizeX,Canvas.SizeY);
        }
    };
}
