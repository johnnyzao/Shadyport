#include "ShadyportBooking.h"
#include "ShadyportFonts.h"
#include "ShadyportNametags.h"
#include "ShadyportSavedFile.h"
#include "ShadyportSfx.h"
#include "ShadyportText.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/AudioComponent.h"
#include "FileMediaSource.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"
#include "UObject/Package.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Slate/WidgetRenderer.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"


namespace
{
    // Film timeline, in seconds of Booking.mp4 (24 fps, 540 frames). Shot 8 of the study is now the coin of the menu opening.
    constexpr double Fps=24, Detail=4.5, Look=7.5, NameShot=11.5, Front=14.5, Side=16.5, Leave=19.0, FilmEnd=22.5;
    constexpr double NamerAt=NameShot+1.9, Hold=Front-2/Fps, FadeOut=.6;
    // Moment of the loudest sample of each wave, so the peak lands on the action (Tools/Booking/import_booking.py).
    constexpr float FlashPeak=3.4868f, LetterPeak=.0759f, SwitchPeak=.0104f, WhooshPeak=.7602f;
    // Box of the name on the board texture, in the units of the browser study (1000x219, 150 px letters).

    enum ECue : int32 { Cell, Tubes, HumOn, SlateOn, SubNext, SlateOff, SubChin, Clear1, Clear2, SubName, Namer,
        FrontFlash, SubFront, Pop1, SideFlash, Pop2, Clear3, SubFree, Switch1, Switch2, Whoosh };

    FString File() { return ShadyportSavedFile::Find(FPaths::ProjectSavedDir(),TEXT("Booking.ini"),TEXT("Ficha.ini")); }

    FLinearColor Srgb(uint8 R,uint8 G,uint8 B,float A=1.f)
    {
        FLinearColor C=FLinearColor::FromSRGBColor(FColor(R,G,B));
        C.A=A;
        return C;
    }

    float Ease(double A,double B,double X)
    {
        const float T=FMath::Clamp(float((X-A)/FMath::Max(.0001,B-A)),0.f,1.f);
        return T*T*(3.f-2.f*T);
    }

    FVector2f Measure(const FString& Text,const FSlateFontInfo& Font)
    {
        return FVector2f(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font));
    }
}

bool FShadyportBooking::Wanted()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("NoShadyportBooking")) || FApp::IsBenchmarking() || !FApp::CanEverRender()
        || FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportIntroProbe="))) return false;
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportBooking")) || FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportBookingProbe="))) return true;
    FString Text;
    return !FFileHelper::LoadFileToString(Text,*File()) || !Text.Contains(TEXT("Done=1"));
}

FString FShadyportBooking::StoredName()
{
    FString Text,Name;
    if (FFileHelper::LoadFileToString(Text,*File())) FParse::Value(*Text,TEXT("Name="),Name);
    return Name;
}

