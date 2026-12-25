#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "FormCases.generated.h"

USTRUCT()
struct FFormOption
{
    GENERATED_BODY()
    UPROPERTY() FString OptionId;
    UPROPERTY() FString DisplayLabel;
    UPROPERTY() FString Explanation;
};

USTRUCT()
struct FFormIssue
{
    GENERATED_BODY()
    UPROPERTY() FString IssueId;
    UPROPERTY() FString Category;
    UPROPERTY() FString Field;
    UPROPERTY() FString Broken;
    UPROPERTY() FString Evidence;
    UPROPERTY() FString CorrectOptionId;
    UPROPERTY() TArray<FFormOption> Options;
};

USTRUCT()
struct FFormCase
{
    GENERATED_BODY()
    UPROPERTY() FString CaseId;
    UPROPERTY() FString Title;
    UPROPERTY() FString ApplicantAlias;
    UPROPERTY() FString StoryIntro;
    UPROPERTY() FString Success;
    UPROPERTY() FString Lesson;
    UPROPERTY() TArray<FFormIssue> Issues;
};

USTRUCT()
struct FFormCaseFile
{
    GENERATED_BODY()
    UPROPERTY() int32 Version = 0;
    UPROPERTY() TArray<FFormCase> Cases;

    static bool Load(FFormCaseFile& Out, FString& Error);
    bool Validate(FString& Error) const;
};

enum class EFormStage : uint8 { Fetch, Station, Stamp, Outbox, Results };

struct FFormProgress
{
    TSet<int32> Read;
    TMap<int32, int32> Selected;
    int32 WrongAttempts = 0;
    int32 Tests = 0;
    double StartedAt = 0;
    double FinishedAt = 0;
    bool bKeyboardTrial = false;
    bool bComplete = false;
};

struct FFormRun
{
    FFormCaseFile Data;
    TArray<FFormProgress> Records;
    int32 Index = 0;
    EFormStage Stage = EFormStage::Fetch;

    void Reset();
    const FFormCase* Current() const { return Data.Cases.IsValidIndex(Index) ? &Data.Cases[Index] : nullptr; }
    bool Take(int32 Folder);
    bool Inspect(int32 Issue);
    bool Select(int32 Issue, int32 Choice);
    bool IsCorrect(int32 Issue) const;
    int32 CorrectCount() const;
    bool SolutionsReady() const;
    bool CompleteKeyboardTrial();
    bool Test(FString& Report);
    bool Stamp();
    bool File();
};

UCLASS()
class UFormGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    FFormRun Run;
    FString DataError;
};
