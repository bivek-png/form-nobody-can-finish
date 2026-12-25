#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FormPlayerController.generated.h"

class AFormSite;
class AFormGameMode;
class SFormPanel;
class SWidget;
struct FFormRun;

UENUM()
enum class EOfficeScreen : uint8 { World, Title, Briefing, Evidence, Repairs, Feedback, Trial, Pause, Help, Graphics, Results, Error };

UCLASS()
class AFormPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void SetupInputComponent() override;
    FString Objective() const;
    FString Prompt() const;
    void Back();
    void Help();
private:
    void Interact();
    void StartRun();
    void UpdateDossier();
    void SetScreen(EOfficeScreen NewScreen);
    void Refresh(FName Focus = NAME_None);
    void OpenStation(AFormSite* Site);
    void LeaveStation();
    void TrialStep(int32 Step);
    FString TestReport;
    EOfficeScreen Screen = EOfficeScreen::Title;
    EOfficeScreen BeforeHelp = EOfficeScreen::World;
    EOfficeScreen BeforeGraphics = EOfficeScreen::Title;
    int32 IssueIndex = 0;
    int32 TrialProgress = 0;
    bool bTestPassed = false;
    TWeakObjectPtr<AFormSite> Station;
    TWeakObjectPtr<AActor> InspectionCamera;
    TSharedPtr<SWidget> View;
    TSharedPtr<SFormPanel> Panel;
    FFormRun& Run() const;
    AFormGameMode* Office() const;
    AFormSite* NearestSite() const;
    friend class SFormPanel;
};
