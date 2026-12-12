#include "FugaGallery.h"
#include "FugaAccessories.h"
#include "FugaEstaleiro.h"
#include "FugaGame.h"
#include "FugaFacetas.h"
#include "FugaFleet.h"
#include "FugaLook.h"
#include "FugaCar.h"
#include "FugaShapes.h"
#include "Animation/AnimSequence.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"

namespace
{
    AActor* Anchor(UWorld* World,FVector At)
    {
        auto* A=World->SpawnActor<AActor>();
        auto* Root=NewObject<USceneComponent>(A);
        A->SetRootComponent(Root);
        Root->RegisterComponent();
        A->SetActorLocation(At);
        return A;
    }

    template<class T>
    T* Part(AActor* Parent,FVector Offset)
    {
        auto* C=NewObject<T>(Parent);
        C->SetupAttachment(Parent->GetRootComponent());
        C->SetRelativeLocation(Offset);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->RegisterComponent();
        return C;
    }

    UStaticMeshComponent* Block(AActor* Parent,FVector Center,FVector Size,const TCHAR* Color)
    {
        auto* C=Part<UStaticMeshComponent>(Parent,Center);
        C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube")));
        C->SetRelativeScale3D(Size/100.);
        C->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*(FString(TEXT("/Game/Fuga/Art/Palette/M_"))+Color)));
        return C;
    }

    void Sign(AActor* Owner,FVector At,const FString& Title,float Size)
    {
        auto* Text=Part<UTextRenderComponent>(Owner,At);
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetWorldSize(Size);
        Text->SetText(FText::FromString(Title));
        Text->SetRelativeRotation(FRotator(0,180,0));
    }
}

