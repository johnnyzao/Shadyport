#include "FugaCity.h"
#include "FugaGallery.h"
#include "FugaConnection.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
    FString VaultFile()
    {
#if !UE_BUILD_SHIPPING
        FString Probe;
        if (FParse::Value(FCommandLine::Get(),TEXT("FugaBayProbe="),Probe) && !Probe.IsEmpty())
            return Probe+TEXT(".base");
#endif
        return FPaths::ProjectSavedDir()/TEXT("SaveGames/Base-v1.txt");
    }
    bool ValidEndpoint(const FString& Value)
    {
        FString Host,Port;
        if (!Value.Split(TEXT(":"),&Host,&Port) || Port.IsEmpty() || Port.Len()>5) return false;
        for (TCHAR C : Port) if (!FChar::IsDigit(C)) return false;
        const int32 Number=FCString::Atoi(*Port);
        if (Number<1 || Number>65535) return false;
        TArray<FString> Parts;
        Host.ParseIntoArray(Parts,TEXT("."),false);
        if (Parts.Num()!=4) return false;
        for (const FString& Part : Parts)
        {
            if (Part.IsEmpty() || Part.Len()>3 || FCString::Atoi(*Part)>255) return false;
            for (TCHAR C : Part) if (!FChar::IsDigit(C)) return false;
        }
        return true;
    }
}

bool FugaCity::FBase::Load()
{
    *this={};
    if (!IFileManager::Get().FileExists(*VaultFile())) return true;
    FString Data;
    if (!FFileHelper::LoadFileToString(Data,*VaultFile())) return false;
    return Decode(Data);
}

bool FugaCity::FBase::Decode(const FString& Data)
{
    *this={};
    if (Data.Len()>130) return false;
    TArray<FString> Values;
    Data.ParseIntoArray(Values,TEXT(","),false);
    if (Values.Num()!=4 && Values.Num()!=9) return false;
    FBase Next;
    int32* Fields[]={&Next.Credits,&Next.Hauls,&Next.Arrests,&Next.Deliveries,&Next.Owned,&Next.Pack,&Next.Vest};
    for (int32 I=0;I<Values.Num();++I)
    {
        if (Values[I].IsEmpty() || Values[I].Len()>10) return false;
        for (const TCHAR C : Values[I]) if (C<'0' || C>'9') return false;
        const int64 V=FCString::Atoi64(*Values[I]);
        if (I<7)
        {
            if (V>FugaTrade::Limit) return false;
            *Fields[I]=int32(V);
        }
        else if (V<=MAX_uint32) (I==7 ? Next.Carry : Next.Reserve)=uint32(V);
        else return false;
    }
    if (!Next.Check()) return false;
    *this=Next;
    return true;
}

FString FugaCity::FBase::Encode() const
{
    FString Data=FString::Printf(TEXT("%d,%d,%d,%d"),Credits,Hauls,Arrests,Deliveries);
    if (Owned || Carry || Reserve)
        Data+=FString::Printf(TEXT(",%d,%d,%d,%u,%u"),Owned,Pack,Vest,Carry,Reserve);
    return Data;
}

bool FugaCity::FBase::Save() const
{
    if (!Check()) return false;
    const FString Path=VaultFile(),Temp=Path+TEXT(".tmp");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    const FString Data=Encode();
    return FFileHelper::SaveStringToFile(Data,*Temp) && IFileManager::Get().Move(*Path,*Temp,true);
}

void AFugaGallery::BaseAction(FKey Key)
{
    if (Key==EKeys::Escape || (Key==EKeys::Enter && BaseRow==7))
    {
        bBase=false;
        Status.Reset();
        return;
    }
    if (Key==EKeys::Down || Key==EKeys::Up)
    {
        BaseRow=(BaseRow+(Key==EKeys::Down ? 1 : 7))%8;
        return;
    }
    if (Key==EKeys::BackSpace && BaseRow==4 && !Address.IsEmpty()) Address.LeftChopInline(1);
    if (Key!=EKeys::Enter) return;
    if (BaseRow<3) { BaseProfile=BaseRow; BaseRow=3; return; }
    if (BaseRow==4) { BaseRow=5; return; }
    if (BaseRow==5 && !ValidEndpoint(Address))
    {
        Status=TEXT("Usa um endereço IPv4 com porta, como 127.0.0.1:7777.");
        BaseRow=4;
        return;
    }
    auto* Link=GetGameInstance()->GetSubsystem<UFugaConnection>();
    Link->LastAddress=Address;
    Link->LastProfile=BaseProfile;
    Link->Notice.Reset();
    const bool bAdmin=BaseRow==6;
    const FString Options=FString::Printf(TEXT("Profile=%d%s%s"),BaseProfile,
        bAdmin ? TEXT("?Admin") : TEXT(""),
        bReduced ? TEXT("?Comfort") : TEXT(""));
    if (BaseRow==5)
    {
        Status=TEXT("A ligar à Baía…");
        ClientTravel(Address+TEXT("?")+Options,TRAVEL_Absolute);
    }
    else UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Baia"),true,Options);
}