FShadyportBooking::FShadyportBooking(UObject* InOwner) : Owner(InOwner)
{
    Cues={{0,Cell},{.4,Tubes},{.96,HumOn},{1.2,SlateOn},{2.3,SubNext},{Detail,SlateOff},{Detail+.3,SubChin},{Look,Clear1},
        {NameShot,Clear2},{NameShot+.2,SubName},{NamerAt,Namer},{Front,FrontFlash},{Front+.05,SubFront},{Front+1,Pop1},
        {Side,SideFlash},{Side+1.583,Pop2},{Leave,Clear3},{Leave+.15,SubFree},{Leave+.875,Switch1},{Leave+1.62,Switch2},{Leave+2.1,Whoosh}};
    Player.Reset(NewObject<UMediaPlayer>(GetTransientPackage()));
    Player->PlayOnOpen=true;
    Player->SetLooping(false);
    // Booking.mp4 is 1280x1440: the film on top, the board-coordinate pass of the name below.
    UMediaTexture* Shown=LoadObject<UMediaTexture>(nullptr,TEXT("/Game/Shadyport/Movies/MT_Booking.MT_Booking"));
    if (!Shown) { Shown=NewObject<UMediaTexture>(GetTransientPackage()); Shown->NewStyleOutput=true; }
    Texture.Reset(Shown);
    Texture->AutoClear=true;
    Texture->ClearColor=FLinearColor::Black;
    Texture->SetMediaPlayer(Player.Get());
    Texture->UpdateResource();
    Source.Reset(NewObject<UFileMediaSource>(GetTransientPackage()));
    Source->SetFilePath(FPaths::ProjectContentDir()/TEXT("Movies/Booking.mp4"));
    Ink.Reset(LoadObject<UTextureRenderTarget2D>(nullptr,TEXT("/Game/Shadyport/Movies/RT_BookingName.RT_BookingName")));
    if (UMaterialInterface* Board=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Movies/M_BookingFilm.M_BookingFilm")); Board && Ink.IsValid())
    {
        Plate.Reset(UMaterialInstanceDynamic::Create(Board,GetTransientPackage()));
        Plate->SetTextureParameterValue(TEXT("Film"),Texture.Get());
        Plate->SetTextureParameterValue(TEXT("Name"),Ink.Get());
        Plate->SetScalarParameterValue(TEXT("Ink"),0.f);
#if !UE_BUILD_SHIPPING
        float Decoded=1.f;
        if (FParse::Value(FCommandLine::Get(),TEXT("-ShadyportBookingDecoded="),Decoded)) Plate->SetScalarParameterValue(TEXT("Decoded"),Decoded);
#endif
        Film.SetResourceObject(Plate.Get());
    }
    else
    {
        Film.SetResourceObject(Texture.Get());
        Film.SetUVRegion(FBox2f(FVector2f(0,0),FVector2f(1,.5f)));
    }
    Film.ImageSize=FVector2D(1280,720);
    Film.DrawAs=ESlateBrushDrawType::Image;
    InkFor=TEXT("\n");
    Player->OpenSource(Source.Get());
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BOOKING open %s"),*Source->GetFilePath());
}

FShadyportBooking::~FShadyportBooking()
{
    if (Music.IsValid()) Music->Stop();
    if (Hum.IsValid()) Hum->Stop();
    if (Player.IsValid()) Player->Close();
}

// The time of the frame on screen, so the name stays on the board the viewer sees.
double FShadyportBooking::Now() const
{
    if (!Player.IsValid()) return 0.;
    const double Shown=Player->GetDisplayTime().GetTotalSeconds();
    return Shown>0 ? Shown : Player->GetTime().GetTotalSeconds();
}

void FShadyportBooking::Tick(float Dt)
{
    Clock+=Dt;
    if (bFinished) return;
    if (EndAt>=0)
    {
        if (Clock-EndAt>=FadeOut) Finish();
        return;
    }
    if (!bStarted)
    {
        bStarted=Player->IsPlaying() && Now()>0;
        // Without Electra or the film the opening must still be reachable.
        if (!bStarted && (Player->HasError() || Clock>8.))
        {
            UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_BOOKING film did not start: skipped"));
            bFinished=true;
        }
        if (!bStarted) return;
    }
    // Some players report zero once the film has ended.
    const double Prev=Time;
    Time=Now();
    if (Prev>Leave && Time<Prev-1) Time=Prev;
#if !UE_BUILD_SHIPPING
    // -ShadyportBookingProbe=<folder> saves two frames a second, signs "Barqueiro" and leaves the profile untouched.
    FString Probe;
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportBookingProbe="),Probe))
    {
        static double NextShot=0;
        if (Clock>=NextShot)
        {
            NextShot=Clock+.5;
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(Probe,FString::Printf(TEXT("%05.1f_%05.2f.png"),Clock,Time)),true,false);
        }
        if (bNamer && Name.IsEmpty() && bHeld)
        {
            for (TCHAR C : FString(TEXT("Barqueiro"))) Type(C);
        }
        else if (bNamer && bHeld && NameOk() && Clock>=NextShot-.1) Sign();
    }
#endif
    while (Cues.IsValidIndex(NextCue) && Time>=Cues[NextCue].At) Fire(Cues[NextCue++].Id);
    if (Name!=InkFor) Letter();
    // The board is blank in the study until the name shot; the name is then written for good.
    if (Plate.IsValid()) Plate->SetScalarParameterValue(TEXT("Ink"),!Name.IsEmpty() && (Time<NameShot || Time>=NamerAt) ? 1.f : 0.f);
    // The exit shot leaves the light on the name, then dims it with the switches.
    // The film waits on the board until the name is signed.
    if (!bSigned && !bHeld && Time>=Hold)
    {
        Player->Pause();
        bHeld=true;
    }
    if (Time>=FilmEnd-1/Fps || (Prev>Leave+3 && !Player->IsPlaying()))
    {
        EndAt=Clock;
        Loop(Music,TEXT("Booking_Music"),.35f,false,1.2f);
        Loop(Hum,TEXT("Booking_Hum"),.2f,false,.15f);
    }
}

