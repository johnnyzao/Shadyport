#pragma once

#include "FugaBruma.h"
#include "FugaSlotArt.h"
#include "FugaEstaleiro.h"
#include "FugaRange.h"

namespace FugaRangeUI
{
    using namespace FugaBruma;
    using namespace FugaRangePlay;

    inline const TCHAR* Name(int32 Id)
    {
        return Id<Estaleiro::Count ? Estaleiro::Designs[Id].Name : Facetas::Designs[Id-Estaleiro::Count].Name;
    }

    inline FVector2D Cell(int32 Slot) { return {260.+241*(Slot/5),244.+39*(Slot%5)}; }
    inline int32 Hit(FVector2D Pos,int32 Count)
    {
        for (int32 I=0;I<Count;++I)
        {
            const auto XY=Cell(I);
            if (In(Pos,XY.X,XY.Y,233,35)) return I;
        }
        return INDEX_NONE;
    }

    inline void Carried(const FPaper& D,const FFugaRange& R)
    {
        const int32 Count=R.Models.Num()+R.FacetItems.Num();
        for (int32 Id=0;Id<Count;++Id)
        {
            const bool Active=Id==R.Current();
            const int32 Row=Id/5, Column=Id%5, Columns=FMath::Min(5,Count-Row*5);
            const float X=1226-88*(Columns-Column),Y=602+Row*83-(Count>5 ? 83 : 0);
            const auto C=Active ? Gold : Ivory;
            D.Box(X,Y,84,60,RGB(0x081421,Active ? .74f : .52f),2);
            if (Active)
            {
                D.Line({{X,Y},{X+84,Y},{X+84,Y+60},{X,Y+60},{X,Y}},Gold,1.6f);
                D.Box(X,Y,84,2,Gold);
            }
            const float U=X+42,V=Y+23;
            constexpr float K=.72f;
            if (!R.Blind)
            {
                FugaSlotArt::ItemGlyph(Id>=Estaleiro::Count ? -2 : Id,
                    [&](float A,float B,float W,float H){D.Box(U+K*A,V+K*B,K*W,K*H,C);},
                    [&](float A,float B,float E,float F,float Size){D.Line({{U+K*A,V+K*B},{U+K*E,V+K*F}},C,K*Size);},
                    [&](float A,float B,float Radius){D.Box(U+K*(A-Radius),V+K*(B-Radius),Radius*2*K,Radius*2*K,C,Radius*K);});
                D.Label(U,Y+46,14,Name(Id),C,78,true);
            }
            else D.Label(U,Y+30,17,TEXT("•••"),C,70,true);
            D.Label(U,Y+73,14,FString::FromInt(Digit(Id)),C,30,true,true);
        }
    }

