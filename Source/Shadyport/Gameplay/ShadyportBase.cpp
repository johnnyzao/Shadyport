#include "Framework/Application/SlateApplication.h"
#include "ShadyportCharacter.h"
#include "HAL/PlatformApplicationMisc.h"
#include "ShadyportHomeMode.h"
#include "ShadyportMaps.h"
#include "ShadyportAlpha.h"
#include "ShadyportMenu.h"
#include "ShadyportSfx.h"
#include "ShadyportCity.h"
#include "ShadyportVault.h"
#include "ShadyportCar.h"
#include "ShadyportGallery.h"
#include "../Commerce/ShadyportSCOutfits.h"
#include "ShadyportConnection.h"
#include "ShadyportGuild.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#else
#include <cstdio>
#endif

namespace
{
    FString VaultFile()
    {
#if !UE_BUILD_SHIPPING
        FString Probe;
        if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),Probe) && !Probe.IsEmpty())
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

    using FVaultRecord=ShadyportVault::TRecord<FString>;
    // Keep an unwriteable receipt across controller destruction and travel. Never
    // let another visit proceed past it in this process without retrying the write.
    struct FUnwrittenReceipt { FString Data,Stamp; };
    TMap<FString,FUnwrittenReceipt> UnwrittenReceipts;

    bool VaultStamp(const FString& Path,FString& Stamp);

    bool WriteVaultFile(const FString& Path,const FString& Data,const FString* Expected=nullptr)
    {
        const FString Temp=Path+TEXT(".tmp");
        auto& Files=FPlatformFileManager::Get().GetPlatformFile();
        TUniquePtr<IFileHandle> File(Files.OpenWrite(*Temp));
        if (!File) return false;
        FTCHARToUTF8 Bytes(*Data);
        const bool Written=File->Write(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length()) && File->Flush(true);
        File.Reset();
        // IFileManager::Move can unlink the good copy before the rename fails.
        FString Stamp;
        if (Written && (!Expected || (VaultStamp(Path,Stamp) && Stamp==*Expected)))
        {
#if PLATFORM_WINDOWS
            if (::MoveFileExW(*Temp,*Path,MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
#else
            if (std::rename(TCHAR_TO_UTF8(*Temp),TCHAR_TO_UTF8(*Path))==0) return true;
#endif
        }
        Files.DeleteFile(*Temp);
        return false;
    }

    bool VaultStamp(const FString& Path,FString& Stamp)
    {
#if PLATFORM_WINDOWS
        HANDLE File=::CreateFileW(*Path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (File==INVALID_HANDLE_VALUE)
        {
            if (::GetLastError()!=ERROR_FILE_NOT_FOUND) return false;
            Stamp=TEXT("missing");
            return true;
        }
        BY_HANDLE_FILE_INFORMATION Info{};
        const bool Ok=::GetFileInformationByHandle(File,&Info)!=0;
        ::CloseHandle(File);
        if (!Ok || Info.nFileSizeHigh || Info.nFileSizeLow>512) return false;
        Stamp=FString::Printf(TEXT("%08x%08x%08x%08x"),uint32(Info.nFileIndexHigh),uint32(Info.nFileIndexLow),
            uint32(Info.ftLastWriteTime.dwHighDateTime),uint32(Info.ftLastWriteTime.dwLowDateTime));
#else
        const auto Info=IFileManager::Get().GetStatData(*Path);
        if (Info.FileSize>512) return false;
        Stamp=Info.bIsValid ? LexToString(Info.ModificationTime.GetTicks()) : FString(TEXT("missing"));
#endif
        return true;
    }
}

bool FShadyportVaultSession::Open()
{
    Path=FPaths::ConvertRelativePathToFull(VaultFile());
    if (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true)) return false;
    Lock.Reset(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*(Path+TEXT(".lock")),false,false));
    if (!Lock) return false;
    if (const auto* Receipt=UnwrittenReceipts.Find(Path))
    {
        if (!WriteVaultFile(Path+TEXT(".retry"),Receipt->Data,&Receipt->Stamp)) return false;
        UnwrittenReceipts.Remove(Path);
    }
    return Journal.Open(*this);
}

