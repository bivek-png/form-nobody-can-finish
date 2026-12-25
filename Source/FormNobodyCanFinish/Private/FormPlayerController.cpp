#include "FormPlayerController.h"
#include "FormCases.h"
#include "FormOffice.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformMisc.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FLinearColor Surface(.025f, .045f, .066f, .98f);
const FLinearColor Dark(.053f, .090f, .116f);
const FLinearColor Accent(.96f, .65f, .27f);
const FLinearColor Light(.86f, .93f, .92f);
const FLinearColor Muted(.58f, .72f, .74f);

FText Txt(const FString& In) { return FText::FromString(In); }

TSharedRef<STextBlock> Text(const FString& In, int32 Size, FLinearColor Color, bool bBold = false)
{
    return SNew(STextBlock).Text(Txt(In)).ColorAndOpacity(Color)
        .Font(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size)).WrapTextAt(590);
}
}

class SFormPanel final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SFormPanel) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, AFormPlayerController* InController)
    {
        Controller = InController;
        ChildSlot
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [
                SNew(SBox).WidthOverride(664)
                [
                    SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(Surface).Padding(FMargin(28, 22))
                    [
                        SAssignNew(Body, SVerticalBox)
                    ]
                ]
            ]
        ];
    }

    virtual bool SupportsKeyboardFocus() const override { return true; }

    virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event) override
    {
        const FKey Key = Event.GetKey();
        auto* Player = Controller.Get();
        if (!Player) return FReply::Unhandled();
        if (Key == EKeys::Escape)
        {
            Player->Back();
            return FReply::Handled();
        }
        if (Key == EKeys::H)
        {
            Player->Help();
            return FReply::Handled();
        }
        const bool bTrial = Player->Screen == EOfficeScreen::Trial;
        if ((Key == EKeys::Tab || (!bTrial && (Key == EKeys::Up || Key == EKeys::Down))) && !Buttons.IsEmpty())
        {
            const int32 Index = Buttons.IndexOfByPredicate([](const FChoice& Item) { return Item.Widget->HasKeyboardFocus(); });
            const int32 Delta = (Event.IsShiftDown() || Key == EKeys::Up) ? -1 : 1;
            const int32 Next = Index == INDEX_NONE ? (Delta < 0 ? Buttons.Num() - 1 : 0)
                : (Index + Delta + Buttons.Num()) % Buttons.Num();
            return FReply::Handled().SetUserFocus(Buttons[Next].Widget, EFocusCause::Navigation);
        }
        if (bTrial && (Key == EKeys::Enter || Key == EKeys::SpaceBar))
        {
            for (int32 Index = 0; Index < Buttons.Num(); ++Index)
            {
                if (!Buttons[Index].Widget->HasKeyboardFocus()) continue;
                const FString Id = Buttons[Index].Id.ToString();
                if (Id.StartsWith(TEXT("Audit")) && !Event.IsRepeat()) Player->TrialStep(FCString::Atoi(*Id.Right(1)));
                if (Id.StartsWith(TEXT("Audit"))) return FReply::Handled();
                break;
            }
        }
        return FReply::Unhandled();
    }

    TSharedRef<SWidget> FocusTarget(FName Id)
    {
        if (const auto* Choice = Buttons.FindByPredicate([Id](const FChoice& Item) {return Item.Id == Id;}))
        {
            return Choice->Widget;
        }
        if (!Buttons.IsEmpty()) return Buttons[0].Widget;
        return AsShared();
    }

    void Build()
    {
        Body->ClearChildren();
        Buttons.Reset();
        auto* Player = Controller.Get();
        if (!Player) return;
        auto& Run = Player->Run();
        const FFormCase* Case = Run.Current();

        switch (Player->Screen)
        {
        case EOfficeScreen::Title:
            Line(TEXT("MUNICIPAL ACCESS OFFICE  /  NIGHT SHIFT"), 13, Accent, true);
            Line(TEXT("The Form Nobody Can Finish"), 39, Light, true, 15);
            Line(TEXT("A Night at the Access Office"), 23, Muted);
            Line(TEXT("Five applications are held up by the portal itself. Investigate the files, repair the forms, and get the applicants through."), 19, Light, false, 15);
            Button("Start", TEXT("Begin night shift"), [Player]{ Player->SetScreen(EOfficeScreen::Briefing); });
            Button("Graphics", TEXT("Display settings"), [Player]{ Player->SetScreen(EOfficeScreen::Graphics); });
            Button("Quit", TEXT("Quit"), []{ FPlatformMisc::RequestExit(false); });
            break;
        case EOfficeScreen::Briefing:
            Title(TEXT("Shift briefing"));
            Line(TEXT("Pick up the highlighted dossier at Night Intake. Walk to its marked workstation. Read the evidence, revise the form, and run an applicant test."), 20, Light);
            Line(TEXT("When the test passes, stamp the dossier at the workstation and put it in the outbox. The next folder will light up."), 19, Light, false, 11);
            Line(TEXT("WASD to move. Mouse or arrow keys to look. E to interact. H for help. Escape opens pause or leaves a workstation."), 16, Muted, false, 12);
            Button("Begin", TEXT("Enter the office"), [Player]{ Player->StartRun(); });
            break;
        case EOfficeScreen::Evidence:
            CaseTitle(Run);
            Line(Case->StoryIntro, 16, Light);
            for (int32 Index = 0; Index < Case->Issues.Num(); ++Index)
            {
                const FFormIssue& Issue = Case->Issues[Index];
                Line(Issue.Evidence, 16, Light, false, 9);
            }
            Button("Leave", TEXT("Return to office"), [Player]{ Player->SetScreen(EOfficeScreen::World); });
            break;
        case EOfficeScreen::Repairs:
        {
            CaseTitle(Run);
            const int32 CurrentIssue = Player->IssueIndex;
            const FFormIssue& Issue = Case->Issues[CurrentIssue];
            const FFormProgress& Progress = Run.Records[Run.Index];
            Line(FString::Printf(TEXT("FIELD %d / %d     %s"), CurrentIssue + 1, Case->Issues.Num(), *Issue.Field), 15, Accent, true);
            Line(Issue.Broken, 19, Light, true, 4);
            const bool bRead = Progress.Read.Contains(CurrentIssue);
            if (bRead) Line(Issue.Evidence, 16, Muted, false, 7);
            else Button("Read", TEXT("Examine dossier evidence"), [Player, CurrentIssue]{ Player->Run().Inspect(CurrentIssue); Player->Refresh("Choice0"); });
            for (int32 Index = 0; Index < Issue.Options.Num(); ++Index)
            {
                const bool bSelected = Progress.Selected.FindRef(CurrentIssue) == Index + 1;
                const FName Id(*FString::Printf(TEXT("Choice%d"), Index));
                Button(Id, (bSelected ? FString(TEXT("Selected  /  ")) : FString()) + Issue.Options[Index].DisplayLabel,
                    [Player, CurrentIssue, Index, Id]{ Player->Run().Select(CurrentIssue, Index); Player->Refresh(Id); }, bSelected);
            }
            const int32 Chosen = Progress.Selected.FindRef(CurrentIssue) - 1;
            if (Run.Index != 4 && Issue.Options.IsValidIndex(Chosen))
            {
                Line(Issue.Options[Chosen].Explanation, 15, Light, false, 6);
            }
            NavButtonRow(Player, CurrentIssue, Case->Issues.Num());
            if (Run.Index == 3)
            {
                Button("Trial", TEXT("Open keyboard audit"), [Player]{ Player->TrialProgress = 0; Player->SetScreen(EOfficeScreen::Trial); });
            }
            Button("Test", TEXT("Test revised application"), [Player]
            {
                Player->bTestPassed = Player->Run().Test(Player->TestReport);
                Player->Office()->SetActiveSites();
                Player->SetScreen(EOfficeScreen::Feedback);
            });
            break;
        }
        case EOfficeScreen::Feedback:
            Title(Player->bTestPassed ? TEXT("Applicant test passed") : TEXT("Application needs another revision"));
            Line(Player->TestReport, 18, Light);
            if (Player->bTestPassed)
            {
                Button("Stamp", TEXT("Stamp the dossier"), [Player]
                {
                    if (Player->Run().Stamp())
                    {
                        if (AFormSite* Site = Player->Station.Get()) Site->PlayStamp();
                        Player->Office()->SetActiveSites();
                    }
                    Player->SetScreen(EOfficeScreen::World);
                });
            }
            else
            {
                Button("Revise", TEXT("Return to revisions"), [Player]{ Player->SetScreen(EOfficeScreen::Repairs); });
            }
            break;
        case EOfficeScreen::Trial:
        {
            Title(TEXT("Keyboard audit"));
            const bool bFixed = Run.SolutionsReady();
            Line(bFixed ? TEXT("Starting at Read instructions, press Enter or Space, then Tab to the next control. Activate all three in order.")
                : TEXT("Observe the original focus path. The mouse-only upload is skipped. Revise all four barriers to verify the repaired path."),
                17, Light);
            const TCHAR* Names[] = {TEXT("Read instructions"), TEXT("Upload proof of address"), TEXT("Submit sample application")};
            for (int32 Index = 0; Index < 3; ++Index)
            {
                if (!bFixed && Index == 1)
                {
                    Line(TEXT("Upload proof of address  /  unavailable in keyboard path"), 17, Muted, true, 10);
                    continue;
                }
                const FString Label = (Player->TrialProgress > Index ? FString(TEXT("Verified  /  ")) : FString()) + Names[Index];
                Button(FName(*FString::Printf(TEXT("Audit%d"), Index)), Label, []{}, Player->TrialProgress > Index);
            }
            if (Player->TrialProgress == 3)
            {
                Line(TEXT("Keyboard path verified. Return to revisions and run the applicant test."), 16, Accent, true, 8);
            }
            Button("Return", TEXT("Return to repairs"), [Player]{ Player->SetScreen(EOfficeScreen::Repairs); });
            break;
        }
        case EOfficeScreen::Pause:
            Title(TEXT("Shift paused"));
            Button("Resume", TEXT("Resume shift"), [Player]{ Player->SetScreen(EOfficeScreen::World); });
            Button("Help", TEXT("Controls and help"), [Player]{ Player->Help(); });
            Button("Graphics", TEXT("Display settings"), [Player]{ Player->SetScreen(EOfficeScreen::Graphics); });
            Button("Restart", TEXT("Restart shift"), [Player]{ Player->StartRun(); });
            Button("Title", TEXT("Return to title"), [Player]{ Player->SetScreen(EOfficeScreen::Title); });
            break;
        case EOfficeScreen::Help:
            Title(TEXT("Shift controls"));
            Line(TEXT("WASD: walk. Mouse or arrow keys: look. E: interact when the office prompt appears."), 18, Light);
            Line(TEXT("At the terminal use Tab or Shift+Tab to move focus. Use Enter or Space to activate. A mouse also works outside the keyboard audit. Escape goes back. H returns from help."), 18, Light, false, 9);
            Line(Player->Objective(), 16, Accent, true, 10);
            Button("Return", TEXT("Return"), [Player]{ Player->Back(); });
            break;
        case EOfficeScreen::Graphics:
            Title(TEXT("Display settings"));
            Line(TEXT("Choose a safe low preset or medium quality. Changes are saved to this computer."), 17, Light);
            Button("Low", TEXT("Low quality  /  75% scale"), [Player]{ Graphics(0, 75); Player->Refresh("Low"); });
            Button("Med", TEXT("Medium quality  /  100% scale"), [Player]{ Graphics(1, 100); Player->Refresh("Med"); });
            Button("Mode", TEXT("Toggle windowed / fullscreen"), [Player]
            {
                if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
                {
                    Settings->SetFullscreenMode(Settings->GetFullscreenMode() == EWindowMode::Windowed
                        ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
                    Settings->ApplySettings(false);
                    Settings->SaveSettings();
                }
                Player->Refresh("Mode");
            });
            Button("Return", TEXT("Back"), [Player]{ Player->Back(); });
            break;
        case EOfficeScreen::Results:
        {
            Title(TEXT("Night shift complete"));
            Line(TEXT("Five applications filed. Review how each repair improved the fictional application."), 16, Light);
            int32 Found = 0;
            int32 Repaired = 0;
            int32 Attempts = 0;
            for (int32 Index = 0; Index < Run.Data.Cases.Num(); ++Index)
            {
                const FFormCase& Item = Run.Data.Cases[Index];
                const FFormProgress& Progress = Run.Records[Index];
                Found += Progress.Read.Num();
                Repaired += Item.Issues.Num();
                Attempts += Progress.WrongAttempts;
                Line(Item.Title + TEXT("  /  ") + Item.Lesson, 15, Light, false, 7);
            }
            Line(FString::Printf(TEXT("%d repairs filed   |   %d clues examined   |   %d incorrect revisions"), Repaired, Found, Attempts),
                15, Accent, true, 11);
            Line(TEXT("Design references: W3C Web Accessibility Initiative and OECD. The applicants and results are fictional."), 13, Muted, false, 7);
            Button("Restart", TEXT("Replay the shift"), [Player]{ Player->StartRun(); });
            Button("Title", TEXT("Return to title"), [Player]{ Player->SetScreen(EOfficeScreen::Title); });
            break;
        }
        case EOfficeScreen::Error:
            Title(TEXT("Case files unavailable"));
            Line(Player->GetGameInstance<UFormGameInstance>()->DataError, 18, Light);
            Button("Quit", TEXT("Quit"), []{ FPlatformMisc::RequestExit(false); });
            break;
        default:
            break;
        }
    }

private:
    struct FChoice
    {
        FName Id;
        TSharedRef<SButton> Widget;
    };
    TArray<FChoice> Buttons;
    TSharedPtr<SVerticalBox> Body;
    TWeakObjectPtr<AFormPlayerController> Controller;

    void Line(const FString& In, int32 Size, FLinearColor Color, bool bBold = false, float Top = 0)
    {
        Body->AddSlot().AutoHeight().Padding(0, Top, 0, 0)[Text(In, Size, Color, bBold)];
    }

    void Title(const FString& In)
    {
        Line(In, 32, Light, true);
        Body->AddSlot().AutoHeight().Padding(0, 9)[SNew(SBox).HeightOverride(1)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Accent)]];
    }

    void CaseTitle(const FFormRun& Run)
    {
        Line(FString::Printf(TEXT("CASE %02d / 05    |    %s"), Run.Index + 1, *Run.Current()->ApplicantAlias), 13, Accent, true);
        Title(Run.Current()->Title);
    }

    TSharedRef<SButton> MakeButton(FName Id, const FString& Label, TFunction<void()> Action, bool bSelected = false)
    {
        auto Widget = SNew(SButton)
            .ContentPadding(FMargin(12, 7))
            .ButtonColorAndOpacity_Lambda([this, Id, bSelected]() -> FSlateColor
            {
                const auto* Item = Buttons.FindByPredicate([Id](const FChoice& Choice) { return Choice.Id == Id; });
                if (Item && Item->Widget->HasKeyboardFocus()) return FLinearColor(.42f, .52f, .65f);
                return bSelected ? FLinearColor(.30f, .36f, .33f) : Dark;
            })
            .OnClicked_Lambda([Action = MoveTemp(Action)]{ Action(); return FReply::Handled(); })
            [
                Text(Label, 16, bSelected ? Accent : Light)
            ];
        Buttons.Add({Id, Widget});
        return Widget;
    }

    void Button(FName Id, const FString& Label, TFunction<void()> Action, bool bSelected = false)
    {
        Body->AddSlot().AutoHeight().Padding(0, 5, 0, 0)[MakeButton(Id, Label, MoveTemp(Action), bSelected)];
    }

    void NavButtonRow(AFormPlayerController* Player, int32 Issue, int32 Count)
    {
        auto Row = SNew(SHorizontalBox);
        if (Issue > 0)
        {
            Row->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[MakeButton("Prev", TEXT("Previous field"),
                [Player, Issue]{ Player->IssueIndex = Issue - 1; Player->Refresh("Prev"); })];
        }
        if (Issue + 1 < Count)
        {
            Row->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[MakeButton("Next", TEXT("Next field"),
                [Player, Issue]{ Player->IssueIndex = Issue + 1; Player->Refresh("Next"); })];
        }
        Row->AddSlot().AutoWidth()[MakeButton("Leave", TEXT("Leave workstation"), [Player]{ Player->Back(); })];
        Body->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[Row];
    }

    static void Graphics(int32 Quality, float Scale)
    {
        if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
        {
            Settings->SetOverallScalabilityLevel(Quality);
            Settings->SetResolutionScaleValueEx(Scale);
            Settings->ApplySettings(false);
            Settings->SaveSettings();
        }
    }
};

void AFormPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) return;
    TSharedPtr<SOverlay> Overlay;
    auto Hud = SNew(SVerticalBox);
    Hud->AddSlot().AutoHeight()
    [
        SNew(STextBlock).Text_Lambda([this]{ return Txt(Objective()); }).ColorAndOpacity(Accent)
        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
    ];
    Hud->AddSlot().AutoHeight().Padding(0, 4, 0, 0)
    [
        SNew(STextBlock).Text_Lambda([this]{ return Txt(Prompt()); }).ColorAndOpacity(Light)
        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
    ];
    View = SAssignNew(Overlay, SOverlay)
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(22)
        [
            SNew(SBorder).Visibility_Lambda([this]{ return Screen == EOfficeScreen::World ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Surface).Padding(14)
            [
                Hud
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(22, 12)
        [
            SAssignNew(Panel, SFormPanel, this)
        ];
    GEngine->GameViewport->AddViewportWidgetContent(View.ToSharedRef(), 10);
    if (auto* Settings = GEngine->GetGameUserSettings())
    {
        Settings->ApplyNonResolutionSettings();
    }
    SetScreen(GetGameInstance<UFormGameInstance>()->DataError.IsEmpty() ? EOfficeScreen::Title : EOfficeScreen::Error);
}

void AFormPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (GEngine && GEngine->GameViewport && View) GEngine->GameViewport->RemoveViewportWidgetContent(View.ToSharedRef());
    Panel.Reset();
    View.Reset();
    Super::EndPlay(Reason);
}

void AFormPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindAction("Interact", IE_Pressed, this, &AFormPlayerController::Interact);
    InputComponent->BindAction("Back", IE_Pressed, this, &AFormPlayerController::Back);
    InputComponent->BindAction("Help", IE_Pressed, this, &AFormPlayerController::Help);
}

