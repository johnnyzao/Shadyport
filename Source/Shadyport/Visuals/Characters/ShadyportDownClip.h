#pragma once
#include "CoreMinimal.h"

class USkeletalMesh;
struct FReferenceSkeleton;

// The approved Caído study (Cotovelos), recorded by Tools/Atelier/BakeCaido.cjs into
// Content/Shadyport/Motion/Caido/*.bin at 60 Hz and played at the study's own speed.
// The two-body actions carry the patient (Caido) and the helper (Ajuda); the helper is recorded in
// its own frame and stands at HelperPlace from the patient, as in the study.
namespace ShadyportDownClip
{
    enum class EClip : uint8
    {
        Queda, Caido, Frente, Tras, Esquerda, Direita, Seringa, Erguer,
        ReviverCaido, ReviverAjuda, LevantarCaido, LevantarAjuda, SeringaGASP, Num
    };

    EClip SyringeClip();
    FTransform SyringeGrip(float Phase);

    // Crawl stride of the study: one cycle carries the body this far (cm).
    constexpr double CrawlStride=58.;
    // The helper's place in the patient's body frame (+Y front, +X left, cm) and its yaw (degrees).
    inline const FVector HelperPlace(-66.,-8.,0.);
    constexpr double HelperYaw=-90.;

    // Length of a clip in seconds, 0 when it is missing or invalid.
    double Seconds(EClip Clip);

    // A pose being mixed: local bone transforms of one mesh and the study's contact heights.
    struct FMix
    {
        TArray<FTransform,TInlineAllocator<160>> Local;
        double Contacts[6]={};
        bool bValid=false;
    };

    // Samples Clip at Time into Out (Time wraps when bLoop, otherwise clamps).
    bool Sample(const USkeletalMesh& Mesh,EClip Clip,double Time,bool bLoop,FMix& Out);
    // Moves A towards B by Alpha in local space (rotations slerped, translations lerped).
    void Mix(FMix& A,const FMix& B,double Alpha);
    // Builds the component pose of Mix, plants the study's floor contacts on this body and blends
    // it over Pose by Weight. Place carries the clip's body frame into the component (the body's turn,
    // or the helper's spot beside the patient).
    bool Apply(const USkeletalMesh& Mesh,const FMix& Mix,TArrayView<FTransform> Pose,double Weight,const FTransform& Place=FTransform::Identity);
}
