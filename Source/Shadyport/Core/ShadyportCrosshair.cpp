#include "ShadyportCrosshair.h"
#include "ShadyportSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Crc.h"

namespace
{
    using namespace ShadyportCrosshair;

    constexpr uint8 CodeVersion=1;
    constexpr int32 PayloadSize=20,CodeSize=PayloadSize+2,CodeLetters=36;
    constexpr TCHAR Prefix[]=TEXT("FUGA");
    constexpr TCHAR Letters[]=TEXT("0123456789ABCDEFGHJKMNPQRSTVWXYZ");
    constexpr TCHAR SaveKey[]=TEXT("Crosshair");

    int32 Digit(TCHAR C)
    {
        if (C=='O') C='0';
        if (C=='I' || C=='L') C='1';
        for (int32 I=0;I<32;++I) if (Letters[I]==C) return I;
        return INDEX_NONE;
    }

    uint16 Checksum(const uint8* Data) { return uint16(FCrc::MemCrc32(Data,PayloadSize)&0xffff); }

    struct FPen
    {
        TArray<FVertex>& Out;
        FLinearColor Tint;

        void Triangle(FVector2f A,FVector2f B,FVector2f C)
        {
            Out.Add({A,Tint});
            Out.Add({B,Tint});
            Out.Add({C,Tint});
        }
        void Rect(float X,float Y,float W,float H)
        {
            if (W<=0.f || H<=0.f) return;
            const FVector2f A(X,Y),B(X+W,Y),C(X+W,Y+H),D(X,Y+H);
            Triangle(A,B,C);
            Triangle(A,C,D);
        }
        // Same twelve sides as FBoard::Shape, which drew the original dot.
        void Disc(FVector2f Centre,float Radius)
        {
            constexpr int32 Sides=12;
            const auto At=[&](int32 I)
            {
                const float Angle=UE_TWO_PI*I/Sides;
                return Centre+FVector2f(FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
            };
            for (int32 I=0;I<Sides;++I) Triangle(Centre,At(I),At(I+1));
        }
        // Soft half-pixel edges keep thin curves clean.
        void Arc(FVector2f Centre,float Inner,float Outer,float From,float To)
        {
            if (To<=From || Outer<=0.f) return;
            Inner=FMath::Max(0.f,Inner);
            const float Radii[]={FMath::Max(0.f,Inner-.5f),Inner+.5f,FMath::Max(Inner+.5f,Outer-.5f),Outer+.5f};
            const float Alphas[]={0.f,1.f,1.f,0.f};
            const int32 Steps=FMath::Max(3,FMath::CeilToInt((To-From)/UE_TWO_PI*48.f));
            for (int32 I=0;I<Steps;++I)
            {
                const float A=FMath::Lerp(From,To,float(I)/Steps),B=FMath::Lerp(From,To,float(I+1)/Steps);
                const FVector2f DA(FMath::Cos(A),FMath::Sin(A)),DB(FMath::Cos(B),FMath::Sin(B));
                for (int32 Ring=0;Ring<3;++Ring)
                {
                    if (Radii[Ring+1]<=Radii[Ring]) continue;
                    const auto Near=Tint.CopyWithNewOpacity(Tint.A*Alphas[Ring]);
                    const auto Far=Tint.CopyWithNewOpacity(Tint.A*Alphas[Ring+1]);
                    const FVertex P{Centre+DA*Radii[Ring],Near},Q{Centre+DB*Radii[Ring],Near};
                    const FVertex R{Centre+DB*Radii[Ring+1],Far},T{Centre+DA*Radii[Ring+1],Far};
                    for (const FVertex& V : {P,Q,R,P,R,T}) Out.Add(V);
                }
            }
        }
        // Square ring without overlapping corners.
        void Frame(FVector2f Low,FVector2f High,float Width)
        {
            Rect(Low.X,Low.Y,High.X-Low.X,Width);
            Rect(Low.X,High.Y-Width,High.X-Low.X,Width);
            Rect(Low.X,Low.Y+Width,Width,High.Y-Low.Y-2*Width);
            Rect(High.X-Width,Low.Y+Width,Width,High.Y-Low.Y-2*Width);
        }
    };

    struct FState
    {
        FStyle Style;
        bool bLoaded=false;
    };
    FState& State()
    {
        static FState Value;
        return Value;
    }

