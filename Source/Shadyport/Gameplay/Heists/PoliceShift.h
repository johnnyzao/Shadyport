#pragma once

#include "../ShadyportCity.h"
#include "../ShadyportRoles.h"
#include <cmath>

namespace BahiaHeists
{
    // One instance per server controller and visit. Call even on skipped TradeStep
    // frames so a new pawn or a pending vault operation cannot bridge a gap.
    class PoliceShift
    {
        double Earned=0, Last=-1, ActiveUntil=-1, MovingSince=0;
        double AnchorX=0, AnchorY=0, PreviousX=0, PreviousY=0;
        bool Tracking=false, Driving=false;

        void Pause()
        {
            Tracking=false;
            ActiveUntil=-1;
        }

    public:
#if defined(UE_BUILD_SHIPPING) && !UE_BUILD_SHIPPING
        // Loopback test only. The final movement and statement still run through TradeStep.
        void PrepareTestBoundary()
        {
            Pause();
            Earned=ShadyportRoles::SalarySeconds-2.;
        }
#endif
        double Seconds() const { return Earned; }

        // The game mode supplies its current controller, world state, player state
        // and pawn. No client time, activity flag, pay amount or saved time.
        template<class Controller,class WorldState,class PlayerState,class Character>
        int32 Step(Controller* PC,const WorldState* GS,const PlayerState* PS,const Character* Runner)
        {
            using namespace ShadyportRoles;
            if (!PC || !PC->HasAuthority() || PC->IsActorBeingDestroyed() ||
                !GS || !GS->bCity || GS->Block || GS->bAlpha ||
                !PS || PS->Profile!=ShadyportCity::Police || PS->bReturning ||
                PS->IsOnlyASpectator() || PS->IsABot() || PS->IsInactive() ||
                !Runner || Runner->Out() || Runner->Downed() || Runner->Tumbling() ||
                (Runner->Ride && (Runner->RideSeat!=0 || Runner->Ride->Driver!=Runner)) ||
                !PC->bHasBase || PC->bVaultRejected || PC->VaultSale || PC->VaultPicks ||
                PC->SaleStart>=0 || PC->Applying || !PC->FieldReady() || PC->Wallet.Credits<0 ||
                PC->Wallet.Credits>ShadyportTrade::Limit-SalaryPay)
            {
                Pause();
                return 0;
            }

            const double Now=GS->GetServerWorldTimeSeconds();
            const bool AtWheel=Runner->Ride!=nullptr;
            const auto Here=AtWheel ? Runner->Ride->GetActorLocation() : Runner->GetActorLocation();
            if (!std::isfinite(Now) || Now<0 || !std::isfinite(Here.X) || !std::isfinite(Here.Y))
            {
                Pause();
                return 0;
            }
            if (Now<=Last) return 0;
            const double From=Last, Dt=Now-From;
            Last=Now;

            // A seat change, missed samples or a teleport is not a patrol.
            // Allow for small movement corrections and bunched network updates.
            const double DX=Here.X-PreviousX, DY=Here.Y-PreviousY;
            const double MaxStep=100.+Dt*(AtWheel ? 10000. : 1800.);
            PreviousX=Here.X;
            PreviousY=Here.Y;
            if (!Tracking || AtWheel!=Driving || Dt>2. || DX*DX+DY*DY>MaxStep*MaxStep)
            {
                Tracking=true;
                Driving=AtWheel;
                AnchorX=Here.X;
                AnchorY=Here.Y;
                ActiveUntil=-1;
                MovingSince=Now;
                return 0;
            }

            // Two horizontal metres from the last qualifying position. A parked
            // officer gets no initial grace from spawning, looking or reconnecting.
            if (DX==0 && DY==0) MovingSince=Now;
            const double X=Here.X-AnchorX, Y=Here.Y-AnchorY;
            double Start=From;
            if (X*X+Y*Y>=200.*200.)
            {
                // At high tick rates the first two metres span several frames.
                // Recover at most half a second, bounded by the last stop and
                // the end of any previously counted interval.
                if (ActiveUntil<From && Dt<.5)
                    Start=FMath::Max(ActiveUntil,FMath::Max(MovingSince,Now-.5));
                AnchorX=Here.X;
                AnchorY=Here.Y;
                ActiveUntil=Now+IdleSeconds;
            }
            // As in B2's AdvanceDuty, count only the part before the idle cutoff.
            if (ActiveUntil<=Start) return 0;
            Earned+=FMath::Min(Now,ActiveUntil)-Start;
            if (Earned<SalarySeconds) return 0;

            // Consume before the reliable statement (also synchronous on a host).
            // The trade value is the old balance minus the new balance.
            Earned-=SalarySeconds;
            PC->Wallet.Credits+=SalaryPay;
            PC->ClientStatement(PC->Wallet.Encode(),-2,-SalaryPay);
            return SalaryPay;
        }
    };
}
