#include "ShadyportText.h"
#include "ShadyportSettings.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Crc.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"

namespace
{
    using ShadyportText::ELanguage;

    struct FEntry { const TCHAR* English; const TCHAR* Local; };
    constexpr FEntry Portuguese[]={
#include "ShadyportPortuguese.inl"
    };
    // Follows accents, which FString::ToUpper does not.
    FString Upper(const FString& Value) { return FText::FromString(Value).ToUpper().ToString(); }
    constexpr TCHAR LanguageKey[]=TEXT("Language");

    // FString keys ignore case by default. "Active" and "ACTIVE" are different captions here.
    struct FExactKeys : TDefaultMapKeyFuncs<FString,FString,false>
    {
        static bool Matches(const FString& A,const FString& B) { return A.Equals(B,ESearchCase::CaseSensitive); }
        static uint32 GetKeyHash(const FString& Key) { return FCrc::StrCrc32(*Key); }
    };
    using FExactMap=TMap<FString,FString,FDefaultSetAllocator,FExactKeys>;

    // A line built with Printf: literal, value, literal, value, literal.
    struct FTemplate
    {
        TArray<FString> English, Local;
        TArray<TCHAR> Kinds;
        int32 Weight=0;

        static TArray<FString> Cut(const FString& Format,TArray<TCHAR>& Kinds)
        {
            TArray<FString> Parts;
            FString Part;
            for (int32 I=0;I<Format.Len();++I)
            {
                if (Format[I]!='%') { Part.AppendChar(Format[I]); continue; }
                int32 End=I+1;
                while (End<Format.Len() && (FChar::IsDigit(Format[End]) || Format[End]=='.')) ++End;
                if (End>=Format.Len()) break;
                if (Format[End]=='%') Part.AppendChar('%');
                else
                {
                    Parts.Add(MoveTemp(Part));
                    Part.Reset();
                    Kinds.Add(Format[End]);
                }
                I=End;
            }
            Parts.Add(MoveTemp(Part));
            return Parts;
        }

        static bool Fits(const FString& Value,TCHAR Kind)
        {
            if (Value.IsEmpty()) return false;
            if (Kind=='s') return true;
            for (const TCHAR C : Value)
                if (!FChar::IsDigit(C) && C!='-' && C!='+' && !(Kind=='f' && C=='.')) return false;
            return true;
        }

        bool Read(const FString& Line,TArray<FString>& Values) const
        {
            // StartsWith and EndsWith are false for an empty string.
            if (!English[0].IsEmpty() && !Line.StartsWith(English[0],ESearchCase::CaseSensitive)) return false;
            int32 At=English[0].Len();
            for (int32 I=0;I<Kinds.Num();++I)
            {
                const FString& Next=English[I+1];
                int32 End;
                if (I+1==Kinds.Num())
                {
                    End=Line.Len()-Next.Len();
                    if (End<At || (!Next.IsEmpty() && !Line.EndsWith(Next,ESearchCase::CaseSensitive))) return false;
                }
                else
                {
                    End=Next.IsEmpty() ? INDEX_NONE : Line.Find(Next,ESearchCase::CaseSensitive,ESearchDir::FromStart,At);
                    if (End==INDEX_NONE) return false;
                }
                Values.Add(Line.Mid(At,End-At));
                if (!Fits(Values.Last(),Kinds[I])) return false;
                At=End+Next.Len();
            }
            return true;
        }
    };

    struct FBook
    {
        FExactMap Exact, Capitals, Seen;
        TArray<FTemplate> Templates;

        FBook()
        {
            for (const FEntry& Entry : Portuguese)
            {
                const FString English(Entry.English);
                if (!English.Contains(TEXT("%")))
                {
                    Exact.Add(English,Entry.Local);
                    const FString Heading=Upper(English);
                    if (!Capitals.Contains(Heading)) Capitals.Add(Heading,Entry.Local);
                    continue;
                }
                FTemplate Line;
                TArray<TCHAR> Check;
                Line.English=FTemplate::Cut(English,Line.Kinds);
                Line.Local=FTemplate::Cut(Entry.Local,Check);
                if (!ensureMsgf(Check==Line.Kinds,TEXT("ShadyportPortuguese: values differ in \"%s\""),*English)) continue;
                for (const FString& Part : Line.English) Line.Weight+=Part.Len();
                Templates.Add(MoveTemp(Line));
            }
            // The most specific line wins.
            Templates.StableSort([](const FTemplate& A,const FTemplate& B) { return A.Weight>B.Weight; });
        }

        bool Whole(const FString& Line,FString& Result)
        {
            if (const FString* Found=Exact.Find(Line)) { Result=*Found; return true; }
            for (const FTemplate& Candidate : Templates)
            {
                TArray<FString> Values;
                if (!Candidate.Read(Line,Values)) continue;
                Result=Candidate.Local[0];
                for (int32 I=0;I<Values.Num();++I)
                    Result+=(Candidate.Kinds[I]=='s' ? Translate(Values[I]) : Values[I])+Candidate.Local[I+1];
                return true;
            }
            // Headings capitalise a caption that is stored in sentence case.
            if (Line.Len()>2 && Upper(Line).Equals(Line,ESearchCase::CaseSensitive))
                if (const FString* Found=Capitals.Find(Line)) { Result=Upper(*Found); return true; }
            return false;
        }

