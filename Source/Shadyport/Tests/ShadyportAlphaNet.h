#pragma once
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
class AShadyportCharacter;
class AShadyportGallery;
class AShadyportPlayerController;
class UShadyportConnection;

// Two real processes open and join an Alpha-Tester room from the menu. See Tests/AlphaNet.ps1.
struct FShadyportAlphaNet
{
    static void Start(UShadyportConnection& Link);
private:
    static void Tick(UShadyportConnection& Link);
    static void Menu(AShadyportGallery& Gallery);
    static void Host(UWorld& World);
    static void Guest(AShadyportPlayerController& PC,AShadyportCharacter& Runner);
    static FString Fault(const AShadyportPlayerController& PC,const AShadyportCharacter& Runner,int32 Plates);
};
#endif
