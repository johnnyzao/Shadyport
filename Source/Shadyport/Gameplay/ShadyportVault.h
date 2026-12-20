#pragma once

// Local, single-writer journal. The profile format and the network payload stay unchanged.
namespace ShadyportVault
{
    constexpr int Reserve=-5, Delivered=-6, Quote=-7, Cancel=-8;
    enum class EKind { Payment, Picks, Offer, Conflict };

    template<class Text> struct TRecord
    {
        EKind Kind=EKind::Payment;
        Text Revision,Before,After;
    };

    // Store owns the exclusive file handle for the entire visit, including recovery.
    // A snapshot is cumulative, so queued reliable statements can extend a pending
    // payment without ever reapplying a delta or resuming a rejected visit.
    template<class Text> struct TJournal
    {
        Text Revision,Current,PendingAfter;
        bool Rejected=false;
        bool Pending=false;
        bool Claim=false;
        bool Claimed=false;
        bool Offered=false;
        bool Conflict=false;

        template<class Store> bool Open(Store& Files)
        {
            if (!Files.Read(Current,Revision)) return false;
            TRecord<Text> R;
            bool Found=false;
            if (!Files.LoadRecord(R,Found)) return false;
            if (!Found) return true;
            if (R.Kind==EKind::Conflict || R.Kind==EKind::Offer) return false;
            // A quote is not a payment. An interrupted handoff after debit
            // needs explicit reconciliation, never an automatic second grant.
            if (R.Kind==EKind::Picks)
                return Current==R.Before && Revision==R.Revision && Files.Clear();
            if (Current!=R.After)
            {
                if (Current!=R.Before || Revision!=R.Revision || !Files.Replace(R.After) ||
                    !Files.Read(Current,Revision) || Current!=R.After) return false;
            }
            return Files.Clear();
        }

        template<class Store> bool Apply(Store& Files,const Text& Next,int Job)
        {
            if (Rejected)
            {
                if (Pending && Job>=-2 && Job!=-1 && Files.AddsReward(PendingAfter,Next))
                {
                    PendingAfter=Next;
                    Files.Stage({Conflict ? EKind::Conflict : EKind::Payment,Revision,Current,Next});
                }
                return false;
            }
            Text Disk,Stamp;
            const bool Read=Files.Read(Disk,Stamp);
            Conflict=Read && (Disk!=Current || Stamp!=Revision);
            if (Job==Cancel)
            {
                if (!Read || Conflict || Claim) return Reject();
                if (!Offered) return true;
                Offered=false;
                Rejected=!Files.Clear();
                return !Rejected;
            }
            if (Job==Quote || Job==Reserve)
            {
                if (!Read || Conflict || Claim || Offered || Next==Current || (Job==Reserve && Claimed) ||
                    !Files.Stage({Job==Quote ? EKind::Offer : EKind::Picks,Revision,Current,Next}))
                    return Reject();
                if (Job==Quote) { Offered=true; return true; }
                Claim=Claimed=true;
            }
            else
            {
                // A failed claim must never become a recoverable debit.
                if (Claim && Job!=Delivered) return Reject();
                if (Job==Delivered && !Claim) return Reject();
                Pending=true;
                PendingAfter=Next;
                if (!Files.Stage({Conflict ? EKind::Conflict : EKind::Payment,Revision,Current,Next}) ||
                    !Read || Conflict) return Reject();
                Offered=Claim=false;
            }
            if (Next!=Current && (!Files.Replace(Next) || !Files.Read(Disk,Stamp) || Disk!=Next))
                return Reject();
            Current=Next;
            Revision=Stamp;
            if (!Claim && !Files.Clear()) return Reject();
            Pending=false;
            return true;
        }

        bool Reject() { Rejected=true; return false; }
    };
}

#if defined(UE_BUILD_SHIPPING)
#include "HAL/PlatformFile.h"

class FShadyportVaultSession
{
public:
    bool Open();
    bool Read(FString& Data,FString& Revision) const;
    bool LoadRecord(ShadyportVault::TRecord<FString>& Record,bool& Found) const;
    bool AddsReward(const FString& Before,const FString& After) const;
    bool Stage(const ShadyportVault::TRecord<FString>& Record) const;
    bool Clear() const;
    bool Replace(const FString& Data) const;
    bool Locked() const { return Lock.IsValid(); }
    bool NeedsRecovery() const;
    ShadyportVault::TJournal<FString> Journal;
private:
    FString Path;
    TUniquePtr<IFileHandle> Lock;
};
#endif
