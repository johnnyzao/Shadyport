#include "FugaPings.h"

#include "Engine/World.h"
#include "FugaCar.h"
#include "FugaCity.h"
#include "FugaGame.h"
#include "GameFramework/PlayerController.h"

namespace
{
    constexpr double MinInterval = .25;
    constexpr double ToggleRadius = 250.0;
    constexpr double AimRange = 24000.0;
    constexpr double MapLimit = 300000.0;

    bool IsAlly(const AFugaGameState& State, const AFugaPlayerState& A, const AFugaPlayerState& B)
    {
        if (&A == &B || A.bReturning || B.bReturning) return false;
        // Patrol is a shared role. Away from the training teams, other visits are independent.
        if (State.bCity) return A.Profile == FugaCity::Police && B.Profile == FugaCity::Police;
        return A.Seat >= 0 && A.Seat < FugaTeams::Capacity &&
            B.Seat >= 0 && B.Seat < FugaTeams::Capacity && A.bEast == B.bEast;
    }

    bool CanMark(const AFugaCharacter& Player)
    {
        const auto* State = Player.GetPlayerState<AFugaPlayerState>();
        return IsValid(State) && !State->bReturning && Player.IsPlayerControlled() && !Player.Out();
    }

    bool IsInMap(const FVector& Point)
    {
        return !Point.ContainsNaN() && FMath::Abs(Point.X) <= MapLimit && FMath::Abs(Point.Y) <= MapLimit;
    }

    bool TraceScenery(const AFugaCharacter& Player, const FVector& Start, const FVector& End, FHitResult& Hit)
    {
        // A ping marks a fixed point in the scenery. It never acquires or tracks another player.
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(FugaPing), true, &Player);
        const FCollisionObjectQueryParams Objects(ECC_WorldStatic);
        return Player.GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, Objects, Query);
    }

    FVector ResolveMapPoint(const AFugaCharacter& Player, const FVector& Point)
    {
        FHitResult Hit;
        // Keep the requested XY on the map, including charted water beyond the walkable shore.
        const FVector Top(Point.X, Point.Y, 50000.0);
        const FVector Bottom(Point.X, Point.Y, -12000.0);
        return TraceScenery(Player, Top, Bottom, Hit)
            ? Hit.ImpactPoint : FVector(Point.X, Point.Y, 0.0);
    }
}

bool FugaPings::Aim(AFugaCharacter& Player, const APlayerController& Controller)
{
    if (Player.GetController() != &Controller || !Controller.IsLocalController() || !CanMark(Player))
        return false;
    FVector Origin;
    FRotator Rotation;
    Controller.GetPlayerViewPoint(Origin, Rotation);
    Player.ServerFugaPing(false, Origin, Rotation.Vector());
    return true;
}

bool FugaPings::Mark(AFugaCharacter& Player, const FVector& WorldPoint)
{
    if (!Player.IsLocallyControlled() || !CanMark(Player) || !IsInMap(WorldPoint))
        return false;
    Player.ServerFugaPing(true, FVector(WorldPoint.X, WorldPoint.Y, 0.0), FVector::ZeroVector);
    return true;
}

bool FugaPings::AreAllies(const AFugaCharacter& Observer, const AFugaCharacter& Other)
{
    const auto* State = Observer.GetWorld()->GetGameState<AFugaGameState>();
    const auto* A = Observer.GetPlayerState<AFugaPlayerState>();
    const auto* B = Other.GetPlayerState<AFugaPlayerState>();
    return Observer.GetWorld() == Other.GetWorld() && IsValid(State) && IsValid(A) && IsValid(B) &&
        !Observer.IsBot() && !Other.IsBot() && IsAlly(*State, *A, *B);
}

TArray<FugaPings::FMarker> FugaPings::Active(const AFugaCharacter& Player)
{
    TArray<FMarker> Result;
    if (Player.ReceivedPings.IsEmpty() || !Player.IsLocallyControlled()) return Result;
    const auto* State = Player.GetWorld()->GetGameState<AFugaGameState>();
    const auto* Local = Player.GetPlayerState<AFugaPlayerState>();
    if (!IsValid(State) || !IsValid(Local) || Local->bReturning) return Result;

    const double Now = State->GetServerWorldTimeSeconds();
    for (const FMarker& Marker : Player.ReceivedPings)
    {
        if (Marker.ExpiresAt <= Now) continue;
        const bool bPresentAlly = !Marker.bOwn && State->PlayerArray.ContainsByPredicate([&](const auto& Entry)
        {
            const auto* Author = Cast<AFugaPlayerState>(Entry.Get());
            return IsValid(Author) && Author->GetPlayerId() == Marker.AuthorId && IsAlly(*State, *Local, *Author);
        });
        if (Marker.bOwn || bPresentAlly) Result.Add(Marker);
    }
    return Result;
}

void AFugaCharacter::ServerFugaPing_Implementation(bool bFromMap, FVector_NetQuantize Request,
                                                    FVector_NetQuantizeNormal Direction)
{
    if (!CanMark(*this) || !IsInMap(Request)) return;
    const auto* State = GetWorld()->GetGameState<AFugaGameState>();
    if (!IsValid(State)) return;

    const double Now = State->GetServerWorldTimeSeconds();
    if (Now < NextPingAt) return;
    NextPingAt = Now + MinInterval;

    FVector Point;
    if (bFromMap)
    {
        Point = ResolveMapPoint(*this, Request);
    }
    else
    {
        // A remote server does not run the local chase camera. Accept the submitted
        // view only near the controlled pawn or car, then resolve the ray on the server.
        const FVector Reference = Ride ? Ride->GetActorLocation() + FVector(0, 0, 120) : GetPawnViewLocation();
        const double ViewAllowance = Ride ? 1600.0 : 320.0;
        if (FVector::DistSquared(Request, Reference) > FMath::Square(ViewAllowance) ||
            Direction.ContainsNaN() || !FMath::IsNearlyEqual(Direction.SizeSquared(), 1.0, .02))
            return;

        const FVector End = Request + Direction * AimRange;
        FHitResult Hit;
        Point = TraceScenery(*this, Request, End, Hit)
            ? Hit.ImpactPoint : ResolveMapPoint(*this, End);
    }
    if (!IsInMap(Point)) return;

    const bool bRemove = LastPingExpiresAt > Now &&
        FVector::DistSquared2D(LastPingPoint, Point) <= FMath::Square(ToggleRadius);
    LastPingPoint = Point;
    LastPingExpiresAt = bRemove ? 0.0 : Now + FugaPings::Lifetime;

    const auto* Author = GetPlayerState<AFugaPlayerState>();
    for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        const auto* PC = It->Get();
        auto* Recipient = PC ? Cast<AFugaCharacter>(PC->GetPawn()) : nullptr;
        if (Recipient && (Recipient == this || FugaPings::AreAllies(*this, *Recipient)))
            Recipient->ClientFugaPing(Author->GetPlayerId(), Author->GetPlayerName(), Point, LastPingExpiresAt);
    }
}

void AFugaCharacter::ClientFugaPing_Implementation(int32 AuthorId, const FString& Author, FVector_NetQuantize Point,
                                                    double ExpiresAt)
{
    const double Now = Clock();
    ReceivedPings.RemoveAll([&](const FugaPings::FMarker& Marker)
    {
        return Marker.AuthorId == AuthorId || Marker.ExpiresAt <= Now;
    });

    const auto* Local = GetPlayerState<AFugaPlayerState>();
    if (ExpiresAt > Now && Local)
        ReceivedPings.Add({Point, Author, AuthorId, ExpiresAt, Local->GetPlayerId() == AuthorId});
}
