#pragma once

#include "CoreMinimal.h"

enum class EFugaSetting : uint8
{
    Motion, Fov, Sensitivity, Confirmation, Volume, Controls, Return, ExitMenu, Count
};

namespace FugaSettings
{
    inline constexpr TCHAR Section[]=TEXT("Fuga.MatchSettings");
    inline constexpr TCHAR Motion[]=TEXT("ReducedMotion");
    inline constexpr TCHAR Fov[]=TEXT("FieldOfView");
    inline constexpr TCHAR Sensitivity[]=TEXT("MouseSensitivity");
    inline constexpr TCHAR Confirmation[]=TEXT("ConfirmationSound");
    inline constexpr TCHAR Volume[]=TEXT("MasterVolume");
    inline constexpr int32 Count=int32(EFugaSetting::Count);

    struct FLayout
    {
        static constexpr float Width=696.f,Height=550.f;
        static constexpr float RowLeft=28.f,RowWidth=640.f,FirstRow=122.f,RowStep=61.f,RowHeight=53.f;
        static constexpr float Minus=459.f,Plus=605.f,ButtonWidth=43.f;
        static constexpr float ActionsTop=438.f,ActionHeight=51.f,ActionWidth=204.f,ActionGap=14.f;
        float Scale;
        float X,Y;

        FLayout(float W,float H) :
            Scale(FMath::Min(W/1152.f,H/684.f)),
            X((W/Scale-Width)*.5f),
            Y((H/Scale-Height)*.5f)
        {}

        static float RowTop(int32 Row) { return FirstRow+RowStep*Row; }
        static float ActionLeft(int32 Slot) { return RowLeft+Slot*(ActionWidth+ActionGap); }
        static bool IsToggle(EFugaSetting Setting)
        {
            return Setting==EFugaSetting::Motion || Setting==EFugaSetting::Confirmation;
        }

        int32 HitRow(float MouseX,float MouseY) const
        {
            if (MouseX<RowLeft || MouseX>=RowLeft+RowWidth) return INDEX_NONE;
            if (MouseY>=ActionsTop && MouseY<ActionsTop+ActionHeight)
            {
                if (MouseX<ActionLeft(0)+ActionWidth) return int32(EFugaSetting::Controls);
                if (MouseX>=ActionLeft(1) && MouseX<ActionLeft(1)+ActionWidth) return int32(EFugaSetting::Return);
                if (MouseX>=ActionLeft(2)) return int32(EFugaSetting::ExitMenu);
            }
            for (int32 Row=0;Row<int32(EFugaSetting::Controls);++Row)
            {
                const float Top=RowTop(Row);
                if (MouseY>=Top && MouseY<Top+RowHeight) return Row;
            }
            return INDEX_NONE;
        }
    };
}