FFormRun& AFormPlayerController::Run() const
{
    return GetGameInstance<UFormGameInstance>()->Run;
}

AFormGameMode* AFormPlayerController::Office() const
{
    return GetWorld()->GetAuthGameMode<AFormGameMode>();
}

FString AFormPlayerController::Objective() const
{
    const FFormRun& Progress = Run();
    const FString Name = Progress.Current() ? Progress.Current()->Title : FString();
    switch (Progress.Stage)
    {
    case EFormStage::Fetch:
        return FString::Printf(TEXT("Pick up dossier %02d at Night Intake"), Progress.Index + 1);
    case EFormStage::Station:
        return FString::Printf(TEXT("Workstation %02d  /  %s"), Progress.Index + 1, *Name);
    case EFormStage::Stamp:
        return TEXT("Return to the active workstation to stamp the dossier");
    case EFormStage::Outbox:
        return TEXT("Deliver the stamped dossier to the outbox");
    default:
        return TEXT("Shift complete");
    }
}

FString AFormPlayerController::Prompt() const
{
    AFormSite* Site = NearestSite();
    if (!Site) return TEXT("WASD  Move    E  Interact    H  Help    Esc  Pause");
    switch (Site->Kind)
    {
    case EOfficeSite::Folder: return TEXT("E  Take dossier");
    case EOfficeSite::Evidence: return TEXT("E  Inspect evidence");
    case EOfficeSite::Station: return Run().Stage == EFormStage::Stamp ? TEXT("E  Stamp dossier") : TEXT("E  Open Form Machine");
    case EOfficeSite::Outbox: return TEXT("E  File approved dossier");
    default: return FString();
    }
}

