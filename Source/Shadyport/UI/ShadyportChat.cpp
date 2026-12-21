#include "ShadyportConnection.h"
#include "ShadyportChatComponent.h"
#include "ShadyportVoiceComponent.h"
#include "ShadyportCharacter.h"
#include "ShadyportFonts.h"
#include "ShadyportText.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"

namespace
{
    const FLinearColor Ink[] = {
        FLinearColor::White, FLinearColor::FromSRGBColor(FColor(201,227,91)),
        FLinearColor::FromSRGBColor(FColor(217,182,255)), FLinearColor::FromSRGBColor(FColor(255,145,130))
    };
    const FLinearColor Panel=FLinearColor::FromSRGBColor(FColor(58,52,56,166));
    FText Local(const TCHAR* Source) { return FText::FromString(ShadyportText::Show(Source)); }
    TSharedRef<STextBlock> Label(const FString& Value,FLinearColor Color=FLinearColor::White,float Size=11)
    {
        return SNew(STextBlock).Text(FText::FromString(Value)).Font(ShadyportType::Font(ShadyportType::EFace::Label,Size))
            .ColorAndOpacity(Color).ShadowOffset(FVector2D(0,1)).ShadowColorAndOpacity(FLinearColor::Black);
    }
}

class SShadyportChat final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SShadyportChat) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&,AShadyportPlayerController* Owner)
    {
        PC=Owner;
        Owner->Chat->OnChanged.AddSP(this,&SShadyportChat::Refresh);
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        ChildSlot
        [
            SNew(SDPIScaler).DPIScale_Lambda([this]{return Units;})
            [
                SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Bottom)
                .Padding_Lambda([this]{return FMargin(32,0,0,Bottom);})
                [
                    SAssignNew(Body,SBox).WidthOverride(418)
                    [
                        SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()
                        [
                            SAssignNew(Background,SBorder).BorderImage(White)
                            [
                                SNew(SBox).MaxDesiredHeight(210)
                                [
                                    SAssignNew(History,SScrollBox).AllowOverscroll(EAllowOverscroll::No)
                                    .ScrollBarThickness(FVector2D(4,4))
                                ]
                            ]
                        ]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,0)
                        [
                            SAssignNew(Composer,SVerticalBox)
                            +SVerticalBox::Slot().AutoHeight()
                            [
                                SNew(SBorder).BorderImage(White).BorderBackgroundColor(Panel).Padding(FMargin(10,6))
                                [
                                    SNew(SHorizontalBox)
                                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)
                                    [ SAssignNew(ChannelLabel,STextBlock).Font(ShadyportType::Font(ShadyportType::EFace::Label,11)) ]
                                    +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                                    [
                                        SAssignNew(Edit,SEditableText).HintText(Local(TEXT("Type a message…")))
                                        .Font(ShadyportType::Font(ShadyportType::EFace::Text,11)).ColorAndOpacity(FLinearColor::White)
                                        .OnTextChanged(this,&SShadyportChat::Changed)
                                        .OnTextCommitted(this,&SShadyportChat::Committed)
                                        .OnKeyDownHandler(this,&SShadyportChat::KeyDown)
                                    ]
                                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0,0,0)
                                    [ SAssignNew(Counter,STextBlock).Font(ShadyportType::Font(ShadyportType::EFace::Label,10)) ]
                                ]
                            ]
                            +SVerticalBox::Slot().AutoHeight().Padding(0,4)
                            [ SAssignNew(Help,STextBlock).Font(ShadyportType::Font(ShadyportType::EFace::Label,10))
                              .ShadowOffset(FVector2D(0,1)).ShadowColorAndOpacity(FLinearColor::Black) ]
                        ]
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
                        [ SAssignNew(Prompt,SBorder).BorderImage(White).BorderBackgroundColor(Panel).Padding(FMargin(5,1))
                          [ Label(TEXT("Enter"),Ink[0],9) ] ]
                    ]
                ]
            ]
        ];
        Refresh();
    }

    void Place(float Scale,int32 Allies)
    {
        Frame=GFrameCounter;
        Units=Scale/FMath::Max(.1f,GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale());
        Bottom=FMath::Max(160+28*Allies,116+62*Allies);
        Body->SetVisibility(EVisibility::SelfHitTestInvisible);
    }

    virtual void Tick(const FGeometry& Geometry,double Time,float Delta) override
    {
        SCompoundWidget::Tick(Geometry,Time,Delta);
        if (!PC.IsValid()) return;
        if (GFrameCounter>Frame+1)
        {
            Close();
            Body->SetVisibility(EVisibility::Collapsed);
        }
        if (bWriting && (!PC->Chat->CanUse(Channel) || !FSlateApplication::Get().IsActive()))
            Close();
    }

    bool Open()
    {
        if (bWriting || GFrameCounter>Frame+1 || !PC.IsValid() || !PC->Chat->CanUse(0)) return false;
        if (!PC->Chat->CanUse(Channel)) Channel=0;
        if (auto* Player=Cast<AShadyportCharacter>(PC->GetPawn())) Player->SuspendMatchInput();
        if (auto* Voice=PC->FindComponentByClass<UShadyportVoiceComponent>()) Voice->StopTalking();
        PC->FlushPressedKeys();
        bWriting=true;
        Refresh();
        Select();
        PC->bShowMouseCursor=true;
        PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Edit).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        return true;
    }

    void Close()
    {
        if (!bWriting || !PC.IsValid()) return;
        bWriting=false;
        Refresh();
        PC->FlushPressedKeys();
        PC->bShowMouseCursor=false;
        PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }

    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& Event) override
    {
        if (!bWriting) return FReply::Unhandled();
        if (!Body->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) Close();
        else if (ChannelLabel->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) Cycle();
        return FReply::Handled();
    }