void FShadyportBooking::Fire(int32 Id)
{
    const auto Say=[this](const TCHAR* Line){ Sub=Line; SubAt=Clock; };
    switch (Id)
    {
    case Cell: Sfx(TEXT("Booking_Cell"),0.f); Loop(Music,TEXT("Booking_Music"),.35f,true,0); break;
    case Tubes: Sfx(TEXT("Booking_Tubes"),0.f); break;
    case HumOn: Loop(Hum,TEXT("Booking_Hum"),.2f,true,0); break;
    case SlateOn: SlateAt=Clock; break;
    case SubNext: Say(TEXT("Next.")); break;
    case SlateOff: SlateOffAt=Clock; Sub.Reset(); break;
    case SubChin: Say(TEXT("Chin up. Eyes on the lens.")); break;
    case Clear1: case Clear2: case Clear3: Sub.Reset(); break;
    case SubName: Say(TEXT("Name. Letters on the board.")); break;
    case Namer: bNamer=!bSigned; if (bNamer) Sub.Reset(); break;
    case FrontFlash: Sub.Reset(); bNamer=false; Sfx(TEXT("Booking_Flash"),1.f); break;
    case SubFront: Say(TEXT("Front.")); break;
    case Pop1: case Pop2: FlashAt=Clock; break;
    case SideFlash: Say(TEXT("Turn left.")); Sfx(TEXT("Booking_Flash"),1.583f); break;
    case SubFree: Say(TEXT("You're free to go. For now.")); break;
    case Switch1: Sfx(TEXT("Booking_Switch"),.03f); break;
    case Switch2: Sfx(TEXT("Booking_Switch"),.03f); Loop(Hum,TEXT("Booking_Hum"),.2f,false,.15f); break;
    case Whoosh: Sub.Reset(); Sfx(TEXT("Booking_Whoosh"),.6f); break;
    default: break;
    }
}

namespace
{
    USoundWave* Wave(const TCHAR* Name)
    {
        auto* W=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Audio/Booking/%s.%s"),Name,Name),nullptr,LOAD_NoWarn);
        ShadyportSfx::Route(W);
        return W;
    }

    float Peak(const TCHAR* Name)
    {
        const FString N(Name);
        return N==TEXT("Booking_Flash") ? FlashPeak : N==TEXT("Booking_Letter") ? LetterPeak : N==TEXT("Booking_Switch") ? SwitchPeak
            : N==TEXT("Booking_Whoosh") ? WhooshPeak : 0.f;
    }
}

// Lead is how long before the peak the sound starts, so the peak falls on the action.
void FShadyportBooking::Sfx(const TCHAR* Cue,float Lead,float Volume)
{
    UObject* O=Owner.Get();
    if (!O || !ShadyportSfx::CanPlay(O->GetWorld())) return;
    if (auto* W=Wave(Cue)) UGameplayStatics::PlaySound2D(O,W,Volume,1.f,FMath::Max(0.f,Peak(Cue)-Lead));
}

void FShadyportBooking::Loop(TStrongObjectPtr<UAudioComponent>& Slot,const TCHAR* Cue,float Volume,bool bOn,float Fade)
{
    UObject* O=Owner.Get();
    if (!bOn)
    {
        if (Slot.IsValid()) Slot->FadeOut(Fade,0.f);
        Slot.Reset();
        return;
    }
    if (Slot.IsValid() || !O || !ShadyportSfx::CanPlay(O->GetWorld())) return;
    if (auto* W=Wave(Cue)) Slot.Reset(UGameplayStatics::SpawnSound2D(O,W,Volume,1.f,0.f,nullptr,false,false));
}

bool FShadyportBooking::NameOk() const
{
    if (Name.Len()<ShadyportNametags::MinName || Name.Len()>ShadyportNametags::MaxName) return false;
    for (TCHAR C : Name) if (!(FChar::IsAlnum(C) && C<128) && C!='_' && C!='-') return false;
    return true;
}

void FShadyportBooking::Type(TCHAR C)
{
    if (!bNamer || bSigned || Name.Len()>=ShadyportNametags::MaxName) return;
    if (!((FChar::IsAlnum(C) && C<128) || C=='_' || C=='-')) return;
    Name.AppendChar(C);
    Sfx(TEXT("Booking_Letter"),.03f,.7f);
}

void FShadyportBooking::Sign()
{
    if (!bNamer || bSigned || !NameOk()) return;
    bSigned=true;
    bNamer=false;
    Sfx(TEXT("Booking_Letter"),.03f,.7f);
    if (!FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportBookingProbe=")))
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("Name=%s\n"),*Name),*File());
    if (bHeld)
    {
        bHeld=false;
        Player->Play();
    }
}

