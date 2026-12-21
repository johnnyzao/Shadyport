#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

class UAudioComponent;
class UFileMediaSource;
class UMediaPlayer;
class UMediaTexture;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;
class USoundWave;
class FSlateWindowElementList;
struct FGeometry;
struct FKey;

// Booking at the station: the cinematic of a profile's first entry. It plays before the Drum menu opening,
// which is the game's loading screen, and hands over to it at the end of the exit shot.
// The film was rendered in Blender (output/ficha-1217) and plays from Content/Movies/Booking.mp4 through Electra.
// The name typed on the board is written into the film by M_BookingFilm, through the board-coordinate pass under the picture.
class FShadyportBooking
{
public:
    // First entry of this profile. -ShadyportBooking forces it, -NoShadyportBooking skips it.
    static bool Wanted();
    // The name signed on the board, or empty before the first entry.
    static FString StoredName();

    explicit FShadyportBooking(UObject* Owner);
    ~FShadyportBooking();

    void Tick(float Dt);
    bool Finished() const { return bFinished; }
    int32 Paint(const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const;
    // Enter signs the board, Backspace erases and Escape skips to the next step that needs the player.
    void Key(const FKey& Key);
    void Type(TCHAR C);
    // Position in the 1280x720 frame.
    void Click(FVector2D Pos);

private:
    struct FCue { double At; int32 Id; };
    TWeakObjectPtr<UObject> Owner;
    TStrongObjectPtr<UMediaPlayer> Player;
    TStrongObjectPtr<UMediaTexture> Texture;
    TStrongObjectPtr<UFileMediaSource> Source;
    TStrongObjectPtr<UAudioComponent> Music, Hum;
    FSlateBrush Film;
    // The name is lettered into RT_BookingName; M_BookingFilm writes it onto the board through the board-coordinate pass
    // rendered in Blender under the film, pixel by pixel, so it moves, blurs and hides behind the fingers with the board.
    TStrongObjectPtr<UTextureRenderTarget2D> Ink;
    TStrongObjectPtr<UMaterialInstanceDynamic> Plate;
    FString InkFor;
    void Letter();
    TArray<FCue> Cues;
    int32 NextCue=0;
    double Time=0, Clock=0, FlashAt=-10, SlateAt=-10, SlateOffAt=-10, SubAt=-10, EndAt=-1;
    FString Sub, Name;
    bool bNamer=false, bSigned=false, bHeld=false, bStarted=false, bFinished=false;

    double Now() const;
    void Fire(int32 Id);
    void Sfx(const TCHAR* Cue,float Lead,float Volume=.8f);
    void Loop(TStrongObjectPtr<UAudioComponent>& Slot,const TCHAR* Cue,float Volume,bool bOn,float Fade);
    void Sign();
    void Seek(double Seconds);
    void Finish();
    bool NameOk() const;
};
