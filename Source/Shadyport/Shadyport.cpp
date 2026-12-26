#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Engine/StaticMesh.h"
#include "UObject/ObjectSaveContext.h"
#endif

#if WITH_EDITOR && PLATFORM_WINDOWS
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericWindow.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "Widgets/SWindow.h"
#include "Windows/WindowsHWrapper.h"

// The development window belongs to UnrealEditor.exe and would show its icon. The packaged game takes the same file at build time.
static void ShowGameIcon()
{
    if (!IsRunningGame() || !GEngine || !GEngine->GameViewport) return;
    const TSharedPtr<SWindow> Window=GEngine->GameViewport->GetWindow();
    const TSharedPtr<FGenericWindow> Native=Window ? Window->GetNativeWindow() : nullptr;
    const HWND Handle=Native ? static_cast<HWND>(Native->GetOSWindowHandle()) : nullptr;
    if (!Handle) return;
    const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Build/Windows/Application.ico"));
    const auto Set=[&](int32 Wide,int32 High,int32 Slot,WPARAM Kind)
    {
        const HANDLE Icon=LoadImageW(nullptr,*File,IMAGE_ICON,GetSystemMetrics(Wide),GetSystemMetrics(High),LR_LOADFROMFILE);
        if (!Icon) return;
        // The engine reads the class icon again when it leaves full screen.
        SetClassLongPtrW(Handle,Slot,reinterpret_cast<LONG_PTR>(Icon));
        SendMessageW(Handle,WM_SETICON,Kind,reinterpret_cast<LPARAM>(Icon));
    };
    Set(SM_CXICON,SM_CYICON,GCLP_HICON,ICON_BIG);
    Set(SM_CXSMICON,SM_CYSMICON,GCLP_HICONSM,ICON_SMALL);
}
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
#if PLATFORM_WINDOWS
        FCoreDelegates::OnFEngineLoopInitComplete.AddStatic(&ShowGameIcon);
#endif
        // In editor -game the layer assets can be read before the HLOD builder
        // settings classes are registered. Cooked builds use the baked proxies.
        if (IsRunningGame())
            FModuleManager::Get().LoadModule(TEXT("WorldPartitionHLODUtilities"));
        MeshSave=FCoreUObjectDelegates::OnObjectPreSave.AddLambda([](UObject* Object,FObjectPreSaveContext Context)
        {
            if (!Context.IsCooking()) return;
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