AFormSite* AFormPlayerController::NearestSite() const
{
    const APawn* ControlledPawn = GetPawn();
    const AFormGameMode* Mode = Office();
    if (!ControlledPawn || !Mode || !Run().Current()) return nullptr;
    const FFormRun& Progress = Run();
    double Best = FMath::Square(185.0);
    AFormSite* Closest = nullptr;
    for (AFormSite* Site : Mode->Sites)
    {
        const bool bActive = Site->Kind == EOfficeSite::Outbox ? Progress.Stage == EFormStage::Outbox
            : Site->CaseIndex == Progress.Index &&
                ((Site->Kind == EOfficeSite::Folder && Progress.Stage == EFormStage::Fetch)
                || (Site->Kind == EOfficeSite::Station && (Progress.Stage == EFormStage::Station || Progress.Stage == EFormStage::Stamp))
                || (Site->Kind == EOfficeSite::Evidence && Progress.Stage == EFormStage::Station));
        if (!bActive) continue;
        const double Distance = FVector::DistSquared(ControlledPawn->GetActorLocation(), Site->Reach);
        if (Distance <= Best)
        {
            Best = Distance;
            Closest = Site;
        }
    }
    return Closest;
}

void AFormPlayerController::Interact()
{
    if (Screen != EOfficeScreen::World) return;
    AFormSite* Site = NearestSite();
    if (!Site) return;
    auto& Progress = Run();
    switch (Site->Kind)
    {
    case EOfficeSite::Folder:
        Progress.Take(Site->CaseIndex);
        IssueIndex = 0;
        break;
    case EOfficeSite::Evidence:
        for (int32 Index = 0; Index < Progress.Current()->Issues.Num(); ++Index) Progress.Inspect(Index);
        SetScreen(EOfficeScreen::Evidence);
        break;
    case EOfficeSite::Station:
        OpenStation(Site);
        break;
    case EOfficeSite::Outbox:
        if (Progress.File() && Progress.Stage == EFormStage::Results) SetScreen(EOfficeScreen::Results);
        break;
    }
    Office()->SetActiveSites();
    UpdateDossier();
}