AActor* AFugaGallery::Model(const FFugaEntry& T,FVector Base,bool bDetail)
{
    if (T.Kind==EExhibit::Car)
    {
        auto* Car=GetWorld()->SpawnActor<AFugaCar>(Base+FVector(0,0,59),FRotator(0,bDetail ? 137 : Base.Y<0 ? 144 : -144,0));
        Car->bEast=T.Base.Y>0;
        Car->SetActorEnableCollision(false);
        return Car;
    }
    if (T.Kind==EExhibit::Plate)
    {
        auto* Plate=GetWorld()->SpawnActor<AFugaPlate>(Base+FVector(0,0,77),FRotator::ZeroRotator);
        Plate->SetActorEnableCollision(false);
        return Plate;
    }
    auto* A=Anchor(GetWorld(),Base);
    if (T.Kind==EExhibit::Fleet)
    {
        FugaFleet::Build(A,T.FleetId);
        A->SetActorRotation(FRotator(0,bDetail ? 142 : Base.Y<0 ? 138 : -138,0));
    }
    else if (T.Kind==EExhibit::Bag || T.Kind==EExhibit::Safe)
    {
        auto* Shape=T.Kind==EExhibit::Bag ? FugaShapes::BagModel(A,Base+FVector(0,0,23.5)) :
            FugaShapes::SafeModel(A,Base+FVector(0,0,63));
        Shape->AttachToComponent(A->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
    }
    else if (T.Kind==EExhibit::Stall)
    {
        Block(A,{0,0,158.5},{19,532,265},TEXT("glass"));
        Block(A,{-26,0,51.5},{70,554,95},TEXT("blue"));
        Block(A,{-27,0,105},{78,561,12},TEXT("foam"));
        for (int32 I=-2;I<=2;++I)
            Block(A,{-57,100.*I,309},{155,100,18},I%2 ? TEXT("red") : TEXT("foam"));
    }
    else if (T.Kind==EExhibit::Material)
    {
        auto* C=Block(A,{0,0,50},{100,100,100},TEXT("steel"));
        if (auto* Mat=LoadObject<UMaterialInterface>(nullptr,*T.Path)) C->SetMaterial(0,Mat);
        else Status=TEXT("Material indisponível");
    }
    else if (T.Kind==EExhibit::Person || T.Kind==EExhibit::Prop || T.Kind==EExhibit::Mesh || T.Kind==EExhibit::Clip)
    {
        const FString Path=T.Kind==EExhibit::Clip ? TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple") : T.Path;
        UObject* Asset=LoadObject<UObject>(nullptr,*Path);
        UMeshComponent* Mesh=nullptr;
        if (auto* Skin=Cast<USkeletalMesh>(Asset))
        {
            auto* C=Part<USkeletalMeshComponent>(A,{});
            C->SetSkeletalMesh(Skin);
            Mesh=C;
            if (T.Kind==EExhibit::Person || T.Kind==EExhibit::Clip)
            {
                C->SetRelativeRotation(FRotator(0,90,0));
                if (T.Kind==EExhibit::Person) FugaLook::Restore(C,T.Name);
                if (auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")))
                {
                    C->PlayAnimation(Idle,false);
                    C->Stop();
                }
            }
        }
        else if (auto* Static=Cast<UStaticMesh>(Asset))
        {
            auto* C=Part<UStaticMeshComponent>(A,{});
            C->SetStaticMesh(Static);
            if (T.Group==1 && View!=EGalleryView::Range && T.Path.StartsWith(TEXT("/Game/Fuga/Estaleiro/")))
                for (int32 I=0;I<Estaleiro::Count;++I)
                    if (T.Path==Estaleiro::Designs[I].MeshPath())
                        FugaAccessories::Apply(C,I,FugaAccessories::Kit(FugaAccessories::Load(),I),false,false);
            if (T.Group==1 && T.Path==Facetas::Designs[1].Path()) Facetas::Wings(C,true);
            Mesh=C;
        }
        if (!Mesh) Status=TEXT("Malha indisponível");
        else if (T.Kind==EExhibit::Prop || T.Kind==EExhibit::Mesh)
        {
            if (T.Group==1 && T.Path.StartsWith(TEXT("/Game/Fuga/Facetas/")))
            {
                Mesh->SetRelativeRotation(FRotator(0,90,0));
                FVector Origin,Half;
                A->GetActorBounds(false,Origin,Half);
                Mesh->SetRelativeLocation(Base-Origin+FVector(0,0,Half.Z));
                return A;
            }
            const FBox Box=Mesh->Bounds.GetBox();
            const auto Center=Box.GetCenter();
            A->SetActorLocation(Base);
            Mesh->SetWorldLocation(Base+Base-FVector(Center.X,Center.Y,Box.Min.Z));
            if (Box.GetSize().X>Box.GetSize().Y) Mesh->SetRelativeRotation(FRotator(0,90,0));
        }
    }
    return A;
}

void AFugaGallery::Pavilion()
{
    for (TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
        if (auto* Light=It->FindComponentByClass<UDirectionalLightComponent>())
            Light->SetForwardShadingPriority(Light->IsUsedAsAtmosphereSunLight() ? 1 : 0);
    auto* Hall=Anchor(GetWorld(),{});
    // The architecture never moves. Batch identical cubes by material while
    // keeping labels, inspectable models and their behaviour independent.
    TMap<FString,TArray<FTransform>> Blocks;
    auto Add=[&Blocks](FVector At,FVector Size,const TCHAR* Color)
    {
        Blocks.FindOrAdd(Color).Emplace(FQuat::Identity,At,Size/100.);
    };
    Add({2630,0,-12},{8680,3040,24},TEXT("floor"));
    // The second floor is a separate, uniformly lit inspection space.
    Add({12000,0,-15},{9800,11000,30},TEXT("road"));
    Add({15500,0,2200},{20,11000,4400},TEXT("slate"));
    for (double S : {-1.,1.})
    {
        Add({2630,S*1490,620},{8680,24,1240},TEXT("slate"));
        Add({2630,S*1475,240},{8680,12,230},TEXT("pane"));
        Add({2630,S*1460,119},{8680,8,7},TEXT("light"));
        Add({2630,S*99,1},{8500,5,1},TEXT("mint"));
        for (int32 N=-3;N<=16;++N)
        {
            const double X=N*420.;
            Add({X,S*1440,440},{36,92,880},TEXT("steel"));
            Add({X-20,S*1397,290},{8,10,540},TEXT("cyan"));
            Add({X,S*755,.4},{3,1270,.7},TEXT("road"));
            Add({X,S*1120,804},{36,710,38},TEXT("slate"));
            Add({X,S*1120,783},{14,665,4},TEXT("light"));
        }
        Add({S>0 ? 6930. : -1650.,0,625},{28,2990,1250},TEXT("slate"));
    }
    for (int32 Y=-1300;Y<=1300;Y+=260)
        Add({6908,double(Y),472},{8,210,540},TEXT("glass"));
    Add({6880,0,390},{28,3000,216},TEXT("slate"));
    Add({6863,0,275},{6,3000,6},TEXT("cyan"));
    Sign(Hall,{6858,0,345},TEXT("F U G A    /    B A I A    D A    M A R E"),105);
    Add({2280,0,590},{40,2950,155},TEXT("slate"));
    Add({2259,0,510},{6,2900,5},TEXT("cyan"));
    Sign(Hall,{2257,0,544},TEXT("0 2     /     G A R A G E M     D A     M A R E"),73);
    for (int32 Id=0;Id<Items.Num();++Id)
    {
        const auto& T=Items[Id];
        if (!T.Group) continue;
        const double H=T.Base.Z, W=T.Width, D=T.Kind==EExhibit::Fleet ? 632 : T.Group==2 ? 466 : T.Group==5 ? 290 : 148;
        const TCHAR* Trim=T.Group%2 ? TEXT("light") : TEXT("cyan");
        const FVector Bottom(T.Base.X,T.Base.Y,0);
        Add(Bottom+FVector(0,0,H*.5),{D,W,H},TEXT("slate"));
        Add(Bottom+FVector(0,0,H-6),{D+3,W+3,4},Trim);
        Add(Bottom+FVector(0,0,H-1.6),{D+5,W+5,3},TEXT("steel"));
        const double Tag=FMath::Min(235.,W);
        Add(Bottom+FVector(-D*.5-5,0,14),{12,Tag,28},TEXT("rubber"));
        Sign(Hall,Bottom+FVector(-D*.5-12,0,6),T.Kind==EExhibit::Car ? T.Title() : T.Name,17);
        auto* Exhibit=Model(T,T.Base,false);
        if (T.Kind==EExhibit::Person) Mannequins.Add(Id,Exhibit);
    }
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube"));
    int32 Count=0;
    for (const auto& Batch : Blocks)
    {
        auto* Pieces=NewObject<UInstancedStaticMeshComponent>(Hall);
        Pieces->SetupAttachment(Hall->GetRootComponent());
        Pieces->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Pieces->SetGenerateOverlapEvents(false);
        Pieces->SetCanEverAffectNavigation(false);
        Pieces->SetStaticMesh(Cube);
        const FString Path=FString(TEXT("/Game/Fuga/Art/Palette/M_"))+Batch.Key;
        Pieces->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*Path));
        Pieces->AddInstances(Batch.Value,false,false,false);
        Pieces->RegisterComponent();
        Count+=Pieces->GetInstanceCount();
    }
    UE_LOG(LogTemp,Display,TEXT("FUGA_PAVILION pieces=%d batches=%d"),Count,Blocks.Num());
}
