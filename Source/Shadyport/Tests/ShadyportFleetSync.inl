// Dedicated server and two rendering clients. Only phase acknowledgements use files.
// All vehicle identity, damage and positions reach the clients through Unreal replication.
#include "StaticMeshResources.h"
#include "Camera/CameraActor.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
namespace
{
    FDelayedAutoRegisterHelper FleetSyncHook(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("FleetSync")))
            FWorldDelegates::OnWorldPostActorTick.AddStatic(&FShadyportDamageTest::FleetSync);
    });
}

void FShadyportDamageTest::FleetSync(UWorld* World,ELevelTick,float)
{
    if (!World || !World->IsGameWorld() || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
    // The Windows Game target exposes a listen server instead of a dedicated target.
    const bool Server=World->GetNetMode()==NM_DedicatedServer ||
        (World->GetNetMode()==NM_ListenServer && FParse::Param(FCommandLine::Get(),TEXT("FleetListenHost")));
    if (!Server && World->GetNetMode()!=NM_Client) return;
    constexpr int32 N=AShadyportCar::GarageCount;
    constexpr int32 Matrix=4*N*4+3;
    static const bool AllModels=FParse::Param(FCommandLine::Get(),TEXT("FleetAllFPS"));
    const int32 Steps=Matrix+8*(AllModels ? N : 1);
    static double Previous=0.;
    const double Now=FPlatformTime::Seconds();
    const double FrameMs=1000.*(Now-Previous);
    Previous=Now;
    static int32 Step=0;
    if (Step>=Steps) return;
    const auto* GS=World->GetGameState<AShadyportGameState>();
    if (!GS) return;
    FString FleetSyncLogFile;
    if (!FParse::Value(FCommandLine::Get(),TEXT("abslog="),FleetSyncLogFile)) return;
    FPaths::NormalizeFilename(FleetSyncLogFile);
    FString Dir=FPaths::GetPath(FleetSyncLogFile);
    FString Shared;
    if (FParse::Value(FCommandLine::Get(),TEXT("FleetAckDir="),Shared))
    {
        FPaths::NormalizeFilename(Shared);
        Dir=Shared;
    }
    if (!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("fleet-sync-"))) return;
    const FString Role=FPaths::GetBaseFilename(FleetSyncLogFile);
    const bool Observer=!Server && Role==TEXT("second") && FParse::Param(FCommandLine::Get(),TEXT("FleetHeadless"));
    if (Observer && FApp::CanEverRender())
    {
        UE_LOG(LogTemp,Error,TEXT("FLEET_SYNC FAIL observer rendering enabled"));
        Step=Steps;
        return;
    }
    auto Ack=[&](const FString& Who) { return Dir/FString::Printf(TEXT("%s-%d.ready"),*Who,Step); };
    if (Step==0)
    {
        if (Server)
        {
            if (!FPaths::FileExists(Dir/TEXT("first.joined")) || !FPaths::FileExists(Dir/TEXT("second.joined"))) return;
        }
        else
        {
            static bool Joined=false;
            if (!World->GetFirstPlayerController() || !World->GetFirstPlayerController()->GetPawn()) return;
            if (!Joined) Joined=FFileHelper::SaveStringToFile(TEXT("ok"),*(Dir/(Role+TEXT(".joined"))));
        }
    }
    static bool Waiting=false;
    static double Since=0;
    if (Server && Waiting)
    {
        if (!FPaths::FileExists(Ack(TEXT("first"))) || !FPaths::FileExists(Ack(TEXT("second"))))
        {
            if (FPlatformTime::Seconds()-Since>60)
            {
                UE_LOG(LogTemp,Error,TEXT("FLEET_SYNC FAIL timeout step=%d"),Step);
                Step=Steps;
            }
            return;
        }
        Waiting=false;
        if (++Step==Steps) { UE_LOG(LogTemp,Display,TEXT("FLEET_SYNC DONE")); return; }
    }
    const bool Pair=Step>=Matrix;
    const bool Final=!Pair && Step>=Matrix-3;
    const int32 Phase=Pair ? ((Step-Matrix)%2)*3 : Final ? Step-(Matrix-3) : Step%4;
    const int32 Zone=Pair ? ((Step-Matrix)/2)%4 : Final ? 0 : (Step/4)%4;
    static const int32 Offset=[](){
        int32 Value=0;
        FParse::Value(FCommandLine::Get(),TEXT("FleetOffset="),Value);
        return FMath::Max(0,Value);
    }();
    const int32 Subject=Pair && AllModels ? ((Step-Matrix)/8+Offset%N)%N : 4;
    const int32 Shift=Pair || Final ? 0 : Step/16;
    constexpr float Angles[]={180,0,-90,90};
    const double Z=20000.+Step*5.;
    auto At=[Z](int32 K) { return FVector(60000.+1000.*(K%2),60000.+2000.*(K/2),Z); };
    AShadyportCar* Cars[2*N]={};
    static TWeakObjectPtr<AShadyportCar> Staged[2*N];
    if (Server)
    {
        for (int32 K=0;K<2*N;++K)
        {
            if (Step==0) Staged[K]=World->SpawnActor<AShadyportCar>(At(K),FRotator::ZeroRotator);
            auto* C=Staged[K].Get();
            const int32 Model=AShadyportCar::GarageCars[Pair && K==10 ? Subject : Pair && K==11 ? (Subject+1)%N : (K/2+(K%2)*Shift)%N];
            if (!C) { UE_LOG(LogTemp,Error,TEXT("FLEET_SYNC FAIL spawn")); Step=Steps; return; }
            C->SetActorTickEnabled(false);
            C->Speed=C->Slip=C->YawKick=0;
            C->ClearContact();
            C->PairCooldowns.Reset();
            C->SetActorLocationAndRotation(At(K),FRotator(0,K%2 ? Angles[Zone] : 0,0),false,nullptr,ETeleportType::TeleportPhysics);
            if (!Phase || (Final && Phase==2))
            {
                if (!C->SelectFleetCar(Model)) { UE_LOG(LogTemp,Error,TEXT("FLEET_SYNC FAIL select=%d"),Model); Step=Steps; return; }
                C->ResetDamage();
            }
            Cars[K]=C;
        }
        if (Phase && !(Final && Phase==2))
        {
            const float Kmh=Final ? 120.f : Phase==1 ? 29.99f : Phase==2 ? 60.f : 100.f;
            for (int32 K=0;K<2*N;K+=2)
            {
                if (Pair && K!=10) continue;
                auto* A=Cars[K];
                auto* B=Cars[K+1];
                const int32 Hits=Final ? 45 : 1;
                for (int32 H=0;H<Hits && (A->Running() || B->Running());++H)
                {
                    A->PairCooldowns.Reset(); B->PairCooldowns.Reset();
                    A->ClearContact(); B->ClearContact();
                    A->YawKick=B->YawKick=A->Slip=B->Slip=0;
                    A->Speed=(Zone==0 ? .5f*Kmh : Kmh)/.036f;
                    B->Speed=Zone==0 ? A->Speed : 0;
                    FRotator Facing=FRotator::ZeroRotator;
                    A->SweepDrive(At(K),At(K)+FVector(1100,0,0),Facing,FVector::ForwardVector,1100.f/A->Speed);
                    if (A->Contacts.IsEmpty() || B->Contacts.IsEmpty() || B->Contacts.Last().Panel!=Zone ||
                        !A->Contacts.Last().Pair || !B->Contacts.Last().Pair ||
                        FMath::Abs(A->Contacts.Last().Closing*.036f-Kmh)>.02f)
                    {
                        UE_LOG(LogTemp,Error,TEXT("FLEET_SYNC FAIL contact step=%d k=%d"),Step,K);
                        Step=Steps; return;
                    }
                }
            }
        }
        for (auto* C:Cars)
        {
            C->Speed=C->Slip=C->YawKick=0;
            C->ClearContact();
            C->ForceNetUpdate();
        }
    }
    else
    {
        for (TActorIterator<AShadyportCar> It(World);It;++It)
        {
            const FVector P=It->GetActorLocation();
            if (FMath::Abs(P.Z-Z)>.5) continue;
            const int32 K=2*FMath::RoundToInt((P.Y-60000.)/2000.)+(P.X>60500. ? 1 : 0);
            if (K>=0 && K<2*N && P.Equals(At(K),.5)) Cars[K]=*It;
        }
        static int32 Frames=0;
        // Defer forced log flushes until the entire timing window is over.
        static TArray<double> Timings;
        if (!Timings.Max()) Timings.Reserve(128);
        static TWeakObjectPtr<ACameraActor> Camera;
        if (!Observer && Pair && !Camera.IsValid())
        {
            Camera=World->SpawnActor<ACameraActor>(FVector(60500.,68700.,Z+760.),FRotator(-27.,90.,0.));
            if (Camera.IsValid()) World->GetFirstPlayerController()->SetViewTarget(Camera.Get());
        }
        if (Pair && Camera.IsValid() && !Phase && Frames==0)
            Camera->SetActorLocation(FVector(60500.,68700.,Z+760.));
        // Sample before computing mesh checksums so their CPU cost is excluded.
        if (!Observer && Pair && Phase && (Cars[10] || Cars[11]))
            Timings.Add(FrameMs);
        // NullRHI has no visible mesh. Compare its replicated state at the same
        // stage as the rendering peer, without waiting for a visual update.
        for (auto* C:Cars) if (!C || (!Observer && !C->BodyMatchesDamage())) return;
        if (Observer && !Step) UE_LOG(LogTemp,Display,TEXT("FLEET_OBSERVER rendering=0"));
        if (Pair && !Phase && Frames>=12)
            Timings.Add(FrameMs);
        if (!Observer && Pair && ++Frames<(AllModels ? (Phase ? 60 : 72) : (Phase ? 12 : 32))) return;
        for (double Sample:Timings)
            UE_LOG(LogTemp,Display,TEXT("FLEET_%s step=%d ms=%.3f"),Phase ? TEXT("FRAME") : TEXT("IDLE"),Step,Sample);
        Timings.Reset();
        Frames=0;
    }
    for (int32 K=0;K<2*N;++K)
    {
        const auto* C=Cars[K];
        const bool Clean=Pair ? (!Phase || K/2!=5) : Final ? Phase!=1 : Phase<=1;
        if (Server && ((Clean && (C->Integrity!=100 || C->Crumple || C->SideFolds || C->CollisionRemainder)) ||
            (!Clean && (C->Integrity>=100 || !C->Crumple)) || (Final && Phase==1 && C->Running())))
        {
            UE_LOG(LogTemp,Error,TEXT("FLEET_SYNC FAIL state step=%d k=%d hp=%d"),Step,K,C->Integrity);
            Step=Steps; return;
        }
        UE_LOG(LogTemp,Display,TEXT("FLEET_STATE step=%d slot=%d model=%d hp=%d running=%d dents=%08x folds=%016llx burnt=%d"),
            Step,K,C->FleetIndex(),C->Integrity,int(C->Running()),C->Crumple,C->SideFolds,int(C->bBurnt));
        if (!Server && !Observer)
        {
            const auto* Mesh=C->PanelMesh();
            if (C->FleetBodyDented())
                for (int32 J=0;J<2*N;++J)
                    if (J!=K && Mesh && Cars[J]->PanelMesh()==Mesh)
                    {
                        UE_LOG(LogTemp,Error,TEXT("FLEET_SYNC FAIL shared mesh step=%d slots=%d,%d"),Step,J,K);
                        Step=Steps; return;
                    }
            const auto* Data=Mesh ? Mesh->GetRenderData() : nullptr;
            uint32 Hash=0;
            if (Data && !Data->LODResources.IsEmpty())
            {
                const auto& Buffer=Data->LODResources[0].VertexBuffers.PositionVertexBuffer;
                if (Buffer.GetNumVertices() && Buffer.GetAllowCPUAccess())
                    Hash=FCrc::MemCrc32(&Buffer.VertexPosition(0),Buffer.GetNumVertices()*Buffer.GetStride());
            }
            UE_LOG(LogTemp,Display,TEXT("FLEET_SHAPE step=%d slot=%d mesh=%08x"),Step,K,Hash);
        }
    }
    if (Server) { Since=FPlatformTime::Seconds(); Waiting=true; }
    else
    {
        FFileHelper::SaveStringToFile(TEXT("ok"),*Ack(Role));
        if (++Step==Steps) UE_LOG(LogTemp,Display,TEXT("FLEET_SYNC DONE"));
    }
}
