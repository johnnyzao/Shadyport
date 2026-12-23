#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportWorldMap.h"

class FSlateWindowElementList;
class UTexture;
struct FGeometry;

// STORE: a hard case on a bench of the basement, approved on 2026-12-23. What is chosen in the lid lies in the foam,
// and one tag carries every order. The objects are the level MenuBasement; AShadyportMenuScene moves the camera, the lid,
// the weapon and the lamps. Here: the page, its orders and the keys over the picture. ShadyportStorePrint.cpp writes the sheets.
// Every order goes to the simulated wallet of Commerce/ShadyportLocalCommerce. Nothing here talks to a payment service.
namespace ShadyportStoreCase
{
    enum ESpot : int32
    {
#define STORE_SPOT(Name,...) Spot##Name,
#include "ShadyportStoreSpots.inl"
#undef STORE_SPOT
        SpotCount
    };
    // Middle, half of the width and half of the height, from the hinge line with the case open. X away, Y right, Z up.
    struct FSpot { FVector Mid,Right,Up; FIntRect Area; };
    extern const FSpot Spots[SpotCount];
    constexpr int32 SheetWide=2048, SheetHigh=1460;

    // Pieces of the level, in the order of MenuScene::StoreParts.
    enum EPart : int32 { PartCase, PartLid, PartStruts, PartFoam, PartOffer=PartFoam+6, PartRolls=PartOffer+3, PartSpikes, PartBlank,
        PartTabs, PartFinishes, PartOffers, PartWant, PartOrigins, PartCollection, PartList, PartTag, PartCard, PartPacks, PartSlip, PartCount };

    constexpr float Length=ShadyportWorldMap::Length;
    // The case starts to open on the way. Seconds of its own clock: latches, lid leaving, lid up.
    constexpr float CaseAt=.7f, LatchOne=.33f, LatchTwo=.45f, LidFrom=.72f, LidTo=1.95f;

    // What the scene needs.
    struct FView
    {
        float Fly=0;        // 0 in the menu, Length in front of the case
        float Clock=0;      // of the case: 0 shut, LidTo open
        float Lid=0;        // 1 open
        float Close=0;      // 1 over the tag
        float Hold=0;       // 1 with the weapon in the hand
        float Yaw=0, Zoom=1;
        int32 Weapon=INDEX_NONE;    // finish in the foam
        bool bOriginal=false;
        uint32 Parts=0;
        bool There() const { return Fly>=Length; }
    };
    // A sheet as the camera sees it: X ahead, Y and Z already divided by the lens.
    struct FSeen
    {
        FVector Mid=FVector::ZeroVector,Right=FVector::ZeroVector,Up=FVector::ZeroVector;
        // U from the left and V from the bottom, 0 to 1. In the 1280 by 720 units of the menu.
        FVector2D At(double U,double V) const;
        bool Under(FVector2D Point,FVector2D& UV) const;
    };
    struct FCue { const TCHAR* Name; int32 Take; float Wait; };
    class FPad;

    enum class EAt : uint8 { Move, Main, Close, Inspect };
    enum ETab : int32 { TabFinishes, TabOffers, TabCredits, TabCollection, TabReceipts, TabCount };
    enum class EOp : uint8 { Buy, Gift, Refund };
    // Rows of the sheet of sets. 0 to 4 are the sets of this page.
    enum ERow : int32 { RowRole=-1, RowSave=5, RowAuto, RowRotate, RowRestore };
    enum class EAct : uint8 { None, Go, Update, Delete, Claim, Return, Previous, Next, Back, Favourite, Rotation, Inspect, Trial, Gift, Refund,
        Rename, Duplicate, Original, TurnLeft, TurnRight, ZoomIn, ZoomOut };
    constexpr int32 PackExact=-1;

    struct FCase
    {
        bool bOpen=false;
        FView View;
        float Rows=1;       // bar of the menu: 1 in place, 0 gone
        float Back=0;       // Esc hint
        TSharedPtr<FPad> Pad;
        // Filled by the panel before painting.
        mutable FSeen Seen[SpotCount];
        mutable bool bSeen=false;
        TArray<FCue> Cues;
        TMap<FName,int32> Takes;
        // A finish to try in the TestZone. The menu takes it and travels.
        int32 Trial=INDEX_NONE;

        EAt At=EAt::Move;
        int32 Tab=TabFinishes, Finish=0, Offer=1, Pack=1, Mini=0;
        bool bSets=false;   // Collection: the sheet of sets instead of the finishes
        int32 Row=RowRole, SetPage=0, Receipt=0, ReceiptPage=0;
        const TCHAR* Note=nullptr;

        // The product the credits are for, and where to go back to.
        int32 Want=INDEX_NONE, WantTab=0;
        EOp WantOp=EOp::Buy;
        bool bSoft=false;
        // Answer written on a pack: which one and what it says.
        int32 PaidPack=INDEX_NONE-1;
        const TCHAR* Paid=nullptr;

        bool bOrder=false, bDone=false;     // a tag in front of the player, and its order already answered
        int32 OrderId=INDEX_NONE;
        EOp Op=EOp::Buy;
        uint8 Result=0;                     // ShadyportSC::EResult

        // Name of a set being written. INDEX_NONE makes a new one.
        bool bNaming=false, bFresh=false, bSkip=false;
        int32 NameId=INDEX_NONE;
        FString Name;

        EAct Held=EAct::None;
        float HeldFor=0;
        float Turn=0, Spin=0;       // key held, and speed in degrees a second
        bool bDrag=false;
        FVector2D Down=FVector2D(-1), Last=FVector2D(-1);
        int32 Over=INDEX_NONE;
        TFunction<void(FCase&)> After;      // when the camera is back from the tag
        float GiftIn=-1;
        bool bWrite=true, bPortuguese=false;

        UTexture* Paper() const;
        void Cue(const TCHAR* Name,float Wait=0);
    };

    // bAtOnce: the camera is already over the case, coming back from the TestZone.
    void Open(FCase& C,int32 Finish=INDEX_NONE,bool bAtOnce=false);
    void Tick(FCase& C,float Dt);
    void Key(FCase& C,const FKey& Key,bool bRepeat);
    void KeyUp(FCase& C,const FKey& Key);
    void Type(FCase& C,TCHAR Letter);
    void MouseMove(FCase& C,FVector2D At);
    void MouseDown(FCase& C,FVector2D At);
    void MouseUp(FCase& C);
    void Wheel(FCase& C,float Delta);
    // Focus lost: nothing stays held.
    void Release(FCase& C);
    int32 Draw(const FCase& C,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer);

    // Shared with ShadyportStorePrint.cpp.
    int32 Item(const FCase& C);             // product of the tag, or INDEX_NONE
    int32 Need(const FCase& C);             // credits still missing for what is wanted
    bool ExactOn(const FCase& C);
    TArray<int32> Rows(const FCase& C);     // rows of the sheet of sets, from the top
    FString Say(const TCHAR* Text);
    FString Number(int64 Value);            // thousands apart, without a sign
    FString Price(int32 Amount);           // "1 200 SC"
    FString Euros(int32 Cents);
    TSharedRef<FPad> MakePad();
    void Write(FPad& Pad,const FCase& C);
    UTexture* Picture(const FPad& Pad);
}
