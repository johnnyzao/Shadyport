#if !UE_BUILD_SHIPPING
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace ShadyportWalkthrough
{
    // Hash the actual local-space body vertices, independently of the replicated fields.
    static uint32 FleetMeshCRC(const AShadyportCar& Car)
    {
        const auto* Mesh=Car.PanelMesh();
        const auto* Data=Mesh ? Mesh->GetRenderData() : nullptr;
        if (!Data || Data->LODResources.IsEmpty()) return 0;
        const auto& Buffer=Data->LODResources[0].VertexBuffers.PositionVertexBuffer;
        if (!Buffer.GetNumVertices() || !Buffer.GetAllowCPUAccess()) return 0;
        return FCrc::MemCrc32(&Buffer.VertexPosition(0),Buffer.GetNumVertices()*Buffer.GetStride());
    }

    // The Bay no longer parks two cars, so the server brings its own to a clear
    // deck above the map. Scenery changes cannot reach the collisions there.
    const FVector FleetStage(60000,60000,20073);

    static bool StageFleet(UWorld& World,TArrayView<AShadyportCar*> Cars)
    {
        static bool Ready=false;
        if (!Ready && World.GetNetMode()!=NM_Client)
        {
            for (TActorIterator<AShadyportCar> It(&World);It;++It) It->Destroy();
            auto* Deck=World.SpawnActor<AStaticMeshActor>(FleetStage-FVector(0,0,123),FRotator::ZeroRotator);
            if (!Deck) return false;
            Deck->SetMobility(EComponentMobility::Movable);
            Deck->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube")));
            Deck->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
            Deck->SetActorScale3D(FVector(100,100,1));
            for (int32 K=0;K<Cars.Num();++K)
            {
                const FVector At=FleetStage+FVector(K*1200,0,0);
                auto* Car=World.SpawnActor<AShadyportCar>(At,FRotator::ZeroRotator);
                if (!Car) return false;
                // Replicated markers identify the same car on both peers.
                Car->bEast=K==1;
                Car->bOpen=K==2;
                Car->SetGarageHome(At);
            }
            Ready=true;
        }
        int32 Found=0;
        for (auto*& Car:Cars) Car=nullptr;
        for (TActorIterator<AShadyportCar> It(&World);It;++It,++Found)
        {
            const int32 K=It->bOpen ? 2 : It->bEast ? 1 : 0;
            if (Cars.IsValidIndex(K)) Cars[K]=*It;
        }
        return Found==Cars.Num() && !Cars.Contains(nullptr);
    }

    static void TickFleetChain(AShadyportCharacter& Runner)
    {
        auto* World=Runner.GetWorld();
        const bool Client=World->GetNetMode()==NM_Client;
        const double Now=World->GetTimeSeconds();
        static int32 Trial=0,Phase=0;
        static double Since=Now,QuietSince=0;
        static FVector Previous[3];
        static uint32 Original[3];
        // Rear car, middle car, side-on target. Rotate all four classes through each role.
        constexpr int32 Cases[][3]={{18,11,17},{11,7,18},{7,17,11},{17,18,7}};
        if (Phase<0) return;
        AShadyportCar* Cars[3]={};
        const bool Staged=World->GetGameState<AShadyportGameState>() && StageFleet(*World,Cars);
        auto Finish=[&](bool Ok)
        {
            if (!Ok)
                for (auto* Car:Cars)
                    if (Car) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET_NET chain failure %s hp=%d dents=%x contacts=%d speed=%.1f at=%s"),
                        Car->FleetName(),Car->Integrity,Car->Crumple,Car->Contacts.Num(),Car->Speed,*Car->GetActorLocation().ToString());
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s chain trial=%d phase=%d"),Ok ? TEXT("PASS") : TEXT("FAIL"),Trial,Phase);
            Phase=-1;
        };
        if (Now-Since>(Trial ? 20. : 120.)) return Finish(false);
        const auto* GS=World->GetGameState<AShadyportGameState>();
        if (!Staged || GS->PlayerArray.Num()<2 || GS->Elapsed()<200) return;
        FString Log;
        if (!FParse::Value(FCommandLine::Get(),TEXT("abslog="),Log)) return Finish(false);
        FPaths::NormalizeFilename(Log);
        const FString Dir=FPaths::GetPath(Log);
        if (!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("play-"))) return Finish(false);
        // Only phase acknowledgements cross the filesystem. Each peer reads its own actors.
        auto Signal=[&](const TCHAR* Name,bool Write)
        {
            const FString Path=Dir/FString::Printf(TEXT("chain-%d-%s.ready"),Trial,Name);
            return Write ? FFileHelper::SaveStringToFile(TEXT("ok"),*Path) : FPaths::FileExists(Path);
        };
        const auto& Models=Cases[Trial];
        const FVector End=FleetStage;
        if (!Client && Phase==0)
        {
            for (int32 K=0;K<3;++K)
            {
                Cars[K]->Park();
                if (!Cars[K]->SelectFleetCar(Models[K])) return Finish(false);
            }
            Cars[2]->bOpen=true; // Replicated marker distinguishing the additional car.
            const double Middle=Cars[2]->CollisionExtent().Y+Cars[1]->CollisionExtent().X+5.;
            const double Rear=Middle+Cars[1]->CollisionExtent().X+Cars[0]->CollisionExtent().X+12.;
            Cars[0]->SetActorLocationAndRotation(End+FVector(Rear,0,0),FRotator(0,180,0));
            Cars[1]->SetActorLocationAndRotation(End+FVector(Middle,0,0),FRotator(0,180,0));
            Cars[2]->SetActorLocationAndRotation(End,FRotator(0,90,0));
            for (auto* Car:Cars) { Car->ResetMotion(); Car->ForceNetUpdate(); }
            Phase=1;
        }
        for (int32 K=0;K<3;++K)
            if (FString(Cars[K]->FleetName())!=AShadyportCar::FleetName(Models[K])) return;
        if (Phase<=1)
        {
            for (int32 K=0;K<3;++K)
            {
                auto* Car=Cars[K];
                if (Car->Integrity!=100 || !Car->BodyMatchesDamage() || Car->Crumple || Car->SideFolds) return;
                Original[K]=FleetMeshCRC(*Car);
                Previous[K]=Car->GetActorLocation();
                if (!Original[K]) return;
            }
            if (!Signal(TEXT("start"),Client)) return;
            if (!Client)
            {
                Cars[0]->Speed=1800.f;
                Cars[0]->ReleaseDriver(true);
            }
            QuietSince=Now;
            Phase=2;
            return;
        }
        // Never hold or reposition a car during the chain. Wait out rebound, sliding
        // and any subsequent contacts, then let the client catch up independently.
        for (int32 K=0;K<3;++K)
        {
            auto* Car=Cars[K];
            if (Car->Integrity==100 || !Car->HasDentMesh() || FMath::Abs(Car->Speed)>1.f)
                QuietSince=Now;
            if (!Car->GetActorLocation().Equals(Previous[K],.5))
            {
                QuietSince=Now;
                Previous[K]=Car->GetActorLocation();
            }
        }
        if (Now-QuietSince<.85 || !Signal(TEXT("settled"),!Client)) return;
        if (!(Cars[0]->Crumple&255u) || !(Cars[1]->Crumple&255u) || !(Cars[1]->Crumple&0xff00u) ||
            !Cars[2]->SideFolds || FVector::Dist2D(Cars[2]->GetActorLocation(),End)<1.) return Finish(false);
        FString State;
        for (int32 K=0;K<3;++K)
        {
            auto* Car=Cars[K];
            if (!Client)
            {
                int32 Loss=0;
                for (const auto& Hit:Car->Contacts) Loss+=Hit.Loss;
                if (Loss!=100-Car->Integrity || Car->Contacts.Num()<(K==1 ? 2 : 1) ||
                    !Car->Contacts[0].Pair || (K==1 && (!Car->Contacts[1].Pair ||
                    Car->Contacts[0].Panel!=1 || Car->Contacts[1].Panel!=0))) return Finish(false);
            }
            const uint32 Mesh=FleetMeshCRC(*Car);
            if (!Mesh || Mesh==Original[K]) return Finish(false);
            State+=FString::Printf(TEXT(" model=%d hp=%d dents=%08x folds=%012llx mesh=%08x"),
                Models[K],Car->Integrity,Car->Crumple,Car->SideFolds,Mesh);
        }
        if (!Signal(TEXT("observed"),Client)) return;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET_NET chain=%d%s"),Trial,*State);
        if (++Trial==UE_ARRAY_COUNT(Cases)) return Finish(true);
        Phase=0;
        Since=Now;
    }

    // Each model takes a frontal blow and a side blow, then both cars move and
    // turn. Every peer checks that all parts still sit on the deformed body.
    static void TickFleetLamps(AShadyportCharacter& Runner)
    {
        auto* World=Runner.GetWorld();
        auto* PC=Cast<APlayerController>(Runner.GetController());
        const bool Client=World->GetNetMode()==NM_Client;
        const double Now=World->GetTimeSeconds();
        static int32 Trial=0,Phase=0,Shot=0;
        static double Since=Now,QuietSince=0,ShotAt=0;
        static FVector Previous[2];
        static bool AllOk=true;
        static TWeakObjectPtr<ACameraActor> Camera;
        constexpr int32 Count=AShadyportCar::GarageCount;
        constexpr float Turned[2]={240.f,-25.f};
        if (Phase<0 || !PC) return;
        AShadyportCar* Cars[2]={};
        const bool Staged=World->GetGameState<AShadyportGameState>() && StageFleet(*World,Cars);
        auto *A=Cars[0],*B=Cars[1];
        auto Finish=[&](bool Ok)
        {
            if (!Ok && A && B)
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET_LAMPS failed %s hp=%d/%d dents=%x/%x folds=%llx/%llx speed=%.1f/%.1f"),
                    A->FleetName(),A->Integrity,B->Integrity,A->Crumple,B->Crumple,A->SideFolds,B->SideFolds,A->Speed,B->Speed);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s lamps trial=%d phase=%d"),Ok ? TEXT("PASS") : TEXT("FAIL"),Trial,Phase);
            Phase=-1;
        };
        if (Now-Since>(Trial==0 && Phase<2 ? 120. : 40.)) return Finish(false);
        if (!FApp::CanEverRender() || (!Client && World->GetNetMode()!=NM_ListenServer)) return Finish(false);
        const auto* GS=World->GetGameState<AShadyportGameState>();
        if (!Staged || GS->PlayerArray.Num()<2 || GS->Elapsed()<200) return;
        FString Log;
        if (!FParse::Value(FCommandLine::Get(),TEXT("abslog="),Log)) return Finish(false);
        FPaths::NormalizeFilename(Log);
        const FString Dir=FPaths::GetPath(Log);
        if (!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("play-"))) return Finish(false);
        auto Signal=[&](const TCHAR* Name,bool Write)
        {
            const FString Path=Dir/FString::Printf(TEXT("lamps-%d-%s.ready"),Trial,Name);
            return Write ? FFileHelper::SaveStringToFile(TEXT("ok"),*Path) : FPaths::FileExists(Path);
        };
        auto Advance=[&](int32 Next) { Phase=Next; Since=Now; QuietSince=Now; };
        // Both cars at rest, after any rebound or coasting.
        auto Quiet=[&]()
        {
            for (int32 K=0;K<2;++K)
            {
                if (FMath::Abs(Cars[K]->Speed)>1.f) QuietSince=Now;
                if (!Cars[K]->GetActorLocation().Equals(Previous[K],.5))
                {
                    QuietSince=Now;
                    Previous[K]=Cars[K]->GetActorLocation();
                }
            }
            return Now-QuietSince>=1.;
        };
        const FVector Target=FleetStage;
        if (Phase==0)
        {
            if (!Client)
            {
                for (auto* Car:{A,B})
                {
                    Car->SetActorTickEnabled(true);
                    Car->Park();
                    if (!Car->SelectFleetCar(AShadyportCar::GarageCars[Trial])) return Finish(false);
                }
                const double Gap=A->CollisionExtent().X+B->CollisionExtent().Y+15.;
                A->SetActorLocationAndRotation(Target+FVector(Gap,55,0),FRotator(0,180,0));
                B->SetActorLocationAndRotation(Target,FRotator(0,90,0));
                for (auto* Car:{A,B}) { Car->ResetMotion(); Car->ForceNetUpdate(); }
            }
            return Advance(1);
        }
        if (FString(A->FleetName())!=AShadyportCar::FleetName(AShadyportCar::GarageCars[Trial]) || FString(B->FleetName())!=AShadyportCar::FleetName(AShadyportCar::GarageCars[Trial])) return;
        if (Phase==1)
        {
            if (A->Integrity!=100 || B->Integrity!=100 || A->Crumple || A->SideFolds || B->Crumple || B->SideFolds ||
                !A->BodyMatchesDamage() || !B->BodyMatchesDamage() || !B->GetActorLocation().Equals(Target,2.)) return;
            if (!Signal(TEXT("start"),Client)) return;
            if (!Client)
            {
                A->Speed=1800.f;
                A->ReleaseDriver(true);
            }
            return Advance(2);
        }
        if (Phase==2)
        {
            if (A->Integrity==100 || B->Integrity==100 || !A->HasDentMesh() || !B->HasDentMesh() || !Quiet()) return;
            if (!(A->Crumple&255u) || !B->SideFolds) return Finish(false);
            if (!Client)
            {
                // Turn both cars away from the crash and set them rolling.
                A->SetActorLocationAndRotation(Target+FVector(-1500,-1500,0),FRotator(0,Turned[0],0));
                B->SetActorLocationAndRotation(Target+FVector(1500,-1500,0),FRotator(0,Turned[1],0));
                for (auto* Car:{A,B}) { Car->ResetMotion(); Car->ForceNetUpdate(); }
                A->Speed=900.f;
                B->Speed=600.f;
                A->ReleaseDriver(true);
                B->ReleaseDriver(true);
                Signal(TEXT("moved"),true);
            }
            return Advance(3);
        }
        if (Phase==3)
        {
            if (!Signal(TEXT("moved"),false)) return;
            // The client must see both new headings before it measures.
            for (int32 K=0;K<2;++K)
                if (FMath::Abs(FRotator::NormalizeAxis(Cars[K]->GetActorRotation().Yaw-Turned[K]))>5.f) { QuietSince=Now; return; }
            if (!Quiet() || !A->BodyMatchesDamage() || !B->BodyMatchesDamage()) return;
            if (!Camera.IsValid())
            {
                Camera=World->SpawnActor<ACameraActor>();
                if (!Camera.IsValid()) return Finish(false);
                Camera->GetCameraComponent()->bConstrainAspectRatio=false;
                Camera->GetCameraComponent()->SetFieldOfView(50.f);
            }
            PC->SetViewTarget(Camera.Get());
            if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
            // Front quarter of the car that hit, then the struck flank.
            const bool Left=(B->SideFolds&0xffffffull)!=0;
            const AShadyportCar* Subject=Shot==0 ? A : B;
            const FVector At=Subject->GetActorLocation(),Ahead=Subject->GetActorForwardVector(),Side=Subject->GetActorRightVector();
            const FVector Eye=Shot==0 ? At+Ahead*620.+Side*(-360.)+FVector(0,0,190.)
                                      : At+Side*(Left ? -640. : 640.)+Ahead*170.+FVector(0,0,170.);
            const FVector Look=Shot==0 ? At+Ahead*170.+FVector(0,0,40.) : At+FVector(0,0,40.);
            Camera->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
            if (ShotAt==0) ShotAt=Now;
            if (Now-ShotAt<1.2) return;
            const FString Name=FString::Printf(TEXT("Headlights-%d-%s-%s-%s.png"),Trial,A->FleetName(),Shot==0 ? TEXT("front") : TEXT("side"),
                Client ? TEXT("cliente") : TEXT("anfitriao"));
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
            ShotAt=0;
            if (++Shot<2) return;
            Shot=0;
            FString WorstA,WorstB;
            const float Front=A->PartDrift(WorstA),Flank=B->PartDrift(WorstB);
            const bool Ok=Front==0.f && Flank==0.f;
            AllOk&=Ok;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET_LAMPS trial=%d model=%s ok=%d front=%.0f %s side=%.0f %s dents=%08x/%08x folds=%012llx/%012llx yaw=%.0f/%.0f"),
                Trial,A->FleetName(),int(Ok),Front,*WorstA,Flank,*WorstB,A->Crumple,B->Crumple,A->SideFolds,B->SideFolds,
                A->GetActorRotation().Yaw,B->GetActorRotation().Yaw);
            if (Client) Signal(TEXT("measured"),true);
            return Advance(4);
        }
        if (!Client && !Signal(TEXT("measured"),false)) return;
        PC->SetViewTarget(&Runner);
        if (++Trial==Count) return Finish(AllOk);
        Advance(0);
    }

    void TickFleetNet(AShadyportCharacter& Runner)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportFleetLamps"))) return TickFleetLamps(Runner);
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportFleetChain"))) return TickFleetChain(Runner);
        auto* World=Runner.GetWorld();
        const bool Client=World->GetNetMode()==NM_Client;
        const double Now=World->GetTimeSeconds();
        static double Since=Now;
        static int32 Trial=0, Phase=0;
        static uint32 BeforeA=0,BeforeB=0;
        constexpr int32 Count=AShadyportCar::GarageCount;
        if (Phase<0) return;
        AShadyportCar* Cars[2]={};
        const bool Staged=World->GetGameState<AShadyportGameState>() && StageFleet(*World,Cars);
        auto *A=Cars[0],*B=Cars[1];
        auto Finish=[&](bool Ok)
        {
            if (!Ok && A && B)
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET_NET failed %s/%s hp=%d/%d dents=%x/%x meshes=%d/%d contacts=%d/%d closing=%.1f positions=%s/%s"),
                    A->FleetName(),B->FleetName(),A->Integrity,B->Integrity,A->Crumple,B->Crumple,int(A->HasDentMesh()),int(B->HasDentMesh()),
                    A->Contacts.Num(),B->Contacts.Num(),A->Contacts.IsEmpty() ? 0.f : A->Contacts[0].Closing,
                    *A->GetActorLocation().ToString(),*B->GetActorLocation().ToString());
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s fleet trial=%d phase=%d"),Ok ? TEXT("PASS") : TEXT("FAIL"),Trial,Phase);
            Phase=-1;
        };
        if (Now-Since>(Trial==0 ? 115. : 15.)) return Finish(false);
        if (!FApp::CanEverRender() || (!Client && World->GetNetMode()!=NM_ListenServer)) return Finish(false);
        const auto* GS=World->GetGameState<AShadyportGameState>();
        if (!Staged || GS->PlayerArray.Num()<2 || GS->Elapsed()<200) return;

        // Only acknowledge observations via the harness. All car state travels over Unreal replication.
        FString Log;
        if (!FParse::Value(FCommandLine::Get(),TEXT("abslog="),Log)) return Finish(false);
        FPaths::NormalizeFilename(Log);
        const FString Dir=FPaths::GetPath(Log);
        if (!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("play-"))) return Finish(false);
        auto Observed=[&]()
        {
            const FString Path=Dir/FString::Printf(TEXT("fleet-%d-%d.ready"),Trial,Phase);
            return Client ? FFileHelper::SaveStringToFile(TEXT("ok"),*Path) : FPaths::FileExists(Path);
        };
        const int32 I=AShadyportCar::GarageCars[Trial/Count],J=AShadyportCar::GarageCars[Trial%Count];
        const FVector Target=FleetStage;
        if (Phase==0)
        {
            if (!Client)
            {
                A->SetActorTickEnabled(true);
                B->SetActorTickEnabled(true);
                A->Park();
                B->Park();
                if (!A->SelectFleetCar(I) || !B->SelectFleetCar(J)) return Finish(false);
                const double Gap=A->CollisionExtent().X+B->CollisionExtent().Y+15.;
                A->SetActorLocationAndRotation(Target+FVector(Gap,55,0),FRotator(0,180,0));
                B->SetActorLocationAndRotation(Target,FRotator(0,90,0));
                for (auto* Car:{A,B}) { Car->ResetMotion(); Car->ForceNetUpdate(); }
            }
            Phase=1;
            return;
        }
        if (FString(A->FleetName())!=AShadyportCar::FleetName(I) || FString(B->FleetName())!=AShadyportCar::FleetName(J)) return;
        if (Phase==1)
        {
            if (A->Integrity!=100 || B->Integrity!=100 || A->Crumple || A->SideFolds || B->Crumple || B->SideFolds ||
                !A->BodyMatchesDamage() || !B->BodyMatchesDamage() || !B->GetActorLocation().Equals(Target,2.)) return;
            BeforeA=FleetMeshCRC(*A);
            BeforeB=FleetMeshCRC(*B);
            if (!BeforeA || !BeforeB) return;
            // Two repaired cars of one model are the same again. Neither keeps a dent of the other.
            if (I==J && BeforeA!=BeforeB) return Finish(false);
            if (!Observed()) return;
            if (!Client)
            {
                // Coast from a short gap so the normal gameplay sweep resolves a single T-bone.
                A->Speed=1800.f;
                A->ReleaseDriver(true);
            }
            Phase=2;
            return;
        }
        if (A->Integrity==100 || B->Integrity==100 || !A->HasDentMesh() || !B->HasDentMesh()) return;
        if (!(A->Crumple&255u) || !(B->Crumple&0xffff0000u) || !B->SideFolds) return Finish(false);
        if (!Client && (A->Contacts.Num()!=1 || B->Contacts.Num()!=1 || !A->Contacts[0].Pair ||
            !B->Contacts[0].Pair || A->Contacts[0].Closing<1750.f)) return Finish(false);
        const uint32 MeshA=FleetMeshCRC(*A),MeshB=FleetMeshCRC(*B);
        // The front of one car and the side of the other: equal meshes mean they share one.
        if (!MeshA || !MeshB || MeshA==BeforeA || MeshB==BeforeB || MeshA==MeshB) return Finish(false);
        // A nose and a side have different resistance even for equal masses.
        // Check the actual contact on the authority. The harness compares both
        // replicated health values and the mesh hashes on every client.
        if (!Client)
        {
            const auto& Front=A->Contacts[0];
            const auto& Side=B->Contacts[0];
            if (Front.Panel!=0 || Side.Panel<2 || Front.Closing!=Side.Closing) return Finish(false);
            const auto Expected=[](const AShadyportCar& Body,const AShadyportCar& Other,const FShadyportCarContact& Hit)
            {
                return Body.DriveTune().CollisionUnits(Hit.Closing,Other.DriveTune().Mass,Hit.Panel)/ShadyportDriving::DamageScale;
            };
            const int32 LossA=Expected(*A,*B,Front),LossB=Expected(*B,*A,Side);
            if (Front.Loss!=LossA || Side.Loss!=LossB || A->Integrity!=100-LossA || B->Integrity!=100-LossB)
                return Finish(false);
        }
        // A second impact during the network round trip would compare different
        // events. Hold the resolved bodies until the client sees this collision.
        // Actor replication and client mesh updates remain active.
        if (!Client)
        {
            A->SetActorTickEnabled(false);
            B->SetActorTickEnabled(false);
        }
        if (!Observed()) return;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET_NET pair=%d/%d hp=%d/%d dents=%08x/%08x folds=%012llx/%012llx mesh=%08x/%08x"),
            I,J,A->Integrity,B->Integrity,A->Crumple,B->Crumple,A->SideFolds,B->SideFolds,MeshA,MeshB);
        if (++Trial==Count*Count) return Finish(true);
        Phase=0;
        Since=Now;
    }
}
#endif
