#include "Bancada.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Caldeira, "Caldeira");
ABancadaMode::ABancadaMode(){ HUDClass=ABancada::StaticClass(); DefaultPawnClass=nullptr; }

namespace {
using V=FVector;
using R=FRotator;
using Mesh=UStaticMeshComponent;
const TCHAR* IDs[]={TEXT("Nevoa"),TEXT("Sismo"),TEXT("Lume"),TEXT("Breu"),TEXT("Farol"),TEXT("Alga"),TEXT("Eco")};
const TCHAR* Labels[]={TEXT("NÉVOA   /   Fumo"),TEXT("SISMO   /   HE"),TEXT("LUME   /   Flashbang"),TEXT("BREU   /   Molotov"),TEXT("FAROL   /   Sinalizador"),TEXT("ALGA   /   Gás"),TEXT("ECO   /   Isco sonoro")};
const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
const V View=V(1,1,-1).GetSafeNormal();
FLinearColor Hex(const TCHAR* C){return FLinearColor::FromSRGBColor(FColor::FromHex(C));}
template<class T> T* Resource(FString Name){
    return LoadObject<T>(nullptr,*(FString(TEXT("/Game/Caldeira/"))+Name));
}
}

Mesh* ABancada::Shape(const TCHAR* Type,V P,V Size,const TCHAR* Color,float Yaw)
{
    auto* C=NewObject<Mesh>(Stage);
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Engine/BasicShapes/"))+Type)));
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetWorldLocation(P);
    C->SetWorldRotation(R(0,Yaw,0));
    C->SetWorldScale3D(Size/100.);
    if(Color){
        auto* M=C->CreateDynamicMaterialInstance(0,Resource<UMaterialInterface>(TEXT("M_Barro")));
        M->SetVectorParameterValue(TEXT("Tint"),Hex(Color));
    }
    C->RegisterComponent();
    return C;
}

void ABancada::Dock()
{
    auto Box=[&](V P,V S,const TCHAR* C,float Angle=0.){return Shape(TEXT("Cube"),P,S,C,Angle);};
    auto Drum=[&](V P,V S,const TCHAR* C){return Shape(TEXT("Cylinder"),P,S,C);};
    const auto Ivory=TEXT("f1debb"),Blue=TEXT("224656"),Dark=TEXT("172f37"),Orange=TEXT("d4532f");
    FRandomStream Random(92);
    Box(V(0,0,-94),V(3600,3400,10),TEXT("1a8187"));
    for(int i=0;i<130;++i) Box(V(Random.FRandRange(-900,900),Random.FRandRange(-900,900),-88),V(Random.FRandRange(13,86),4,2),i%4?TEXT("259599"):TEXT("82c8bc"));
    Box(V(-80,-80,-46),V(1080,1080,78),Blue);
    const TCHAR* Pavement[]={TEXT("afaa96"),TEXT("b7b09e"),TEXT("b6ae98"),TEXT("b3ad99")};
    for(int i=-6;i<5;i++)for(int j=-6;j<5;j++)
        Box(V(i*96+24,j*96+24,-4),V(95.2f,95.2f,8),Pavement[Random.RandRange(0,3)]);
    for(int s=0;s<2;s++){
        auto Swap=[&](V P){return s?V(P.Y,P.X,P.Z):P;};
        Box(Swap(V(441,-59,1)),Swap(V(24,1040,4)),Ivory);
        Box(Swap(V(416,-59,.4f)),Swap(V(4,1040,1)),Ivory);
        for(int i=-5;i<5;i++){
            Box(Swap(V(445,i*101,3)),Swap(V(16,54,1)),Orange);
            Box(Swap(V(456,i*101,-42)),Swap(V(13,29,76)),Dark);
        }
        for(int i=-1;i<=1;i++){
            V P=Swap(V(397,i*300,0));
            Drum(P+V(0,0,4),V(41,41,9),Dark);
            Drum(P+V(0,0,26),V(25,25,42),Blue);
            Drum(P+V(0,0,30),V(26,26,10),Ivory);
            Drum(P+V(0,0,47),V(35,35,10),Dark);
        }
        for(int i=-5;i<=5;i++)
            Box(Swap(V(0,i*54,.6f)),Swap(V(3,26,1)),Ivory);
    }
    for(int i=0;i<96;i++){
        float a=i*PI/48;
        V P(cos(a),sin(a),0);
        Box(P*213.+V(0,0,1.1f),V(4,13.97f,1),Ivory,a*180/PI);
        if(i%3==0)Box(P*231.+V(0,0,1.1f),V(i%12?10:21,4,1),Blue,a*180/PI);
        if(i%2==0)Box(P*73.+V(0,0,1.1f),V(6,9,1),Orange,a*180/PI);
    }
    auto Crate=[&](V P,const TCHAR* Paint){
        Box(P+V(0,0,42),V(104,89,82),Paint);
        for(int s:{-1,1}) {
            Box(P+V(41*s,0,42),V(7,92,86),Ivory);
            Box(P+V(0,35*s,42),V(107,7,86),Ivory);
        }
        Box(P+V(-53,0,46),V(2,31,16),Ivory);
        Box(P+V(0,-46,46),V(31,2,16),Ivory);
    };
    Crate(V(-258,336,0),Blue); Crate(V(-146,336,0),Orange);
    Crate(V(-207,336,86),TEXT("287978")); Crate(V(315,-185,0),Blue);
    Crate(V(315,-286,0),TEXT("287978"));
    for(V P:{V(252,294,0),V(251,352,0),V(-315,212,0),V(-364,187,0)}){
        Drum(P+V(0,0,42),V(53,53,84),Orange);
        for(int i:{4,29,54,81})Drum(P+V(0,0,i),V(55,55,5),i==29||i==54?Ivory:Dark);
        Drum(P+V(11,4,84),V(10,10,3),Dark);
    }
    // A survey marker behind the cloud makes a temporary clearing measurable.
    Drum(V(50,50,36),V(8,8,72),Dark);
    Drum(V(50,50,4),V(50,50,7),Blue);
    for(int i=0;i<4;i++){
        auto* Disc=Drum(V(50-i,50-i,80),V(64-15*i,64-15*i,4),i%2?Ivory:Orange);
        Disc->SetWorldRotation(R(90,45,0));
    }
}

