#include "FormCases.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
bool Prepare(FFormRun& Run, FAutomationTestBase& Test)
{
    FString Error;
    if (!Run.Data.Load(Run.Data, Error))
    {
        Test.AddError(Error);
        return false;
    }
    Run.Reset();
    return true;
}

void CorrectRepairs(FFormRun& Run)
{
    for (int32 Index = 0; Index < Run.Current()->Issues.Num(); ++Index)
    {
        const auto& Issue = Run.Current()->Issues[Index];
        const int32 Choice = Issue.Options.IndexOfByPredicate([&Issue](const FFormOption& Option)
        {
            return Option.OptionId == Issue.CorrectOptionId;
        });
        Run.Inspect(Index);
        Run.Select(Index, Choice);
    }
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFormSchemaTest, "Form.Cases.SchemaAndCorruption",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFormSchemaTest::RunTest(const FString&)
{
    FFormRun Run;
    if (!Prepare(Run, *this)) return false;
    TestEqual(TEXT("Five definitions"), Run.Data.Cases.Num(), 5);
    FString Error;
    FFormCaseFile Broken = Run.Data;
    Broken.Cases[0].Issues[0].CorrectOptionId = TEXT("missing");
    TestFalse(TEXT("Reject missing solution"), Broken.Validate(Error));
    TestFalse(TEXT("Explain data error"), Error.IsEmpty());
    Broken = Run.Data;
    Broken.Cases[4].CaseId = Broken.Cases[0].CaseId;
    TestFalse(TEXT("Reject duplicate cases"), Broken.Validate(Error));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFormRetryTest, "Form.Progression.RevalidationAndRetry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFormRetryTest::RunTest(const FString&)
{
    FFormRun Run;
    if (!Prepare(Run, *this)) return false;
    TestFalse(TEXT("Future dossier locked"), Run.Take(1));
    TestFalse(TEXT("Outbox locked at start"), Run.File());
    TestTrue(TEXT("Take current file"), Run.Take(0));
    TestFalse(TEXT("Repeated take has no effect"), Run.Take(0));
    const FFormIssue& Issue = Run.Current()->Issues[0];
    const int32 Wrong = Issue.Options.IndexOfByPredicate([&Issue](const auto& Option) { return Option.OptionId != Issue.CorrectOptionId; });
    Run.Select(0, Wrong);
    Run.Select(0, Wrong);
    TestEqual(TEXT("Repeated selection counts once"), Run.Records[0].WrongAttempts, 1);
    FString Report;
    TestFalse(TEXT("Incomplete incorrect application"), Run.Test(Report));
    TestTrue(TEXT("Feedback identifies the unresolved field"), Report.Contains(Issue.Field));
    TestFalse(TEXT("Cannot stamp failed application"), Run.Stamp());
    CorrectRepairs(Run);
    Run.Select(0, Wrong);
    TestFalse(TEXT("Replacing a correct answer reopens its barrier"), Run.Test(Report));
    CorrectRepairs(Run);
    TestTrue(TEXT("Retry can succeed"), Run.Test(Report));
    TestFalse(TEXT("Approval cannot be filed before stamp"), Run.File());
    TestTrue(TEXT("Stamp works once"), Run.Stamp());
    TestFalse(TEXT("Repeated stamp blocked"), Run.Stamp());
    TestTrue(TEXT("File stamped dossier"), Run.File());
    TestEqual(TEXT("Next unlocked"), Run.Index, 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFormFullRunTest, "Form.Progression.FiveCasesAndReplay",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFormFullRunTest::RunTest(const FString&)
{
    FFormRun Run;
    if (!Prepare(Run, *this)) return false;
    for (int32 Replay = 0; Replay != 2; ++Replay)
    {
        Run.Reset();
        TestTrue(TEXT("Reset starts at shelf"), Run.Stage == EFormStage::Fetch);
        TestEqual(TEXT("Reset clears attempts"), Run.Records[0].WrongAttempts, 0);
        for (int32 Index = 0; Index < 5; ++Index)
        {
            TestTrue(TEXT("Take dossier"), Run.Take(Index));
            CorrectRepairs(Run);
            FString Report;
            if (Index == 3)
            {
                TestFalse(TEXT("Test requires trial even with correct repairs"), Run.Test(Report));
                TestTrue(TEXT("Model records audit completion"), Run.CompleteKeyboardTrial());
            }
            TestTrue(TEXT("Correct case passes"), Run.Test(Report));
            TestTrue(TEXT("Stamp case"), Run.Stamp());
            TestTrue(TEXT("File case"), Run.File());
            TestTrue(TEXT("Record complete"), Run.Records[Index].bComplete);
            TestTrue(TEXT("Elapsed recorded"), Run.Records[Index].FinishedAt >= Run.Records[Index].StartedAt);
        }
        TestTrue(TEXT("Results state reached"), Run.Stage == EFormStage::Results);
        TestFalse(TEXT("No case after results"), Run.Take(5));
    }
    return true;
}
#endif