void FShadyportBooking::Seek(double Seconds)
{
    Player->Seek(FTimespan::FromSeconds(Seconds));
    // Skipped cues leave the loops running and the frame clean.
    NextCue=0;
    while (Cues.IsValidIndex(NextCue) && Cues[NextCue].At<Seconds) ++NextCue;
    Loop(Music,TEXT("Booking_Music"),.35f,true,0);
    if (Seconds<Leave+1.62) Loop(Hum,TEXT("Booking_Hum"),.2f,true,0);
    Sub.Reset();
    SlateOffAt=Clock;
}

void FShadyportBooking::Key(const FKey& K)
{
    if (!bStarted || EndAt>=0) return;
    if (K==EKeys::Enter) Sign();
    else if (K==EKeys::BackSpace) { if (bNamer && Name.Len()) Name.LeftChopInline(1); }
    else if (K==EKeys::Escape)
    {
        if (!bSigned && Time<NamerAt) Seek(NamerAt);
        else if (bSigned) { EndAt=Clock; Loop(Music,TEXT("Booking_Music"),.35f,false,1.2f); Loop(Hum,TEXT("Booking_Hum"),.2f,false,.15f); }
    }
}

namespace
{
    // The name panel, in the 1280x720 frame.
    constexpr float PanelX=420, PanelY=430, PanelW=440, PanelH=204, ButtonX=PanelX+20, ButtonY=PanelY+140, ButtonW=PanelW-40, ButtonH=44;
}

void FShadyportBooking::Click(FVector2D Pos)
{
    if (bNamer && Pos.X>=ButtonX && Pos.X<=ButtonX+ButtonW && Pos.Y>=ButtonY && Pos.Y<=ButtonY+ButtonH) Sign();
}

// Letters of the board in the study's box (1000x219 units, 150 px). RT_BookingName covers the box plus 4% on each side,
// as the board-coordinate pass does, so its pixels are the study's units.
void FShadyportBooking::Letter()
{
    InkFor=Name;
    if (!Ink.IsValid()) return;
    const FVector2D Size(Ink->SizeX,Ink->SizeY);
    // FWidgetRenderer lays out at 72 dpi: a quarter less in points gives the study's 150 px letters.
    FSlateFontInfo Letters=ShadyportType::Font(ShadyportType::Face(FName("Bold")),150*.75f*.75f);
    Letters.LetterSpacing=60;
    // A long name shrinks to the 1000 units of the box instead of being cut at the edges.
    if (const float Wide=Measure(ShadyportType::Upper(Name),Letters).X,Room=Size.X/1.08f; Wide>Room) Letters.Size*=Room/Wide;
    const TSharedRef<SWidget> Board=SNew(SBox).WidthOverride(Size.X).HeightOverride(Size.Y).HAlign(HAlign_Center).VAlign(VAlign_Center)
        [SNew(STextBlock).Text(FText::FromString(ShadyportType::Upper(Name))).Font(Letters).ColorAndOpacity(FLinearColor::White)];
    FWidgetRenderer Renderer(false,true);
    Renderer.DrawWidget(Ink.Get(),Board,Size,0.f);
}

