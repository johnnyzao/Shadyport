#pragma once

#include <initializer_list>
#include <string>

// Trust of a contact: marks in pencil on their page. There are no levels. A finished job adds marks, a failed one
// takes them, and refusing or cancelling costs nothing. Pure rules, tested by Tests/TrustRules.cpp.
namespace ShadyportTrust
{
    // Ksum's jobs, in the order he offers them. The numbers are BayHeists::Missions::Job.
    constexpr int KsumJobs[]={1,3,2};
    constexpr int JobCount=3, Gain=2, Loss=2, Limit=30, Lines=3;

    enum EMark : int { Offered, Taken, Done, Failed, Refused, MarkCount };
    constexpr bool IsKsum(int Job)
    {
        for (const int Known : KsumJobs) if (Known==Job) return true;
        return false;
    }

    struct FNote { int Job=0, Mark=Offered; };
    // What happened in the city since the last call. Trust has already changed; the page has not.
    struct FNews { int Job=0; bool bDone=false; int Change=0; };

    struct FContact
    {
        int Trust=0;            // the truth
        int Heard=0;            // marks already on the page
        int Taken=0;            // job accepted on the phone and not finished
        int Queue[JobCount]={KsumJobs[0],KsumJobs[1],KsumJobs[2]}, Waiting=JobCount;
        FNote Page[Lines];
        int Notes=0;
        FNews News[Lines];
        int Fresh=0;

        int Offer() const { return !Taken && Waiting ? Queue[0] : 0; }
        // Somebody is on the line: news to give, or a job to offer.
        bool Calling() const { return Fresh>0 || Offer(); }

        // The server closed a job of his.
        bool Close(int Job,bool bDone)
        {
            if (!IsKsum(Job)) return false;
            const int Before=Trust;
            Trust+=bDone ? Gain : -Loss;
            Trust=Trust<0 ? 0 : Trust>Limit ? Limit : Trust;
            if (Fresh==Lines)
            {
                Heard+=News[0].Change;
                for (int I=1;I<Lines;++I) News[I-1]=News[I];
                --Fresh;
            }
            News[Fresh++]={Job,bDone,Trust-Before};
            if (Taken==Job) Taken=0;
            Drop(Job);
            // A failed job comes back after the others.
            if (!bDone) Queue[Waiting++]=Job;
            return true;
        }
        // Cancelling is the same as refusing: the job goes to the end of the list.
        bool Cancel(int Job)
        {
            if (!Job || Taken!=Job) return false;
            Taken=0;
            Write(Job,Refused);
            Drop(Job);
            Queue[Waiting++]=Job;
            return true;
        }
        // He tells the oldest news and the page takes its marks.
        FNews Hear()
        {
            if (!Fresh) return {};
            const FNews Told=News[0];
            for (int I=1;I<Fresh;++I) News[I-1]=News[I];
            --Fresh;
            Heard=Fresh ? Heard+Told.Change : Trust;
            Write(Told.Job,Told.bDone ? Done : Failed);
            return Told;
        }
        // The offer appears on the page while he explains it.
        void Note() { if (const int Job=Offer()) Write(Job,Offered); }
        bool Answer(bool bTake)
        {
            const int Job=Offer();
            if (!Job) return false;
            Drop(Job);
            if (bTake) Taken=Job;
            else Queue[Waiting++]=Job;
            Write(Job,bTake ? EMark::Taken : Refused);
            return true;
        }

        std::string Encode() const
        {
            std::string Out="1";
            const auto Add=[&Out](int Value) { Out+=','; Out+=std::to_string(Value); };
            for (const int Value : {Trust,Heard,Taken,Waiting}) Add(Value);
            for (int I=0;I<Waiting;++I) Add(Queue[I]);
            Add(Notes);
            for (int I=0;I<Notes;++I) { Add(Page[I].Job); Add(Page[I].Mark); }
            Add(Fresh);
            for (int I=0;I<Fresh;++I) { Add(News[I].Job); Add(News[I].bDone); Add(News[I].Change); }
            return Out;
        }
        // False leaves this contact as it was.
        bool Decode(const std::string& Data)
        {
            int Values[40], Count=0;
            for (std::size_t At=0;At<=Data.size();)
            {
                std::size_t End=Data.find(',',At);
                if (End==std::string::npos) End=Data.size();
                const bool bMinus=At<End && Data[At]=='-';
                const std::size_t First=At+bMinus;
                if (Count==40 || First>=End || End-First>4) return false;
                int Value=0;
                for (std::size_t I=First;I<End;++I)
                {
                    if (Data[I]<'0' || Data[I]>'9') return false;
                    Value=Value*10+Data[I]-'0';
                }
                Values[Count++]=bMinus ? -Value : Value;
                At=End+1;
            }
            int At=0;
            bool bOk=true;
            const auto Take=[&](int Low,int High)
            {
                if (At>=Count || Values[At]<Low || Values[At]>High) { bOk=false; return Low; }
                return Values[At++];
            };
            const auto Job=[&]() { const int Id=Take(0,99); bOk=bOk && IsKsum(Id); return Id; };
            FContact Next;
            Take(1,1);
            Next.Trust=Take(0,Limit);
            Next.Heard=Take(0,Limit);
            Next.Taken=Take(0,99);
            bOk=bOk && (!Next.Taken || IsKsum(Next.Taken));
            Next.Waiting=Take(0,JobCount);
            for (int I=0;bOk && I<Next.Waiting;++I)
            {
                Next.Queue[I]=Job();
                bOk=bOk && Next.Queue[I]!=Next.Taken;
                for (int J=0;J<I;++J) bOk=bOk && Next.Queue[J]!=Next.Queue[I];
            }
            Next.Notes=Take(0,Lines);
            for (int I=0;bOk && I<Next.Notes;++I) { Next.Page[I].Job=Job(); Next.Page[I].Mark=Take(0,MarkCount-1); }
            Next.Fresh=Take(0,Lines);
            for (int I=0;bOk && I<Next.Fresh;++I)
            {
                Next.News[I].Job=Job();
                Next.News[I].bDone=Take(0,1)!=0;
                Next.News[I].Change=Take(-Loss,Gain);
            }
            if (!bOk || At!=Count) return false;
            *this=Next;
            return true;
        }

    private:
        void Drop(int Job)
        {
            int Kept=0;
            for (int I=0;I<Waiting;++I) if (Queue[I]!=Job) Queue[Kept++]=Queue[I];
            Waiting=Kept;
        }
        // One line for each job: an old one leaves by the top when there is no room.
        void Write(int Job,int Mark)
        {
            int Kept=0;
            bool bMove=Mark==Offered;
            for (int I=0;I<Notes;++I)
            {
                if (Page[I].Job==Job && !bMove) { Page[I].Mark=Mark; return; }
                if (Page[I].Job!=Job && !(bMove && Page[I].Mark==Offered)) Page[Kept++]=Page[I];
            }
            Notes=Kept;
            if (Notes==Lines)
            {
                for (int I=1;I<Lines;++I) Page[I-1]=Page[I];
                --Notes;
            }
            Page[Notes++]={Job,Mark};
        }
    };
}
