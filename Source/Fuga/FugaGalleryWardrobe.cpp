#include "FugaGallery.h"
#include "FugaPeople.h"
#include "FugaLook.h"
#include "FugaWardrobe.h"
#include "Components/SkeletalMeshComponent.h"

bool AFugaGallery::Customizable() const
{
    return !bCompare && Items.IsValidIndex(Selected) && Items[Selected].Kind == EExhibit::Person &&
        FugaLook::Supports(Items[Selected].Name);
}

void AFugaGallery::RememberLook()
{
    TArray<int32> State=Outfit;
    State.Append(FaceDraft);
    if (!DressHistory.IsEmpty() && DressHistory.Last()==State) return;
    if (DressHistory.Num()>=24) DressHistory.RemoveAt(0);
    DressHistory.Add(MoveTemp(State));
}
void AFugaGallery::UndoLook()
{
    if (DressHistory.IsEmpty()) return;
    const auto State=DressHistory.Pop();
    Outfit.Reset();
    FaceDraft.Reset();
    Outfit.Append(State.GetData(),FugaWardrobe::SlotCount);
    FaceDraft.Append(State.GetData()+FugaWardrobe::SlotCount,FugaLook::FaceSlotCount);
    Status.Reset();
    PreviewDraft();
}
int32 AFugaGallery::DressValue(int32 Id) const
{
    return Id==FugaPeople::Shoes ? FaceDraft[FugaPeople::ShoeField] : Outfit[Id];
}
void AFugaGallery::DressCategory(int32 Id)
{
    if (bFaceMode) FaceSlot=Id;
    else Slot=Id;
    Status.Reset();
    FrameWardrobe();
}
void AFugaGallery::OpenCollection(int32 Mode)
{
    bSets=Mode==2;
    const bool Face=Mode==1;
    const bool Toggle=Face!=bFaceMode;
    bFaceMode=Face;
    if (bSets) Slot=0;
    if (Toggle) PreviewDraft();
    Status.Reset();
    FrameWardrobe();
}

void AFugaGallery::FrameWardrobe()
{
    const double Height = FMath::Max(150., Items[Selected].Height);
    if (bFaceMode)
    {
        const bool Human=FugaPeople::Supports(Items[Selected].Name);
        Lift=Height*(Human ? .829 : .835);
        Zoom=Human ? .206 : .282;
        Yaw=Human ? -3 : 10;
        Pitch=Human ? -4.5 : 2;
        return;
    }
    const double FrameFocus[] = {.475, .827, .696, .70, .49, .113};
    const double DetailZoom[] = {.812, .365, .50, .495, .395, .335};
    static_assert(UE_ARRAY_COUNT(FrameFocus)==FugaPeople::Shoes+1 && UE_ARRAY_COUNT(DetailZoom)==FugaPeople::Shoes+1);
    Lift = Height * FrameFocus[Slot];
    Zoom = DetailZoom[Slot];
    Yaw = Slot == 3 ? 195. : 17.;
    Pitch = Slot == 0 ? 3. : 2.;
}

void AFugaGallery::PreviewDraft(int32 ChangedSlot)
{
    auto* Skin=Display[0]->FindComponentByClass<USkeletalMeshComponent>();
    TArray<int32> Visible=Outfit;
    if (bFaceMode)
    {
        Visible[1]=0;
        if (FugaPeople::Supports(Items[Selected].Name)) Visible[2]=Visible[3]=0;
        else if (Visible[2]==2 || Visible[2]==4) Visible[2]=0;
    }
    if (FugaWardrobe::ChangesBody(ChangedSlot))
        FugaLook::PreviewFace(Skin, Items[Selected].Name, Visible, FaceDraft);
    FugaWardrobe::Apply(Skin, Visible, ChangedSlot);
}

