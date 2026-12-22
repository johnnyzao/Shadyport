#pragma once

#include "CoreMinimal.h"

// Final meshes of the furniture block kit, by model. Until every mesh of a piece is imported, its blocks stay.
// Tests/furniture_meshes.py compares each row with the prop.json of the piece: one FMove per line, plain numbers.
class UStaticMesh;

namespace ShadyportFurnitureMeshes
{
    struct FMove
    {
        const TCHAR* Suffix;
        FVector Pivot, Slide;
        double Yaw, Pitch;
        // Taken off instead of moved.
        bool bLifts=false;
    };
    struct FPiece
    {
        int32 Model;
        const TCHAR* Name;
        // What stays in place when the piece opens. Without it the whole piece is one mesh that never moves.
        const TCHAR* Body;
        // The closed piece is one mesh, lighter than its parts. False when the parts are always drawn.
        bool bClosedMesh;
        TArray<FMove,TInlineAllocator<3>> Moves;
    };

    // Moves go in the order of the groups in HouseBlocks.inl: drawers from the bottom, doors from -Y.
    inline const TArray<FPiece>& All()
    {
        static const TArray<FPiece> List={
            {0,TEXT("DrawerChest"),TEXT("_Body"),true,{
                {TEXT("_Drawer0"),FVector(0,0,0),FVector(32.64,0,0),0,0},
                {TEXT("_Drawer1"),FVector(0,0,0),FVector(32.64,0,0),0,0},
                {TEXT("_Drawer2"),FVector(0,0,0),FVector(32.64,0,0),0,0}}},
            {0,TEXT("DrawerChest"),TEXT("_Body"),true,{
                {TEXT("_Drawers"),FVector(0,0,0),FVector(32.64,0,0),0,0}}},
            {1,TEXT("Nightstand"),TEXT("_Body"),true,{
                {TEXT("_Drawer"),FVector(0,0,0),FVector(27.2,0,0),0,0}}},
            {2,TEXT("Wardrobe"),TEXT("_Body"),true,{
                {TEXT("_DoorRight"),FVector(26.2,-56.45,108.9),FVector(0,0,0),-98,0},
                {TEXT("_DoorLeft"),FVector(26.2,56.45,108.9),FVector(0,0,0),98,0}}},
            {3,TEXT("KitchenCabinet"),TEXT("_Body"),true,{
                {TEXT("_DoorRight"),FVector(14.2,-39.35,36),FVector(0,0,0),-98,0},
                {TEXT("_DoorLeft"),FVector(14.2,39.35,36),FVector(0,0,0),98,0}}},
            {5,TEXT("Bookcase"),nullptr,true,{}},
            {9,TEXT("CashRegister"),TEXT("_Body"),true,{
                {TEXT("_Drawer"),FVector(0,0,0),FVector(27.2,0,0),0,0}}},
            {10,TEXT("ShopShelf"),nullptr,true,{}},
            {11,TEXT("GlassCase"),TEXT("_Body"),false,{
                {TEXT("_Glass"),FVector(25.6,0,73),FVector(0,0,0),0,0,true}}},
            {14,TEXT("Locker"),TEXT("_Body"),true,{
                {TEXT("_Door"),FVector(23.1,-19.2,94),FVector(0,0,0),-98,0}}},
            {20,TEXT("GunCabinet"),TEXT("_Body"),true,{
                {TEXT("_DoorLeft"),FVector(25,-56.85,0),FVector(0,0,0),-98,0},
                {TEXT("_DoorRight"),FVector(25,56.85,0),FVector(0,0,0),98,0}}},
            {21,TEXT("WoodCrate"),TEXT("_Body"),true,{
                {TEXT("_Lid"),FVector(-44.4,0,86),FVector(0,0,0),0,100}}},
            {22,TEXT("ShippingContainer"),TEXT("_Body"),true,{
                {TEXT("_Left"),FVector(295.5,-112,0),FVector(0,0,0),-98,0},
                {TEXT("_Right"),FVector(295.5,112,0),FVector(0,0,0),98,0}}},
            {36,TEXT("Counter"),nullptr,true,{}},
            {37,TEXT("Bed"),nullptr,true,{}},
            {38,TEXT("Sofa"),nullptr,true,{}},
            {39,TEXT("Table"),nullptr,true,{}},
        };
        return List;
    }

    // First complete row of the model, or null while something is missing.
    const FPiece* Find(int32 Model);
    UStaticMesh* Load(const FPiece& Piece,const TCHAR* Suffix);
}