void AFormPlayerController::OpenStation(AFormSite* Site)
{
    Station = Site;
    const FVector Target = Site->GetActorLocation() + FVector(Site->Reach.Y > 0 ? 142 : -74, 0, 65);
    const FVector Position = Site->Reach + FVector(-30, Site->Reach.Y > 0 ? -140 : 140, 111);
    if (ACameraActor* Camera = GetWorld()->SpawnActor<ACameraActor>(Position, (Target - Position).Rotation()))
    {
        Camera->GetCameraComponent()->FieldOfView = 73;
        InspectionCamera = Camera;
        SetViewTarget(Camera);
    }
    if (Run().Stage == EFormStage::Stamp)
    {
        TestReport = Run().Current()->Success + TEXT("\n\n") + Run().Current()->Lesson;
        bTestPassed = true;
        SetScreen(EOfficeScreen::Feedback);
    }
    else
    {
        SetScreen(EOfficeScreen::Repairs);
    }
}

void AFormPlayerController::LeaveStation()
{
    if (GetPawn()) SetViewTarget(GetPawn());
    if (AActor* Camera = InspectionCamera.Get()) Camera->Destroy();
    InspectionCamera.Reset();
    Station.Reset();
}

void AFormPlayerController::UpdateDossier()
{
    if (auto* InspectorPawn = Cast<AFormPlayer>(GetPawn()))
    {
        const EFormStage Stage = Run().Stage;
        InspectorPawn->ShowDossier(Stage == EFormStage::Station || Stage == EFormStage::Stamp || Stage == EFormStage::Outbox,
            Stage == EFormStage::Outbox);
    }
}

