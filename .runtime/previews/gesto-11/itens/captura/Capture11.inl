#include "Misc/FileHelper.h"
#include "Engine/StaticMesh.h"
#include "AnimationRuntime.h"
static FString Vec11(const FVector& V){return FString::Printf(TEXT("%.5f,%.5f,%.5f"),V.X,V.Y,V.Z);}
static FString Quat11(FQuat Q){Q.Normalize();return FString::Printf(TEXT("%.7f,%.7f,%.7f,%.7f"),Q.X,Q.Y,Q.Z,Q.W);}
static FString Tr11(const FTransform& T){return TEXT("[")+Vec11(T.GetLocation())+TEXT(",")+Quat11(T.GetRotation())+TEXT(",")+Vec11(T.GetScale3D())+TEXT("]");}
static void Capture11(AFugaCharacter& P,UStaticMeshComponent* Item,bool& Aim)
{
    auto* B=CastChecked<UFugaBodyMesh>(P.GetMesh());
    auto* M=P.GetCharacterMovement();
    static int32 Frame=-120,Design=0,Action=0;
    static FString Out;
    const auto& R=B->GetSkeletalMeshAsset()->GetRefSkeleton();
    const auto Bones=[&](bool Bind){
        FString S=TEXT("{");
        for (int32 I=0;I<R.GetNum();++I)
        {
            const FString N=R.GetBoneName(I).ToString();
            if (!(N==TEXT("pelvis")||N.StartsWith(TEXT("spine"))||N.StartsWith(TEXT("neck"))||N.StartsWith(TEXT("clavicle"))||N.StartsWith(TEXT("upperarm"))||N.StartsWith(TEXT("lowerarm"))||N.StartsWith(TEXT("hand_"))||N==TEXT("head")||N.Contains(TEXT("_0")))) continue;
            const auto T=Bind?FAnimationRuntime::GetComponentSpaceTransformRefPose(R,I):B->GetSocketTransform(R.GetBoneName(I),RTS_Component);
            if(S.Len()>1) S+=TEXT(",");
            S+=TEXT("\"")+N+TEXT("\":[")+Quat11(T.GetRotation())+TEXT("]");
        }
        return S+TEXT("}");
    };
    if (Design>=7) return;
    if(Frame==-120) Out=TEXT("{\"fps\":60,\"bind\":")+Bones(true)+TEXT(",\"clips\":{");
    const TCHAR* Names[]={TEXT("rifle"),TEXT("pistol"),TEXT("design2"),TEXT("design3"),TEXT("design4"),TEXT("design5"),TEXT("design6")};
    const TCHAR* Actions[]={TEXT("draw"),TEXT("low"),TEXT("aim"),TEXT("reload"),TEXT("run"),TEXT("jump"),TEXT("sprint")};
    const int32 Warm[]={0,35,55,0,66,0,61};
    const int32 Length[]={Design==1?39:45,30,30,Design==1?63:80,36,136,31};
    if(Frame>=Warm[Action])
    {
        if(Frame==Warm[Action])
        {
            if(!Action) Out+=FString(Design?TEXT(","):TEXT(""))+TEXT("\"")+Names[Design]+TEXT("\":{");
            Out+=FString(Action?TEXT(","):TEXT(""))+TEXT("\"")+Actions[Action]+TEXT("\":[");
        }
        else Out+=TEXT(",");
        const FTransform Object=Item->GetComponentTransform().GetRelativeTransform(B->GetComponentTransform());
        FString Parts=TEXT("{");
        if(Action==3)
        {
            for(USceneComponent* Child:Item->GetAttachChildren())
            {
                const auto* C=Cast<UStaticMeshComponent>(Child);
                if(!C||!C->GetStaticMesh()||C->bHiddenInGame)continue;
                if(Parts.Len()>1)Parts+=TEXT(",");
                Parts+=TEXT("\"")+C->GetStaticMesh()->GetName()+TEXT("_")+FString::FromInt(Item->GetAttachChildren().IndexOfByKey(Child))+TEXT("\":")+Tr11(C->GetRelativeTransform());
            }
        }
        Parts+=TEXT("}");
        Out+=FString::Printf(TEXT("{\"time\":%.6f,\"phase\":%.6f,\"visible\":%s,\"pelvisPos\":[%s],\"bones\":%s,\"item\":%s,\"parts\":%s}"),
            (Frame-Warm[Action])/60.,B->Motion.Seconds(),Item->IsVisible()?TEXT("true"):TEXT("false"),*Vec11(B->GetSocketTransform(TEXT("pelvis"),RTS_Component).GetLocation()),*Bones(false),*Tr11(Object),*Parts);
        if(Frame>=Warm[Action]+Length[Action])
        {
            Out+=TEXT("]");
            UE_LOG(LogTemp,Display,TEXT("CAP11 %d %d %d"),Design,Action,Frame);
            if(++Action==7)
            {
                Out+=TEXT("}");
                Action=0;
                if(++Design==7)
                {
                    Out+=TEXT("}}");
                    FFileHelper::SaveStringToFile(Out,*(FPaths::ProjectDir()/TEXT("poses.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                Frame=-75;
            }
            else Frame=0;
        }
    }
    P.bHolstered=Frame<0;
    P.bCompact=Design==1;
    P.PrimaryDesign=Design==1?0:Design;
    P.Utility=0;
    P.EquipUntil=0;
    P.ReloadUntil=Action==3?P.Clock()+FMath::Max(.0001,(Design==1?1.05:1.32)-Frame/60.):0.;
    Aim=Action==2;
    const double T=Frame/60.;
    const bool Air=Action==5 && T>=.71 && T<.85+6./13.;
    M->SetMovementMode(Air?MOVE_Falling:MOVE_Walking);
    M->Velocity=P.GetActorForwardVector()*(Action==6?860.:Action>=4?560.:0.);
    if(Air)M->Velocity.Z=455.*(1.-2.*(T-.71)/(.14+6./13.));
    ++Frame;
}

