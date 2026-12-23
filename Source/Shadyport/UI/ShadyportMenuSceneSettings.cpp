#include "ShadyportMenuScene.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

// The electrical panel of the SETTINGS page on the wall over the map: the shot, its door and its face. The page itself is
// ShadyportSettingsWall. Tests/settings_page.py compares these measures with Assets/Interface/Menu/Basement/Settings/pose.json.
namespace MenuSettings
{
    using namespace ShadyportSettingsWall;

    // Same place as MenuScene::Origin.
    const FVector Base(0,60000,0);
    // Middle of the plate, 9.5 cm in front of the wall. One unit of the page is half a millimetre.
    const FVector Panel(400.5,-121,163),Hinge(-3.1,40.2,0),Latch(0,77,0);
    constexpr double Unit=.05,MidX=960,MidY=550,FaceOut=1.5;
    // Where the camera stops and the points of the page that it looks at and keeps sharp.
    const FVector Stand(260.5,-137.7,167.2);
    const FVector2D Centre(972,548),Sharp(900,550);
    // Lenses of the shot in millimetres: the angle is that of a 36 mm picture.
    constexpr double Lens=38.6,Fstop=9;
    // The meshes come from Blender: their X is right and their Y is away.
    const FQuat Mesh(FVector::ZAxisVector,UE_DOUBLE_HALF_PI);

    FVector Place(FVector2D P) { return Panel+FVector(-FaceOut*Unit,(P.X-MidX)*Unit,(MidY-P.Y)*Unit); }
    double Soft(double T) { return FMath::SmoothStep(0.,1.,T); }
}

void AShadyportMenuScene::FindSettings(AActor& Item,UStaticMeshComponent& Part)
{
    if (Item.ActorHasTag(TEXT("SettingsLid"))) SettingsLid=&Part;
    else if (Item.ActorHasTag(TEXT("SettingsLatch"))) SettingsLatch=&Part;
    else if (Item.ActorHasTag(TEXT("SettingsPage"))) SettingsFace=Part.CreateDynamicMaterialInstance(0);
}

void AShadyportMenuScene::SettingsPaper(UTexture* Picture)
{
    if (!SettingsFace || SettingsWritten==Picture) return;
    SettingsWritten=Picture;
    if (Picture) SettingsFace->SetTextureParameterValue(TEXT("Page"),Picture);
    else SettingsFace->ClearParameterValues();
}

// One shot: the camera leaves at once, swings to the right of the panel after passing the character and meets the open door.
void AShadyportMenuScene::FilmSettings(FVector& Eye,FVector& Target,double& Roll,double& Angle) const
{
    using namespace MenuSettings;
    const double T=Settings.At;
    if (T<=0) return;
    const double Way=Bell(1.1,2.3,T),From=FMath::Max(150.,Panel.X-Eye.X),To=Panel.X-Stand.X;
    // The distance shrinks by the same share all the time, so the panel grows evenly.
    const double Left=From*FMath::Pow(To/From,Way),Along=(From-Left)/(From-To);
    const double Arc=FMath::Sin(UE_DOUBLE_PI*FMath::Pow(Way,1.8));
    const FVector Ahead=(Target-Eye).GetSafeNormal();
    FVector At=FMath::Lerp(Eye,Stand,Along);
    At.X=Panel.X-Left;
    At+=FVector(0,45,-10)*Arc;
    const FVector Aim=Place(Centre);
    Target=FMath::Lerp(At+Ahead*FMath::Max(40.,FVector::Dist(At,Aim)),Aim,Soft(Way/.62));
    Eye=At;
    Roll=FMath::RadiansToDegrees(.05)*Arc*(1-T);
    const double Start=18/FMath::Tan(FMath::DegreesToRadians(Angle*.5));
    Angle=FMath::RadiansToDegrees(2*FMath::Atan(18/(FMath::Lerp(Start,Lens,Way)+5*Arc)));
}

void AShadyportMenuScene::FocusSettings(const FVector& Eye,FPostProcessSettings& Picture) const
{
    if (Settings.At<=0) return;
    const double Way=MenuSettings::Bell(1.1,2.3,Settings.At);
    Picture.DepthOfFieldFocalDistance=FMath::Lerp(double(Picture.DepthOfFieldFocalDistance),FVector::Dist(Eye,MenuSettings::Place(MenuSettings::Sharp)),FMath::Min(1.,Way*1.5));
    Picture.DepthOfFieldFstop=Picture.DepthOfFieldFstop*FMath::Pow(MenuSettings::Fstop/1.6,Way);
}

// Door, latch and the light of the face. Nothing is touched while the camera is with the character.
void AShadyportMenuScene::MoveSettings()
{
    using namespace MenuSettings;
    const bool bRests=Settings.At<=0;
    if ((bRests && bSettingsRests) || !SettingsLid.IsValid() || !SettingsLatch.IsValid()) return;
    bSettingsRests=bRests;
    const double T=Settings.At;
    const FTransform Wall(Base+Panel),Turned(Mesh);
    // Shut, the door lies half a turn from the way it was modelled.
    const FTransform Door=FTransform(FRotator(0,180-DoorAngle((T-DoorAt)/(1-DoorAt)),0),Hinge)*Wall;
    SettingsLid->SetWorldTransform(Turned*Door);
    const double Turn=UE_DOUBLE_HALF_PI*Soft((T-.32)/.12);
    SettingsLatch->SetWorldTransform(Turned*FTransform(FQuat(FVector::XAxisVector,Turn),Latch)*Door);
    if (SettingsFace) SettingsFace->SetScalarParameterValue(TEXT("Light"),.04f+.96f*ShadyportWorldMap::Strike(Settings.Power));
}

bool AShadyportMenuScene::OnPanel(FVector2D At,FVector2D& Unit) const
{
    using namespace MenuSettings;
    if (!bShown || !Camera) return false;
    const FVector Eye=Camera->GetActorLocation()-Base;
    const FVector Way=Camera->GetActorRotation().RotateVector(FVector(1,(At.X-640)/640*Slope,(360-At.Y)/640*Slope));
    if (Way.X<.01) return false;
    const FVector On=Eye+Way*((Panel.X-FaceOut*MenuSettings::Unit-Eye.X)/Way.X)-Panel;
    Unit=FVector2D(MidX+On.Y/MenuSettings::Unit,MidY-On.Z/MenuSettings::Unit);
    return true;
}

bool AShadyportMenuScene::FromPanel(FVector2D Unit,FVector2D& At) const { return Project(MenuSettings::Place(Unit),At); }
