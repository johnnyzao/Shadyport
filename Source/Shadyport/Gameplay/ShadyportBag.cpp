#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "ShadyportCatch.h"
#include "ShadyportConnection.h"
#include "ShadyportSfx.h"
#include "EngineUtils.h"

void AShadyportCharacter::Pass()
{
    if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>()) ServerPass(GS->Revision);
}
void AShadyportCharacter::ServerRelease_Implementation()
{
    UseStart=0;
    auto* Down=Patient.Get();
    if (!Down || Down->Rescuer!=this) return;
    const double Now=Clock();
    if (Now>=Down->RescueEnd) return; // DownTick completes the revive.
    const double Progress=FMath::Max(0.,Now-Down->RescueStart);
    StopRescue(false);
    // Without a rescuer, RescueEnd is when the remaining progress reaches zero.
    Down->RescueEnd=Now+Progress;
    Down->ForceNetUpdate();
}
void AShadyportCharacter::ServerPass_Implementation(int32 ExpectedRevision)
{
    if (auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>()) GM->Throw(this,ExpectedRevision);
}
void AShadyportGameMode::Throw(AShadyportCharacter* Player,int32 ExpectedRevision)
{
    if (!Player || !Player->OnFootNow() || Holder.Get()!=Player) return;
    auto* GS=GetGameState<AShadyportGameState>();
    if (Rules.Revision!=ExpectedRevision || GS->Elapsed()<0 ||
        !Rules.Drop(Rules.Owner)) return;
    FlightRevision=Rules.Revision;
#if !UE_BUILD_SHIPPING
    if (bBalcony && Player->IsLocallyControlled()) StartTrial();
#endif
    SafeBag=Player->GetActorLocation()-FVector(0,0,60);
    GS->Bag=Player->GetActorLocation()+FVector(0,0,46);
    Flight=Player->GetBaseAimRotation().Vector()*1250+FVector(0,0,280)+Player->GetVelocity()*.35;
    GS->BagYaw=Flight.Rotation().Yaw;
    FlightEnd=GetWorld()->TimeSeconds+3.5;
    GS->bFlying=true;
    Holder.Reset();
    Publish();
    GS->LastBounceAudio=-1.0;
    GS->CaseSound(ShadyportSfx::Throw,GS->Bag);
}
void AShadyportGameMode::Store(AShadyportCar* Car)
{
    auto* GS=GetGameState<AShadyportGameState>();
    if (!Car || Car->IsMotorcycle() || !Car->Running() || GS->Cargo || GS->bLocked) return;
    if (GS->bCity && !GS->Block &&
        ShadyportFieldGrid::FirstFit(Car->FieldStock,{MAX_int32,ShadyportFieldGrid::Case,0,false})==INDEX_NONE)
    {
        if (Holder.IsValid())
            if (auto* PC=Cast<AShadyportPlayerController>(Holder->GetController()))
                PC->CityNotice(TEXT("Free a two-by-two area in the trunk"),true);
        return;
    }
    if (Holder.IsValid())
    {
        if (!Rules.Drop(Rules.Owner)) return;
        Holder.Reset();
    }
    else if (!GS->bFlying || !Car->bOpen || !Rules.EndFlight(FlightRevision)) return;
    GS->bFlying=false;
    GS->Cargo=Car;
    GS->Bag=Car->Boot();
    Car->bOpen=false;
    Car->ForceNetUpdate();
    Publish();
    GS->CaseSound(ShadyportSfx::Catch,GS->Bag);
}
void AShadyportGameMode::ReleaseCargo(AShadyportCar* Car)
{
    auto* GS=GetGameState<AShadyportGameState>();
    if (!Car || !GS || GS->Cargo!=Car) return;
    GS->Cargo=nullptr;
    GS->Bag=CaseStart;
    ++Rules.Revision;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(FreeBoot),false,Car);
    const FVector Extent=Car->CollisionExtent();
    const double Side=Extent.Y+98.;
    const double End=Car->EngineEnd();
    for (FVector Local:{FVector(-End*(Extent.X+88.),0,0),FVector(-End*95.,-Side,0),FVector(-End*95.,Side,0),FVector(End*(Extent.X+83.),0,0)})
    {
        const FVector P=Car->GetActorTransform().TransformPosition(Local);
        FHitResult Floor;
        if (GetWorld()->LineTraceTestByChannel(Car->GetActorLocation(),P,ECC_Visibility,Q) ||
            !GetWorld()->LineTraceSingleByChannel(Floor,P,P-FVector(0,0,210),ECC_WorldStatic,Q) ||
            Floor.ImpactNormal.Z<.8 || Floor.ImpactPoint.Z< -1) continue;
        const FVector At=Floor.ImpactPoint+FVector(0,0,25);
        if (GetWorld()->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_WorldDynamic,FCollisionShape::MakeBox(FVector(32,32,20)),Q)) continue;
        GS->Bag=At;
        break;
    }
    Publish();
}