void ABancada::BeginPlay()
{
    Super::BeginPlay();
    SetActorHiddenInGame(false);
    FParse::Value(FCommandLine::Get(),TEXT("OutDir="),Folder);
    FParse::Value(FCommandLine::Get(),TEXT("Study="),Study);
    FParse::Value(FCommandLine::Get(),TEXT("First="),Choice);
    FParse::Value(FCommandLine::Get(),TEXT("Last="),Last);
    Choice=FMath::Clamp(Choice,0,8);
    Capture=!Folder.IsEmpty();
    Field=Study!=TEXT("Orbit");
    auto* World=GetWorld();
    Stage=World->SpawnActor<AActor>();
    Cam=World->SpawnActor<ACameraActor>();
    auto* Lens=Cam->GetCameraComponent();
    Lens->SetConstraintAspectRatio(false);
    Lens->SetProjectionMode(ECameraProjectionMode::Orthographic);
    Lens->SetAutoCalculateOrthoPlanes(false);
    Lens->SetOrthoNearClipPlane(1); Lens->SetOrthoFarClipPlane(5000);
    Lens->SetOrthoWidth(Field?1110:275);
    Cam->SetActorLocationAndRotation(Field?V(0,0,79)-View*1600:V(-890,0,0),Field?View.Rotation():R::ZeroRotator);
    PlayerOwner->bAutoManageActiveCameraTarget=false;
    PlayerOwner->SetViewTarget(Cam);
    auto Sun=[&](R Aim,float Power,FLinearColor Color,bool Shadow){
        auto* A=World->SpawnActor<ADirectionalLight>();
        auto* L=CastChecked<UDirectionalLightComponent>(A->GetLightComponent());
        L->SetMobility(EComponentMobility::Movable);
        A->SetActorRotation(Aim);
        L->SetIntensity(Power);
        L->SetLightColor(Color);
        L->SetCastShadows(Shadow);
        L->SetLightSourceAngle(4);
    };
    Sun(R(-51,Field?82:36,0),Field?3.9f:4.7f,FLinearColor(1,.92f,.79f),true);
    Sun(R(-24,-62,0),1.85f,FLinearColor(.68f,.87f,1),false);
    Sun(R(-32,177,0),3.7f,FLinearColor(.91f,1,1),false);
    if(Field){
        Dock();
        Shell=Shape(TEXT("Cube"),V(0,0,190),V(710,710,386),nullptr);
        Shell->SetCastShadow(false);
        FX=Shell->CreateDynamicMaterialInstance(0,Resource<UMaterialInterface>(TEXT("M_Mare")));
        Pulse=NewObject<UPointLightComponent>(Stage);
        Pulse->SetMobility(EComponentMobility::Movable);
        Pulse->SetWorldLocation(V(-41,-37,104));
        Pulse->SetAttenuationRadius(504);
        Pulse->SetCastShadows(false);
        Pulse->SetIntensity(0);
        Pulse->RegisterComponent();
        for(int i=0;i<58;++i){
            auto* Bit=Shape(TEXT("Cube"),V::ZeroVector,V(3),nullptr);
            Bit->SetCastShadow(false);
            auto* Mat=Bit->CreateDynamicMaterialInstance(0,Resource<UMaterialInterface>(TEXT("M_Brilho")));
            Mat->SetVectorParameterValue(TEXT("Tint"),i%3?FLinearColor(6,1.72f,.23f):FLinearColor(7,5,2));
            Bits.Add(Bit);
        }
    }
    Model=Shape(TEXT("Cube"),V::ZeroVector,V(100),nullptr);
    Select(Choice);
    if(Capture){
        UGameViewportClient::OnScreenshotCaptured().AddUObject(this,&ABancada::Receive);
        GEngine->bEnableOnScreenDebugMessages=false;
    }
    UE_LOG(LogTemp,Display,TEXT("CALDEIRA_READY %s"),*Study);
}
void ABancada::Sound(const TCHAR* Id)
{
    if(Capture||Muted)return;
    if(auto* Wave=Resource<USoundWave>(FString(TEXT("S_"))+Id)){
        Voices.RemoveAll([](UAudioComponent* C){return !IsValid(C)||!C->IsPlaying();});
        Voices.Add(UGameplayStatics::SpawnSound2D(this,Wave,.66f));
    }
}

