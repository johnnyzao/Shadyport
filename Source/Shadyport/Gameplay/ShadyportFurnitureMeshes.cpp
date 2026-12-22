#include "ShadyportFurnitureMeshes.h"

#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

const ShadyportFurnitureMeshes::FPiece* ShadyportFurnitureMeshes::Find(int32 Model)
{
    static const TMap<int32,const FPiece*> Ready=[]
    {
        TMap<int32,const FPiece*> Out;
        for (const auto& Piece : All())
        {
            const auto Has=[&](const TCHAR* Suffix)
            {
                return FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Shadyport/Environments/Interiors/SM_%s%s"),Piece.Name,Suffix));
            };
            bool bAll=!Out.Contains(Piece.Model) && (!Piece.bClosedMesh || Has(TEXT(""))) && (!Piece.Body || Has(Piece.Body));
            for (const auto& Move : Piece.Moves) bAll=bAll && Has(Move.Suffix);
            for (const auto& Extra : Piece.Extras) bAll=bAll && Has(Extra.Suffix);
            if (bAll) Out.Add(Piece.Model,&Piece);
        }
        return Out;
    }();
    return Ready.FindRef(Model);
}

UStaticMesh* ShadyportFurnitureMeshes::Load(const FPiece& Piece,const TCHAR* Suffix)
{
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Environments/Interiors/SM_%s%s.SM_%s%s"),
        Piece.Name,Suffix,Piece.Name,Suffix));
}