    inline void Readout(const FPaper& D,const FFugaRange& R,const APlayerController& PC)
    {
        D.Shade(0,0,1280,128,RGB(0x081421,.62f),RGB(0x081421,0));
        D.Shade(0,531,1280,189,RGB(0x081421,0),RGB(0x081421,.63f));
        D.Box(54,48,27,3,Gold);
        D.Label(92,50,14,TEXT("DOCA 07    /    TREINO"),Ivory,222,false,true);
        D.Label(54,84,28,R.Zones ? TEXT("Manequim") : R.Moving ? TEXT("Alvos móveis") : TEXT("Alvos fixos"),Ivory,310,false,true);
        if (R.Zones) D.Label(54,149,16,FString::Printf(TEXT("Cabeça   %d       Corpo   %d"),R.HeadHits,R.BodyHits),Ivory,310,false,true);
        if (R.NoticeUntil>R.Time) D.Label(54,119,17,R.Notice,Gold,344,false,true);
        const TCHAR* Captions[]={TEXT("ACERTOS"),TEXT("SÉRIE"),TEXT("MELHOR")};
        const FString Values[]={FString::Printf(TEXT("%d / %d"),R.Hits,R.Attempts),FString::FromInt(R.Chain),FString::FromInt(R.Best)};
        for(int J=0;J<3;++J)
        {
            D.Label(965+110*J,49,13,Captions[J],Ivory,105,true,true);
            D.Label(965+110*J,82,27,Values[J],J==1 ? Gold : Ivory,104,true,true);
        }
        // Keep the glove and the falling part clear of the quick selector.
        if ((!R.Zones || R.Facet.Showing()) && !R.ReloadStop) Carried(D,R);
        if (!R.Hand.IsValid() || R.Facet.Showing() || R.ScopeAim()>.65f) return;
        const auto& Supply=R.Supply();
        FVector2D Tip;
        int32 W=0,H=0;
        PC.GetViewportSize(W,H);
        const bool Visible=W>0 && H>0 && PC.ProjectWorldLocationToScreen(R.EquipmentAnchor,Tip,true)
            && Tip.X>0 && Tip.X<W && Tip.Y>0 && Tip.Y<H;
        const float Limit=R.Models.Num()+R.FacetItems.Num()>5 ? 471.f : 527.f;
        float X=1060,Y=Limit;
        if (Visible)
        {
            const FVector2D Local=(Tip/FVector2D(W,H)*D.G.GetLocalSize()-FVector2D(D.Origin))/D.S;
            const float U=Local.X,V=Local.Y;
            X=FMath::Clamp(U+48.f,712.f,1092.f);
            Y=FMath::Clamp(V-62.f,170.f,Limit);
            D.Line({{U,V},{X,Y}},Ivory,1.3f);
            D.Box(U-3,V-3,6,6,Gold,3);
        }
        D.Box(X-4,Y-63,147,95,RGB(0x081421,.62f),5);
        D.Line({{X,Y},{X+137,Y}},Ivory,1.3f);
        D.Label(X+4,Y-34,45,FString::Printf(TEXT("%02d"),Supply.Loaded),Supply.Loaded<3 ? Coral : Ivory,61,false,true);
        D.Label(X+70,Y-26,21,FString::Printf(TEXT("/ %02d"),Supply.Reserve),Ivory,80,false,true);
        const bool Reload=R.ReloadStop>R.ReloadStart && R.ReloadStop>0;
        const float Fraction=Reload ? float((R.Time-R.ReloadStart)/(R.ReloadStop-R.ReloadStart)) :
            float(Supply.Loaded)/R.Capacity(R.Index);
        D.Box(X,Y-1,137*FMath::Clamp(Fraction,0.f,1.f),3,Gold);
        D.Label(X+4,Y+19,14,Reload ? FString(TEXT("RECARGA")) : R.EquippedAt>R.Time ? FString(TEXT("TROCA")) :
            R.Blind ? FString() : FString(Name(R.Current())).ToUpper(),Ivory,140,false,true);
    }

    inline void Catalogue(const FPaper& Paper,const FFugaRange& R,FVector2D Mouse)
    {
        Paper.Label(260,220,16,TEXT("ESCOLHER ARMA OU FACA"),Gold);
        const int32 Count=R.Models.Num()+R.FacetItems.Num();
        const int32 Hover=Hit(Mouse,Count);
        for (int32 I=0;I<Count;++I)
        {
            const auto XY=Cell(I);
            const bool Active=I==R.Current();
            Paper.Box(XY.X,XY.Y,233,35,Active ? Gold : I==Hover ? RGB(0x354D59) : RGB(0x1C303E),4);
            Paper.Label(XY.X+20,XY.Y+17,17,FString::FromInt(Digit(I)),Active ? Night : Gold,0,true);
            Paper.Label(XY.X+43,XY.Y+17,17,R.Blind ? TEXT("•••") : Name(I),Active ? Night : Ivory,174);
        }
        const FString Extra=R.Facet.Showing() ? FString(TEXT("Q    Voltar à arma anterior")) :
            FString::Printf(TEXT("J    Pendente    /    %s"),Estaleiro::Tags[R.Pendant]);
        Paper.Label(260,460,17,Extra,Fog,R.Facet.Showing() ? 470 : 230);
        if (!R.Facet.Showing())
        {
            Paper.Box(501,442,233,36,In(Mouse,501,442,233,36) ? RGB(0x405765) : RGB(0x253C48),5);
            Paper.Label(617,460,17,TEXT("K    Acessórios"),Gold,210,true);
        }
    }
}
