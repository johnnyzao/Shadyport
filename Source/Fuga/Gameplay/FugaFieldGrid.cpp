#include "FugaFieldGrid.h"
#include "FugaEstaleiro.h"
#include "FugaFacetas.h"
#include "FugaTrade.h"

namespace
{
    struct FTraits
    {
        const TCHAR* Detail;
        uint8 Rarity;
        uint8 Width;
        uint8 Height;
    };

    // Dimensions are explicit per item. The old market capacity still uses FugaTrade::Kit.
    constexpr FTraits TradeTraits[]={
        {TEXT(""),0,0,0},
        {TEXT("Mochila impermeável"),0,2,1},
        {TEXT("Mala de correio"),1,1,2},
        {TEXT("Mochila de caminhada"),2,2,2},
        {TEXT("Mala de sela"),3,2,2},
        {TEXT("Mochila de viagem"),4,2,1},
        {TEXT("Colete de trabalho"),0,2,2},
        {TEXT("Colete de flutuação"),0,2,2},
        {TEXT("Colete de carga"),2,2,2},
        {TEXT("Colete de proteção"),3,2,2},
        {TEXT("Colete de regata"),4,2,2},
        {TEXT("Rádio"),2,1,1},
        {TEXT("Bússola"),4,1,1},
        {TEXT("Estojo de reparação"),3,2,1},
        {TEXT("Cantil"),0,1,1},
        {TEXT("Ligadura"),0,1,1},
        {TEXT("Sardinhas"),1,1,1},
        {TEXT("Kit médico"),2,2,1},
        {TEXT("Termo de café"),3,1,2},
        {TEXT("Placa balística"),0,1,1}
    };
    static_assert(UE_ARRAY_COUNT(TradeTraits)==FugaTrade::Count);
    static_assert(FugaTrade::Count<=FugaFieldGrid::WeaponBase);
    static_assert(FugaFieldGrid::WeaponBase+Estaleiro::Count+Facetas::Count<=FugaFieldGrid::Silk);

    FTraits Traits(uint8 Kind)
    {
        using namespace FugaFieldGrid;
        if (FugaTrade::Valid(Kind)) return TradeTraits[Kind];
        if (IsWeapon(Kind))
        {
            const int32 Design=Kind-WeaponBase;
            if (Design>=Estaleiro::Count) return {TEXT("Faca"),2,1,1};
            return {Design==1 ? TEXT("Pistola") : TEXT("Arma principal"),2,2,1};
        }
        switch (Kind)
        {
        case Silk: return {TEXT("Retrosaria"),1,1,1};
        case Watch: return {TEXT("Ourivesaria"),3,2,1};
        case Case: return {TEXT("Valores do banco"),3,2,2};
        default: return {TEXT(""),0,0,0};
        }
    }

    bool Fits(int32 Cell,const FTraits& Shape)
    {
        using namespace FugaFieldGrid;
        return Shape.Width && Shape.Height && Cell>=0 && Cell<Capacity &&
            Cell%Columns+Shape.Width<=Columns && Cell/Columns+Shape.Height<=Rows;
    }

    bool Overlaps(int32 A,const FTraits& ShapeA,int32 B,const FTraits& ShapeB)
    {
        using FugaFieldGrid::Columns;
        const int32 AX=A%Columns,AY=A/Columns,BX=B%Columns,BY=B/Columns;
        return AX<BX+ShapeB.Width && BX<AX+ShapeA.Width && AY<BY+ShapeB.Height && BY<AY+ShapeA.Height;
    }
}

bool FugaFieldGrid::IsWeapon(uint8 Kind)
{
    return Kind>=WeaponBase && Kind<WeaponBase+Estaleiro::Count+Facetas::Count;
}

bool FugaFieldGrid::IsVest(uint8 Kind)
{
    return Kind>=FugaTrade::Lota && Kind<=FugaTrade::Ribeira;
}

bool FugaFieldGrid::Valid(uint8 Kind)
{
    return Traits(Kind).Width>0;
}

FugaFieldGrid::FDefinition FugaFieldGrid::Describe(uint8 Kind)
{
    const FTraits Shape=Traits(Kind);
    if (!Shape.Width) return {};

    const TCHAR* Name=TEXT("");
    int32 Value=0;
    if (FugaTrade::Valid(Kind))
    {
        Name=FugaTrade::ItemName(Kind);
        Value=FugaTrade::Price[Kind];
    }
    else if (IsWeapon(Kind))
    {
        const int32 Design=Kind-WeaponBase;
        Name=Design<Estaleiro::Count ? Estaleiro::Designs[Design].Name : Facetas::Designs[Design-Estaleiro::Count].Name;
    }
    else
    {
        switch (Kind)
        {
        case Silk: Name=TEXT("Seda"); Value=FugaTrade::Goods{1,0}.Value(); break;
        case Watch: Name=TEXT("Relógio"); Value=FugaTrade::Goods{0,1}.Value(); break;
        case Case: Name=TEXT("Mala"); Value=1200; break;
        }
    }
    return {Name,Shape.Detail,Value,Shape.Rarity,Shape.Width,Shape.Height};
}

bool FugaFieldGrid::CanPlace(const TArray<FFugaFieldItem>& Items,const FFugaFieldItem& Item,int32 Cell,int32 IgnoreId)
{
    const FTraits Shape=Traits(Item.Kind);
    if (Item.Id<=0 || !Fits(Cell,Shape)) return false;
    for (const FFugaFieldItem& Present : Items)
    {
        if (IgnoreId>0 && Present.Id==IgnoreId) continue;
        const FTraits OtherShape=Traits(Present.Kind);
        if (Present.Id<=0 || !Fits(Present.Cell,OtherShape) || Overlaps(Cell,Shape,Present.Cell,OtherShape)) return false;
    }
    return true;
}

int32 FugaFieldGrid::FirstFit(const TArray<FFugaFieldItem>& Items,const FFugaFieldItem& Item,int32 IgnoreId)
{
    for (int32 Cell=0;Cell<Capacity;++Cell)
        if (CanPlace(Items,Item,Cell,IgnoreId)) return Cell;
    return INDEX_NONE;
}

bool FugaFieldGrid::Insert(TArray<FFugaFieldItem>& Items,FFugaFieldItem Item,int32 Cell)
{
    if (Items.ContainsByPredicate([&Item](const FFugaFieldItem& Present){ return Present.Id==Item.Id; })) return false;
    if (Cell==INDEX_NONE)
    {
        Cell=FirstFit(Items,Item);
        if (Cell==INDEX_NONE) return false;
    }
    else if (!CanPlace(Items,Item,Cell)) return false;
    Item.Cell=uint8(Cell);
    Items.Add(Item);
    return true;
}

int32 FugaFieldGrid::Used(const TArray<FFugaFieldItem>& Items)
{
    int32 Total=0;
    for (const FFugaFieldItem& Item : Items)
    {
        const FTraits Shape=Traits(Item.Kind);
        Total+=Shape.Width*Shape.Height;
    }
    return Total;
}