private:
    void Select()
    {
        const TCHAR* Name=Channel==1 ? TEXT("SQUAD") : Channel==2 ? TEXT("GUILD") : TEXT("GLOBAL");
        ChannelLabel->SetText(Local(Name));
        ChannelLabel->SetColorAndOpacity(Ink[Channel]);
        Edit->SetText(FText::FromString(Drafts[Channel]));
        Changed(Edit->GetText());
        Help->SetText(!PC->Chat->CanUse(1) && !PC->Chat->CanUse(2) ? Local(TEXT("No group · Global only"))
            : Local(TEXT("Tab  Channel     Enter  Send     Esc  Close     ↑ ↓  History")));
    }

    void Cycle()
    {
        for (int32 I=1;I<=3;++I)
        {
            const uint8 Next=(Channel+I)%3;
            if (PC->Chat->CanUse(Next)) { Channel=Next; Select(); break; }
        }
    }

    FReply KeyDown(const FGeometry&,const FKeyEvent& Event)
    {
        const FKey Key=Event.GetKey();
        if (Key==EKeys::Escape) Close();
        else if (Key==EKeys::Tab) Cycle();
        else if (Key==EKeys::PageUp || Key==EKeys::PageDown || Key==EKeys::Up || Key==EKeys::Down)
        {
            const float Move=Key==EKeys::PageUp ? -180 : Key==EKeys::PageDown ? 180 : Key==EKeys::Up ? -22 : 22;
            History->SetScrollOffset(FMath::Clamp(History->GetScrollOffset()+Move,0.f,History->GetScrollOffsetOfEnd()));
        }
        else if (Key==EKeys::Enter)
        {
            if (!Event.IsRepeat() && PC.IsValid() && PC->Chat->CanUse(Channel) && !Drafts[Channel].TrimStartAndEnd().IsEmpty())
            {
                PC->Chat->Send(Channel,Drafts[Channel]);
                Drafts[Channel].Reset();
                Close();
            }
        }
        else return FReply::Unhandled();
        return FReply::Handled();
    }

    void Changed(const FText& Value)
    {
        constexpr int32 Max=UShadyportChatComponent::MaxMessageLength;
        Drafts[Channel]=Value.ToString().Left(Max);
        if (Value.ToString().Len()>Max) Edit->SetText(FText::FromString(Drafts[Channel]));
        Counter->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"),Drafts[Channel].Len(),Max)));
    }

    void Committed(const FText&,ETextCommit::Type Reason)
    {
        if (Reason!=ETextCommit::OnEnter) Close();
    }

    void Refresh()
    {
        if (!PC.IsValid()) return;
        SetVisibility(bWriting ? EVisibility::Visible : EVisibility::HitTestInvisible);
        Background->SetBorderBackgroundColor(bWriting ? Panel : FLinearColor::Transparent);
        Background->SetPadding(bWriting ? FMargin(10,7) : FMargin(0));
        Composer->SetVisibility(bWriting ? EVisibility::Visible : EVisibility::Collapsed);
        Prompt->SetVisibility(bWriting ? EVisibility::Collapsed : EVisibility::Visible);
        History->ClearChildren();
        const auto& Lines=PC->Chat->Lines;
        for (int32 I=bWriting ? 0 : FMath::Max(0,Lines.Num()-5);I<Lines.Num();++I)
        {
            const auto& Line=Lines[I];
            auto Row=SNew(SHorizontalBox);
            Row->AddSlot().AutoWidth().Padding(0,0,8,0)[Label(Line.Time,FLinearColor(.8f,.82f,.86f,.81f),10)];
            if (Line.Channel)
                Row->AddSlot().AutoWidth().Padding(0,0,5,0)[Label(Line.Channel==1 ? ShadyportText::Show(TEXT("[S]")) : TEXT("[G]"),Ink[Line.Channel],10)];
            Row->AddSlot().AutoWidth().Padding(0,0,5,0)[SNew(SBox).MaxDesiredWidth(132)
                [Label(Line.Author+TEXT(":"),Ink[Line.Relation])]];
            auto Message=Label(Line.Text);
            Message->SetAutoWrapText(true);
            Message->SetWrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
            Row->AddSlot().FillWidth(1)[Message];
            History->AddSlot().Padding(0,1)[Row];
        }
        History->ScrollToEnd();
    }

    TWeakObjectPtr<AShadyportPlayerController> PC;
    TSharedPtr<SBox> Body;
    TSharedPtr<SBorder> Background,Prompt;
    TSharedPtr<SVerticalBox> Composer;
    TSharedPtr<SScrollBox> History;
    TSharedPtr<SEditableText> Edit;
    TSharedPtr<STextBlock> ChannelLabel,Counter,Help;
    FString Drafts[3];
    uint64 Frame=0;
    float Units=1,Bottom=160;
    uint8 Channel=0;
    bool bWriting=false;
};

void AShadyportPlayerController::LayoutChat(float Scale,int32 Allies)
{
    if (!IsLocalController() || !GetWorld()->GetGameViewport()) return;
    if (!ChatView)
    {
        ChatView=SNew(SShadyportChat,this);
        GetWorld()->GetGameViewport()->AddViewportWidgetContent(ChatView.ToSharedRef(),20);
    }
    ChatView->Place(Scale,Allies);
}

bool AShadyportPlayerController::OpenChat()
{
    return ChatView && ChatView->Open();
}

void AShadyportPlayerController::RemoveChat()
{
    if (!ChatView) return;
    ChatView->Close();
    if (auto* Viewport=GetWorld()->GetGameViewport()) Viewport->RemoveViewportWidgetContent(ChatView.ToSharedRef());
    ChatView.Reset();
}