bool FShadyportVaultSession::Read(FString& Data,FString& Revision) const
{
    if (!VaultStamp(Path,Revision)) return false;
    ShadyportCity::FBase Base;
    if (Revision!=TEXT("missing"))
    {
        FString Raw,End;
        if (!FFileHelper::LoadFileToString(Raw,*Path) || !Base.Decode(Raw) ||
            !VaultStamp(Path,End) || End!=Revision) return false;
    }
    Data=Base.Encode();
    return true;
}

bool FShadyportVaultSession::NeedsRecovery() const
{
    return UnwrittenReceipts.Contains(Path) || IFileManager::Get().FileExists(*(Path+TEXT(".pending"))) ||
        IFileManager::Get().FileExists(*(Path+TEXT(".retry")));
}

bool FShadyportVaultSession::AddsReward(const FString& Before,const FString& After) const
{
    // A second reward may already have been in flight when the first write failed.
    // Never let a purchase, replay or older snapshot replace an unpaid receipt.
    ShadyportCity::FBase A,B;
    if (!A.Decode(Before) || !B.Decode(After) || B.Credits<A.Credits || B.MissionPicks<A.MissionPicks ||
        B.Hauls<A.Hauls || B.Arrests<A.Arrests || B.Deliveries<A.Deliveries ||
        (B.Credits==A.Credits && B.MissionPicks==A.MissionPicks)) return false;
    A.Credits=B.Credits;
    A.MissionPicks=B.MissionPicks;
    A.Hauls=B.Hauls;
    A.Arrests=B.Arrests;
    A.Deliveries=B.Deliveries;
    return A.Encode()==After;
}

bool FShadyportVaultSession::LoadRecord(FVaultRecord& Record,bool& Found) const
{
    // A replacement may have failed because another program is reading the
    // primary receipt. A durable fallback supersedes that earlier snapshot.
    FString File=Path+TEXT(".retry");
    FString Stamp,Data;
    if (!VaultStamp(File,Stamp)) return false;
    if (Stamp==TEXT("missing"))
    {
        File=Path+TEXT(".pending");
        if (!VaultStamp(File,Stamp)) return false;
    }
    Found=Stamp!=TEXT("missing");
    if (!Found) return true;
    if (!FFileHelper::LoadFileToString(Data,*File)) return false;
    TArray<FString> Parts;
    Data.ParseIntoArray(Parts,TEXT("|"),false);
    ShadyportCity::FBase Base;
    if (Parts.Num()!=5 || Parts[0].Len()!=1 || Parts[0][0]<'0' || Parts[0][0]>'3' ||
        Parts[1].IsEmpty() || !Base.Decode(Parts[2]) || Base.Encode()!=Parts[2] ||
        !Base.Decode(Parts[3]) || Base.Encode()!=Parts[3]) return false;
    const FString Body=Data.LeftChop(Parts[4].Len()+1);
    if (Parts[4]!=LexToString(FCrc::StrCrc32(*Body))) return false;
    Record={ShadyportVault::EKind(Parts[0][0]-'0'),Parts[1],Parts[2],Parts[3]};
    return true;
}

bool FShadyportVaultSession::Stage(const FVaultRecord& Record) const
{
    FString Data=FString::Printf(TEXT("%d|%s|%s|%s"),int32(Record.Kind),*Record.Revision,*Record.Before,*Record.After);
    Data+=TEXT("|")+LexToString(FCrc::StrCrc32(*Data));
    const FString Retry=Path+TEXT(".retry");
    FString Stamp;
    const bool Known=VaultStamp(Retry,Stamp);
    if (Known && Stamp==TEXT("missing") && WriteVaultFile(Path+TEXT(".pending"),Data))
    {
        UnwrittenReceipts.Remove(Path);
        return true;
    }
    if (Record.Kind==ShadyportVault::EKind::Payment || Record.Kind==ShadyportVault::EKind::Conflict)
    {
        if (Known && WriteVaultFile(Retry,Data,&Stamp)) UnwrittenReceipts.Remove(Path);
        else UnwrittenReceipts.Add(Path,FUnwrittenReceipt{Data,Stamp});
    }
    return false;
}