    FString SlotKey(int32 Index) { return FString::Printf(TEXT("%sSlot%d"),SaveKey,Index+1); }

    bool ReadStyle(const FString& Key,FStyle& Out)
    {
        FString Code;
        return ShadyportSettings::UsesFile() && GConfig->GetString(ShadyportSettings::Section,*Key,Code,GGameUserSettingsIni) &&
            FStyle::Decode(Code,Out);
    }

    template<class T> T Valid(T Value) { return uint8(Value)<uint8(T::Count) ? Value : T(0); }
    int32 ValidSize(int32 Value) { return FMath::Clamp(FMath::RoundToInt(float(Value)/SizeStep)*SizeStep,MinSize,MaxSize); }
}

namespace ShadyportCrosshair
{
    void FStyle::Clamp()
    {
        Shape=Valid(Shape);
        Motion=Valid(Motion);
        Outline=Valid(Outline);
        Length=FMath::Clamp(Length,0,MaxLength);
        Thickness=FMath::Clamp(Thickness,1,MaxThickness);
        Gap=FMath::Clamp(Gap,MinGap,MaxGap);
        DotSize=ValidSize(DotSize);
        AimSize=ValidSize(AimSize);
    }

    FString FStyle::Encode() const
    {
        FStyle S=*this;
        S.Clamp();
        uint8 Data[CodeSize]={
            CodeVersion,
            uint8(uint8(S.Shape)|uint8(S.Motion)<<3|uint8(S.Outline)<<5|uint8(S.bCentreDot)<<7),
            uint8(uint8(S.bTee)|uint8(S.bAllyWarning)<<1|uint8(S.bAimCross)<<2),
            uint8(S.Length),uint8(S.Thickness),uint8(S.Gap+64),uint8(S.DotSize/SizeStep),uint8(S.AimSize/SizeStep),
            S.Color.R,S.Color.G,S.Color.B,S.Color.A,
            S.OutlineColor.R,S.OutlineColor.G,S.OutlineColor.B,S.OutlineColor.A,
            S.AimColor.R,S.AimColor.G,S.AimColor.B,S.AimColor.A
        };
        const uint16 Sum=Checksum(Data);
        Data[PayloadSize]=uint8(Sum>>8);
        Data[PayloadSize+1]=uint8(Sum);
        FString Code(Prefix);
        for (int32 I=0;I<CodeLetters;++I)
        {
            int32 Value=0;
            for (int32 Bit=I*5;Bit<I*5+5;++Bit)
                Value=(Value<<1)|(Bit<CodeSize*8 ? (Data[Bit/8]>>(7-Bit%8))&1 : 0);
            Code.AppendChar(Letters[Value]);
        }
        return Code;
    }

    bool FStyle::Decode(const FString& Text,FStyle& Out)
    {
        const FString Source=Text.Left(4096).ToUpper();
        constexpr int32 PrefixSize=UE_ARRAY_COUNT(Prefix)-1;
        for (int32 From=Source.Find(Prefix,ESearchCase::CaseSensitive);From!=INDEX_NONE;
            From=Source.Find(Prefix,ESearchCase::CaseSensitive,ESearchDir::FromStart,From+1))
        {
            if (From+PrefixSize+CodeLetters>Source.Len()) return false;
            uint8 Data[CodeSize]={};
            bool bValid=true;
            for (int32 I=0;I<CodeLetters && bValid;++I)
            {
                const int32 Value=Digit(Source[From+PrefixSize+I]);
                bValid=Value!=INDEX_NONE;
                for (int32 Bit=0;Bit<5 && bValid;++Bit)
                {
                    const int32 At=I*5+Bit;
                    if (At<CodeSize*8 && ((Value>>(4-Bit))&1)) Data[At/8]|=uint8(1<<(7-At%8));
                }
            }
            const uint16 Sum=uint16((Data[PayloadSize]<<8)|Data[PayloadSize+1]);
            if (!bValid || Data[0]!=CodeVersion || Sum!=Checksum(Data)) continue;
            FStyle S;
            S.Shape=EShape(Data[1]&7);
            S.Motion=EMotion((Data[1]>>3)&3);
            S.Outline=EOutline((Data[1]>>5)&3);
            S.bCentreDot=(Data[1]>>7)!=0;
            S.bTee=(Data[2]&1)!=0;
            S.bAllyWarning=(Data[2]&2)!=0;
            S.bAimCross=(Data[2]&4)!=0;
            S.Length=Data[3];
            S.Thickness=Data[4];
            S.Gap=int32(Data[5])-64;
            S.DotSize=Data[6]*SizeStep;
            S.AimSize=Data[7]*SizeStep;
            S.Color=FColor(Data[8],Data[9],Data[10],Data[11]);
            S.OutlineColor=FColor(Data[12],Data[13],Data[14],Data[15]);
            S.AimColor=FColor(Data[16],Data[17],Data[18],Data[19]);
            S.Clamp();
            Out=S;
            return true;
        }
        return false;
    }

