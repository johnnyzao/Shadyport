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
    // Rides on a move, or on the piece itself: the lock of a safe, the glass of a door. The lock runs before the door does.
    struct FExtra
    {
        const TCHAR* Suffix;
        FVector Pivot, Slide;
        // Degrees about X, from Y to Z.
        double Roll;
        // The move that carries it, or -1.
        int32 Of;
        // Its share of the lock time. Equal for a part that only rides. Whatever slides springs back once the door is open.
        double From, To;
        // Drawn with the closed mesh too. Glass, which has its own material.
        bool bAlways=false;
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
        TArray<FExtra> Extras={};
        bool HasLock() const { return Extras.ContainsByPredicate([](const FExtra& Each) { return Each.From<Each.To; }); }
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
            {4,TEXT("Fridge"),TEXT("_Body"),true,{
                {TEXT("_Door"),FVector(33.4,-34.4,97),FVector(0,0,0),-90,0}},{
                {TEXT("_Glass"),FVector(0,0,0),FVector(0,0,0),0,-1,0,0}}},
            {5,TEXT("Bookcase"),nullptr,true,{}},
            {7,TEXT("SmallSafe"),TEXT("_Body"),true,{
                {TEXT("_Door"),FVector(16.9,-20.8,19),FVector(0,0,0),-90,0}},{
                {TEXT("_Dial"),FVector(16,-1,19),FVector(0,0,0),300,0,0,.67},
                {TEXT("_Lever"),FVector(16,11.5,19),FVector(0,0,0),-80,0,.57,1},
                {TEXT("_Bolts"),FVector(0,0,0),FVector(0,-2.4,0),0,0,.67,1}}},
            {8,TEXT("LargeSafe"),TEXT("_Body"),true,{
                {TEXT("_Door"),FVector(37.75,-43.5,78),FVector(0,0,0),-90,0}},{
                {TEXT("_Dial"),FVector(36.5,0,104),FVector(0,0,0),300,0,0,.48},
                {TEXT("_Wheel"),FVector(36.5,0,78),FVector(0,0,0),216,0,.29,1},
                {TEXT("_Bolts"),FVector(0,0,0),FVector(0,-3.4,0),0,0,.48,1}}},
            {9,TEXT("CashRegister"),TEXT("_Body"),true,{
                {TEXT("_Drawer"),FVector(0,0,0),FVector(27.2,0,0),0,0}}},
            {10,TEXT("ShopShelf"),nullptr,true,{}},
            {11,TEXT("GlassCase"),TEXT("_Body"),false,{
                {TEXT("_Glass"),FVector(25.6,0,73),FVector(0,0,0),0,0,true}}},
            {12,TEXT("JewelryCounter"),TEXT("_Body"),false,{
                {TEXT("_Slider"),FVector(0,0,0),FVector(0,68,0),0,0}},{
                {TEXT("_Glass"),FVector(0,0,0),FVector(0,0,0),0,-1,0,0,true}}},
            {13,TEXT("ATM"),TEXT("_Body"),true,{
                {TEXT("_Door"),FVector(29.9,-33,79),FVector(0,0,0),-90,0}}},
            {14,TEXT("Locker"),TEXT("_Body"),true,{
                {TEXT("_Door"),FVector(23.1,-19.2,94),FVector(0,0,0),-98,0}}},
            {15,TEXT("FilingCabinet"),TEXT("_Body"),true,{
                {TEXT("_Drawer0"),FVector(0,0,0),FVector(45,0,0),0,0},
                {TEXT("_Drawer1"),FVector(0,0,0),FVector(45,0,0),0,0},
                {TEXT("_Drawer2"),FVector(0,0,0),FVector(45,0,0),0,0}}},
            {16,TEXT("Desk"),TEXT("_Body"),true,{
                {TEXT("_Drawer0"),FVector(0,0,0),FVector(45,0,0),0,0}}},
            {17,TEXT("PharmacyCabinet"),TEXT("_Body"),true,{
                {TEXT("_DoorRight"),FVector(17.4,-47.2,84),FVector(0,0,0),-90,0},
                {TEXT("_DoorLeft"),FVector(17.4,47.2,84),FVector(0,0,0),90,0}},{
                {TEXT("_GlassRight"),FVector(15.5,-23.6,84),FVector(0,0,0),0,0,0,0,true},
                {TEXT("_GlassLeft"),FVector(15.5,23.6,84),FVector(0,0,0),0,1,0,0,true}}},
            {18,TEXT("NursingCart"),TEXT("_Body"),true,{
                {TEXT("_Drawer0"),FVector(0,0,0),FVector(36,0,0),0,0},
                {TEXT("_Drawer1"),FVector(0,0,0),FVector(36,0,0),0,0},
                {TEXT("_Drawer2"),FVector(0,0,0),FVector(36,0,0),0,0}}},
            {19,TEXT("EvidenceBox"),TEXT("_Body"),true,{
                {TEXT("_Door"),FVector(19.9,-23.9,16),FVector(0,0,0),-90,0}}},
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
