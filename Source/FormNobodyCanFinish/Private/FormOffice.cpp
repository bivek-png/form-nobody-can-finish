#include "FormOffice.h"
#include "FormCases.h"
#include "FormPlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"

#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AFormSite::AFormSite()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SiteRoot")));
}

void AFormSite::ShowActive(bool bActive)
{
    if (Highlight) Highlight->SetVisibility(bActive);
    if (Marker) Marker->SetVisibility(bActive);
}

void AFormSite::PlayStamp()
{
    if (!Accent || !GetWorld()) return;
    GetWorld()->GetTimerManager().ClearTimer(StampTimer);
    const FVector Raised = Accent->GetRelativeLocation();
    Accent->SetRelativeLocation(Raised - FVector(0, 0, 13));
    GetWorld()->GetTimerManager().SetTimer(StampTimer, FTimerDelegate::CreateWeakLambda(this, [this, Raised]()
    {
        Accent->SetRelativeLocation(Raised);
    }), 0.25f, false);
}

AFormPlayer::AFormPlayer()
{
    GetCapsuleComponent()->InitCapsuleSize(32, 88);
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate.Yaw = 650;
    GetCharacterMovement()->MaxWalkSpeed = 315;

    auto* Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    Arm->SetupAttachment(GetRootComponent());
    Arm->TargetArmLength = 340;
    Arm->TargetOffset = FVector(0, 0, 86);
    Arm->ProbeSize = 13;
    Arm->bUsePawnControlRotation = true;

    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("ThirdPersonCamera"));
    Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Camera->FieldOfView = 88;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/Materials/M_OfficePaint.M_OfficePaint"));
    auto Part = [this](const TCHAR* Name, UStaticMesh* PartMesh, FVector Position, FVector Scale)
    {
        auto* Component = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
        Component->SetupAttachment(GetRootComponent());
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetStaticMesh(PartMesh);
        Component->SetRelativeLocation(Position);
        Component->SetRelativeScale3D(Scale);
        Component->SetMaterial(0, Mat.Object);
        return Component;
    };
    auto* Body = Part(TEXT("Coat"), Box.Object, FVector(0, 0, -9), FVector(.44, .48, .60));
    auto* Head = Part(TEXT("Head"), Sphere.Object, FVector(0, 0, 43), FVector(.34));
    auto* Bag = Part(TEXT("Satchel"), Box.Object, FVector(-25, 0, -12), FVector(.14, .38, .32));
    Body->SetDefaultCustomPrimitiveDataVector4(0, FVector4(.15, .30, .52, 1));
    Head->SetDefaultCustomPrimitiveDataVector4(0, FVector4(.80, .54, .33, 1));
    Bag->SetDefaultCustomPrimitiveDataVector4(0, FVector4(.23, .15, .07, 1));
    Part(TEXT("LeftBoot"), Box.Object, FVector(0, -15, -64), FVector(.28, .23, .35));
    Part(TEXT("RightBoot"), Box.Object, FVector(0, 15, -64), FVector(.28, .23, .35));
    Dossier = Part(TEXT("Dossier"), Box.Object, FVector(15, 30, -20), FVector(.29, .05, .37));
    Dossier->SetVisibility(false);
}

void AFormPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("MoveForward", this, &AFormPlayer::MoveForward);
    Input->BindAxis("MoveRight", this, &AFormPlayer::MoveRight);
    Input->BindAxis("Turn", this, &AFormPlayer::Turn);
    Input->BindAxis("LookUp", this, &AFormPlayer::Look);
}

void AFormPlayer::MoveForward(float Value)
{
    if (Controller && Value) AddMovementInput(FRotator(0, Controller->GetControlRotation().Yaw, 0).Vector(), Value);
}

void AFormPlayer::MoveRight(float Value)
{
    if (Controller && Value) AddMovementInput(FRotator(0, Controller->GetControlRotation().Yaw + 90, 0).Vector(), Value);
}

void AFormPlayer::Turn(float Value) { AddControllerYawInput(Value); }
void AFormPlayer::Look(float Value) { AddControllerPitchInput(Value); }

void AFormPlayer::ShowDossier(bool bCarrying, bool bStamped)
{
    Dossier->SetVisibility(bCarrying);
    Dossier->SetCustomPrimitiveDataVector4(0, bStamped ? FVector4(.25, .63, .39, 1) : FVector4(.93, .62, .28, 1));
}