void ABancada::Select(int Item)
{
    for(auto& Voice:Voices) if(IsValid(Voice))Voice->Stop();
    Voices.Reset();
    Age=-.6f; Shot=Blast=-10; Offset=0; Played=Paused=false;
    Choice=Item;
    int Id=Choice>6?0:Choice;
    auto* Prop=Resource<UStaticMesh>(IDs[Id]);
    checkf(Prop,TEXT("Importar primeiro: %s"),IDs[Id]);
    Model->SetStaticMesh(Prop);
    auto E=Prop->GetBounds().BoxExtent;
    Scale=(Field?15.:105.)/E.GetMax();
    Model->SetWorldScale3D(V(Scale));
    if(Field)Sound(TEXT("Voo"));
    Update();
}

void ABancada::Update()
{
    if(!Field){
        float Pitch=Frame==49?90:Frame==48?0:14;
        float Yaw=Frame>=48?0:(Frame-3)*7.5f+111;
        Model->SetWorldRotation(R(Pitch,Yaw,0));
        return;
    }
    int Id=Choice>6?0:Choice;
    float T=FMath::Max(0.f,Age);
    if(Age>=0&&!Played){Sound(IDs[Id]);Played=true;}
    float U=FMath::Clamp((Age+.6f)/.6f,0.f,1.f);
    float Z=U<.55f?190*4*(U/.55f)*(1-U/.55f):U<.8f?36*4*((U-.55f)/.25f)*(1-(U-.55f)/.25f):8*4*((U-.8f)/.2f)*(1-(U-.8f)/.2f);
    float H=Scale*Model->GetStaticMesh()->GetBounds().BoxExtent.Z;
    Model->SetWorldLocationAndRotation(V(138*(U-1),604*(U-1),H+Z+2),R(360*U,405*U,0));
    Model->SetVisibility(Age<0||Id==0||Id>=4);
    Shell->SetVisibility(Age>=0);
    FX->SetScalarParameterValue(TEXT("Kind"),Id);
    FX->SetScalarParameterValue(TEXT("Age"),T);
    FX->SetScalarParameterValue(TEXT("Shot"),Shot);
    FX->SetScalarParameterValue(TEXT("Blast"),Blast);
    FX->SetScalarParameterValue(TEXT("Offset"),Offset);
    float B=Id==1?Age:Blast;
    float Intensity=B>=0?8500*exp(-6*B):0;
    if(Id==2)Intensity=7400*exp(-5*T);
    if(Id==3||Id==4)Intensity=(Id==3?1760:1100)*(1+.17f*sin(37*T))*FMath::Clamp(5.35f-T,0.f,1.f);
    if(Id==6)Intensity=1350*exp(-5*FMath::Fmod(T,.89f)) * FMath::Clamp(5.35f-T,0.f,1.f);
    Pulse->SetLightColor(Id==6?FLinearColor(.54f,.18f,1):Id==2?FLinearColor(1,.86f,.54f):FLinearColor(1,Id==4?.035f:.22f,.017f));
    Pulse->SetIntensity(Age<0?0:Intensity);
    FRandomStream Seed(878);
    for(int i=0;i<Bits.Num();i++){
        auto* Part=Bits[i].Get();
        float A=Seed.FRandRange(0,6.283f),Speed=Seed.FRandRange(80,453);
        V Axis(cos(A),sin(A),0);
        V P(0), S(1), D(1,0,0);
        bool Alive=false;
        if(B>=0&&B<1.6f){
            float Rise=Seed.FRandRange(120,590);
            P=Axis*Speed*B+V(-32,-32,37+Rise*B-599*B*B);
            D=Axis*Speed+V(0,0,Rise-1198*B);
            S=V(2+16*exp(-3*B),2,2);
            Alive=P.Z>1;
        }else if(Age>=0&&(Id==3||Id==4)){
            float W=FMath::Fmod(T*Seed.FRandRange(.65f,1.15f)+Seed.FRand(),1.f);
            P=Axis*(Id==4?W*58:Speed*.31f)+V(24*W,0,9+W*Speed*.58f);
            D=V(.25f,0,1); S=V(4,1.6f,1.6f)*(1-W*.8f);
            Alive=Age<4.96f&&W<FMath::Clamp(T*3,0.f,1.f);
        }else if(Shot>=0&&Shot<.126f&&i==0){
            P=V(0,0,102+Offset*100)+V(-1,1,0)*(Shot*5200-320);
            D=V(-1,1,0); S=V(214,2,2); Alive=true;
        }
        Part->SetVisibility(Alive);
        if(Alive){Part->SetWorldLocationAndRotation(P,D.Rotation());Part->SetWorldScale3D(S/100);}
    }
}