bool FShadyportVaultSession::Clear() const
{
    auto& Files=IFileManager::Get();
    return Files.Delete(*(Path+TEXT(".pending"))) && Files.Delete(*(Path+TEXT(".retry")));
}

bool FShadyportVaultSession::Replace(const FString& Data) const
{
    return WriteVaultFile(Path,Data,&Journal.Revision);
}

bool ShadyportCity::FBase::Load()
{
    *this={};
    FShadyportVaultSession Visit;
    if (!Visit.Open() || !Decode(Visit.Journal.Current)) return false;
    LocalRevision=Visit.Journal.Revision+TEXT("|")+Visit.Journal.Current;
    return true;
}

bool ShadyportCity::FBase::Decode(const FString& Data)
{
    *this={};
    if (Data.Len()>130) return false;
    TArray<FString> Values;
    Data.ParseIntoArray(Values,TEXT(","),false);
    if (Values.Num()!=4 && Values.Num()!=9 && Values.Num()!=10 && Values.Num()!=11) return false;
    FBase Next;
    int32* Fields[]={&Next.Credits,&Next.Hauls,&Next.Arrests,&Next.Deliveries,&Next.Owned,&Next.Pack,&Next.Vest};
    for (int32 I=0;I<Values.Num();++I)
    {
        // Wide stock values use up to 63 bits.
        if (Values[I].IsEmpty() || Values[I].Len()>((I==7 || I==8) ? 19 : I<7 ? 10 : 11)) return false;
        for (const TCHAR C : Values[I]) if (C<'0' || C>'9') return false;
        const int64 V=FCString::Atoi64(*Values[I]);
        if (I<7)
        {
            if (V>ShadyportTrade::Limit) return false;
            *Fields[I]=int32(V);
        }
        else if (I==10)
        {
            if (V>ShadyportTrade::Limit) return false;
            Next.MissionPicks=int32(V);
        }
        else if (I==9)
        {
            if (V>ShadyportTrade::Limit) return false;
            Next.TableCash=int32(V);
        }
        else if (V<0 || !ShadyportTrade::DecodeStock(uint64(V),I==7 ? Next.Carry : Next.Reserve)) return false;
    }
    ShadyportTrade::UpgradeVest(Next);
    ShadyportTrade::DropRetired(Next);
    if (!Next.Check()) return false;
    *this=Next;
    return true;
}

FString ShadyportCity::FBase::Encode() const
{
    FString Data=FString::Printf(TEXT("%d,%d,%d,%d"),Credits,Hauls,Arrests,Deliveries);
    if (Owned || Carry || Reserve || TableCash || MissionPicks)
        Data+=FString::Printf(TEXT(",%d,%d,%d,%llu,%llu"),Owned,Pack,Vest,
            static_cast<unsigned long long>(ShadyportTrade::EncodeStock(Carry)),static_cast<unsigned long long>(ShadyportTrade::EncodeStock(Reserve)));
    if (TableCash || MissionPicks) Data+=FString::Printf(TEXT(",%d"),TableCash);
    if (MissionPicks) Data+=FString::Printf(TEXT(",%d"),MissionPicks);
    return Data;
}

bool ShadyportCity::FBase::Save() const
{
    if (!Check() || LocalRevision.IsEmpty()) return false;
    FShadyportVaultSession Visit;
    FBase Valid;
    return Visit.Open() && LocalRevision==Visit.Journal.Revision+TEXT("|")+Visit.Journal.Current &&
        Valid.Decode(Encode()) && Visit.Replace(Encode());
}