void AFormPlayer::ResetPosition()
{
    GetCharacterMovement()->StopMovementImmediately();
    SetActorLocationAndRotation(AFormGameMode::PlayerSpawn(), FRotator::ZeroRotator, false, nullptr,
        ETeleportType::TeleportPhysics);
    if (Controller) Controller->SetControlRotation(FRotator(-14, 0, 0));
}

AFormGameMode::AFormGameMode()
{
    DefaultPawnClass = AFormPlayer::StaticClass();
    PlayerControllerClass = AFormPlayerController::StaticClass();
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/Materials/M_OfficePaint.M_OfficePaint"));
    Cube = Box.Object;
    Paint = Mat.Object;
}

FVector AFormGameMode::PlayerSpawn() { return FVector(-720, 0, 89); }

void AFormGameMode::InitGame(const FString& MapName, const FString& Options, FString& Error)
{
    Super::InitGame(MapName, Options, Error);
    GetWorld()->SpawnActor<APlayerStart>(PlayerSpawn(), FRotator(-14, 0, 0));
    BuildOffice();
}

void AFormGameMode::BeginPlay()
{
    Super::BeginPlay();
    SetActiveSites();
}

UStaticMeshComponent* AFormGameMode::Shape(AActor* ParentActor, const FVector& At, const FVector& Size,
    const FLinearColor& Color, bool bSolid, const FRotator& Rotation)
{
    auto* Component = NewObject<UStaticMeshComponent>(ParentActor);
    Component->SetupAttachment(ParentActor->GetRootComponent());
    Component->SetRelativeLocation(At - ParentActor->GetActorLocation());
    Component->SetRelativeRotation(Rotation);
    Component->SetRelativeScale3D(Size / 100.0);
    Component->SetStaticMesh(Cube);
    Component->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    if (bSolid) Component->SetCollisionProfileName(TEXT("BlockAll"));
    if (Paint)
    {
        Component->SetMaterial(0, Paint);
        Component->SetCustomPrimitiveDataVector4(0, FVector4(Color.R, Color.G, Color.B, 1));
    }
    Component->RegisterComponent();
    return Component;
}

UTextRenderComponent* AFormGameMode::Sign(AActor* ParentActor, const FVector& At, const FRotator& Rotation,
    const FString& Text, float Size, FColor Color)
{
    auto* Label = NewObject<UTextRenderComponent>(ParentActor);
    Label->SetupAttachment(ParentActor->GetRootComponent());
    Label->SetRelativeLocation(At - ParentActor->GetActorLocation());
    Label->SetRelativeRotation(Rotation);
    Label->SetText(FText::FromString(Text));
    Label->SetTextRenderColor(Color);
    Label->SetWorldSize(Size);
    Label->SetHorizontalAlignment(EHTA_Center);
    Label->RegisterComponent();
    return Label;
}

AFormSite* AFormGameMode::Site(EOfficeSite Kind, int32 CaseIndex, const FVector& At, const FVector& Reach)
{
    auto* Result = GetWorld()->SpawnActor<AFormSite>(At, FRotator::ZeroRotator);
    Result->Kind = Kind;
    Result->CaseIndex = CaseIndex;
    Result->Reach = Reach;
    Sites.Add(Result);
    return Result;
}

