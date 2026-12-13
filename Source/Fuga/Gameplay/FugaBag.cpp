#include "FugaGame.h"
#include "FugaCar.h"
#include "FugaCatch.h"
#include "FugaConnection.h"
#include "FugaSfx.h"
#include "EngineUtils.h"

void AFugaCharacter::Pass()
{
    if (const auto* GS=GetWorld()->GetGameState<AFugaGameState>()) ServerPass(GS->Revision);
}
void AFugaCharacter::ReleaseUse(){ ServerRelease(); }
void AFugaCharacter::ServerRelease_Implementation(){ UseStart=0; }
void AFugaCharacter::ServerPass_Implementation(int32 ExpectedRevision)
{
    if (auto* GM=GetWorld()->GetAuthGameMode<AFugaGameMode>()) GM->Throw(this,ExpectedRevision);
}
void AFugaGameMode::Throw(AFugaCharacter* Player,int32 ExpectedRevision)
{
    if (!Player || !Player->OnFootNow() || Holder.Get()!=Player || Rules.Outcome!=FugaRules::Result::Open) return;
    auto* GS=GetGameState<AFugaGameState>();
    if (Rules.Revision!=ExpectedRevision || GS->Elapsed()<0 || (!GS->bCity && GS->Elapsed()>=FugaRules::Round::Limit) ||
        !Rules.Drop(Rules.Owner)) return;
    FlightRevision=Rules.Revision;
#if !UE_BUILD_SHIPPING
    if (bVaranda && Player->IsLocallyControlled()) StartTrial();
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
    GS->CaseSound(FugaSfx::Throw,GS->Bag);
}
void AFugaGameMode::Store(AFugaCar* Car)
{
    auto* GS=GetGameState<AFugaGameState>();
    if (!Car || !Car->Running() || GS->Cargo || GS->bLocked || Rules.Outcome!=FugaRules::Result::Open) return;
    if (GS->bCity && !GS->Block &&
        FugaFieldGrid::FirstFit(Car->FieldStock,{MAX_int32,FugaFieldGrid::Case,0,false})==INDEX_NONE)
    {
        if (Holder.IsValid())
            if (auto* PC=Cast<AFugaPlayerController>(Holder->GetController()))
                PC->CityNotice(TEXT("Liberta uma área de dois por dois na bagageira"));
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
    GS->CaseSound(FugaSfx::Catch,GS->Bag);
}
void AFugaGameMode::ReleaseCargo(AFugaCar* Car)
{
    auto* GS=GetGameState<AFugaGameState>();
    if (!Car || !GS || GS->Cargo!=Car) return;
    GS->Cargo=nullptr;
    GS->Bag=CaseStart;
    ++Rules.Revision;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(FreeBoot),false,Car);
    const FVector Extent=Car->CollisionExtent();
    const double Side=Extent.Y+98.;
    for (FVector Local:{FVector(-Extent.X-88.,0,0),FVector(-95,-Side,0),FVector(-95,Side,0),FVector(Extent.X+83.,0,0)})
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

void AFugaGameMode::AssignCargo(AFugaCharacter* Player)
{
    auto* GS=GetGameState<AFugaGameState>();
    if (!Player->IsBot() && !Player->GetPlayerState()) return;
    if (GS->bCity && !GS->Block)
        if (auto* PC=Cast<AFugaPlayerController>(Player->GetController()); PC && !PC->FieldFitsCase()) return;
    if (!Rules.Pickup(Player->IsBot() ? 10000+Player->BotNumber : Player->GetPlayerState()->GetPlayerId(),Player->UseRevision,GS->Elapsed())) return;
    if (GS->bCity) Player->GetPlayerState<AFugaPlayerState>()->bWanted=true;
    GS->Cargo=nullptr;
    GS->bLocked=false;
    Holder=Player;
    Publish();
}
void AFugaGameMode::AdvanceBag(float Dt)
{
    auto* GS=GetGameState<AFugaGameState>();
    const double Now=GetWorld()->GetTimeSeconds();
    if (GS->bFlying)
    {
        using namespace FugaCatch;
        auto Vec=[](FVector P)->V { return {P.X,P.Y,P.Z}; };
        auto Unreal=[](V P) { return FVector(P.x,P.y,P.z); };
        FCollisionObjectQueryParams Objects;
        Objects.AddObjectTypesToQuery(ECC_WorldStatic);
        Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
        FCollisionQueryParams Query(SCENE_QUERY_STAT(BagFlight),false);
        TArray<AFugaCar*,TInlineAllocator<2>> Cars;
        for (TActorIterator<AFugaCar> It(GetWorld());It;++It)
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
                Best={Hit.Time,FugaCatch::World,-1,Vec(Hit.Normal)};
            AFugaCar* Target=nullptr;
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
                    Contact=Sweep(LocalStart,LocalEnd,Half,FMath::Cos(Angle),FMath::Sin(Angle),Car->bOpen,Slot);
                else
                {
                    for (const auto& Panel:Car->CollisionShapes(Car->FleetVariant))
                    {
                        const V Low=Vec(Panel.Centre-Panel.Extent)-Half;
                        const V High=Vec(Panel.Centre+Panel.Extent)+Half;
                        Event Touch=Box(LocalStart,LocalEnd,Low,High,Metal,Slot);
                        if (Touch.kind==None) continue;
                        const V Point=LocalStart+(LocalEnd-LocalStart)*Touch.time;
                        const bool Rear=Touch.normal.x<0 && Point.z>=-18. && Point.z<=95.;
                        const bool Above=Touch.normal.z>0 && Abs(Point.x+Car->BootDistance)<36.;
                        if ((Rear || Above) && Abs(Point.y)+Half.y<=Panel.Extent.Y &&
                            Car->bOpen && FMath::Sin(Angle)>=.9) Touch.kind=Receive;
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
                    GS->CaseSound(FugaSfx::Bounce,GS->Bag);
                }
#if !UE_BUILD_SHIPPING
                if (bVaranda && Target) ++MetalHits;
                if (bVaranda && (!Target || MetalHits==1))
                    UE_LOG(LogTemp,Display,TEXT("FUGA_CONTACT kind=%d pos=%s v=%s"),int(Best.kind),*GS->Bag.ToString(),*Flight.ToString());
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
    for (TActorIterator<AFugaCharacter> It(GetWorld());It;++It)
    {
        auto* P=*It;
        if (!P->UseStart) continue;
        const bool InReach=GS->Cargo ? AFugaCar::Near(P,true)==GS->Cargo && FMath::Abs(GS->Cargo->Speed)<60 :
            GS->bLocked && FVector::DistSquared(P->GetActorLocation(),GS->Bag)<FMath::Square(235.0);
        if (!InReach || !P->OnFootNow() || Rules.Revision!=P->UseRevision) P->UseStart=0;
        else if (Now-P->UseStart>=P->UseLength)
        {
            AssignCargo(P);
            P->UseStart=0;
        }
    }
}