void AShadyportGallery::EnterGarage()
{
    auto* Link=GetGameInstance()->GetSubsystem<UShadyportConnection>();
    GarageCarIndex=AShadyportCar::GarageSelection(Link->LastGarageCar);
    bGarageMenu=false;
    if (!GarageCar.IsValid() && GetNetMode()==NM_Standalone)
    {
        FActorSpawnParameters Spawn;
        Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        GarageCar=GetWorld()->SpawnActor<AShadyportCar>(FVector(11900,-1100,73),FRotator(0,144,0),Spawn);
        if (GarageCar.IsValid()) GarageCar->SetActorEnableCollision(false);
    }
    ChooseGarageCar(GarageCarIndex);
}

void AShadyportGallery::OpenMap(bool bAtOnce)
{
    ShadyportWorldMap::Open(WorldMap,bAtOnce);
    bMap=true;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MAP open"));
}

void AShadyportGallery::MapResult(ShadyportWorldMap::EResult Result)
{
    switch (Result)
    {
    case ShadyportWorldMap::EResult::Close:
        bMap=false;
        break;
    case ShadyportWorldMap::EResult::EnterTwin:
    case ShadyportWorldMap::EResult::EnterMarina:
        CityMap=Result==ShadyportWorldMap::EResult::EnterTwin ? ShadyportMaps::TwinPath : ShadyportMaps::MarinaPath;
        // Same start as the old "Play Bay": solo, last profile and last garage car.
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MAP enter=%s"),Result==ShadyportWorldMap::EResult::EnterTwin ? TEXT("portogaia") : TEXT("marina"));
        GarageCarIndex=AShadyportCar::GarageSelection(GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCar);
        BaseRow=3;
        BaseAction(EKeys::Enter);
        CityMap.Reset();
        break;
    case ShadyportWorldMap::EResult::EnterHome:
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MAP enter=home"));
        AShadyportHomeMode::Travel(this);
        break;
    case ShadyportWorldMap::EResult::EnterTestZone:
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK menu=1"));
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/TestZone"),true,TEXT("Admin?Parque?Profile=1?Kit"));
        break;
    default:
        break;
    }
}

void AShadyportGallery::EnterBase()
{
    // The base has no place in the world yet: the map shows an empty plot, and inside it keeps profiles, garage and vault.
    // Leaving the base returns to the map.
    if (!bMap) OpenMap(true);
    // Only the base shows the bay: the menu does not carry it in memory.
    if (!MenuArt) MenuArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Art/Menu/T_Bay.T_Bay"),nullptr,LOAD_NoWarn);
    bBase=true;
    BaseRow=BaseProfile;
    Status=Home.Load() ? TEXT("") : TEXT("Could not read the local vault.");
    EnterGarage();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BASE credits=%d hauls=%d jobs=%d arrests=%d"),Home.Credits,Home.Hauls,Home.Deliveries,Home.Arrests);
}

void AShadyportGallery::LeaveGarage()
{
    if (GarageCar.IsValid()) GarageCar->Destroy();
    GarageCar.Reset();
    bGarageMenu=false;
    bBase=false;
}

bool AShadyportGallery::ChooseGarageCar(int32 Variant)
{
    if (!bBase || !AShadyportCar::IsGarageCar(Variant)) return false;
    if (!GarageCar.IsValid() || !GarageCar->SelectFleetCar(Variant))
    {
        Status=TEXT("Could not load the car.");
        return false;
    }
    GarageCarIndex=Variant;
    GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCar=Variant;
    GarageFocus=Variant;
    GarageCar->SetCoat(GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCoat);
    Status.Reset();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GARAGE selected=%d %s"),Variant,GarageCar->FleetName());
    return true;
}