void AFugaGallery::ChooseFace(int32 Category,int32 Choice)
{
    if (!bFitting || !bFaceMode || Display.IsEmpty() || !FaceDraft.IsValidIndex(Category)) return;
    FaceSlot=Category;
    if (Choice<0 || Choice>=FugaPeople::Limit(Items[Selected].Name,Category) || FaceDraft[Category]==Choice) return;
    RememberLook();
    FaceDraft[Category]=Choice;
    Status.Reset();
    PreviewDraft(0);
}

void AFugaGallery::DressChoice(int32 InSlot, int32 Choice)
{
    if (bFitting && InSlot==FugaPeople::Shoes && FugaPeople::Supports(Items[Selected].Name))
    {
        if (Choice<0 || Choice>=FugaLook::FaceChoiceCount || DressValue(InSlot)==Choice) return;
        RememberLook();
        FaceDraft[FugaPeople::ShoeField]=Choice;
        PreviewDraft(0);
        Status.Reset();
        return;
    }
    if (!bFitting || !Outfit.IsValidIndex(InSlot) || Choice < 0 || Choice >= FugaWardrobe::Count(InSlot)) return;
    if (Slot != InSlot)
    {
        Slot = InSlot;
        FrameWardrobe();
    }
    if (Outfit[Slot] == Choice || Display.IsEmpty()) return;
    RememberLook();
    Outfit[Slot] = Choice;
    Status.Reset();
    PreviewDraft(Slot);
}

void AFugaGallery::DressPreset(int32 Preset)
{
    if (!bFitting || Display.IsEmpty()) return;
    TArray<int32> Values = FugaWardrobe::Preset(Preset);
    if (Values.IsEmpty()) return;
    RememberLook();
    Outfit = MoveTemp(Values);
    Slot = 0;
    Status.Reset();
    FrameWardrobe();
    PreviewDraft();
}

