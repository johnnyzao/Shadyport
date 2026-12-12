#pragma once
#include "FugaAccessories.h"
#include "FugaRangeUI.h"

namespace FugaKitUI
{
    using namespace FugaBruma;
    inline int32 Hit(FVector2D At)
    {
        for (int32 I=0;I<12;++I)
            if (In(At,322+204*(I%4),207+102*(I/4),194,92)) return I;
        return INDEX_NONE;
    }
    inline void Draw(const FPaper& D,const FFugaRange& R,FVector2D Mouse)
    {
        const TCHAR* Groups[]={TEXT("Mira"),TEXT("Carregador"),TEXT("Boca")};
        const TCHAR* Levels[]={TEXT("DE ORIGEM"),TEXT("COMUM"),TEXT("ÉPICO"),TEXT("LENDÁRIO")};
        const FLinearColor Tints[]={Fog,Ivory,RGB(0xD5B8FF),Gold};
        const auto Bits=R.ActiveKit();
        const int32 Hover=Hit(Mouse);
        D.Box(112,67,1056,586,RGB(0x0C1C27,.985f),15);
        D.Box(146,105,24,3,Gold);
        D.Label(183,106,16,TEXT("DOCA 07     /     ESTALEIRO"),Gold);
        D.Label(146,154,39,TEXT("Acessórios"),Ivory);
        D.Label(910,114,15,TEXT("MODELO ATIVO"),Fog);
        D.Label(910,149,28,R.Blind ? TEXT("•••") : Estaleiro::Designs[R.Index].Name,Ivory,208);
        for (int32 Col=0;Col<4;++Col)
            D.Label(419+204*Col,188,15,Levels[Col],Tints[Col],185,true);
        for (int32 Row=0;Row<3;++Row)
        {
            const float Y=207+102*Row;
            D.Label(146,Y+33,14,FString::Printf(TEXT("0%d"),Row+1),Gold);
            D.Label(146,Y+58,21,Groups[Row],Ivory,164);
            for (int32 Col=0;Col<4;++Col)
            {
                const float X=322+204*Col;
                const bool On=FugaAccessories::Pick(Bits,Row)==Col;
                const bool Focus=(R.KitRow==Row && R.KitColumn==Col) || Row*4+Col==Hover;
                const auto Tint=Tints[Col];
                D.Box(X,Y,194,92,On ? RGB(0x345054) : Focus ? RGB(0x324B5D) : RGB(0x1B303C),7);
                if (On) D.Box(X+12,Y+12,7,7,Tint,3.5f);
                if (Focus) D.Box(X+10,Y+87,174,3,Gold);
                D.Label(X+97,Y+33,19,FugaAccessories::Name(Row,Col),On ? Tint : Ivory,171,true);
                FString Detail;
                if (Row==0)
                {
                    const TCHAR* Views[]={TEXT("Sem alteração"),TEXT("Janela aberta"),TEXT("Moldura reforçada"),TEXT("Vista mais próxima")};
                    Detail=Views[Col];
                }
                else if (Row==1) Detail=FString::Printf(TEXT("Capacidade   %d"),
                    FugaAccessories::Capacity(R.Profile().Capacity,uint8(Col<<2)));
                else Detail=Col==3 ? TEXT("Som mais discreto") : Col ? TEXT("Acabamento") : TEXT("Som original");
                D.Label(X+97,Y+61,15,Detail,Fog,174,true);
            }
        }
        D.Label(146,534,16,TEXT("As escolhas ficam guardadas para este modelo no treino e na Baía."),Ivory,841);
        D.Label(146,560,15,TEXT("Usa o rato ou as setas e Enter. Carrega em R no treino para preencher o espaço extra."),Fog,912);
        D.Box(146,585,288,44,In(Mouse,146,585,288,44) ? RGB(0x385361) : RGB(0x213642),6);
        D.Label(290,607,16,TEXT("Repor originais    Backspace"),Ivory,264,true);
        D.Box(858,585,268,44,In(Mouse,858,585,268,44) ? Ivory : Gold,6);
        D.Label(992,607,17,TEXT("Voltar ao treino    Esc"),Night,246,true);
    }
}