void AShadyportGallery::BaseAction(FKey Key)
{
    if (bGarageMenu)
    {
        if (Key==EKeys::Escape) bGarageMenu=false;
        if (Key==EKeys::Up || Key==EKeys::Down)
        {
            constexpr int32 Count=AShadyportCar::GarageCount;
            const int32 Step=Key==EKeys::Down ? 1 : -1;
            for (int32 I=0;I<Count;++I)
                if (AShadyportCar::GarageCars[I]==GarageFocus)
                {
                    GarageFocus=AShadyportCar::GarageCars[(I+Step+Count)%Count];
                    break;
                }
        }
        // One colour for whichever car is taken. It shows at once on the one in the garage.
        if (Key==EKeys::Left || Key==EKeys::Right)
        {
            const int32 Count=AShadyportCar::Coats().Num();
            auto& Coat=GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCoat;
            Coat=(Coat+(Key==EKeys::Right ? 1 : Count-1))%Count;
            if (GarageCar.IsValid()) GarageCar->SetCoat(Coat);
        }
        if (Key==EKeys::Enter && ChooseGarageCar(GarageFocus)) bGarageMenu=false;
        return;
    }
    if (Key==EKeys::Escape || (Key==EKeys::Enter && BaseRow==7))
    {
        LeaveGarage();
        Status.Reset();
        return;
    }
    if (Key==EKeys::Down || Key==EKeys::Up)
    {
        BaseRow=(BaseRow+(Key==EKeys::Down ? 1 : 8))%9;
        return;
    }
    if (Key==EKeys::BackSpace && BaseRow==4 && !Address.IsEmpty()) Address.LeftChopInline(1);
    if (Key!=EKeys::Enter) return;
    if (BaseRow==8) { GarageFocus=GarageCarIndex; bGarageMenu=true; return; }
    if (BaseRow<3) { BaseProfile=BaseRow; BaseRow=3; return; }
    if (BaseRow==4) { BaseRow=5; return; }
    if (BaseRow==5 && !ValidEndpoint(Address))
    {
        Status=TEXT("Use an IPv4 address with a port, such as 127.0.0.1:7777.");
        BaseRow=4;
        return;
    }
    auto* Link=GetGameInstance()->GetSubsystem<UShadyportConnection>();
    Link->bAlpha=false;
    Link->LastAddress=Address;
    Link->LastProfile=BaseProfile;
    if (BaseProfile>=0 && BaseProfile<ShadyportSC::ProfessionCount)
        ShadyportSC::Outfits().Rotate(static_cast<ShadyportSC::EProfession>(BaseProfile));
    Link->Notice.Reset();
    const bool bAdmin=BaseRow==6;
    const FString Options=FString::Printf(TEXT("Profile=%d%s?ShadyportName=%s"),BaseProfile,
        bAdmin ? TEXT("?Admin") : TEXT(""),*GetGameInstance()->GetSubsystem<UShadyportGuild>()->TravelName());
    if (BaseRow==5)
    {
        Status=TEXT("Connecting to the city…");
        ClientTravel(Address+TEXT("?")+Options+FString::Printf(TEXT("?Garagem=%d?Coat=%d"),GarageCarIndex,Link->LastGarageCoat),TRAVEL_Absolute);
    }
    else UGameplayStatics::OpenLevel(this,CityMap.IsEmpty() ? FName(ShadyportMaps::TwinPath) : FName(*CityMap),true,
        Options+FString::Printf(TEXT("?Garagem=%d?Coat=%d"),GarageCarIndex,Link->LastGarageCoat));
}