void AFugaGallery::Dress(FKey Key)
{
    if (!Customizable() || Display.IsEmpty()) return;
    auto* Skin = Display[0]->FindComponentByClass<USkeletalMeshComponent>();
    if (!Skin) return;
    const FString& Name = Items[Selected].Name;
    if (!bFitting)
    {
        bFitting = true;
        bSets=false;
        DressHistory.Reset();
        bFaceMode = FugaPeople::Supports(Name);
        FaceSlot = bFaceMode ? FugaPeople::Shape : 0;
        FaceDraft = SavedFace = FugaLook::ReadFace(Name);
        Slot = 0;
        Status.Reset();
        SavedOutfit = FugaLook::Read(Name);
        EquippedAvatar = FugaLook::Active();
        Outfit = SavedOutfit;
        if (bFaceMode) PreviewDraft();
        FrameWardrobe();
        return;
    }

    if ((Key==EKeys::PageUp || Key==EKeys::PageDown) && FugaPeople::Supports(Name))
    {
        const FString Other=Name==TEXT("Duarte") ? TEXT("Leonor") : TEXT("Duarte");
        int32 Next=Items.IndexOfByPredicate([&](const FFugaEntry& Entry){return Entry.Group==3 && Entry.Name==Other;});
        if (Next==INDEX_NONE) return;
        if (Outfit!=SavedOutfit || FaceDraft!=SavedFace)
        {
            Status=TEXT("Guarda ou cancela antes de mudar de personagem");
            return;
        }
        const bool Face=bFaceMode, Sets=bSets;
        const int32 Previous=Face ? FaceSlot : Slot;
        Inspect(Next,false);
        Action(EKeys::V);
        OpenCollection(Sets ? 2 : Face ? 1 : 0);
        DressCategory(Previous);
        return;
    }
    if (Key == EKeys::Enter)
    {
        if (!FugaLook::SaveProfile(Name, Outfit, FaceDraft))
        {
            Status = TEXT("Erro ao guardar o visual");
            return;
        }
        SavedOutfit = Outfit;
        SavedFace = FaceDraft;
        EquippedAvatar = Name;
        if (bFaceMode) { bFaceMode=false; PreviewDraft(1); }
        if (auto* A = Mannequins.FindRef(Selected).Get())
            FugaLook::Apply(A->FindComponentByClass<USkeletalMeshComponent>(), Name, Outfit);
        Status = TEXT("Guardado · equipado em solo");
        bFitting = false;
    }
    else if (Key == EKeys::Escape || Key == EKeys::RightMouseButton || Key == EKeys::V)
    {
        Outfit = SavedOutfit;
        FaceDraft = SavedFace;
        FugaLook::Apply(Skin, Name, Outfit);
        bFitting = false;
        Status.Reset();
    }
    else if (Key == EKeys::Tab)
    {
        OpenCollection(bFaceMode ? 0 : 1);
    }
    else if (Key==EKeys::Z) UndoLook();
    else if (Key==EKeys::C) OpenCollection(bSets ? 0 : 2);
    else if (bSets && (Key==EKeys::Right || Key==EKeys::Left))
    {
        const int32 Count=FugaWardrobe::PresetCount();
        int32 Index=0;
        while (Index<Count && FugaWardrobe::Preset(Index)!=Outfit) ++Index;
        DressPreset(Index==Count ? 0 : (Index+Count+(Key==EKeys::Right ? 1 : -1))%Count);
    }
    else if (bFaceMode)
    {
        const bool Human=FugaPeople::Supports(Name);
        const int32 Rows=Human ? FugaPeople::FaceRows : FugaLook::FaceSlotCount;
        const int32 N=FugaPeople::Limit(Name,FaceSlot);
        if (Key==EKeys::Up || Key==EKeys::Down)
        {
            const int32 Delta=Key==EKeys::Up ? -1 : 1;
            if (Human)
            {
                static constexpr int32 Order[]={FugaPeople::Shape,1,0,2,3};
                int32 Pos=0;
                while (Pos<4 && Order[Pos]!=FaceSlot) ++Pos;
                FaceSlot=Order[(Pos+5+Delta)%5];
            }
            else FaceSlot=(FaceSlot+Rows+Delta)%Rows;
        }
        else if (Key==EKeys::Left || Key==EKeys::Right)
            ChooseFace(FaceSlot,(FaceDraft[FaceSlot]+N+(Key==EKeys::Left ? -1 : 1))%N);
        else if (Key==EKeys::BackSpace)
        {
            RememberLook();
            for (int32 I=0;I<Rows;++I) FaceDraft[I]=0;
            if (Human) FaceDraft[FugaPeople::Shape]=FugaPeople::Neutral;
            PreviewDraft(0);
            Status.Reset();
        }
    }
    else if (Key == EKeys::Up || Key == EKeys::Down)
    {
        const int32 N=FugaWardrobe::SlotCount+(FugaPeople::Supports(Name)?1:0);
        bSets=false;
        DressCategory((Slot+N+(Key==EKeys::Up?-1:1))%N);
    }
    else if (Key == EKeys::Left || Key == EKeys::Right)
    {
        const int32 Count=Slot==FugaPeople::Shoes ? FugaLook::FaceChoiceCount : FugaWardrobe::Count(Slot);
        DressChoice(Slot, (DressValue(Slot) + Count + (Key == EKeys::Left ? -1 : 1)) % Count);
    }
    else if (Key == EKeys::BackSpace)
    {
        RememberLook();
        if (FugaPeople::Supports(Name)) FaceDraft[FugaPeople::ShoeField]=0;
        Outfit.Init(0, FugaWardrobe::SlotCount);
        PreviewDraft();
        Status.Reset();
    }
    else if (Key == EKeys::One || Key == EKeys::Two || Key == EKeys::Three)
    {
        DressPreset(Key == EKeys::One ? 0 : Key == EKeys::Two ? 1 : 2);
    }

    if (!bFitting)
    {
        Lift = Items[Selected].Height * .5;
        Zoom = 1.;
        Pitch = 12.;
        Yaw = 0.;
    }
}