void ABancada::Receive(int32 W,int32 H,const TArray<FColor>& Pixels)
{
    if(!Waiting)return;
    TArray64<uint8> Bytes;
    FImageUtils::PNGCompressImageArray(W,H,Pixels,Bytes);
    FString File=Folder/FString::Printf(TEXT("%s_%d_%03d.png"),*Study,Choice,Frame);
    check(FFileHelper::SaveArrayToFile(Bytes,*File));
    Waiting=false;
    int Count=Field?144:50;
    if(Study==TEXT("Check"))Count=5;
    if(++Frame==Count){
        UE_LOG(LogTemp,Display,TEXT("CALDEIRA_SAVED %d (%dx%d)"),Choice,W,H);
        Frame=0;
        if(Choice>=Last){FPlatformMisc::RequestExit(false);Waiting=true;return;}
        Select(Choice+1);
        Warm=4;
    }
    Hold=0;
}

void ABancada::DrawHUD()
{
    if(PlayerOwner->GetViewTarget()!=Cam)PlayerOwner->SetViewTarget(Cam);
    if(Capture){
        if(Waiting)return;
        if(Warm>0){
            if(Warm==5)UE_LOG(LogTemp,Display,TEXT("CALDEIRA_VIEW %s %s"),*PlayerOwner->PlayerCameraManager->GetCameraLocation().ToString(),*PlayerOwner->PlayerCameraManager->GetCameraRotation().ToString());
            --Warm;return;
        }
        if(!Hold){
            Age=Frame/24.f-.6f;
            if(Study==TEXT("Check"))Age=1.28f+Frame*.05f;
            Shot=Choice==7?Age-1.09f:-10;
            Blast=Choice==8?Age-1.09f:-10;
            Update(); Hold=1;return;
        }
        Waiting=true;
        FScreenshotRequest::RequestScreenshot(false);
        return;
    }
    auto Key=[&](FKey K){return PlayerOwner->WasInputKeyJustPressed(K);};
    for(int i=0;i<7;i++)if(Key(Keys[i]))Select(i);
    if(Key(EKeys::R))Select(Choice);
    if(Key(EKeys::M)){
        Muted=!Muted;
        if(Muted)for(auto& C:Voices)if(IsValid(C))C->Stop();
    }
    if(Key(EKeys::SpaceBar)){
        Paused=!Paused;
        for(auto& C:Voices)if(IsValid(C))C->SetPaused(Paused);
    }
    if(Key(EKeys::Escape))PlayerOwner->ConsoleCommand(TEXT("quit"));
    if(!Paused){
        float Dt=FMath::Min(.08f,GetWorld()->GetDeltaSeconds());
        Age+=Dt; Shot+=Dt; Blast+=Dt;
        if(Choice==0&&(Key(EKeys::T)||Key(EKeys::H))){
            if(Age<.8f||Age>3.7f){if(!Played||Age>3.7f)Sound(TEXT("Nevoa"));Age=1;Shot=Blast=-10;Played=true;}
            if(Key(EKeys::T)){Shot=0;Offset=FMath::FRandRange(-.35f,.48f);Sound(TEXT("Corte"));}
            if(Key(EKeys::H)){Blast=0;Sound(TEXT("Sismo"));}
        }
        Update();
    }
    if(Study==TEXT("PlayTest")){
        // Drive the local player's normal key path, then check the next frame.
        static const FKey Scenario[]={EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,
            EKeys::One,EKeys::T,EKeys::H,EKeys::SpaceBar,EKeys::SpaceBar,EKeys::M,EKeys::R,EKeys::M};
        int Step=Frame/4-5;
        if(Step>=0 && Step<int32(UE_ARRAY_COUNT(Scenario))){
            if(Frame%4==0){
                for(auto Event : {IE_Pressed,IE_Released})
                    PlayerOwner->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
                       FInputDeviceId::CreateFromInternalId(0),Scenario[Step],Event,Event==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
            }
            if(Frame%4==2){
                bool Ok=Step<7?Choice==(Step+1)%7:Step==7?Shot>=0&&Shot<.4f:
                   Step==8?Blast>=0&&Blast<.4f:Step==9?Paused:Step==10?!Paused:
                   Step==11?Muted:Step==12?Age<0&&Blast<0&&Shot<0:!Muted;
                if(!Ok){UE_LOG(LogTemp,Error,TEXT("CALDEIRA_KEY_FAIL %d"),Step);FPlatformMisc::RequestExit(false);}
                else UE_LOG(LogTemp,Display,TEXT("CALDEIRA_KEY_OK %d"),Step);
            }
        }
        if(Step==int32(UE_ARRAY_COUNT(Scenario)))FPlatformMisc::RequestExit(false);
        Frame++;
    }
    float W=Canvas->SizeX,H=Canvas->SizeY;
    float K=FMath::Clamp(W/1152.f,.68f,1.8f);
    FLinearColor Ink(.014f,.028f,.034f,.92f);
    DrawRect(Ink,0,0,W,54*K);
    DrawText(FString(TEXT("Shadyport    /    CALDEIRA     +     "))+Labels[Choice],FLinearColor::White,23*K,16*K,GEngine->GetLargeFont(),.95f*K);
    DrawText(Muted?TEXT("SEM SOM"):Paused?TEXT("EM PAUSA"):TEXT("ENSAIO"),FLinearColor(1,.54f,.23f),W-126*K,17*K,GEngine->GetMediumFont(),K);
    DrawRect(Ink,0,H-53*K,W,53*K);
    DrawText(TEXT("1 Fumo     2 HE     3 Flash     4 Molotov     5 Sinal     6 Gás     7 Isco      /     R Repetir    Espaço Pausa    M Som    Esc Sair"),FLinearColor::White,20*K,H-36*K,GEngine->GetMediumFont(),K);
    if(Choice==0)DrawText(TEXT("T  Corte no fumo      H  Explosão"),FLinearColor::White,24*K,68*K,GEngine->GetMediumFont(),1.15f*K);
}