void AShadyportPlayerController::RoomInput(FKey Key)
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone || !GetWorld()->GetMapName().EndsWith(TEXT("TestZone")) ||
        !GetWorld()->URL.HasOption(TEXT("Kit"))) return;
    auto* Link=GetGameInstance()->GetSubsystem<UShadyportConnection>();
    enum { Create, Endpoint, Join, Back, Count };
    if (!bRoomOpen)
    {
        if (!ShadyportKeys::Is(EShadyportAction::TestZoneRoom,Key)) return;
        RoomAddress=ShadyportAlpha::LoadAddress(Link->LastAddress);
        RoomStatus.Reset();
        RoomRow=Create;
        if (auto* Runner=Cast<AShadyportCharacter>(GetPawn())) Runner->SuspendMatchInput();
        FlushPressedKeys();
        bRoomOpen=bShowMouseCursor=true;
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        return;
    }
    if (Key==EKeys::LeftMouseButton)
    {
        int32 W,H;
        float X,Y;
        GetViewportSize(W,H);
        if (!GetMousePosition(X,Y) || W<=0 || H<=0) return;
        const float Scale=FMath::Min(W/1152.f,H/684.f);
        const float RowY=(Y-H*.5f)/Scale+130;
        if (FMath::Abs(X-W*.5f)>Scale*224 || RowY<0 || RowY>=Count*52 || FMath::Fmod(RowY,52.f)>44) return;
        RoomRow=int32(RowY/52);
        if (RoomRow==Endpoint) return;
        Key=EKeys::Enter;
    }
    // The room key also closes the panel. A key that moves the selection or may type in the address keeps that use.
    const bool bToggle=ShadyportKeys::Is(EShadyportAction::TestZoneRoom,Key) && Key!=EKeys::Enter && Key!=EKeys::Tab &&
        Key!=EKeys::Up && Key!=EKeys::Down && (RoomRow!=Endpoint || Key==EKeys::F4);
    if (Key==EKeys::Escape || bToggle || (Key==EKeys::Enter && RoomRow==Back))
    {
        bRoomOpen=bShowMouseCursor=false;
        FlushPressedKeys();
        SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        return;
    }
    if (Key==EKeys::Down || Key==EKeys::Tab || Key==EKeys::Up)
    {
        RoomRow=(RoomRow+(Key==EKeys::Up ? Count-1 : 1))%Count;
        ShadyportSfx::MenuCue(this,false);
        return;
    }
    if (RoomRow==Endpoint && Key!=EKeys::Enter)
    {
        RoomStatus.Reset();
        if (Key==EKeys::BackSpace && !RoomAddress.IsEmpty()) RoomAddress.LeftChopInline(1);
        if (Key==EKeys::Delete) RoomAddress.Reset();
        if (Key==EKeys::V && FSlateApplication::Get().GetModifierKeys().IsControlDown())
        {
            FString Pasted;
            FPlatformApplicationMisc::ClipboardPaste(Pasted);
            Pasted.TrimStartAndEndInline();
            RoomAddress=Pasted.Len()<=21 ? Pasted : FString();
        }
        const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        if (RoomAddress.Len()<21)
        {
            for (int32 I=0;I<10;++I) if (Key==Digits[I] || Key==Pad[I]) RoomAddress.AppendChar('0'+I);
            if ((Key==EKeys::Period && !FSlateApplication::Get().GetModifierKeys().IsShiftDown()) || Key==EKeys::Decimal) RoomAddress.AppendChar('.');
            if (Key==EKeys::Semicolon || (Key==EKeys::Period && FSlateApplication::Get().GetModifierKeys().IsShiftDown())) RoomAddress.AppendChar(':');
        }
        return;
    }
    if (Key!=EKeys::Enter) return;
    if (RoomRow==Endpoint) { RoomRow=Join; return; }
    if (RoomRow==Join)
    {
        if (!RoomAddress.Contains(TEXT(":"))) RoomAddress+=TEXT(":7777");
        if (!ValidEndpoint(RoomAddress))
        {
            RoomStatus=TEXT("Use the IPv4 address of whoever created the room, such as 100.64.0.10:7777.");
            RoomRow=Endpoint;
            return;
        }
        ShadyportAlpha::SaveAddress(RoomAddress);
    }
    RoomInput(EKeys::Escape);
    Link->bAlpha=true;
    Link->Notice.Reset();
    ShadyportSfx::MenuCue(this,true);
    FString Loadout;
    if (RoomTeam) Loadout=RoomTeam==1 ? TEXT("?TestSide=West") : TEXT("?TestSide=East");
    if (RoomKit!=INDEX_NONE) Loadout+=FString::Printf(TEXT("?TestKit=%d"),RoomKit);
    if (RoomRow==Create)
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/TestZone"),true,FString(ShadyportAlpha::Room)+Loadout);
    else
        ClientTravel(RoomAddress+Loadout+TEXT("?Alpha?ShadyportName=")+GetGameInstance()->GetSubsystem<UShadyportGuild>()->TravelName(),TRAVEL_Absolute);
}
