#include "FugaGallery.h"
#if !UE_BUILD_SHIPPING
#include "FugaTrack.h"
#include "FugaCar.h"
#include "FugaContact.h"
#include "FugaMenu.h"
#include "Engine/StaticMesh.h"
#include "Audio.h"
#include "AudioDevice.h"
#include "Misc/FileHelper.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

void AFugaGallery::TrackTest()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaFleetTest")))
    {
        static int32 Model=0, Phase=0;
        static double Begin=0, StartYaw=0;
        static FVector StartPosition;
        if (Model<0 || !Track || !Track->Car.IsValid()) return;
        auto& Test=*Track;
        auto& Car=*Test.Car.Get();
        const double Now=GetWorld()->GetTimeSeconds();
        auto Finish=[](bool Ok)
        {
            UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET_TEST %s model=%d phase=%d"),
                Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Phase);
            Model=-1;
            FPlatformMisc::RequestExit(false);
        };
        auto Input=[&](FKey Key,bool Down)
        {
            InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                Key,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const auto Next=[&](){++Phase;Begin=Now;};
        if (Phase && Now-Begin>8.) return Finish(false);
        switch (Phase)
        {
        case 0:
        {
            if (Model>AFugaCar::LastGarageCar) return Finish(true);
            const FKey Keys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
            Input(Keys[Model],true);
            Input(Keys[Model],false);
            if (FString(Car.FleetName())!=AFugaCar::FleetName(Model)) return Finish(false);
            if (Model==AFugaCar::LastGarageCar)
            {
                Input(EKeys::Six,true);
                Input(EKeys::Six,false);
                if (FString(Car.FleetName())!=AFugaCar::FleetName(Model)) return Finish(false);
            }
            Test.Reset(0);
            if (Model)
            {
                // A transverse ray inside the roof hits the actor. The same ray
                // over the bonnet passes through empty space.
                const FVector At=Car.GetActorLocation();
                FCollisionQueryParams RoofQuery(SCENE_QUERY_STAT(FleetRoof),false,Test.Partner.Get());
                const auto CheckContact=[&](double X,bool Expected)
                {
                    const FVector P=At+FVector(X,0,Car.CollisionExtent().Z-5.);
                    const FVector Start=P-FVector(0,320,0), End=P+FVector(0,320,0);
                    FHitResult Hit;
                    const bool Chassis=GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_WorldDynamic,RoofQuery)
                        && Hit.GetActor()==&Car;
                    FHitResult Panel;
                    uint8 Kind=0;
                    uint64 Anchor=0;
                    FugaContact::Resolve(GetWorld(),Start,End,RoofQuery,Panel,Kind,Anchor);
                    return Chassis==Expected && (Panel.GetActor()==&Car)==Expected;
                };
                const auto StrikePanel=[&](FVector From,FVector To,uint8 Expected)
                {
                    FHitResult Hit;
                    uint8 Kind=0;
                    uint64 Anchor=0;
                    FugaContact::Resolve(GetWorld(),At+From,At+To,RoofQuery,Hit,Kind,Anchor);
                    if (Hit.GetActor()!=&Car || Kind!=Expected)
                    {
                        UE_LOG(LogTemp,Error,TEXT("FUGA_FLEET_TEST miss from=%s hit=%s kind=%d point=%s"),
                            *From.ToString(),*GetNameSafe(Hit.GetActor()),Kind,*(Hit.ImpactPoint-At).ToString());
                        return false;
                    }
                    const int32 Count=Car.Pits.Num();
                    Car.RegisterPulse(Anchor);
                    FVector Point,Normal;
                    bool Glass=false;
                    return Car.Pits.Num()==Count+1 && Car.ReadPit(Car.Pits.Last(),Point,Normal,Glass)
                        && Glass==(Expected==FugaContact::Glass) && Point.Equals(Hit.ImpactPoint,.1);
                };
                const double Heights[]={0.,42.,71.,153.,57.,53.};
                const double Windows[]={0.,-10.,61.,5.,-36.,34.};
                const double X=Windows[Model], Z=Heights[Model];
                const double FrontZ=Model==3 ? 32. : -10.;
                const bool Pane=StrikePanel({X,320,Z},{X,0,Z},FugaContact::Glass);
                const bool Nose=StrikePanel({510,0,FrontZ},{0,0,FrontZ},FugaContact::Metal);
                UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET_TEST panels=%s glass=%d metal=%d marks=%d hp=%d"),
                    Car.FleetName(),int(Pane),int(Nose),Car.Pits.Num(),Car.Integrity);
                if (!Pane || !Nose || Car.Integrity!=98 || !Car.RepairInPlace() || !Car.Pits.IsEmpty())
                    return Finish(false);
                if (!CheckContact(-36.,true) || !CheckContact(Car.CollisionExtent().X*.84,false))
                    return Finish(false);
                // Leave a mark on a moving component until the next reset.
                const double Axle[]={0.,119.,146.3,229.5,157.8,161.};
                // Sample the rubber away from the centre seam of the rim.
                const double Tyre[]={0.,-65.,-63.,-53.,-63.,-68.};
                const double WheelX=Axle[Model]+3.2, WheelZ=Tyre[Model];
                const bool Wheel=StrikePanel({WheelX,320,WheelZ},{WheelX,0,WheelZ},FugaContact::Metal);
                const int32 Part=Wheel ? int32((Car.Pits.Last()>>45)&7) : -1;
                UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET_TEST tyre=%s part=%d hp=%d"),Car.FleetName(),Part,Car.Integrity);
                if (Part<=0 || Car.Integrity!=100) return Finish(false);
            }
            if (Model==2) TrackAction(EKeys::O);
            Input(EKeys::W,true);
            Next();
            break;
        }
        case 1:
            if (Car.Speed<1500.f) break;
            if (Model==2 && Car.OpenAngle<60.f) return Finish(false);
            if (Model)
            {
                FVector Point,Normal;
                bool Glass=false;
                if (Car.Pits.Num()!=1 || !Car.ReadPit(Car.Pits[0],Point,Normal,Glass) || Glass ||
                    FVector::Distance(Point,Car.GetActorLocation())>Car.CollisionExtent().Size()) return Finish(false);
            }
            StartYaw=Car.GetActorRotation().Yaw;
            StartPosition=Car.GetActorLocation();
            Input(EKeys::A,true);
            Input(EKeys::SpaceBar,true);
            Next();
            break;
        case 2:
        {
            if (Now-Begin<.69) break;
            const double Rotation=FMath::Abs(FRotator::NormalizeAxis(Car.GetActorRotation().Yaw-StartYaw));
            const double Distance=FVector::Dist2D(StartPosition,Car.GetActorLocation());
            UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET_TEST drift=%s yaw=%.1f slip=%.1f speed=%.0f distance_cm=%.0f"),
                Car.FleetName(),Rotation,Car.Slip,Car.Speed,Distance);
            if (Car.Slip<26.f || Car.Slip>40.f || Rotation<70. || Car.Speed<1030.f || Distance<700. || Test.Hits)
                return Finish(false);
            Input(EKeys::A,false);
            Input(EKeys::D,true);
            Input(EKeys::SpaceBar,false);
            Next();
            break;
        }
        case 3:
            if (Now-Begin<.15) break;
            Input(EKeys::D,false);
            Next();
            break;
        case 4:
            if (Now-Begin<.50) break;
            if (FMath::Abs(Car.Slip)>3.f || !Car.Running()) return Finish(false);
            Input(EKeys::W,false);
            Input(EKeys::SpaceBar,true);
            Next();
            break;
        case 5:
            if (Car.Speed!=0) break;
            Input(EKeys::SpaceBar,false);
            Test.Reset(2);
            Car.SetActorLocation(FVector(7050.,Test.Lanes[2],73.));
            Car.bOpen=false;
            Car.OpenAngle=0;
            Car.ResetMotion();
            Input(EKeys::W,true);
            Next();
            break;
        case 6:
        {
            if (!Test.Hits) break;
            Input(EKeys::W,false);
            const auto& Hit=Car.Contacts.Last();
            UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET_TEST wall=%s front_cm=%.1f closing=%.0f loss=%d"),
                Car.FleetName(),Hit.LocalPoint.X,Hit.Closing,Hit.Loss);
            if (!Car.HasDentMesh() || Hit.Pair || Hit.LocalPoint.X<Car.CollisionExtent().X-18. || Hit.Closing<700.f || !Hit.Loss)
                return Finish(false);
            Test.Reset(8);
            Input(EKeys::W,true);
            Next();
            break;
        }
        case 7:
            if (!Test.PairHit) break;
            Input(EKeys::W,false);
            if (Car.Contacts.IsEmpty() || Test.Partner->Contacts.IsEmpty() ||
                !Car.Contacts.Last().Pair || !Test.Partner->Contacts.Last().Pair ||
                Car.Contacts.Last().LocalPoint.X<Car.CollisionExtent().X-18.)
                return Finish(false);
            UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET_TEST pair=%s closing=%.0f partner_loss=%d"),
                Car.FleetName(),Car.Contacts.Last().Closing,Test.Partner->Contacts.Last().Loss);
            Next();
            break;
        case 8:
        {
            // Start the measurement on the first braking substep, excluding
            // the frame of input polling latency already exercised in phase 5.
            Test.Reset(4);
            StartPosition=Car.GetActorLocation();
            Car.Speed=1800.f;
            Car.Brake=true;
            for (int32 Frame=0;Frame<360 && Car.Speed!=0;++Frame) Test.Step(1.f/120.f);
            if (Car.Speed!=0) return Finish(false);
            const double Distance=FVector::Dist2D(StartPosition,Car.GetActorLocation());
            const double Expected=1800.*1800./(2.*Car.DriveTune().StopRate(true));
            UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET_TEST braking=%s mass=%.2f cm=%.1f"),
                Car.FleetName(),Car.DriveTune().Mass,Distance);
            if (Test.Hits || FMath::Abs(Distance-Expected)>10.) return Finish(false);
            // Hold the approach speed through the real track sweeps, before
            // the next keyboard poll replaces the fractional throttle.
            for (int32 Trial=0;Trial<2;++Trial)
            {
                const bool Pair=Trial==1;
                Test.Reset(Pair ? 8 : 2);
                if (!Pair) Car.SetActorLocation(FVector(7050.,Test.Lanes[2],73.));
                Car.Speed=1800.f;
                Car.Gas=Car.Speed/Car.DriveTune().ForwardSpeed;
                for (int32 Frame=0;Frame<240 && !Test.Hits;++Frame) Test.Step(1.f/120.f);
                if (!Test.Hits || Car.Contacts.IsEmpty()) return Finish(false);
                const auto& Hit=Car.Contacts.Last();
                UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET_TEST comparison=%s pair=%d closing=%.1f loss=%d"),
                    Car.FleetName(),int(Pair),Hit.Closing,Hit.Loss);
                if (Hit.Pair!=Pair || FMath::Abs(Hit.Closing-1800.f)>1.f ||
                    Hit.Loss!=FugaDriving::CrashCost(1800.f,Pair,Car.DriveTune().Mass)) return Finish(false);
            }
            if (Test.Partner->Contacts.IsEmpty() ||
                Test.Partner->Contacts.Last().Loss!=FugaDriving::CrashCost(1800.f,true)) return Finish(false);
            Test.Reset(0);
            ++Model;
            Phase=0;
        }
            break;
        }
        return;
    }

    static int32 Step=0;
    static double Start=0;
    static FVector Hold;
    static FVector WallStart;
    static bool Captured=false;
    static double ImpactAt=-1,PausedAt=-1;
    static FString AudioFolder;
    static TWeakObjectPtr<const UStaticMesh> PrevMesh;
    static uint32 PreviousDent=0;
    static FVector ParkedGT;
    static int32 Strike=0;
    static bool Repositioned=false;
    static int32 SampleFrames=0;
    static double SimSeconds=0,RunBegan=0;
    const double Now=GetWorld()->GetTimeSeconds();
    auto Finish=[&](bool Ok)
    {
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST %s step=%d"),Ok?TEXT("PASS"):TEXT("FAIL"),Step);
        Step=-1;
        FPlatformMisc::RequestExit(false);
    };
    if (Step<0) return;
    if (Now-Start>10) return Finish(false);
    auto Next=[&](){++Step;Start=Now;};
    auto Capture=[](const TCHAR* Name)
    {
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder))
            FScreenshotRequest::RequestScreenshot(Folder/Name,true,false);
    };
    auto Input=[&](FKey Key,bool Down)
    {
        InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Tap=[&](FKey Key)
    {
        if (bShowMouseCursor)
        {
            FKeyEvent E(Key,FModifierKeysState(),0,false,0,0);
            FSlateApplication::Get().ProcessKeyDownEvent(E);
            FSlateApplication::Get().ProcessKeyUpEvent(E);
        }
        else { Input(Key,true); Input(Key,false); }
    };
    if (View==EGalleryView::Menu)
    {
        if (Now<1.3) return;
        if (Step==9) return Finish(true);
        if (Step!=0) return;
        Capture(TEXT("menu.png"));
        for(int32 I=0;I<FugaMenu::Track;++I) Tap(EKeys::Down);
        if (MenuRow!=FugaMenu::Track) return Finish(false);
        Tap(EKeys::Enter);
        Next();
        Start=0;
        return;
    }
    if (View!=EGalleryView::Track || !Track || !Track->Car.IsValid()) return Finish(false);
    auto& T=*Track;
    if (!T.Partner.IsValid()) return Finish(false);
    if (Step>1) { ++SampleFrames; SimSeconds+=GetWorld()->GetDeltaSeconds(); }
    const auto Pos=T.Car->GetActorLocation();
    const double Age=Now-Start;
    switch(Step)
    {
    case 1:
        if (Age<1.6) return;
        if (T.Lane!=8 || !T.PairView || T.Velocity || GetNetMode()!=NM_Standalone) return Finish(false);
        Capture(TEXT("start.png"));
        if (FParse::Param(FCommandLine::Get(),TEXT("AudioMixer")) &&
            FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),AudioFolder))
        {
            auto Device=GetWorld()->GetAudioDevice();
            if (!Device.IsValid()) return Finish(false);
            Device->StartRecording(nullptr,105.f);
        }
        RunBegan=FPlatformTime::Seconds();
        Hold=Pos;
        ParkedGT=T.Partner->GetActorLocation();
        for (const FKey& Key:{EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::G,EKeys::I})
            Tap(Key);
        Step=43;
        Start=Now;
        break;
    case 43:
        if (Age<.8) return;
        if (!Pos.Equals(Hold,.01) || !T.Partner->GetActorLocation().Equals(ParkedGT,.01) ||
            T.Lane!=8 || T.Hits || T.Pulses || T.Partner->Speed || T.Car->Speed ||
            T.Car->Crumple || T.Partner->Crumple || T.Car->SideFolds || T.Partner->SideFolds ||
            FMath::Abs(ParkedGT.X-Hold.X-1950.)>1) return Finish(false);
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST parked cars=2 speed=0/0 presets=0"));
        Input(EKeys::W,true);
        Next();
        break;
    case 44:
        if (!T.PairHit)
        {
            if (!T.Partner->GetActorLocation().Equals(ParkedGT,.01)) return Finish(false);
            return;
        }
        Input(EKeys::W,false);
        Input(EKeys::SpaceBar,true);
        Next();
        break;
    case 45:
    {
        if (Age<.40) return;
        auto& Struck=*T.Partner.Get();
        if (Struck.Contacts.Num()!=1 || T.Car->Contacts.Num()!=1) return Finish(false);
        const auto& Record=Struck.Contacts.Last();
        const int32 Tip=Strike%3==0 ? 0 : Strike%3==1 ? 1 : -1;
        const int32 Side=Strike<3 ? 1 : -1;
        const double SpinAngle=FRotator::NormalizeAxis(Struck.GetActorRotation().Yaw-90.*Side);
        const double Travel=Struck.GetActorLocation().X-ParkedGT.X;
        const double Nose=Travel+165.*Struck.GetActorForwardVector().X;
        const double Rear=Travel-165.*Struck.GetActorForwardVector().X;
        const int32 Shift=(Side>0 ? 3 : 0)+1+Tip;
        const int32 Fold=(Struck.SideFolds>>(8*Shift))&255ull;
        const uint64 FarBank=Side>0 ? Struck.SideFolds&0xffffffull : Struck.SideFolds>>24;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST lateral=%d arm=%.1f spin=%.1f yaw=%.1f nose=%.1f rear=%.1f panel=%d fold=%d hits=%d"),
            Strike,Record.LocalPoint.X,Record.Spin,SpinAngle,Nose,Rear,Record.Panel,Fold,T.Hits);
        if (!Record.Pair || T.Hits!=1 || !Struck.Running() || Struck.bBurnt || !Struck.HasDentMesh() ||
            Record.Panel!=(Side>0 ? 3 : 2) || !Fold || FarBank || (Struck.Crumple&65535u) ||
            !T.Car->HasDentMesh() || !(T.Car->Crumple&255u) || T.Car->SideFolds ||
            T.Car->Integrity!=Struck.Integrity || Travel<45.) return Finish(false);
        if (Tip==0)
        {
            if (FMath::Abs(Record.LocalPoint.X)>2 || FMath::Abs(SpinAngle)>2 || FMath::Abs(Nose-Rear)>10) return Finish(false);
        }
        else if (Record.LocalPoint.X*Tip<100 || SpinAngle*Tip*Side>-4 || (Nose-Rear)*Tip<35) return Finish(false);
        if (Strike==0) Capture(TEXT("contact-side.png"));
        if (Strike==1) Capture(TEXT("nose-turn.png"));
        if (Strike==2) Capture(TEXT("tail-turn.png"));
        Next();
        break;
    }
    case 46:
        if (Age<.8) return;
        Tap(EKeys::Q);
        if (!T.Car->bEast) return;
        Input(EKeys::SpaceBar,false);
        if (T.Partner->bEast || !T.Car->SideFolds) return Finish(false);
        Tap(EKeys::V);
        if (!T.Inspect) return Finish(false);
        Next();
        break;
    case 47:
    {
        if (Age<.75) return;
        const TCHAR* Views[]={TEXT("right-door.png"),TEXT("right-front.png"),TEXT("right-rear.png"),
            TEXT("left-door.png"),TEXT("left-front.png"),TEXT("left-rear.png")};
        Capture(Views[Strike]);
        Next();
        break;
    }
    case 48:
    {
        if (Age<.2) return;
        if (!Repositioned)
        {
            Tap(EKeys::Escape);
            if (!T.Paused) return Finish(false);
            Next();
            break;
        }
        if (++Strike<6)
        {
            T.Reset(8);
            const int32 Tip=Strike%3==0 ? 0 : Strike%3==1 ? 1 : -1;
            const int32 Side=Strike<3 ? 1 : -1;
            ParkedGT=T.Partner->GetActorLocation()-FVector(0,160.*Tip*Side,0);
            T.Partner->SetActorLocationAndRotation(ParkedGT,FRotator(0,90.*Side,0));
            T.Partner->ResetMotion();
            if (T.Car->SideFolds || T.Partner->SideFolds || !T.Partner->Contacts.IsEmpty()) return Finish(false);
            Step=44;
        }
        else
        {
            // Moving approaches are regression fixtures only, never selectable in free driving.
            T.Reset(5);
            T.Partner->SetActorLocation(T.Car->GetActorLocation()+FVector(1460,0,0));
            T.Partner->ResetMotion();
            T.PairView=true;
            Step=30;
        }
        Input(EKeys::W,true);
        Start=Now;
        break;
    }
    case 49:
    {
        if (Age<.5) return;
        const auto& Geometry=Panel->GetCachedGeometry();
        const FVector2D Size=Geometry.GetLocalSize();
        const double Scale=FMath::Min(Size.X/1280.,Size.Y/720.);
        const FVector2D Screen=Geometry.LocalToAbsolute(Size*.5+FVector2D(0,-31)*Scale);
        const TSet<FKey> Buttons{EKeys::LeftMouseButton};
        const FPointerEvent Mouse(0,Screen,Screen,Buttons,EKeys::LeftMouseButton,0.f,FModifierKeysState());
        Panel->NativeOnMouseButtonDown(Geometry,Mouse);
        if (T.Paused || T.Lane!=8 || T.Car->bEast || T.Car->Crumple || T.Partner->Crumple ||
            T.Partner->SideFolds || T.Inspect || T.Hits || !T.Car->Contacts.IsEmpty() ||
            !T.Car->GetActorLocation().Equals(Hold,.01) || !T.Partner->GetActorLocation().Equals(ParkedGT,.01)) return Finish(false);
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST pause reset=mouse"));
        Repositioned=true;
        Step=48;
        Start=Now;
        break;
    }
    case 30:
        if (!T.PairHit) return;
        Input(EKeys::W,false);
        Next();
        break;
    case 31:
        if (Age<.32) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST duel hp=%d/%d speed=%.1f burnt=%d"),T.Car->Integrity,T.Partner->Integrity,T.Impact,int(T.Car->bBurnt));
        if (T.Hits!=1 || !T.Car->Running() || !T.Partner->Running() || T.Car->Integrity>=100 ||
            T.Car->Integrity!=T.Partner->Integrity || T.Car->bBurnt || T.Partner->bBurnt ||
            !T.Car->HasDentMesh() || !T.Partner->HasDentMesh() || !T.Car->Crumple ||
            T.Car->Crumple>100 || T.Partner->Crumple!=T.Car->Crumple) return Finish(false);
        Capture(TEXT("duel.png"));
        Next();
        break;
    case 32:
        if (Age<.55) return;
        T.Reset(0);
        if (T.Lane || T.Car->bEast || T.Car->Crumple || T.Partner->Crumple || T.Inspect) return Finish(false);
        Input(EKeys::W,true);
        Step=2;
        Start=Now;
        break;
    case 2:
    case 3:
        if (T.Air && T.AirTime>.4 && !Captured) Input(EKeys::C,true);
        if (T.Air && T.AirTime>.75 && !Captured) { Capture(TEXT("jump.png")); Captured=true; }
        if (!T.Landings) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST lane=%d distance=%.2f time=%.3f speed=%.1f launch=%.1f hits=%d"),T.Lane,T.Metres,T.AirTime,T.Velocity,T.Launch.X,T.Hits);
        if (T.Hits || T.Landings!=1 || T.Velocity<99 ||
            (Step==2 ? T.Metres<55 || T.Metres>67 : T.Metres<28 || T.Metres>38)) return Finish(false);
        Input(EKeys::C,false);
        T.Reset(Step==2 ? 1 : 2);
        if (T.Lane!=Step-1 || T.Air || T.Metres || T.Velocity) return Finish(false);
        Next();
        break;
    case 4:
        if (!T.Hits) return;
        if (ImpactAt<0)
        {
            UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST impact=%.1f x=%.1f"),T.Impact,Pos.X);
            ImpactAt=Now;
            Capture(TEXT("contact.png"));
        }
        if (Pos.X<8200 || Pos.X>8300 || T.Impact<100 || T.Hits!=1) return Finish(false);
        if (Now-ImpactAt>.14 && Captured) { Capture(TEXT("chips.png")); Captured=false; }
        if (Now-ImpactAt<.9) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST held x=%.2f speed=%.2f hits=%d"),Pos.X,T.Velocity,T.Hits);
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST wall first hp=%d dent=%08x"),T.Car->Integrity,T.Car->Crumple);
        if (T.Velocity>1 || T.Car->Integrity!=43 || T.Car->Crumple!=57 || !T.Car->Running() ||
            !T.Car->HasDentMesh() || T.Car->bBurnt || T.Car->HasBurst()) return Finish(false);
        PrevMesh=T.Car->PanelMesh();
        PreviousDent=T.Car->Crumple;
        Capture(TEXT("impact.png"));
        Captured=false;
        WallStart=Pos;
        Input(EKeys::W,false);
        Input(EKeys::S,true);
        Step=10;
        Start=Now;
        break;
    case 10:
        if (Age<.44) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST reverse travel=%.1f speed=%.1f"),WallStart.X-Pos.X,T.Car->Speed);
        if (Pos.X>WallStart.X-70 || T.Car->Speed>=-450 || T.Hits!=1) return Finish(false);
        Input(EKeys::S,false);
        Input(EKeys::W,true);
        Step=35;
        Start=Now;
        break;
    case 35:
        if (T.Hits<2) return;
        Next();
        break;
    case 36:
        if (Age<.95) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST wall second hp=%d dent=%08x"),T.Car->Integrity,T.Car->Crumple);
        if (T.Hits!=2 || T.Car->Crumple<=PreviousDent || T.Car->Crumple>100 || !T.Car->Running() ||
            T.Car->HasBurst() || T.Car->bBurnt || T.Car->PanelMesh()==PrevMesh.Get()) return Finish(false);
        PreviousDent=T.Car->Crumple;
        PrevMesh=T.Car->PanelMesh();
        Capture(TEXT("second.png"));
        Input(EKeys::W,false);
        Input(EKeys::S,true);
        Next();
        break;
    case 37:
        if (WallStart.X-Pos.X<3150) return;
        Input(EKeys::S,false);
        Input(EKeys::W,true);
        Next();
        break;
    case 38:
        if (T.Hits<3) return;
        Next();
        break;
    case 39:
        if (Age<1.) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST wall stop hp=%d dent=%08x hits=%d smoke=%d burnt=%d"),
            T.Car->Integrity,T.Car->Crumple,T.Hits,int(T.Car->HasSmoke()),int(T.Car->bBurnt));
        if (T.Hits!=3 || T.Car->Running() || T.Car->Integrity || T.Car->Crumple!=100 ||
            T.Car->Crumple<=PreviousDent || T.Car->PanelMesh()==PrevMesh.Get() || !T.Car->HasSmoke() ||
            T.Car->HasBurst() || T.Car->bBurnt || T.Velocity>1) return Finish(false);
        Capture(TEXT("mechanical.png"));
        {
            FHitResult RearContact;
            uint8 Kind=0;
            uint64 Pit=0;
            const auto Pose=T.Car->GetActorTransform();
            if (!T.Car->PanelContact(Pose.TransformPosition({-320,0,-12}),Pos,RearContact,Pit,Kind)) return Finish(false);
            T.Car->RegisterPulse(Pit);
            if (T.Car->CriticalCount()!=1 || T.Car->bBurnt || T.Car->Integrity || T.Car->Crumple!=100) return Finish(false);
        }
        Hold=Pos;
        Input(EKeys::W,false);
        Input(EKeys::S,true);
        Next();
        break;
    case 40:
        if (Age<.7) return;
        if (FVector::Dist(Pos,Hold)>1 || T.Car->HasBurst() || T.Car->bBurnt) return Finish(false);
        Input(EKeys::S,false);
        T.Reset(T.Lane);
        if (T.Hits || T.Impact || T.Car->GetActorLocation().X!=0) return Finish(false);
        WallStart=FVector(8320,FFugaTrack::Lanes[2]-350,73);
        T.Car->SetActorLocationAndRotation(WallStart,FRotator(0,75,0));
        T.Car->Speed=2000;
        Input(EKeys::W,true);
        Step=11;
        Start=Now;
        break;
    case 11:
    {
        if (Age<.34) return;
        // The glancing impulse now turns the GT along the wall. The centre
        // moves closer as it turns. Check the outermost corner of the actual box.
        const double EdgeX=Pos.X+FugaDriving::HalfLength*FMath::Abs(T.Car->GetActorForwardVector().X)
            +FugaDriving::HalfWidth*FMath::Abs(T.Car->GetActorRightVector().X);
        constexpr double WallFace=8600.-186./2.;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST scrape impact=%.1f x=%.1f edge=%.1f slide=%.1f speed=%.1f"),
            T.Impact,Pos.X,EdgeX,Pos.Y-WallStart.Y,T.Car->Speed);
        if (T.Hits!=1 || T.Impact<10 || T.Impact>35 || EdgeX>WallFace+.25 ||
            Pos.Y<WallStart.Y+350 || T.Car->Speed<1200) return Finish(false);
        T.Reset(5);
        if (!T.Partner.IsValid() || T.Car->Integrity!=100 || T.Car->HasDentMesh()) return Finish(false);
        Step=12;
        Start=Now;
        break;
    }
    case 12:
        if (!T.PairHit) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST headon closing=%.1f hp=%d/%d hits=%d"),T.Impact,T.Car->Integrity,T.Partner->Integrity,T.Hits);
        if (T.Impact<185 || T.Car->Integrity || T.Partner->Integrity || T.Hits!=1 ||
            !T.Car->bBurnt || !T.Partner->bBurnt || !T.Car->HasBurst() || !T.Partner->HasBurst()) return Finish(false);
        Next();
        break;
    case 13:
        if (Age<.28) return;
        Capture(TEXT("burst.png"));
        if (!T.Car->HasDentMesh() || !T.Partner->HasDentMesh() || T.Car->Running()) return Finish(false);
        Next();
        break;
    case 14:
        if (Age<1.6) return;
        if (T.Velocity>1 || T.Hits!=1 || T.Partner->GetActorLocation().X-Pos.X<443.) return Finish(false);
        Capture(TEXT("wreck.png"));
        Step=25;
        Start=Now;
        break;
    case 25:
        if (Age<.12) return;
        Step=14;
        T.Reset(6);
        WallStart=T.Partner->GetActorLocation();
        Next();
        break;
    case 15:
        if (!T.PairHit) return;
        Input(EKeys::W,false);
        Next();
        break;
    case 16:
        if (Age<.24) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST side hp=%d/%d zones=%08x/%08x travel=%.1f"),T.Car->Integrity,T.Partner->Integrity,
            T.Car->Crumple,T.Partner->Crumple,T.Partner->GetActorLocation().X-WallStart.X);
        if (T.Hits!=1 || T.Car->Integrity!=70 || T.Partner->Integrity!=T.Car->Integrity || !T.Partner->Running() ||
            !(T.Car->Crumple&255u) || !(T.Partner->Crumple&0xffff0000u) || !T.Partner->HasDentMesh() ||
            T.Partner->GetActorLocation().X-WallStart.X<60) return Finish(false);
        Capture(TEXT("side.png"));
        Next();
        break;
    case 17:
        T.Reset(7);
        if (T.Partner->Integrity!=100 || T.Pulses || T.Car->Integrity!=100 || T.Car->HasDentMesh()) return Finish(false);
        Step=27;
        Start=Now;
        break;
    case 27:
        if (Age<.35) return;
        Capture(TEXT("intact.png"));
        Step=28;
        Start=Now;
        break;
    case 28:
        if (Age<.12) return;
        Step=70;
        Start=Now;
        break;
    case 70:
    {
        auto& C=*T.Car.Get();
        const auto Pose=C.GetActorTransform();
        auto Sample=[&](FVector Begin,FVector End,uint8 Expected,int32 Count)
        {
            FHitResult Hit;
            uint8 Kind=0;
            uint64 PitAddress=0;
            FugaContact::Resolve(GetWorld(),Pose.TransformPosition(Begin),Pose.TransformPosition(End),
                FCollisionQueryParams::DefaultQueryParam,Hit,Kind,PitAddress);
            const FVector Local=Pose.InverseTransformPosition(Hit.ImpactPoint);
            UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST panel expected=%d kind=%d part=%d local=%s count=%d"),
                int(Expected),int(Kind),int(PitAddress>>45),*Local.ToString(),Count);
            if (Hit.GetActor()!=&C || Kind!=Expected || Hit.ImpactNormal.Dot(End-Begin)>=0 ||
                FMath::PointDistToSegment(Local,Begin,End)>.1) return false;
            for (int32 I=0;I<Count;++I) C.RegisterPulse(PitAddress);
            return true;
        };
        if (!Sample({0,300,-8},{0,0,-8},FugaContact::Metal,72) || C.Pits.Num()!=64 ||
            C.Integrity!=100 || C.CriticalCount() || C.bBurnt || C.Crumple || !C.RepairInPlace() || !C.Pits.IsEmpty()) return Finish(false);
        if (!Sample({0,-300,-8},{0,0,-8},FugaContact::Metal,1) ||
            !Sample({-27,-300,4},{-27,0,4},FugaContact::Metal,1) ||
            !Sample({32,-300,-17},{32,0,-17},FugaContact::Metal,1)) return Finish(false);
        bool Window=false;
        for (double Height:{37.,42.,31.,46.,26.})
        {
            FHitResult Hit;
            uint8 Kind=0;
            uint64 PitAddress=0;
            if (!C.PanelContact(Pose.TransformPosition({-22,-300,Height}),Pose.TransformPosition({-22,0,Height}),Hit,PitAddress,Kind) ||
                Kind!=FugaContact::Glass) continue;
            Window=Sample({-22,-300,Height},{-22,0,Height},FugaContact::Glass,1);
            break;
        }
        if (!Window || C.CriticalCount() || C.Integrity!=100 || C.Crumple || C.Pits.Num()!=4) return Finish(false);
        if (!Sample({320,0,-10},{0,0,-10},FugaContact::Metal,1) || C.CriticalCount()!=1 || C.Crumple ||
            C.SideFolds || C.Integrity!=98 || C.Pits.Num()!=5) return Finish(false);
        if (!Sample({-320,0,-10},{0,0,-10},FugaContact::Metal,1) || C.CriticalCount()!=2 ||
            C.Crumple || C.SideFolds || C.Integrity!=96 || C.Pits.Num()!=6) return Finish(false);
        // An empty corner of the collision box cannot create a mark.
        FHitResult Air;
        uint64 Unused=0;
        uint8 Surface=0;
        if (C.PanelContact(Pose.TransformPosition({300,104,46}),Pose.TransformPosition({80,104,46}),Air,Unused,Surface))
            return Finish(false);
        T.Pulses=C.Pits.Num();
        T.PitView=1;
        Next();
        break;
    }
    case 71:
        if (Age<.42) return;
        Capture(TEXT("glass-door.png"));
        Next();
        break;
    case 72:
        if (Age<.23) return;
        T.PitView=2;
        Next();
        break;
    case 73:
        if (Age<.42) return;
        Capture(TEXT("nose.png"));
        Next();
        break;
    case 74:
    {
        if (Age<.22) return;
        auto& C=*T.Car.Get();
        FVector P,N;
        bool Glass=false;
        // Confirm both windscreens, opposite side, frame and roof against
        // the actual UV islands, independent of the structural damage zones.
        const auto CheckSurface=[&](FVector Begin,FVector End,uint8 Expected)
        {
            FHitResult Face;
            uint8 Kind=0;
            uint64 PointId=0;
            const auto Pose=C.GetActorTransform();
            return C.PanelContact(Pose.TransformPosition(Begin),Pose.TransformPosition(End),Face,PointId,Kind) && Kind==Expected;
        };
        if (!CheckSurface({-22,310,37},{-22,0,37},FugaContact::Glass) ||
            !CheckSurface({65,0,180},{65,0,0},FugaContact::Glass) ||
            !CheckSurface({-114,0,180},{-114,0,0},FugaContact::Glass) ||
            !CheckSurface({-38,0,180},{-38,0,0},FugaContact::Metal) ||
            !CheckSurface({-22,-310,48},{-22,0,48},FugaContact::Metal)) return Finish(false);
        if (C.HasDentMesh() || C.bBurnt || !C.ReadPit(C.Pits[4],P,N,Glass) || Glass) return Finish(false);
        Hold=C.GetActorTransform().InverseTransformPosition(P);
        C.SetActorLocationAndRotation(Pos+FVector(100,50,0),FRotator(0,37,0));
        Next();
        break;
    }
    case 75:
    {
        if (Age<.25) return;
        auto& C=*T.Car.Get();
        FVector P,N;
        bool Glass=false;
        if (!C.ReadPit(C.Pits[4],P,N,Glass) || !Hold.Equals(C.GetActorTransform().InverseTransformPosition(P),.12)) return Finish(false);
        C.Crumple=FugaDriving::Dent(0,0,42);
        Next();
        break;
    }
    case 76:
    {
        if (Age<.34) return;
        auto& C=*T.Car.Get();
        FVector P,N;
        bool Glass=false;
        if (!C.ReadPit(C.Pits[4],P,N,Glass) || !C.HasDentMesh()) return Finish(false);
        const auto NewPoint=C.GetActorTransform().InverseTransformPosition(P);
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST anchor before=%s after=%s"),*Hold.ToString(),*NewPoint.ToString());
        if (Hold.X-NewPoint.X<3 || FMath::Abs(Hold.Y-NewPoint.Y)>1.) return Finish(false);
        T.PitView=0;
        T.Reset(7);
        Step=77;
        Start=Now;
        break;
    }
    case 77:
        if (Age<.3) return;
        Step=17;
        Input(EKeys::SpaceBar,true);
        Next();
        break;
    case 18:
        if (T.Pulses<FugaDriving::Cutoff)
        {
            if (Age>9) UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST pending pulses=%d critical=%d"),T.Pulses,T.Car->CriticalCount());
            return;
        }
        Input(EKeys::SpaceBar,false);
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST disabled count=%d hp=%d mesh=%d"),T.Pulses,T.Car->Integrity,int(T.Car->HasDentMesh()));
        if (T.Pulses!=FugaDriving::Cutoff || T.Car->Running() || T.Car->Integrity!=20 || T.Car->HasDentMesh() || T.Car->Crumple || T.Car->SideFolds || T.Car->Pits.Num()!=T.Pulses) return Finish(false);
        Capture(TEXT("dent.png"));
        Step=26;
        Start=Now;
        break;
    case 26:
        if (Age<.18) return;
        Step=18;
        Tap(EKeys::Escape);
        Next();
        break;
    case 19:
        if (Age<.5) return;
        if (!T.Paused || T.Pulses!=FugaDriving::Cutoff || T.Car->Integrity!=20) return Finish(false);
        Tap(EKeys::Escape);
        Next();
        break;
    case 20:
        if (Age<.28) return;
        Input(EKeys::SpaceBar,true);
        Next();
        break;
    case 21:
        if (T.Pulses<FugaDriving::CriticalLimit) return;
        Next();
        break;
    case 22:
        if (Age<.32) return;
        Capture(TEXT("plume.png"));
        Next();
        break;
    case 23:
        if (Age<1.65) return;
        Input(EKeys::SpaceBar,false);
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST wreck count=%d hp=%d mesh=%d"),T.Pulses,T.Car->Integrity,int(T.Car->HasDentMesh()));
        if (T.Pulses!=FugaDriving::CriticalLimit || T.Car->Integrity || T.Car->Running() || !T.Car->bBurnt || T.Car->Crumple || T.Car->Pits.Num()!=T.Pulses) return Finish(false);
        Capture(TEXT("shell.png"));
        Next();
        break;
    case 24:
        T.Reset(T.Lane);
        if (T.Pulses || T.Car->Integrity!=100 || T.Car->Crumple || T.Car->HasDentMesh()) return Finish(false);
        if (T.Car->bBurnt || T.Car->HasSmoke() || !T.Car->Pits.IsEmpty() || T.Car->CriticalCount()) return Finish(false);
        T.BlastSample();
        Step=41;
        Start=Now;
        break;
    case 41:
        if (Age<.24) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST radial burnt=%d hp=%d other=%d"),int(T.Car->bBurnt),T.Car->Integrity,T.Partner->Integrity);
        if (!T.Car->bBurnt || !T.Car->HasBurst() || T.Car->Integrity || T.Partner->Integrity!=100) return Finish(false);
        Capture(TEXT("radial.png"));
        Next();
        break;
    case 42:
        if (Age<.3) return;
        T.Reset(3);
        Input(EKeys::W,true);
        Step=5;
        Start=Now;
        break;
    case 5:
        if (T.Lane!=3) return Finish(false);
        if (T.Velocity<64) return;
        Input(EKeys::SpaceBar,true);
        Input(EKeys::D,true);
        Next();
        break;
    case 6:
        if (Age<.42) return;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST drift=%.1f"),T.SlipPeak);
        if (T.SlipPeak<15 || T.Hits) return Finish(false);
        Input(EKeys::SpaceBar,false);
        Input(EKeys::D,false);
        Input(EKeys::W,false);
        T.Reset(4);
        Input(EKeys::W,true);
        Next();
        break;
    case 7:
        if (T.Lane!=4) return Finish(false);
        if (Pos.X<6100) return;
        Input(EKeys::W,false);
        Input(EKeys::SpaceBar,true);
        Next();
        break;
    case 8:
        if (!T.Paused)
        {
            if (T.Velocity>0 || Age<.2) return;
            if (T.Hits || Pos.X<7000 || Pos.X>7900) return Finish(false);
            Hold=Pos;
            Input(EKeys::SpaceBar,false);
            Tap(EKeys::Escape);
            if (!T.Paused || !bShowMouseCursor) return Finish(false);
            PausedAt=Now;
            Capture(TEXT("pause.png"));
            return;
        }
        if (Now-PausedAt<.32) return;
        // Slate applies the new widget focus after the frame that opened the pause screen.
        if (!Captured)
        {
            Tap(EKeys::M);
            Captured=true;
            UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST paused=%d muted=%d delta=%.3f"),int(T.Paused),int(T.Muted),FVector::Dist(Pos,Hold));
            return;
        }
        if (Now-PausedAt<.75) return;
        if (!T.Muted || !Pos.Equals(Hold)) return Finish(false);
        // Game time is clamped through hitches. Also report elapsed time before WAV encoding.
        const double Elapsed=FPlatformTime::Seconds()-RunBegan;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST elapsed=%.3f wall_fps=%.2f"),Elapsed,SampleFrames/FMath::Max(Elapsed,.001));
        if (!AudioFolder.IsEmpty())
        {
            auto Device=GetWorld()->GetAudioDevice();
            if (!Device.IsValid()) return Finish(false);
            float Channels=0,Rate=0,Peak=0;
            const auto& Mix=Device->StopRecording(nullptr,Channels,Rate);
            TArray<int16> Samples;
            Samples.Reserve(Mix.Num());
            for (float V:Mix)
            {
                Peak=FMath::Max(Peak,FMath::Abs(V));
                Samples.Add(int16(FMath::Clamp(V,-1.f,1.f)*32767.f));
            }
            UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST mix samples=%d peak=%.3f"),Samples.Num(),Peak);
            if (Samples.IsEmpty() || Channels<1 || Rate<=0) return Finish(false);
            TArray<uint8> Wave;
            SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2,int32(Channels),int32(Rate));
            if (!FFileHelper::SaveArrayToFile(Wave,*(AudioFolder/TEXT("track.wav")))) return Finish(false);
        }
        UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK_TEST sampled_fps=%.2f frames=%d"),SampleFrames/SimSeconds,SampleFrames);
        Tap(EKeys::BackSpace);
        Next();
        Start=0;
        break;
    }
}
#endif
