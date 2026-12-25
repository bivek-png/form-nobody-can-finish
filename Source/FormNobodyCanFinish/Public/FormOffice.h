#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "FormOffice.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInterface;

class UStaticMesh;

UENUM()
enum class EOfficeSite : uint8 { Folder, Station, Evidence, Outbox };

UCLASS()
class AFormSite : public AActor
{
    GENERATED_BODY()
public:
    AFormSite();
    EOfficeSite Kind = EOfficeSite::Folder;
    int32 CaseIndex = 0;
    FVector Reach;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Highlight;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Marker;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Accent;
    void ShowActive(bool bActive);
    void PlayStamp();
private:
    FTimerHandle StampTimer;
};

UCLASS()
class AFormPlayer : public ACharacter
{
    GENERATED_BODY()
public:
    AFormPlayer();
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    void ResetPosition();
    void ShowDossier(bool bCarrying, bool bStamped);
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Dossier;
    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void Look(float Value);
};

UCLASS()
class AFormGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFormGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
    virtual void BeginPlay() override;
    UPROPERTY() TArray<TObjectPtr<AFormSite>> Sites;
    static FVector PlayerSpawn();
    void SetActiveSites();
private:
    void BuildOffice();
    UStaticMeshComponent* Shape(AActor* ParentActor, const FVector& At, const FVector& Size,
                               const FLinearColor& Color, bool bSolid = false,
                               const FRotator& Rotation = FRotator::ZeroRotator);
    UTextRenderComponent* Sign(AActor* ParentActor, const FVector& At, const FRotator& Rotation,
                              const FString& Text, float Size, FColor Color);
    AFormSite* Site(EOfficeSite Kind, int32 CaseIndex, const FVector& At, const FVector& Reach);

    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;

    friend class AFormPlayerController;
};