    const TArray<FPreset>& Presets()
    {
        static const TArray<FPreset> List=[]
        {
            const auto Make=[](EShape Shape,EMotion Motion,int32 Length,int32 Gap,FColor Color)
            {
                FStyle S;
                S.Shape=Shape;
                S.Motion=Motion;
                S.Length=Length;
                S.Gap=Gap;
                S.Color=S.AimColor=Color;
                return S;
            };
            const FColor Salt(248,250,255),Cyan(74,216,232),Lime(184,242,90),Green(0,255,0);
            FStyle Tee=Make(EShape::Cross,EMotion::Static,7,3,Lime);
            Tee.bTee=Tee.bCentreDot=true;
            return TArray<FPreset>{
                {TEXT("Shadyport"),FStyle()},
                {TEXT("Dynamic quadrant"),Make(EShape::Quadrant,EMotion::Dynamic,11,8,Green)},
                {TEXT("Static cross"),Make(EShape::Cross,EMotion::Static,6,3,Cyan)},
                {TEXT("Dynamic cross"),Make(EShape::Cross,EMotion::Dynamic,8,4,Salt)},
                {TEXT("T cross"),Tee},
                {TEXT("Circle"),Make(EShape::Circle,EMotion::Shots,9,0,Cyan)}
            };
        }();
        return List;
    }

    const FStyle& Current()
    {
        FState& S=State();
        if (!S.bLoaded)
        {
            S.bLoaded=true;
            ReadStyle(SaveKey,S.Style);
        }
        return S.Style;
    }

    void Set(const FStyle& Style,bool bSave)
    {
        FState& S=State();
        S.bLoaded=true;
        S.Style=Style;
        S.Style.Clamp();
        if (bSave) Save();
    }

    void Save()
    {
        if (!ShadyportSettings::UsesFile()) return;
        GConfig->SetString(ShadyportSettings::Section,SaveKey,*Current().Encode(),GGameUserSettingsIni);
        ShadyportSettings::Save();
    }

    bool ReadSlot(int32 Index,FStyle& Out) { return ReadStyle(SlotKey(Index),Out); }

    void StoreSlot(int32 Index,const FStyle* Style)
    {
        if (!ShadyportSettings::UsesFile()) return;
        if (Style) GConfig->SetString(ShadyportSettings::Section,*SlotKey(Index),*Style->Encode(),GGameUserSettingsIni);
        else GConfig->RemoveKey(ShadyportSettings::Section,*SlotKey(Index),GGameUserSettingsIni);
        ShadyportSettings::Save();
    }

    float Opening(const FStyle& Style,float MovePixels,double ShotAge)
    {
        if (Style.Motion==EMotion::Static) return 0.f;
        const float Shot=ShotAge>=0. && ShotAge<1. ? 9.f*FMath::Exp(-10.f*float(ShotAge)) : 0.f;
        return Shot+(Style.Motion==EMotion::Dynamic ? FMath::Clamp(MovePixels,0.f,80.f) : 0.f);
    }

