#pragma once
#include "ShadyportHUDCanvas.h"
#include "CanvasTypes.h"
#include "Engine/Texture2D.h"
#include "ShadyportFonts.h"
#include "Fonts/FontMeasure.h"
#include "ShadyportText.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"

namespace ShadyportHUDCanvas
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

        void DrawAtlasTile(UTexture2D* Texture,float X,float Y,float W,float H,
            float U,float V,float UW,float VH,float Angle) const
        {
            float Left=X*Scale,Top=Y*Scale,Right=(X+W)*Scale,Bottom=(Y+H)*Scale;
            if (FMath::IsNearlyZero(Angle))
            {
                // Snap both edges so adjacent atlas patches share the same pixel boundary.
                Left=FMath::RoundToFloat(Left);
                Top=FMath::RoundToFloat(Top);
                Right=FMath::RoundToFloat(Right);
                Bottom=FMath::RoundToFloat(Bottom);
            }
            if (Right<=Left || Bottom<=Top) return;
            HUD.DrawTexture(Texture,Left,Top,Right-Left,Bottom-Top,U,V,UW,VH,
                FLinearColor::White,BLEND_Translucent,1,false,Angle,FVector2D(.5,.5));
        }

        bool BrumaIcon(EBrumaIcon Icon,float X,float Y,float Size,bool bBacked=false,float Angle=0) const
        {
            if (!BrumaAtlas || Icon==EBrumaIcon::None || Size<=0) return false;
            if (bBacked)
            {
                const float Plate=Size+4;
                Panel(X-Plate*.5f,Y-Plate*.5f,Plate,Plate,Paint(0x0C1726,.94f),Plate*.22f);
            }
            const int32 Cell=static_cast<int32>(Icon);
            DrawAtlasTile(BrumaAtlas,X-Size*.5f,Y-Size*.5f,Size,Size,
                (Cell%4)*.25f,(Cell/4)*.5f,.25f,.5f,Angle);
            return true;
        }

        void Stamp(ReliefTile Tile,float X,float Y,float W,float H,float Angle=0,
            float U=0,float V=0,float UW=128,float VH=128) const
        {
            if (!Atlas || W<=0 || H<=0) return;
            DrawAtlasTile(Atlas,X,Y,W,H,((Tile%5)*128+U)/640.f,
                ((Tile/5)*128+V)/640.f,UW/640.f,VH/640.f,Angle);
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
        void DrawLabel(const FString& Source,float X,float MidY,float Pixels,const FLinearColor& Color,
            float MaxWidth,int32 Align,ShadyportType::EFace Face,int32 Spacing,
            const FLinearColor& Shadow=FLinearColor::Transparent) const
        {
            if (Source.IsEmpty() || !Canvas.Canvas) return;
            const FString Value=ShadyportText::Show(Source);
            const float DPI=Canvas.Canvas->GetDPIScale();
            const float PointsPerPixel=.75f/DPI;
            int32 RasterPixels=FMath::Max(10,FMath::RoundToInt(Pixels*Scale*ShadyportType::Fit(Face)));
            FSlateFontInfo Font=ShadyportType::Font(Face,1.f);
            Font.Size=RasterPixels*PointsPerPixel;
            Font.LetterSpacing=Spacing;
            const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            FVector2D Extent=Measure->Measure(Value,Font,DPI);
            const float WidthLimit=MaxWidth*Scale;
            if (WidthLimit>0.f && Extent.X>WidthLimit)
            {
                // Fit at the final raster size so Canvas only rescales exceptionally narrow labels.
                RasterPixels=FMath::Max(8,FMath::FloorToInt(RasterPixels*WidthLimit/float(Extent.X)));
                Font.Size=RasterPixels*PointsPerPixel;
                Extent=Measure->Measure(Value,Font,DPI);
                while (RasterPixels>8 && Extent.X>WidthLimit)
                {
                    Font.Size=(--RasterPixels)*PointsPerPixel;
                    Extent=Measure->Measure(Value,Font,DPI);
                }
            }
            const float FitScale=WidthLimit>0.f && Extent.X>WidthLimit ? WidthLimit/Extent.X : 1.f;
            const FVector2D Pos(FMath::RoundToFloat(X*Scale-Align*.5f*Extent.X*FitScale)/DPI,
                FMath::RoundToFloat(MidY*Scale-Extent.Y*.5f*FitScale)/DPI);
            // UE 5.9 checks UFont for validity/cache type even with a custom Slate face.
            FCanvasTextStringViewItem Item(Pos,FStringView(Value),UEngine::GetMediumFont(),Color);
            Item.SlateFontInfo=Font;
            Item.Scale=FVector2D(FitScale,FitScale);
            if (Shadow.A>0.f)
            {
                Item.EnableShadow(Shadow,FVector2D(0,FMath::Max(1.f,FMath::RoundToFloat(1.8f*Scale))/DPI));
            }
            Canvas.DrawItem(Item);
        }

        void Label(const FString& Value,float X,float MidY,float Pixels,FLinearColor Color=Ivory,
            float MaxWidth=0,bool Center=false) const
        {
            DrawLabel(Value,X,MidY,Pixels,Color,MaxWidth,Center ? 1 : 0,ShadyportType::EFace::Label,0);
        }
        void Title(const FString& Value,float X,float MidY,float Pixels,FLinearColor Color=Ivory,
            float MaxWidth=0,bool Center=false) const
        {
            DrawLabel(Value,X,MidY,Pixels,Color,MaxWidth,Center ? 1 : 0,ShadyportType::EFace::Title,0);
        }
        // Sentences and explanations.
        void Note(const FString& Value,float X,float MidY,float Pixels,FLinearColor Color=Ivory,
            float MaxWidth=0,bool Center=false) const
        {
            DrawLabel(Value,X,MidY,Pixels,Color,MaxWidth,Center ? 1 : 0,ShadyportType::EFace::Text,0);
        }
        void Text(const FString& Value,float X,float Y,FLinearColor Color=Ivory,float Size=1.f,
            float MaxWidth=0.f,bool Center=false) const
        {
            Note(Value,X,Y+11*Size,17*Size,Color,MaxWidth,Center);
        }
        void Shade() const
        {
            HUD.DrawRect(Paint(0x071923,.68f),0,0,Canvas.SizeX,Canvas.SizeY);
        }
    };
}