void AFormPlayerController::StartRun()
{
    Run().Reset();
    TestReport.Reset();
    IssueIndex = 0;
    TrialProgress = 0;
    if (auto* InspectorPawn = Cast<AFormPlayer>(GetPawn())) InspectorPawn->ResetPosition();
    Office()->SetActiveSites();
    SetScreen(EOfficeScreen::World);
}

void AFormPlayerController::SetScreen(EOfficeScreen NewScreen)
{
    if (NewScreen == EOfficeScreen::Graphics) BeforeGraphics = Screen;
    Screen = NewScreen;
    UpdateDossier();
    if (Screen == EOfficeScreen::World || Screen == EOfficeScreen::Title) LeaveStation();
    if (!Panel) return;
    if (Screen == EOfficeScreen::World)
    {
        Panel->SetVisibility(EVisibility::Collapsed);
        bShowMouseCursor = false;
        SetInputMode(FInputModeGameOnly());
        SetIgnoreMoveInput(false);
        SetIgnoreLookInput(false);
        return;
    }
    if (!IsMoveInputIgnored()) SetIgnoreMoveInput(true);
    if (!IsLookInputIgnored()) SetIgnoreLookInput(true);
    Panel->SetVisibility(EVisibility::Visible);
    bShowMouseCursor = Screen != EOfficeScreen::Trial;
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Mode.SetWidgetToFocus(Panel.ToSharedRef());
    SetInputMode(Mode);
    Refresh();
}

