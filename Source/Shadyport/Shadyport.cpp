#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Engine/StaticMesh.h"
#include "UObject/ObjectSaveContext.h"
#endif

class FShadyportGameModule final : public FDefaultGameModuleImpl
{
#if WITH_EDITOR
    // Keep only query meshes CPU-readable in a cooked game. This
    // affects the cook, never a designer's source assets or an editor save.
    FDelegateHandle MeshSave;
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        // In editor -game the layer assets can be read before the HLOD builder
        // settings classes are registered. Cooked builds use the baked proxies.
        if (IsRunningGame())
            FModuleManager::Get().LoadModule(TEXT("WorldPartitionHLODUtilities"));
        MeshSave=FCoreUObjectDelegates::OnObjectPreSave.AddLambda([](UObject* Object,FObjectPreSaveContext Context)
        {
            if (!Context.IsCooking()) return;
            // The street bodies: the skin clearance (ShadyportSkinClearance) reads the visible skin with its morphs
            // from LOD 0 on the CPU, as in the editor.
            if (auto* Body=Cast<USkeletalMesh>(Object))
            {
                const auto Name=Body->GetPathName();
                if (Name==TEXT("/Game/Shadyport/Pessoas/Rua/SK_Rua_M.SK_Rua_M") || Name==TEXT("/Game/Shadyport/Pessoas/Rua/SK_Rua_F.SK_Rua_F"))
                    if (FSkeletalMeshLODInfo* Lod=Body->GetLODInfo(0)) Lod->bAllowCPUAccess=true;
                return;
            }
            auto* Mesh=Cast<UStaticMesh>(Object);
            if (!Mesh) return;
            const auto Path=Mesh->GetPathName();
            if (Path==TEXT("/Engine/BasicShapes/Cube.Cube"))
                Mesh->bAllowCPUAccess=true;
        });
    }
    virtual void ShutdownModule() override
    {
        FCoreUObjectDelegates::OnObjectPreSave.Remove(MeshSave);
        FDefaultGameModuleImpl::ShutdownModule();
    }
#endif
};

IMPLEMENT_PRIMARY_GAME_MODULE(FShadyportGameModule, Shadyport, "Shadyport");