void FShadyportBooking::Finish()
{
    if (bFinished) return;
    bFinished=true;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BOOKING done name=%s film=%.2f clock=%.2f"),*Name,Time,Clock);
    if (FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportBookingProbe="))) return;
    FFileHelper::SaveStringToFile(FString::Printf(TEXT("Name=%s\nDone=1\n"),*Name),*File());
}

int32 FShadyportBooking::Paint(const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
    const FVector2f View(G.GetLocalSize());
    const float S=FMath::Min(View.X/1280.f,View.Y/720.f);
    const FVector2f Origin=(View-FVector2f(1280,720)*S)*.5f;
    const auto Geo=[&](float X,float Y,float W,float H){ return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S)); };
    const FSlateBrush* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto Fill=[&](float X,float Y,float W,float H,FLinearColor C){ FSlateDrawElement::MakeBox(Out,++Layer,Geo(X,Y,W,H),White,ESlateDrawEffect::None,C); };
    const auto Round=[&](float X,float Y,float W,float H,float R,FLinearColor C,FLinearColor Line=FLinearColor::Transparent,float Border=0.f)
    {
        const FSlateRoundedBoxBrush Brush(FLinearColor::White,R,Line,Border);
        FSlateDrawElement::MakeBox(Out,++Layer,Geo(X,Y,W,H),&Brush,ESlateDrawEffect::None,C);
    };
    const auto Text=[&](float X,float Y,const FString& Line,const FSlateFontInfo& Font,FLinearColor C)
    {
        if (C.A<=.005f || Line.IsEmpty()) return;
        FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,1280,200),Line,Font,ESlateDrawEffect::None,C);
    };
    const auto Font=[](FName Weight,float Px){ return ShadyportType::Font(ShadyportType::Face(Weight),Px*.75f); };

    // Black around the film when the window is not 16:9.
    FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(View,FSlateLayoutTransform()),White,ESlateDrawEffect::None,FLinearColor::Black);
    const float Fade=EndAt>=0 ? 1.f-Ease(EndAt,EndAt+FadeOut,Clock) : 1.f;
    if (bStarted)
    {
        // The film, with the name already written on the board by M_BookingFilm.
        FSlateDrawElement::MakeBox(Out,++Layer,Geo(0,0,1280,720),&Film,ESlateDrawEffect::None,FLinearColor::White);
        if (Fade<1) Fill(0,0,1280,720,FLinearColor(0,0,0,1.f-Fade));
    }

    // Flash of the custody camera.
    if (Clock-FlashAt<.55) Fill(0,0,1280,720,FLinearColor(1,1,1,1.f-float((Clock-FlashAt)/.55)));

    // Slate of the custody room, top left.
    const float SlateA=.92f*Ease(SlateAt,SlateAt+.6,Clock)*(1.f-Ease(SlateOffAt,SlateOffAt+.6,Clock))*Fade;
    if (SlateA>0 && SlateAt>SlateOffAt-1)
    {
        const FDateTime Day=FDateTime::Now();
        Text(66,78,FString::Printf(TEXT("%02d · %02d · %02d   %02d:%02d"),Day.GetMonth(),Day.GetDay(),Day.GetYear()%100,Day.GetHour(),Day.GetMinute()),
            Font(FName("Bold"),17),Srgb(233,227,212,SlateA));
        Text(66,100,ShadyportText::Show(TEXT("BAY DIVISION · CUSTODY")),Font(FName("Black"),28),Srgb(233,227,212,SlateA));
    }

    // Officer's line, bottom centre.
    if (!Sub.IsEmpty())
    {
        const float A=Ease(SubAt,SubAt+.3,Clock)*Fade;
        const FSlateFontInfo Who=Font(FName("Regular"),20), Line=Font(FName("Bold"),27);
        const FString Officer=ShadyportText::Show(TEXT("Officer")), Said=ShadyportText::Show(Sub);
        const float Wa=Measure(Officer,Who).X, Wb=Measure(Said,Line).X, X=640-(Wa+10+Wb)*.5f;
        Text(X+1,617,Officer,Who,FLinearColor(0,0,0,.6f*A));
        Text(X,615,Officer,Who,Srgb(201,211,216,A));
        Text(X+Wa+11,612,Said,Line,FLinearColor(0,0,0,.6f*A));
        Text(X+Wa+10,610,Said,Line,Srgb(255,255,255,A));
    }

    // The name step: the film holds on the board until the name follows the nametag rule.
    if (bNamer)
    {
        Round(PanelX,PanelY,PanelW,PanelH,10,Srgb(15,20,24,.9f),FLinearColor(1,1,1,.13f),1);
        Text(PanelX+20,PanelY+18,ShadyportType::Upper(ShadyportText::Show(TEXT("Name for the board"))),Font(FName("Bold"),14),Srgb(185,195,196));
        Round(PanelX+20,PanelY+42,PanelW-40,56,6,FLinearColor(0,0,0,.45f),FLinearColor(1,1,1,.25f),1);
        const FSlateFontInfo Field=Font(FName("Bold"),34);
        const FString Shown=ShadyportType::Upper(Name);
        Text(PanelX+34,PanelY+50,Shown,Field,FLinearColor::White);
        if (FMath::Fmod(Clock,1.0)<.55) Fill(PanelX+36+Measure(Shown,Field).X,PanelY+54,2,32,FLinearColor::White);
        const bool bShort=Name.Len()>0 && Name.Len()<ShadyportNametags::MinName;
        Text(PanelX+20,PanelY+108,ShadyportText::Show(bShort ? TEXT("Too short: 3–14 characters") : TEXT("3–14 letters, numbers, _ or -")),
            Font(FName("Regular"),14),bShort ? Srgb(255,154,61) : Srgb(154,166,167));
        const bool bOk=NameOk();
        Round(ButtonX,ButtonY,ButtonW,ButtonH,6,bOk ? Srgb(241,236,224) : FLinearColor(1,1,1,.12f));
        const FSlateFontInfo Btn=Font(FName("Bold"),18);
        const FString Label=ShadyportText::Show(TEXT("Sign"));
        Text(ButtonX+ButtonW*.5f-Measure(Label,Btn).X*.5f,ButtonY+9,Label,Btn,bOk ? Srgb(15,20,24) : FLinearColor(1,1,1,.4f));
    }
    return Layer;
}