void AShadyportGameMode::AssignCargo(AShadyportCharacter* Player)
{
    auto* GS=GetGameState<AShadyportGameState>();
    if (!Player->IsBot() && !Player->GetPlayerState()) return;
    if (GS->bCity && !GS->Block)
        if (auto* PC=Cast<AShadyportPlayerController>(Player->GetController()); PC && !PC->FieldFitsCase()) return;
    if (!Rules.Pickup(Player->IsBot() ? 10000+Player->BotNumber : Player->GetPlayerState()->GetPlayerId(),Player->UseRevision)) return;
    if (GS->bCity) Player->GetPlayerState<AShadyportPlayerState>()->bWanted=true;
    GS->Cargo=nullptr;
    GS->bLocked=false;
    Holder=Player;
    Publish();
}
void AShadyportGameMode::AdvanceBag(float Dt)
{
    auto* GS=GetGameState<AShadyportGameState>();
    const double Now=GetWorld()->GetTimeSeconds();
    if (GS->bFlying)
    {
        using namespace ShadyportCatch;
        auto Vec=[](FVector P)->V { return {P.X,P.Y,P.Z}; };
        auto Unreal=[](V P) { return FVector(P.x,P.y,P.z); };
        FCollisionObjectQueryParams Objects;
        Objects.AddObjectTypesToQuery(ECC_WorldStatic);
        Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
        FCollisionQueryParams Query(SCENE_QUERY_STAT(BagFlight),false);
        TArray<AShadyportCar*,TInlineAllocator<2>> Cars;
        for (TActorIterator<AShadyportCar> It(GetWorld());It;++It)
        {
            Query.AddIgnoredActor(*It);
            Cars.Add(*It);
        }
        const double Duration=FMath::Min(double(Dt),.15);
        const FQuat Orientation=FRotator(0,GS->BagYaw,0).Quaternion();
        const auto Shape=FCollisionShape::MakeBox(Unreal(Bag));
        double Cursor=0;
        while (Cursor<Duration && GS->bFlying)
        {
            const double Step=FMath::Min(Duration-Cursor,.004);
            const double A=Cursor/Duration, B=(Cursor+Step)/Duration;
            const FVector From=GS->Bag;
            const FVector To=From+Flight*Step-FVector(0,0,490*Step*Step);
            FHitResult Hit;
            Event Best;
            if (GetWorld()->SweepSingleByObjectType(Hit,From,To,Orientation,Objects,Shape,Query))
                Best={Hit.Time,ShadyportCatch::World,-1,Vec(Hit.Normal)};
            AShadyportCar* Target=nullptr;
            FVector Surface=FVector::ZeroVector;
            for (int32 Slot=0;Slot<Cars.Num();++Slot)
            {
                auto* Car=Cars[Slot];
                const double Turn=FRotator::NormalizeAxis(Car->GetActorRotation().Yaw-Car->PreviousYaw);
                auto At=[&](double Alpha)->Pose
                {
                    const double R=FMath::DegreesToRadians(Car->PreviousYaw+Turn*Alpha);
                    return {Vec(FMath::Lerp(Car->PreviousLocation,Car->GetActorLocation(),Alpha)),FMath::Cos(R),FMath::Sin(R)};
                };
                const Pose Start=At(A), End=At(B);
                const V LocalStart=Start.Local(Vec(From)), LocalEnd=End.Local(Vec(To));
                const double Mid=(A+B)*.5;
                const double Angle=FMath::DegreesToRadians(FMath::Lerp(double(Car->PreviousAngle),double(Car->OpenAngle),Mid));
                const double Yaw=FMath::DegreesToRadians(GS->BagYaw-Car->PreviousYaw-Turn*Mid);
                const V Half=Footprint(FMath::Cos(Yaw),FMath::Sin(Yaw));
                Event Contact;
                if (!Car->FleetVariant)
                    Contact=Sweep(LocalStart,LocalEnd,Half,FMath::Cos(Angle),FMath::Sin(Angle),Car->bOpen && !Car->IsMotorcycle(),Slot);
                else
                {
                    for (const auto& Panel:Car->CollisionShapes(Car->FleetVariant))
                    {
                        const V Low=Vec(Panel.Centre-Panel.Extent)-Half;
                        const V High=Vec(Panel.Centre+Panel.Extent)+Half;
                        Event Touch=Box(LocalStart,LocalEnd,Low,High,Metal,Slot);
                        if (Touch.kind==None) continue;
                        const V Point=LocalStart+(LocalEnd-LocalStart)*Touch.time;
                        const bool AtBoot=Touch.normal.x*Car->EngineEnd()<0 && Point.z>=-18. && Point.z<=95.;
                        const bool Above=Touch.normal.z>0 && Abs(Point.x+Car->BootDistance)<36.;
                        if ((AtBoot || Above) && Abs(Point.y)+Half.y<=Panel.Extent.Y &&
                            Car->bOpen && !Car->IsMotorcycle() && FMath::Sin(Angle)>=.9) Touch.kind=Receive;
                        Contact.Consider(Touch);
                    }
                }
                if (Contact.kind==None) continue;
                Contact.normal=At(A+(B-A)*Contact.time).WorldVector(Contact.normal);
                Best.Consider(Contact);
                if (Best.id!=Slot) continue;
                Target=Car;
                const V Point=LocalStart+(LocalEnd-LocalStart)*Best.time;
                Surface=Unreal(End.origin+End.WorldVector(Point)-Start.origin-Start.WorldVector(Point))/Step;
            }
            if (Best.kind==Receive)
            {
                Store(Target);
                break;
            }
            const double Used=Step*FMath::Min(Best.time,1.);
            Cursor+=FMath::Max(Used,.00001);
            Flight.Z-=980*Used;
            bool Settle=false;
            if (Best.kind!=None)
            {
                const FVector Normal=Unreal(Best.normal);
                GS->Bag=FMath::Lerp(From,To,Best.time)+Normal*1.5;
                const FVector Relative=Flight-Surface;
                Flight=Surface+Relative.MirrorByVector(Normal)*.39;
                Settle=!Target && Normal.Z>.7 && Flight.Size()<200;
                if (-FVector::DotProduct(Relative,Normal)>260 && Now-GS->LastBounceAudio>=.18)
                {
                    GS->LastBounceAudio=Now;
                    GS->CaseSound(ShadyportSfx::Bounce,GS->Bag);
                }
#if !UE_BUILD_SHIPPING
                if (bBalcony && Target) ++MetalHits;
                if (bBalcony && (!Target || MetalHits==1))
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CONTACT kind=%d pos=%s v=%s"),int(Best.kind),*GS->Bag.ToString(),*Flight.ToString());
#endif
            }
            else GS->Bag=To;
            const bool Recover=GS->Bag.Z<0 || Now>FlightEnd;
            if ((Recover || Settle) && Rules.EndFlight(FlightRevision))
            {
                if (Recover) GS->Bag=SafeBag;
                GS->bFlying=false;
                Publish();
            }
        }
    }
    if (GS->Cargo) GS->Bag=GS->Cargo->Boot();
    if (GS->bLocked || GS->bFlying || (!GS->Courier && !GS->Cargo) || Now-GS->BeaconTime>=5)
    {
        GS->Beacon=GS->Courier ? GS->Courier->GetActorLocation() : GS->Bag;
        GS->BeaconTime=Now;
    }
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
    {
        auto* P=*It;
        if (!P->UseStart || P->Downed()) continue;
        const bool InReach=GS->Cargo ? AShadyportCar::Near(P,true)==GS->Cargo && FMath::Abs(GS->Cargo->Speed)<60 :
            GS->bLocked && FVector::DistSquared(P->GetActorLocation(),GS->Bag)<FMath::Square(235.0);
        if (!InReach || !P->OnFootNow() || Rules.Revision!=P->UseRevision) P->UseStart=0;
        else if (Now-P->UseStart>=P->UseLength)
        {
            AssignCargo(P);
            P->UseStart=0;
        }
    }
}
