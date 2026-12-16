#if !UE_BUILD_SHIPPING
#include "ShadyportGame.h"
#include "ShadyportCar.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"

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
        constexpr int32 Cases[][3]={{3,1,2},{1,0,3},{0,2,1},{2,3,0}};
        if (Phase<0) return;
        AShadyportCar* Cars[3]={};
        for (TActorIterator<AShadyportCar> It(World);It;++It)
            Cars[It->bOpen ? 2 : It->bEast ? 1 : 0]=*It;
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
        if (!Cars[0] || !Cars[1] || GS->PlayerArray.Num()<2 || GS->Elapsed()<200) return;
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
        const FVector End(-13800,-11555,73);
        if (!Client && Phase==0)
        {
            if (!Trial)
            {
                Runner.StartLife({-11900,-11500,105},FRotator(0,180,0));
                for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                    if (*It!=&Runner && !It->IsBot() && It->GetController())
                        It->StartLife({-13650,-12200,105},FRotator::ZeroRotator);
                Cars[2]=World->SpawnActor<AShadyportCar>(End,FRotator::ZeroRotator);
            }
            if (!Cars[2]) return Finish(false);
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
        if (!Cars[2]) return;
        for (int32 K=0;K<3;++K)
            if (FString(Cars[K]->FleetName())!=AShadyportCar::FleetName(Models[K])) return;
        if (Phase<=1)
        {
            for (int32 K=0;K<3;++K)
            {
                auto* Car=Cars[K];
                if (Car->Integrity!=100 || Car->HasDentMesh() || Car->Crumple || Car->SideFolds) return;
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

    void TickFleetNet(AShadyportCharacter& Runner)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportFleetChain"))) return TickFleetChain(Runner);
        auto* World=Runner.GetWorld();
        const bool Client=World->GetNetMode()==NM_Client;
        const double Now=World->GetTimeSeconds();
        static double Since=Now;
        static int32 Trial=0, Phase=0;
        static uint32 BeforeA=0,BeforeB=0;
        constexpr int32 Count=AShadyportCar::LastGarageCar+1;
        if (Phase<0) return;
        AShadyportCar *A=nullptr,*B=nullptr;
        for (TActorIterator<AShadyportCar> It(World);It;++It)
            (It->bEast ? B : A)=*It;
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
        if (!A || !B || GS->PlayerArray.Num()<2 || GS->Elapsed()<200) return;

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
        const int32 I=Trial/Count,J=Trial%Count;
        const FVector Target(-14000,-11555,73);
        if (Phase==0)
        {
            if (!Client)
            {
                if (!Trial)
                {
                    // Keep both players outside the approach and the target's runout.
                    Runner.StartLife({-12400,-11500,105},FRotator(0,180,0));
                    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                        if (*It!=&Runner && !It->IsBot() && It->GetController())
                            It->StartLife({-13650,-12200,105},FRotator::ZeroRotator);
                }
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
            if (A->Integrity!=100 || B->Integrity!=100 || A->HasDentMesh() || B->HasDentMesh() ||
                !B->GetActorLocation().Equals(Target,2.)) return;
            BeforeA=FleetMeshCRC(*A);
            BeforeB=FleetMeshCRC(*B);
            if (!BeforeA || !BeforeB || !Observed()) return;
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
        if (!MeshA || !MeshB || MeshA==BeforeA || MeshB==BeforeB) return Finish(false);
        const float MassA=A->DriveTune().Mass,MassB=B->DriveTune().Mass;
        if ((MassA==MassB && A->Integrity!=B->Integrity) ||
            (MassA!=MassB && (MassA-MassB)*(int(A->Integrity)-int(B->Integrity))<=0)) return Finish(false);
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