void AFormGameMode::BuildOffice()
{
    AActor* Room = GetWorld()->SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(Room);
    Room->SetRootComponent(Root);
    Root->RegisterComponent();

    const FLinearColor Slate(.11f, .17f, .22f);
    const FLinearColor Navy(.026f, .055f, .092f);
    const FLinearColor Wall(.53f, .60f, .61f);
    const FLinearColor Rail(.14f, .27f, .27f);
    const FLinearColor Paper(.83f, .77f, .60f);
    const FLinearColor Gold(.95f, .49f, .14f);
    const FColor Ink(233, 246, 237);

    Shape(Room, FVector(0, 0, -19), FVector(1800, 1200, 38), Slate, true);
    for (double X : {-900., 900.})
    {
        Shape(Room, FVector(X, 0, 180), FVector(29, 1200, 360), Wall, true);
        Shape(Room, FVector(X * .979, 0, 18), FVector(12, 1190, 36), Rail);
    }
    for (double Y : {-600., 600.})
    {
        Shape(Room, FVector(0, Y, 180), FVector(1800, 29, 360), Wall, true);
        Shape(Room, FVector(0, Y * .968, 18), FVector(1790, 12, 36), Rail);
    }
    for (int32 X = -720; X <= 720; X += 180)
    {
        Shape(Room, FVector(X, 0, 0.25), FVector(115, 4, .5), Rail);
    }
    Shape(Room, FVector(882, 0, 117), FVector(8, 170, 230), Navy);
    Sign(Room, FVector(872, 0, 263), FRotator(0, 180, 0), TEXT("EXIT  /  STAFF ONLY"), 21, Ink);
    Shape(Room, FVector(-875, 245, 100), FVector(45, 120, 190), Navy, true);
    Shape(Room, FVector(-846, 245, 144), FVector(25, 80, 49), Rail);
    Sign(Room, FVector(-849, 245, 210), FRotator::ZeroRotator, TEXT("PRINT & SORT"), 19, Ink);

    Shape(Room, FVector(-680, -501, 63), FVector(406, 119, 126), Navy, true);
    Shape(Room, FVector(-680, -501, 130), FVector(407, 124, 8), Rail);
    Sign(Room, FVector(-680, -574, 233), FRotator(0, 90, 0), TEXT("NIGHT INTAKE  /  CASE FILES"), 31, Ink);
    const FLinearColor Colors[] = {FLinearColor(.22f, .66f, .55f), FLinearColor(.80f, .48f, .21f),
        FLinearColor(.34f, .56f, .83f), FLinearColor(.68f, .42f, .65f), FLinearColor(.86f, .65f, .24f)};
    const TCHAR* Names[] = {TEXT("01  INSTRUCTIONS"), TEXT("02  REVIEW"), TEXT("03  VALIDATION"),
        TEXT("04  KEYBOARD AUDIT"), TEXT("05  FINAL INTAKE")};

    for (int32 Index = 0; Index < 5; ++Index)
    {
        const double FolderX = -830 + Index * 75;
        const FVector FolderAt(FolderX, -483, 140);
        auto* Folder = Site(EOfficeSite::Folder, Index, FolderAt, FVector(FolderX, -403, 88));
        Shape(Folder, FolderAt, FVector(57, 75, 7), Colors[Index], false, FRotator(0, -8, 0));
        Shape(Folder, FolderAt + FVector(0, 0, 6), FVector(48, 65, 2), Paper, false, FRotator(0, -8, 0));
        Folder->Highlight = Shape(Folder, FolderAt - FVector(0, 0, 10), FVector(64, 83, 3), Gold);
        Folder->Marker = Sign(Folder, FolderAt + FVector(0, 10, 44), FRotator(0, 90, 0),
            FString::Printf(TEXT("TAKE %02d"), Index + 1), 16, Ink);

        const double X = -575.0 + Index * 287.5;
        const double Y = (Index % 2 == 0) ? 457.0 : -457.0;
        const double Facing = Y > 0 ? -1.0 : 1.0;
        const FRotator LabelRotation(0, Y > 0 ? -90 : 90, 0);
        auto* Station = Site(EOfficeSite::Station, Index, FVector(X, Y, 108), FVector(X + 40, Y + Facing * 104, 88));
        Shape(Station, FVector(X, Y, 98), FVector(217, 102, 9), Navy, true);
        Shape(Station, FVector(X - 92, Y, 47), FVector(19, 88, 94), Navy, true);
        Shape(Station, FVector(X + 92, Y, 47), FVector(19, 88, 94), Navy, true);
        Shape(Station, FVector(X + 33, Y - Facing * 21, 137), FVector(13, 15, 60), Slate);
        Shape(Station, FVector(X + 33, Y - Facing * 26, 176), FVector(104, 13, 63), Navy);
        Shape(Station, FVector(X + 33, Y - Facing * 18, 176), FVector(95, 3, 53), Rail);
        Shape(Station, FVector(X + 33, Y + Facing * 31, 105), FVector(76, 26, 5), Slate);
        for (int32 Key = 0; Key < 7; ++Key)
        {
            Shape(Station, FVector(X + 3 + Key * 9, Y + Facing * 30, 109), FVector(5, 13, 2), Wall);
        }
        Station->Accent = Shape(Station, FVector(X + 78, Y + Facing * 15, 131), FVector(15, 15, 54), Colors[Index]);
        Station->Highlight = Shape(Station, FVector(X, Y + Facing * 49, 94), FVector(213, 6, 8), Gold);
        Station->Marker = Sign(Station, FVector(X + 33, Y - Facing * 9, 190), LabelRotation, TEXT("ACTIVE"), 16, Ink);
        Sign(Station, FVector(X, Y - Facing * 92, 265), LabelRotation, Names[Index], 25, Ink);

        auto* Evidence = Site(EOfficeSite::Evidence, Index, FVector(X - 71, Y + Facing * 25, 104),
            FVector(X - 78, Y + Facing * 94, 88));
        Shape(Evidence, Evidence->GetActorLocation(), FVector(54, 45, 5), Slate);
        Shape(Evidence, Evidence->GetActorLocation() + FVector(0, 0, 5), FVector(45, 39, 3), Paper);
        Evidence->Highlight = Shape(Evidence, Evidence->GetActorLocation() + FVector(0, 0, 8), FVector(40, 2, 2), Colors[Index]);
        Evidence->Marker = Sign(Evidence, Evidence->GetActorLocation() + FVector(0, Facing * 28, 25),
            LabelRotation, TEXT("DOSSIER"), 13, Ink);
    }

    const FVector OutAt(685, -502, 103);
    auto* Outbox = Site(EOfficeSite::Outbox, 0, OutAt, FVector(685, -412, 88));
    Shape(Outbox, FVector(685, -506, 47), FVector(184, 113, 95), Navy, true);
    Shape(Outbox, OutAt, FVector(134, 75, 11), Rail);
    Shape(Outbox, OutAt + FVector(0, -33, 14), FVector(131, 8, 17), Slate);
    Outbox->Highlight = Shape(Outbox, OutAt + FVector(0, 37, 4), FVector(134, 5, 7), Gold);
    Outbox->Marker = Sign(Outbox, OutAt + FVector(0, 31, 42), FRotator(0, 90, 0), TEXT("FILE HERE"), 20, Ink);
    Sign(Room, FVector(685, -573, 221), FRotator(0, 90, 0), TEXT("OUTBOX  /  APPROVED"), 28, Ink);

    for (const double X : {-585., 0., 585.})
    {
        for (const double Y : {-262., 262.})
        {
            Shape(Room, FVector(X, Y, 316), FVector(270, 29, 11), Paper);
            auto* Light = NewObject<UPointLightComponent>(Room);
            Light->SetupAttachment(Root);
            Light->SetRelativeLocation(FVector(X, Y, 292));
            Light->SetIntensity(15500);
            Light->SetLightColor(FColor(255, 234, 205));
            Light->SetAttenuationRadius(740);
            Light->SetCastShadows(false);
            Light->RegisterComponent();
        }
    }
}

void AFormGameMode::SetActiveSites()
{
    const auto* Instance = Cast<UFormGameInstance>(GetGameInstance());
    const FFormRun* Run = Instance ? &Instance->Run : nullptr;
    for (AFormSite* Item : Sites)
    {
        bool bActive = false;
        if (Run && Run->Current())
        {
            if (Item->Kind == EOfficeSite::Outbox)
            {
                bActive = Run->Stage == EFormStage::Outbox;
            }
            else if (Run->Index == Item->CaseIndex)
            {
                bActive = (Item->Kind == EOfficeSite::Folder && Run->Stage == EFormStage::Fetch)
                    || (Item->Kind == EOfficeSite::Station && (Run->Stage == EFormStage::Station || Run->Stage == EFormStage::Stamp))
                    || (Item->Kind == EOfficeSite::Evidence && Run->Stage == EFormStage::Station);
            }
        }
        Item->ShowActive(bActive);
        if (Item->Kind == EOfficeSite::Folder && Run)
        {
            const bool bOnShelf = Item->CaseIndex > Run->Index
                || (Item->CaseIndex == Run->Index && Run->Stage == EFormStage::Fetch);
            Item->SetActorHiddenInGame(!bOnShelf);
        }
    }
}