    void Build(const FStyle& Style,bool bThroughSight,float Pixel,float Dot,float Open,TArray<FVertex>& Out)
    {
        const bool bFull=Style.Outline==EOutline::Full,bHalf=Style.Outline==EOutline::Half;
        FPen Edge{Out,FLinearColor::FromSRGBColor(Style.OutlineColor)};
        if (bThroughSight && !Style.bAimCross)
        {
            const float Unit=Dot*Style.AimSize*.01f;
            if (bFull) Edge.Rect(-2*Unit,-2*Unit,4*Unit,4*Unit);
            if (bHalf) Edge.Rect(-2*Unit,-2*Unit,3*Unit,3*Unit);
            FPen Centre{Out,FLinearColor::FromSRGBColor(Style.AimColor)};
            Centre.Rect(-Unit,-Unit,2*Unit,2*Unit);
            return;
        }
        FPen Fill{Out,FLinearColor::FromSRGBColor(Style.Color)};
        if (Style.Shape==EShape::Dot)
        {
            const float Unit=Dot*Style.DotSize*.01f;
            if (bFull) Edge.Disc(FVector2f::ZeroVector,4.2f*Unit);
            if (bHalf) Edge.Disc(FVector2f(-.9f,-.9f)*Unit,2.9f*Unit);
            Fill.Disc(FVector2f::ZeroVector,2.4f*Unit);
            return;
        }

        const auto Whole=[&](float Value) { return float(FMath::RoundToInt(Value*Pixel)); };
        const float T=FMath::Max(1.f,Whole(float(Style.Thickness))),L=Whole(float(Style.Length));
        const float O=FMath::Max(1.f,Whole(1.f)),G=Whole(Style.Gap+Open);
        const float Low=-FMath::FloorToFloat(T*.5f),High=Low+T;

        // Outlines first, so no edge ever covers the fill of another part.
        for (int32 Pass=bFull || bHalf ? 0 : 1;Pass<2;++Pass)
        {
            FPen& Pen=Pass ? Fill : Edge;
            const float Before=Pass ? 0.f : O,After=Pass || bHalf ? 0.f : O;
            const auto Bar=[&](float X,float Y,float W,float H)
            {
                if (W>0.f && H>0.f) Pen.Rect(X-Before,Y-Before,W+Before+After,H+Before+After);
            };
            if (Style.Shape==EShape::Cross)
            {
                Bar(High+G,Low,L,T);
                Bar(Low-G-L,Low,L,T);
                Bar(Low,High+G,T,L);
                if (!Style.bTee) Bar(Low,Low-G-L,T,L);
            }
            else if (Style.Shape==EShape::Square)
            {
                const float R=FMath::Max(1.f,L+Whole(Open));
                if (Pass) Pen.Frame({Low-R,Low-R},{High+R,High+R},T);
                else if (bFull) Pen.Frame({Low-R-O,Low-R-O},{High+R+O,High+R+O},T+2*O);
                else Pen.Frame({Low-R-O,Low-R-O},{High+R,High+R},T+O);
            }
            else
            {
                const FVector2f Shift=!Pass && bHalf ? FVector2f(-O,-O)*.7f : FVector2f::ZeroVector;
                const float Grow=!Pass && bFull ? O : 0.f;
                const float R=FMath::Max(1.f,L+Whole(Open));
                const float Inner=R-T*.5f-Grow,Outer=R+T*.5f+Grow;
                if (Style.Shape==EShape::Circle) Pen.Arc(Shift,Inner,Outer,0.f,UE_TWO_PI);
                else
                {
                    // One arc per quadrant. The gap is the distance between neighbours.
                    const float Half=FMath::Max(0.f,Whole(float(Style.Gap))*.5f-Grow);
                    const float Cut=FMath::Asin(FMath::Min(.68f,Half/R));
                    for (int32 I=0;I<4;++I)
                        Pen.Arc(Shift,Inner,Outer,I*UE_HALF_PI+Cut,(I+1)*UE_HALF_PI-Cut);
                }
            }
            if (Style.bCentreDot) Bar(Low,Low,T,T);
        }
    }

    void BuildWarning(float Pixel,TArray<FVertex>& Out)
    {
        for (int32 Pass=0;Pass<2;++Pass)
        {
            FPen Pen{Out,FLinearColor::FromSRGBColor(Pass ? FColor(255,107,61) : FColor(12,23,38,217))};
            const float W=(Pass ? 1.5f : 3.f)*Pixel,R=(Pass ? 9.f : 10.5f)*Pixel*UE_INV_SQRT_2;
            for (const float Sign : {-1.f,1.f})
            {
                const FVector2f Tip(R,R*Sign),Side=FVector2f(-Sign,1.f)*UE_INV_SQRT_2*W;
                Pen.Triangle(Tip+Side,Tip-Side,-Tip-Side);
                Pen.Triangle(Tip+Side,-Tip-Side,-Tip+Side);
            }
        }
    }
}