void AFormPlayerController::Refresh(FName Focus)
{
    if (!Panel) return;
    Panel->Build();
    FSlateApplication::Get().SetKeyboardFocus(Panel->FocusTarget(Focus), EFocusCause::SetDirectly);
}

void AFormPlayerController::Back()
{
    switch (Screen)
    {
    case EOfficeScreen::World: SetScreen(EOfficeScreen::Pause); break;
    case EOfficeScreen::Briefing: SetScreen(EOfficeScreen::Title); break;
    case EOfficeScreen::Help: SetScreen(BeforeHelp); break;
    case EOfficeScreen::Graphics: SetScreen(BeforeGraphics); break;
    case EOfficeScreen::Trial: SetScreen(EOfficeScreen::Repairs); break;
    case EOfficeScreen::Feedback: SetScreen(bTestPassed ? EOfficeScreen::World : EOfficeScreen::Repairs); break;
    case EOfficeScreen::Pause:
    case EOfficeScreen::Evidence:
    case EOfficeScreen::Repairs: SetScreen(EOfficeScreen::World); break;
    default: break;
    }
}

void AFormPlayerController::Help()
{
    if (Screen == EOfficeScreen::Help)
    {
        Back();
        return;
    }
    if (Screen == EOfficeScreen::Error) return;
    BeforeHelp = Screen;
    SetScreen(EOfficeScreen::Help);
}

void AFormPlayerController::TrialStep(int32 Step)
{
    if (!Run().SolutionsReady() || Step != TrialProgress || TrialProgress >= 3) return;
    ++TrialProgress;
    if (TrialProgress == 3) Run().CompleteKeyboardTrial();
    Refresh(FName(*FString::Printf(TEXT("Audit%d"), Step)));
}
