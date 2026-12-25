#include "FormCases.h"
#include "HAL/PlatformTime.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool FFormCaseFile::Load(FFormCaseFile& Out, FString& Error)
{
    FString Json;
    const FString Path = FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/cases.json"));
    if (!FFileHelper::LoadFileToString(Json, *Path))
    {
        Error = TEXT("The case files could not be read. Reinstall the game or restore Data/cases.json.");
        return false;
    }
    FFormCaseFile Parsed;
    if (!FJsonObjectConverter::JsonObjectStringToUStruct(Json, &Parsed))
    {
        Error = TEXT("The case files contain invalid JSON. Restore the original case files.");
        return false;
    }
    if (!Parsed.Validate(Error))
    {
        return false;
    }
    Out = MoveTemp(Parsed);
    return true;
}

bool FFormCaseFile::Validate(FString& Error) const
{
    if (Version != 1 || Cases.Num() != 5 || Cases[3].CaseId != TEXT("keyboard"))
    {
        Error = TEXT("The case file must contain five cases, with the keyboard audit fourth.");
        return false;
    }
    TSet<FString> CaseIds;
    TSet<FString> IssueIds;
    for (const FFormCase& Case : Cases)
    {
        if (Case.CaseId.IsEmpty() || CaseIds.Contains(Case.CaseId) || Case.Title.IsEmpty()
            || Case.ApplicantAlias.IsEmpty() || Case.StoryIntro.IsEmpty() || Case.Success.IsEmpty()
            || Case.Lesson.IsEmpty() || Case.Issues.Num() < 3 || Case.Issues.Num() > 4)
        {
            Error = FString::Printf(TEXT("Incomplete or duplicate case: %s"), *Case.CaseId);
            return false;
        }
        CaseIds.Add(Case.CaseId);
        for (const FFormIssue& Issue : Case.Issues)
        {
            if (Issue.IssueId.IsEmpty() || IssueIds.Contains(Issue.IssueId) || Issue.Field.IsEmpty()
                || Issue.Broken.IsEmpty() || Issue.Evidence.IsEmpty() || Issue.Category.IsEmpty()
                || Issue.Options.Num() < 2 || Issue.Options.Num() > 4)
            {
                Error = FString::Printf(TEXT("Incomplete or duplicate repair: %s"), *Issue.IssueId);
                return false;
            }
            IssueIds.Add(Issue.IssueId);
            TSet<FString> Options;
            for (const FFormOption& Option : Issue.Options)
            {
                if (Option.OptionId.IsEmpty() || Options.Contains(Option.OptionId)
                    || Option.DisplayLabel.IsEmpty() || Option.Explanation.IsEmpty())
                {
                    Error = FString::Printf(TEXT("Missing or duplicate option for %s"), *Issue.IssueId);
                    return false;
                }
                Options.Add(Option.OptionId);
            }
            if (!Options.Contains(Issue.CorrectOptionId))
            {
                Error = FString::Printf(TEXT("Missing solution for %s"), *Issue.IssueId);
                return false;
            }
        }
    }
    return true;
}

void FFormRun::Reset()
{
    Records.Reset();
    Records.SetNum(Data.Cases.Num());
    Index = 0;
    Stage = EFormStage::Fetch;
}

bool FFormRun::Take(int32 Folder)
{
    if (Stage != EFormStage::Fetch || Index != Folder || !Current()) return false;
    Records[Index].StartedAt = FPlatformTime::Seconds();
    Stage = EFormStage::Station;
    return true;
}

bool FFormRun::Inspect(int32 Issue)
{
    if (Stage != EFormStage::Station || !Current() || !Current()->Issues.IsValidIndex(Issue)) return false;
    Records[Index].Read.Add(Issue);
    return true;
}

bool FFormRun::Select(int32 Issue, int32 Choice)
{
    if (Stage != EFormStage::Station || !Current() || !Current()->Issues.IsValidIndex(Issue)
        || !Current()->Issues[Issue].Options.IsValidIndex(Choice)) return false;
    FFormProgress& Progress = Records[Index];
    if (Progress.Selected.FindRef(Issue) == Choice + 1) return true;
    Progress.Selected.Add(Issue, Choice + 1);
    Progress.bKeyboardTrial = false;
    Progress.WrongAttempts += IsCorrect(Issue) ? 0 : 1;
    return true;
}

bool FFormRun::IsCorrect(int32 Issue) const
{
    if (!Current() || !Current()->Issues.IsValidIndex(Issue)) return false;
    const FFormIssue& Definition = Current()->Issues[Issue];
    const int32 Choice = Records[Index].Selected.FindRef(Issue) - 1;
    return Definition.Options.IsValidIndex(Choice)
        && Definition.Options[Choice].OptionId == Definition.CorrectOptionId;
}

int32 FFormRun::CorrectCount() const
{
    if (!Current()) return 0;
    int32 Count = 0;
    for (int32 Issue = 0; Issue < Current()->Issues.Num(); ++Issue)
    {
        Count += IsCorrect(Issue) ? 1 : 0;
    }
    return Count;
}

bool FFormRun::SolutionsReady() const
{
    return Current() && CorrectCount() == Current()->Issues.Num();
}

bool FFormRun::CompleteKeyboardTrial()
{
    if (Index != 3 || Stage != EFormStage::Station || !SolutionsReady()) return false;
    Records[Index].bKeyboardTrial = true;
    return true;
}

bool FFormRun::Test(FString& Report)
{
    if (Stage != EFormStage::Station || !Current()) return false;
    FFormProgress& Progress = Records[Index];
    ++Progress.Tests;
    if (SolutionsReady() && (Index != 3 || Progress.bKeyboardTrial))
    {
        Stage = EFormStage::Stamp;
        Report = Current()->Success + TEXT("\n\n") + Current()->Lesson;
        return true;
    }
    Report = Current()->ApplicantAlias + TEXT(" still encounters a barrier.\n");
    for (int32 Issue = 0; Issue < Current()->Issues.Num(); ++Issue)
    {
        if (IsCorrect(Issue)) continue;
        const FFormIssue& Item = Current()->Issues[Issue];
        const int32 Choice = Progress.Selected.FindRef(Issue) - 1;
        const FString Detail = Item.Options.IsValidIndex(Choice) ? Item.Options[Choice].Explanation
            : FString(TEXT("Choose a repair before testing again."));
        Report += TEXT("\n") + Item.Field + TEXT("  |  ") + Detail;
    }
    if (Index == 3 && SolutionsReady())
    {
        Report += TEXT("\n\nRun the keyboard audit to verify all three controls.");
    }
    return false;
}

bool FFormRun::Stamp()
{
    if (Stage != EFormStage::Stamp) return false;
    Stage = EFormStage::Outbox;
    return true;
}

bool FFormRun::File()
{
    if (Stage != EFormStage::Outbox) return false;
    Records[Index].bComplete = true;
    Records[Index].FinishedAt = FPlatformTime::Seconds();
    ++Index;
    Stage = Current() ? EFormStage::Fetch : EFormStage::Results;
    return true;
}

void UFormGameInstance::Init()
{
    Super::Init();
    if (FFormCaseFile::Load(Run.Data, DataError))
    {
        Run.Reset();
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("%s"), *DataError);
    }
}
