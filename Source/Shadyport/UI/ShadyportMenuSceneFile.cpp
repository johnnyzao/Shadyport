#include "ShadyportMenuScene.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"

// The folder of the POLICE FILE page on its bench by the right wall: the shot, the cover, the sheets and what is printed on them.
// The page itself is ShadyportPoliceFile. Tests/file_page.py compares these measures with
// Assets/Interface/Menu/Basement/File/pose.json. Meshes: X right, Y towards the reader.
namespace MenuFile
{
    using namespace ShadyportPoliceFile;

    // Same place as MenuScene::Origin.
    const FVector Base(0,60000,0);
    // Middle of the fold on the bench. The reader looks along +Y and the folder lies a little turned.
    const FVector Folder(-60,410,78.05);
    constexpr double Lean=2.5;
    const FVector Hinge(0,0,.98),Sheet(13.3,0,.94); // from the fold
    constexpr double SheetTurn=.35,Shut=180*.996;
    // The picture approved on 2026-12-22.
    const FVector Eye(-60,348,157),Aim(-59.7,412.2,78.5);
    constexpr double Angle=39.5;
    // In the order of EFilePiece.
    const TCHAR* const Tags[]={TEXT("FileCover"),TEXT("FileLeft"),TEXT("FilePhoto"),TEXT("FileClips"),TEXT("FileStamp"),TEXT("FileRight"),TEXT("FileUnder")};
    enum EFilePiece : int32 { PieceCover,PieceLeft,PiecePhoto,PieceClips,PieceStamp,PieceRight,PieceUnder,FilePieceCount };
    static_assert(UE_ARRAY_COUNT(Tags)==FilePieceCount);
    // The piece that shows each picture, in the order of EPicture.
    constexpr int32 Shows[]={PieceLeft,PieceRight,PieceUnder,PieceStamp,PiecePhoto};
    static_assert(UE_ARRAY_COUNT(Shows)==PictureCount);

    double Soft(double T) { return FMath::SmoothStep(0.,1.,T); }
    FTransform Bench() { return FTransform(FRotator(0,180+Lean,0),Base+Folder); }
}

void AShadyportMenuScene::FindFile(AActor& Item,UStaticMeshComponent& Part)
{
    using namespace MenuFile;
    FilePart.SetNum(FilePieceCount);
    FileInk.SetNum(PictureCount);
    for (int32 I=0;I<FilePieceCount;++I)
        if (Item.ActorHasTag(MenuFile::Tags[I]))
        {
            FilePart[I]=&Part;
            for (int32 P=0;P<PictureCount;++P) if (Shows[P]==I) FileInk[P]=Part.CreateDynamicMaterialInstance(0);
        }
}

void AShadyportMenuScene::FilePapers(const ShadyportPoliceFile::FDossier& Page)
{
    for (int32 P=0;P<ShadyportPoliceFile::PictureCount;++P) FilePaper[P]=Page.Paper(ShadyportPoliceFile::EPicture(P));
}

// The camera passes the character on the right and turns to the bench.
void AShadyportMenuScene::FilmFile(FVector& Eye,FVector& Target,double& Angle,double Way) const
{
    if (Way<=0) return;
    const double Stay=1-Way;
    Eye=Eye*(Stay*Stay*Stay)+FVector(-330,70,124)*(3*Stay*Stay*Way)+FVector(-110,235,178)*(3*Stay*Way*Way)+MenuFile::Eye*(Way*Way*Way);
    Target=FMath::Lerp(Target,MenuFile::Aim,FMath::SmoothStep(0.,1.,Way*1.12));
    Angle=FMath::Lerp(Angle,MenuFile::Angle,Way);
}

void AShadyportMenuScene::FocusFile(const FVector& Eye,FPostProcessSettings& Picture,double Way) const
{
    if (Way<=0) return;
    Picture.DepthOfFieldFocalDistance=FMath::Lerp(double(Picture.DepthOfFieldFocalDistance),FVector::Dist(Eye,MenuFile::Aim),FMath::Min(1.,Way*1.5));
    Picture.DepthOfFieldFstop=Picture.DepthOfFieldFstop*FMath::Pow(7.,Way);
}

// Cover, sheets and their pictures, always in the same frame. Nothing is touched while the camera is with the character.
void AShadyportMenuScene::MoveFile()
{
    using namespace MenuFile;
    const bool bRests=Dossier.Fly<=0;
    if (bRests && bFileRests) return;
    // Tick can run before the basement has supplied the folder and its materials.
    if (FilePart.Num()!=FilePieceCount || FileInk.Num()!=PictureCount) return;
    bFileRests=bRests;
    const FTransform Table=Bench();
    const auto Put=[&](int32 Piece,const FTransform& Place) { if (auto* Part=FilePart[Piece].Get()) Part->SetWorldTransform(Place*Table); };
    const FTransform Cover(FQuat(FVector::YAxisVector,FMath::DegreesToRadians(Shut*(1-Soft(Dossier.Open)))),Hinge);
    for (const int32 Piece : {PieceCover,PieceLeft,PiecePhoto,PieceClips,PieceStamp}) Put(Piece,Cover);
    // The near edge curls up and the sheet comes towards the reader, out of the picture.
    const double K=Dossier.Turn,Lift=Soft(K/.3),Pull=FMath::Pow(FMath::Max(0.,(K-.1)/.9),1.8);
    Put(PieceRight,FTransform(FRotator(0,SheetTurn-7*Pull,0),MenuFile::Sheet+FVector(2*Pull,66*Pull,Lift+5*Pull)));
    Put(PieceUnder,FTransform(FRotator(0,SheetTurn,0),MenuFile::Sheet-FVector(0,0,.07*(1-Soft(K)))));
    if (auto* Below=FilePart[PieceUnder].Get();Below && Below->IsVisible()!=(K>0)) Below->SetVisibility(K>0);
    if (FileInk[Right]) FileInk[Right]->SetScalarParameterValue(TEXT("Lift"),Lift);
    for (int32 P=0;P<PictureCount;++P)
    {
        UTexture* Now=FilePaper[P].Get();
        if (!FileInk[P] || FileShown[P]==Now) continue;
        FileShown[P]=Now;
        if (Now) FileInk[P]->SetTextureParameterValue(TEXT("Page"),Now);
        else FileInk[P]->ClearParameterValues();
    }
}

bool AShadyportMenuScene::FileEdge(FVector2D& At) const
{
    using namespace MenuFile;
    return Project(Bench().TransformPosition(FVector(MenuFile::Sheet.X,17.1,0))-Base,At);
}