        // Captions joined on screen: "E   Open trunk", "Ember  ·  Pistol", "Wrap   /   Done".
        static int32 Gap(const FString& Line,int32 At)
        {
            int32 End=At,Spaces=0;
            bool bMark=false;
            for (;End<Line.Len();++End)
            {
                const TCHAR C=Line[End];
                if (C==' ') ++Spaces;
                else if (C==0x00B7 || (C=='/' && Spaces)) bMark=true;
                else break;
            }
            return Spaces>1 || (bMark && Spaces) ? End : At;
        }

        FString Translate(const FString& Source)
        {
            int32 First=0,Last=Source.Len();
            while (First<Last && FChar::IsWhitespace(Source[First])) ++First;
            while (Last>First && FChar::IsWhitespace(Source[Last-1])) --Last;
            bool bLetters=false;
            for (int32 I=First;I<Last && !bLetters;++I) bLetters=FChar::IsAlpha(Source[I]);
            if (!bLetters) return Source;

            const FString Line=Source.Mid(First,Last-First);
            FString Result;
            if (!Whole(Line,Result))
            {
                // Split at the widest gaps first: "4   Dock · Sell" keeps "Dock · Sell" together.
                int32 Widest=0;
                for (int32 I=0;I<Line.Len();)
                {
                    const int32 End=Line[I]==' ' ? Gap(Line,I) : I;
                    Widest=FMath::Max(Widest,End-I);
                    I=FMath::Max(End,I+1);
                }
                int32 Start=0;
                for (int32 I=0;Widest && I<Line.Len();)
                {
                    const int32 End=Line[I]==' ' ? Gap(Line,I) : I;
                    if (End-I<Widest) { I=FMath::Max(End,I+1); continue; }
                    if (I>Start) Result+=Translate(Line.Mid(Start,I-Start));
                    Result+=Line.Mid(I,End-I);
                    Start=I=End;
                }
                if (!Start) Result=Line;
                else if (Start<Line.Len()) Result+=Translate(Line.Mid(Start));
            }
            return Source.Left(First)+Result+Source.Mid(Last);
        }

        const FString& Get(const FString& Source)
        {
            if (const FString* Found=Seen.Find(Source)) return *Found;
            // Distances and prices keep producing new lines.
            if (Seen.Num()>=2048) Seen.Reset();
            return Seen.Add(Source,Translate(Source));
        }
    };

    FBook& Book()
    {
        static FBook Instance;
        return Instance;
    }

    ELanguage Read()
    {
        FString Forced;
        if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportLanguage="),Forced))
            return Forced.StartsWith(TEXT("pt")) ? ELanguage::Portuguese : ELanguage::English;
        int32 Saved=0;
        if (ShadyportSettings::UsesFile()) GConfig->GetInt(ShadyportSettings::Section,LanguageKey,Saved,GGameUserSettingsIni);
        return Saved>0 && Saved<int32(ELanguage::Count) ? ELanguage(Saved) : ELanguage::English;
    }

    ELanguage& Chosen()
    {
        static ELanguage Language=Read();
        return Language;
    }

    // English source of each lettering in the world.
    TMap<TWeakObjectPtr<UTextRenderComponent>,FString>& Signs()
    {
        static TMap<TWeakObjectPtr<UTextRenderComponent>,FString> Sources;
        return Sources;
    }

    // Lettering saved in the map is not registered yet.
    void AdoptSigns(UWorld* World)
    {
        if (!World || !FApp::CanEverRender()) return;
        for (auto It=Signs().CreateIterator();It;++It) if (!It.Key().IsValid()) It.RemoveCurrent();
        for (TObjectIterator<UTextRenderComponent> It;It;++It)
            if (It->GetWorld()==World && !Signs().Contains(*It)) ShadyportText::Sign(**It,*It->Text.ToString());
    }

    FDelayedAutoRegisterHelper SignsAtStart(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        FCoreUObjectDelegates::PostLoadMapWithWorld.AddStatic(&AdoptSigns);
    });
}

ELanguage ShadyportText::Current() { return Chosen(); }

const TCHAR* ShadyportText::Name(ELanguage Language)
{
    return Language==ELanguage::Portuguese ? TEXT("Português") : TEXT("English");
}

void ShadyportText::Step(int32 Direction)
{
    constexpr int32 Count=int32(ELanguage::Count);
    Chosen()=ELanguage((int32(Chosen())+Direction%Count+Count)%Count);
    for (const auto& Entry : Signs())
        if (auto* Text=Entry.Key.Get()) Text->SetText(FText::FromString(Show(Entry.Value)));
    if (!ShadyportSettings::UsesFile()) return;
    GConfig->SetInt(ShadyportSettings::Section,LanguageKey,int32(Chosen()),GGameUserSettingsIni);
    ShadyportSettings::Commit();
}

FString ShadyportText::Show(const FString& Source)
{
    if (Portuguese()) return Book().Get(Source);
    FString Line=Source;
    for (int32 Mark;(Mark=Line.Find(TEXT("##"),ESearchCase::CaseSensitive))!=INDEX_NONE;)
    {
        int32 End=Mark+2;
        while (End<Line.Len() && FChar::IsAlpha(Line[End])) ++End;
        Line.RemoveAt(Mark,End-Mark);
    }
    return Line;
}

void ShadyportText::Sign(UTextRenderComponent& Text,const TCHAR* Source)
{
    const FString& Line=Signs().Add(&Text,Source);
    Text.SetText(FText::FromString(Show(Line)));
}
