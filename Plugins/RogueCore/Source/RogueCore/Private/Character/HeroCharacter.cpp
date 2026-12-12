
#include "Character/HeroCharacter.h"

#include "AI/HeroAIController.h"
#include "GAS/RxAbilitySystemComponent.h"
#include "GAS/RxAbilitySystemGlobals.h"
#include "GAS/Attributes/AS_Ammo.h"
#include "GAS/Attributes/AS_Base.h"
// #include "GAS/RxGameModeBase.h"
#include "RxBPFunctionLibrary.h"
#include "GAS/RxGameplayTags.h"
#include "Player/RxPlayerController.h"
#include "Player/RxPlayerState.h"
#include "UI/FloatingStatusBar.h"
#include "Weapons/RxWeapon.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TimelineComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundCue.h"
#include "TimerManager.h"
#include "EnhancedInputSubsystems.h"

AHeroCharacter::AHeroCharacter(const class FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = true;
    // SetActorTickEnabled(true);

    BaseTurnRate                                = 45.0f;
    BaseLookUpRate                              = 45.0f;
    bStartInFirstPersonPerspective              = true;
    bIsFirstPersonPerspective                   = false;
    bWasInFirstPersonPerspectiveWhenKnockedDown = false;
    bASCInputBound                              = false;
    bChangedWeaponLocally                       = false;
    Default1PFOV                                = 90.0f;
    Default3PFOV                                = 80.0f;
    // NoWeaponTag = FGameplayTag::RequestGameplayTag(FName("Weapon.Equipped.None"));
    // WeaponChangingDelayReplicationTag = FGameplayTag::RequestGameplayTag(FName("Ability.Weapon.IsChangingDelayReplication"));
    // WeaponAmmoTypeNoneTag = FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.None"));
    // WeaponAbilityTag = FGameplayTag::RequestGameplayTag(FName("Ability.Weapon"));
    CurrentWeaponTag = TAG::Weapon::Equipped_None;
    Inventory        = FHeroInventory();
    ReviveDuration   = 4.0f;

    GetCapsuleComponent()->InitCapsuleSize(35.f, 96.f);

    GetCharacterMovement()->GravityScale               = 1.5f;
    GetCharacterMovement()->MaxAcceleration            = 3072.f;
    GetCharacterMovement()->BrakingFrictionFactor      = 1.f;
    GetCharacterMovement()->PerchRadiusThreshold       = 30.f;
    GetCharacterMovement()->bUseFlatBaseForFloorChecks = true;
    GetCharacterMovement()->JumpZVelocity              = 750.f;
    GetCharacterMovement()->BrakingDecelerationFalling = 200.f;
    GetCharacterMovement()->AirControl                 = 0.275f;

    ThirdPersonCameraBoom = CreateDefaultSubobject<USpringArmComponent>(FName("CameraBoom"));
    ThirdPersonCameraBoom->SetupAttachment(RootComponent);
    ThirdPersonCameraBoom->bUsePawnControlRotation = true;
    ThirdPersonCameraBoom->SetRelativeLocation(FVector(0, 50.f, 60.f));

    ThirdPersonCamera = CreateDefaultSubobject<UCameraComponent>(FName("FollowCamera"));
    ThirdPersonCamera->SetupAttachment(ThirdPersonCameraBoom);
    ThirdPersonCamera->FieldOfView = Default3PFOV;

    FP_Root = CreateDefaultSubobject<USceneComponent>(TEXT("FP_Root"));
    FP_Root->SetupAttachment(RootComponent);

    FirstPersonLegMesh = CreateDefaultSubobject<USkeletalMeshComponent>(FName("FirstPersonLegMesh"));
    FirstPersonLegMesh->SetupAttachment(FP_Root);
    FirstPersonLegMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FirstPersonLegMesh->SetCollisionProfileName(FName("NoCollision"));
    FirstPersonLegMesh->bReceivesDecals               = false;
    FirstPersonLegMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
    FirstPersonLegMesh->CastShadow                    = false;
    FirstPersonLegMesh->SetVisibility(false, true);
    FirstPersonLegMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
    FirstPersonLegMesh->SetRelativeLocation(FVector(0.f, 0.f, -96.f));

    Mesh_Root = CreateDefaultSubobject<USpringArmComponent>(TEXT("Mesh_Root"));
    Mesh_Root->SetupAttachment(FP_Root);
    Mesh_Root->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
    Mesh_Root->TargetArmLength         = 0;
    Mesh_Root->bDoCollisionTest        = false;
    Mesh_Root->bUsePawnControlRotation = true;
    Mesh_Root->bInheritPitch           = true;
    Mesh_Root->bInheritYaw             = true;
    Mesh_Root->bInheritRoll            = false;

    Offset_Root_LocationOffsetBase = FVector(0.f, 0.f, -60.f);
    Offset_Root                    = CreateDefaultSubobject<USceneComponent>(TEXT("Offset_Root"));
    Offset_Root->SetupAttachment(Mesh_Root);
    Offset_Root->SetRelativeLocation(Offset_Root_LocationOffsetBase);

    FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(FName("FirstPersonMesh"));
    FirstPersonMesh->SetupAttachment(Offset_Root);
    FirstPersonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));
    FirstPersonMesh->bReceivesDecals               = false;
    FirstPersonMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
    FirstPersonMesh->CastShadow                    = false;
    FirstPersonMesh->SetVisibility(false, true);
    FirstPersonMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
    FirstPersonMesh->SetRelativeLocation(FVector(0.f, 0.f, -96.f));

    Cam_Root = CreateDefaultSubobject<USpringArmComponent>(TEXT("Cam_Root"));
    Cam_Root->SetupAttachment(FP_Root);
    Cam_Root->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
    Cam_Root->TargetArmLength         = 0;
    Cam_Root->bDoCollisionTest        = false;
    Cam_Root->bUsePawnControlRotation = true;
    Cam_Root->bInheritPitch           = true;
    Cam_Root->bInheritYaw             = true;
    Cam_Root->bInheritRoll            = false;

    Cam_Skel = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Cam_Skel"));
    Cam_Skel->SetupAttachment(Cam_Root);
    Cam_Skel->SetRelativeLocation(FVector(0.f, 0.f, -60.f));

    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(FName("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(Cam_Skel);
    FirstPersonCamera->bUsePawnControlRotation                         = true;
    FirstPersonCamera->PostProcessSettings.bOverride_VignetteIntensity = true;
    FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 60.f));

    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetCollisionProfileName(FName("NoCollision"));
    GetMesh()->SetCollisionResponseToChannel(COLLISION_INTERACTABLE, ECollisionResponse::ECR_Overlap);
    GetMesh()->bCastHiddenShadow = true;
    GetMesh()->bReceivesDecals   = false;
    GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
    GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -96.f));

    UIFloatingStatusBarComponent = CreateDefaultSubobject<UWidgetComponent>(FName("UIFloatingStatusBarComponent"));
    UIFloatingStatusBarComponent->SetupAttachment(RootComponent);
    UIFloatingStatusBarComponent->SetRelativeLocation(FVector(0, 0, 120));
    UIFloatingStatusBarComponent->SetWidgetSpace(EWidgetSpace::Screen);
    UIFloatingStatusBarComponent->SetDrawSize(FVector2D(500, 500));

    // UIFloatingStatusBarClass = StaticLoadClass(UObject::StaticClass(), nullptr, TEXT("/Game/GASShooter/UI/UI_FloatingStatusBar_Hero.UI_FloatingStatusBar_Hero_C"));
    if (!UIFloatingStatusBarClass)
    {
        // UE_LOG(LogTemp, Error, TEXT("%s() Failed to find UIFloatingStatusBarClass. If it was moved, please update the reference location in C++."), *FString(__FUNCTION__));
    }

    AutoPossessAI     = EAutoPossessAI::PlacedInWorld;
    AIControllerClass = AHeroAIController::StaticClass();

    // Cache tags
    // InteractingTag = FGameplayTag::RequestGameplayTag("State.Interacting");

    ////////////////////// FP Procedural animation setup
    // CrouchTL = CreateDefaultSubobject<UTimelineComponent>(FName("CrouchTL"));
    // CrouchTL->SetTimelineLength(0.2f);
    // CrouchTL->SetTimelineLengthMode(ETimelineLengthMode::TL_LastKeyFrame);

    // FOnTimelineFloat onCrouchTLCallback;
    // onCrouchTLCallback.BindUFunction(this, FName{ TEXT("CrouchTLCallback") });
    // CrouchAlphaCurve = CreateDefaultSubobject<UCurveFloat>(FName("CrouchAlphaCurve"));
    // CrouchAlphaCurve->FloatCurve.SetKeyInterpMode(CrouchAlphaCurve->FloatCurve.AddKey(0.f, 0.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/true);
    // CrouchAlphaCurve->FloatCurve.SetKeyInterpMode(CrouchAlphaCurve->FloatCurve.AddKey(0.2f, 1.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/true);
    // CrouchTL->AddInterpFloat(CrouchAlphaCurve, onCrouchTLCallback);

    WalkingTL = CreateDefaultSubobject<UTimelineComponent>(FName("WalkingTL"));
    WalkingTL->SetTimelineLength(1.f);
    WalkingTL->SetTimelineLengthMode(ETimelineLengthMode::TL_LastKeyFrame);
    WalkingTL->SetLooping(true);

    TL_Walking.SetTimelineLength(1.f);
    TL_Walking.SetTimelineLengthMode(ETimelineLengthMode::TL_LastKeyFrame);
    TL_Walking.SetLooping(true);

    // onWalkingLeftRightTLCallback.BindUFunction(this, FName{TEXT("WalkLeftRightTLCallback")});
    // WalkLeftRightAlphaCurve = CreateDefaultSubobject<UCurveFloat>(FName("WalkLeftRightAlphaCurve"));
    // WalkLeftRightAlphaCurve->FloatCurve.SetKeyInterpMode(WalkLeftRightAlphaCurve->FloatCurve.AddKey(0.f, 0.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkLeftRightAlphaCurve->FloatCurve.SetKeyInterpMode(WalkLeftRightAlphaCurve->FloatCurve.AddKey(0.25f, 0.5f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkLeftRightAlphaCurve->FloatCurve.SetKeyInterpMode(WalkLeftRightAlphaCurve->FloatCurve.AddKey(0.5f, 1.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkLeftRightAlphaCurve->FloatCurve.SetKeyInterpMode(WalkLeftRightAlphaCurve->FloatCurve.AddKey(0.75f, 0.5f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkLeftRightAlphaCurve->FloatCurve.SetKeyInterpMode(WalkLeftRightAlphaCurve->FloatCurve.AddKey(1.f, 0.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkingTL->AddInterpFloat(WalkLeftRightAlphaCurve, onWalkingLeftRightTLCallback);

    // FOnTimelineFloat onWalkingFwdBwdTLCallback;
    // onWalkingFwdBwdTLCallback.BindUFunction(this, FName{TEXT("WalkFwdBwdTLCallback")});
    // WalkFwdBwdAlphaCurve = CreateDefaultSubobject<UCurveFloat>(FName("WalkFwdBwdAlphaCurve"));
    // WalkFwdBwdAlphaCurve->FloatCurve.SetKeyInterpMode(WalkFwdBwdAlphaCurve->FloatCurve.AddKey(0.f, 0.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkFwdBwdAlphaCurve->FloatCurve.SetKeyInterpMode(WalkFwdBwdAlphaCurve->FloatCurve.AddKey(0.3f, 1.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkFwdBwdAlphaCurve->FloatCurve.SetKeyInterpMode(WalkFwdBwdAlphaCurve->FloatCurve.AddKey(0.5f, 0.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkFwdBwdAlphaCurve->FloatCurve.SetKeyInterpMode(WalkFwdBwdAlphaCurve->FloatCurve.AddKey(0.8f, 1.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkFwdBwdAlphaCurve->FloatCurve.SetKeyInterpMode(WalkFwdBwdAlphaCurve->FloatCurve.AddKey(1.f, 0.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkingTL->AddInterpFloat(WalkFwdBwdAlphaCurve, onWalkingFwdBwdTLCallback);

    // FOnTimelineFloat onWalkingRollTLCallback;
    // onWalkingRollTLCallback.BindUFunction(this, FName{TEXT("WalkRollTLCallback")});
    // WalkRollAlphaCurve = CreateDefaultSubobject<UCurveFloat>(FName("WalkRollAlphaCurve"));
    // WalkRollAlphaCurve->FloatCurve.SetKeyInterpMode(WalkRollAlphaCurve->FloatCurve.AddKey(0.f, 0.18f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkRollAlphaCurve->FloatCurve.SetKeyInterpMode(WalkRollAlphaCurve->FloatCurve.AddKey(0.15f, 0.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkRollAlphaCurve->FloatCurve.SetKeyInterpMode(WalkRollAlphaCurve->FloatCurve.AddKey(0.4f, 0.5f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkRollAlphaCurve->FloatCurve.SetKeyInterpMode(WalkRollAlphaCurve->FloatCurve.AddKey(0.65f, 1.f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkRollAlphaCurve->FloatCurve.SetKeyInterpMode(WalkRollAlphaCurve->FloatCurve.AddKey(0.9f, 0.5f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkRollAlphaCurve->FloatCurve.SetKeyInterpMode(WalkRollAlphaCurve->FloatCurve.AddKey(1.f, 0.18f), ERichCurveInterpMode::RCIM_Cubic, /*auto*/ true);
    // WalkingTL->AddInterpFloat(WalkRollAlphaCurve, onWalkingRollTLCallback);

    /*FOnTimelineEvent footstepEvent;
    footstepEvent.BindUFunction(this, FName{ TEXT("WalkTLFootstepCallback") });
    WalkingTL->AddEvent(0.35f, footstepEvent);
    WalkingTL->AddEvent(0.85f, footstepEvent);*/

    // FOnTimelineEvent updateWalkEvent;
    // updateWalkEvent.BindUFunction(this, FName{TEXT("WalkTLUpdateEvent")});
    // WalkingTL->SetTimelinePostUpdateFunc(updateWalkEvent);

    // MoveMode = ECustomMovementMode::Walking;

    // SlideTL = CreateDefaultSubobject<UTimelineComponent>(FName("SlideTL"));
    // SlideTL->SetTimelineLength(1.f);
    // SlideTL->SetTimelineLengthMode(ETimelineLengthMode::TL_LastKeyFrame);

    // FOnTimelineFloat onSlideTLCallback;
    // onSlideTLCallback.BindUFunction(this, FName{ TEXT("SlideTLCallback") });
    // SlideAlphaCurve = CreateDefaultSubobject<UCurveFloat>(FName("SlideAlphaCurve"));
    // KeyHandle = SlideAlphaCurve->FloatCurve.AddKey(0.f, 1.f);
    // SlideAlphaCurve->FloatCurve.SetKeyInterpMode(KeyHandle, ERichCurveInterpMode::RCIM_Cubic, /*auto*/true);
    // KeyHandle = SlideAlphaCurve->FloatCurve.AddKey(1.f, 0.f);
    // SlideAlphaCurve->FloatCurve.SetKeyInterpMode(KeyHandle, ERichCurveInterpMode::RCIM_Cubic, /*auto*/true);
    // SlideTL->AddInterpFloat(SlideAlphaCurve, onSlideTLCallback);
    // FOnTimelineEvent onSlideTLFinished;
    // onSlideTLFinished.BindUFunction(this, FName{ TEXT("FinishedSlideDelegate") });
    // SlideTL->SetTimelineFinishedFunc(onSlideTLFinished);

    ADSTL = CreateDefaultSubobject<UTimelineComponent>(FName("ADSTL"));
    ADSTL->SetTimelineLength(1.f);
    ADSTL->SetTimelineLengthMode(ETimelineLengthMode::TL_LastKeyFrame);
}

void AHeroCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ThisClass, Inventory);
    // Only replicate CurrentWeapon to simulated clients and manually sync CurrentWeapon with Owner when we're ready.
    // This allows us to predict weapon changing.
    DOREPLIFETIME_CONDITION(ThisClass, CurrentWeapon, COND_SimulatedOnly);
}

// Called to bind functionality to input
void AHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EnhancedInputComponent->BindAction(PrimaryFireAction, ETriggerEvent::Triggered, this, &ThisClass::InvokeAbility, ERxAbilityInputID::PrimaryFire, true);
        EnhancedInputComponent->BindAction(PrimaryFireAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::PrimaryFire, false);
        EnhancedInputComponent->BindAction(SecondaryFireAction, ETriggerEvent::Triggered, this, &ThisClass::InvokeAbility, ERxAbilityInputID::SecondaryFire, true);
        EnhancedInputComponent->BindAction(SecondaryFireAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::SecondaryFire, false);
        EnhancedInputComponent->BindAction(AlternateFireAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::AlternateFire, true);
        EnhancedInputComponent->BindAction(AlternateFireAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::AlternateFire, false);
        EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Reload, true);
        EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Reload, false);
        EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Sprint, true);
        EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Sprint, false);
        EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Crouch, true);
        EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Crouch, false);
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Jump, true);
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Jump, false);
        EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Interact, true);
        EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Interact, false);
        EnhancedInputComponent->BindAction(TakedownAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Takedown, true);
        EnhancedInputComponent->BindAction(TakedownAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Takedown, false);
        EnhancedInputComponent->BindAction(ConfirmAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Confirm, true);
        EnhancedInputComponent->BindAction(ConfirmAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Confirm, false);
        EnhancedInputComponent->BindAction(CancelAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Cancel, true);
        EnhancedInputComponent->BindAction(CancelAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::Cancel, false);
        EnhancedInputComponent->BindAction(NextWeaponAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::NextWeapon, true);
        EnhancedInputComponent->BindAction(NextWeaponAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::NextWeapon, false);
        EnhancedInputComponent->BindAction(PrevWeaponAction, ETriggerEvent::Started, this, &ThisClass::InvokeAbility, ERxAbilityInputID::PrevWeapon, true);
        EnhancedInputComponent->BindAction(PrevWeaponAction, ETriggerEvent::Completed, this, &ThisClass::InvokeAbility, ERxAbilityInputID::PrevWeapon, false);
        EnhancedInputComponent->BindAction(TogglePerspectiveAction, ETriggerEvent::Started, this, &ThisClass::TogglePerspective);
    }

    // Bind player input to the AbilitySystemComponent. Also called in OnRep_PlayerState because of a potential race condition.
    // BindASCInput();
}

// Server only
void AHeroCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    ARxPlayerState* PS = GetPlayerState<ARxPlayerState>();
    if (PS)
    {
        // Set the ASC on the Server. Clients do this in OnRep_PlayerState()
        AbilitySystemComponent = Cast<URxAbilitySystemComponent>(PS->GetAbilitySystemComponent());

        // AI won't have PlayerControllers so we can init again here just to be sure. No harm in initing twice for heroes that have PlayerControllers.
        PS->GetAbilitySystemComponent()->InitAbilityActorInfo(PS, this);

        WeaponChangingDelayReplicationTagChangedDelegateHandle = AbilitySystemComponent->RegisterGameplayTagEvent(TAG::Ability::Weapon_IsChangingDelayReplication)
                                                                     .AddUObject(this, &ThisClass::WeaponChangingDelayReplicationTagChanged);

        // Set the AttributeSetBase for convenience attribute functions
        AS_Base = PS->GetAttributeSetBase();

        AS_Ammo = PS->GetAmmoAttributeSet();

        // If we handle players disconnecting and rejoining in the future, we'll have to change this so that possession from rejoining doesn't reset attributes.
        // For now assume possession = spawn/respawn.
        InitializeAttributes();

        AddStartupEffects();

        AddCharacterAbilities();

        ARxPlayerController* PC = Cast<ARxPlayerController>(GetController());
        if (PC)
        {
            PC->CreateHUD();

            // WalkingTL->Play();
            TL_Walking.Play();
            UE_LOG(LogTemp, Log, TEXT("Play walkingTL from possessed by"));
        }

        if (AbilitySystemComponent->GetTagCount(TAG::State::Dead) > 0)
        {
            // Set Health/Mana/Stamina to their max. This is only necessary for *Respawn*.
            SetHealth(GetMaxHealth());
            SetMana(GetMaxMana());
            SetStamina(GetMaxStamina());
            SetShield(GetMaxShield());
        }

        // Remove Dead tag
        AbilitySystemComponent->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(TAG::State::Dead));

        InitializeFloatingStatusBar();

        // If player is host on listen server, the floating status bar would have been created for them from BeginPlay before player possession, hide it
        if (IsLocallyControlled() && IsPlayerControlled() && UIFloatingStatusBarComponent && UIFloatingStatusBar)
        {
            UIFloatingStatusBarComponent->SetVisibility(false, true);
        }
    }

    SetupStartupPerspective();
}

UFloatingStatusBar* AHeroCharacter::GetFloatingStatusBar()
{
    return UIFloatingStatusBar;
}

void AHeroCharacter::KnockDown()
{
    if (!HasAuthority())
    {
        return;
    }

    if (IsValid(AbilitySystemComponent))
    {
        AbilitySystemComponent->CancelAllAbilities();

        FGameplayTagContainer EffectTagsToRemove;
        EffectTagsToRemove.AddTag(TAG::Effect::RemoveOnDeath);
        int32 NumEffectsRemoved = AbilitySystemComponent->RemoveActiveEffectsWithTags(EffectTagsToRemove);

        AbilitySystemComponent->ApplyGameplayEffectToSelf(Cast<UGameplayEffect>(KnockDownEffect->GetDefaultObject()), 1.0f, AbilitySystemComponent->MakeEffectContext());
    }

    SetHealth(GetMaxHealth());
    SetShield(0.0f);
}

void AHeroCharacter::PlayKnockDownEffects()
{
    // Store perspective to restore on Revive
    bWasInFirstPersonPerspectiveWhenKnockedDown = IsInFirstPersonPerspective();

    SetPerspective(false);

    // Play it here instead of in the ability to skip extra replication data
    if (AM_Death)
    {
        PlayAnimMontage(AM_Death);
    }

    if (AbilitySystemComponent)
    {
        FGameplayCueParameters GCParameters;
        GCParameters.Location = GetActorLocation();
        AbilitySystemComponent->ExecuteGameplayCueLocal(FGameplayTag::RequestGameplayTag("GameplayCue.Hero.KnockedDown"), GCParameters);
    }
}

void AHeroCharacter::PlayReviveEffects()
{
    // Restore perspective the player had when knocked down
    SetPerspective(bWasInFirstPersonPerspectiveWhenKnockedDown);

    // Play revive particles or sounds here (we don't have any)
    if (AbilitySystemComponent)
    {
        FGameplayCueParameters GCParameters;
        GCParameters.Location = GetActorLocation();
        AbilitySystemComponent->ExecuteGameplayCueLocal(FGameplayTag::RequestGameplayTag("GameplayCue.Hero.Revived"), GCParameters);
    }
}

void AHeroCharacter::FinishDying()
{
    // AHeroCharacter doesn't follow ARxCharacterBase's pattern of Die->Anim->FinishDying because AHeroCharacter can be knocked down
    // to either be revived, bleed out, or finished off by an enemy.

    if (!HasAuthority())
    {
        return;
    }

    RemoveAllWeaponsFromInventory();

    AbilitySystemComponent->RegisterGameplayTagEvent(TAG::Ability::Weapon_IsChangingDelayReplication).Remove(WeaponChangingDelayReplicationTagChangedDelegateHandle);

    // ARxGameModeBase* GM = Cast<ARxGameModeBase>(GetWorld()->GetAuthGameMode());

    // if (GM)
    // {
    // 	GM->HeroDied(GetController());
    // }

    RemoveCharacterAbilities();

    if (IsValid(AbilitySystemComponent))
    {
        AbilitySystemComponent->CancelAllAbilities();

        FGameplayTagContainer EffectTagsToRemove;
        EffectTagsToRemove.AddTag(TAG::Effect::RemoveOnDeath);
        int32 NumEffectsRemoved = AbilitySystemComponent->RemoveActiveEffectsWithTags(EffectTagsToRemove);

        AbilitySystemComponent->ApplyGameplayEffectToSelf(Cast<UGameplayEffect>(DeathEffect->GetDefaultObject()), 1.0f, AbilitySystemComponent->MakeEffectContext());
    }

    OnCharacterDied.Broadcast(this);

    Super::FinishDying();
}

USkeletalMeshComponent* AHeroCharacter::GetFirstPersonMesh() const
{
    return FirstPersonMesh;
}

USkeletalMeshComponent* AHeroCharacter::GetThirdPersonMesh() const
{
    return GetMesh();
}

ARxWeapon* AHeroCharacter::GetCurrentWeapon() const
{
    return CurrentWeapon;
}

bool AHeroCharacter::AddWeaponToInventory(ARxWeapon* NewWeapon, bool bEquipWeapon)
{
    if (DoesWeaponExistInInventory(NewWeapon))
    {
        USoundCue* PickupSound = NewWeapon->GetPickupSound();

        if (PickupSound && IsLocallyControlled())
        {
            UGameplayStatics::SpawnSoundAttached(PickupSound, GetRootComponent());
        }

        if (GetLocalRole() < ROLE_Authority)
        {
            return false;
        }

        // Create a dynamic instant Gameplay Effect to give the primary and secondary ammo
        UGameplayEffect* GEAmmo = NewObject<UGameplayEffect>(GetTransientPackage(), FName(TEXT("Ammo")));
        GEAmmo->DurationPolicy  = EGameplayEffectDurationType::Instant;

        if (NewWeapon->PrimaryAmmoType != TAG::Weapon::Ammo_None)
        {
            int32 Idx = GEAmmo->Modifiers.Num();
            GEAmmo->Modifiers.SetNum(Idx + 1);

            FGameplayModifierInfo& InfoPrimaryAmmo = GEAmmo->Modifiers[Idx];
            InfoPrimaryAmmo.ModifierMagnitude      = FScalableFloat(NewWeapon->GetPrimaryClipAmmo());
            InfoPrimaryAmmo.ModifierOp             = EGameplayModOp::Additive;
            InfoPrimaryAmmo.Attribute              = UAS_Ammo::GetReserveAmmoAttributeFromTag(NewWeapon->PrimaryAmmoType);
        }

        if (NewWeapon->SecondaryAmmoType != TAG::Weapon::Ammo_None)
        {
            int32 Idx = GEAmmo->Modifiers.Num();
            GEAmmo->Modifiers.SetNum(Idx + 1);

            FGameplayModifierInfo& InfoSecondaryAmmo = GEAmmo->Modifiers[Idx];
            InfoSecondaryAmmo.ModifierMagnitude      = FScalableFloat(NewWeapon->GetSecondaryClipAmmo());
            InfoSecondaryAmmo.ModifierOp             = EGameplayModOp::Additive;
            InfoSecondaryAmmo.Attribute              = UAS_Ammo::GetReserveAmmoAttributeFromTag(NewWeapon->SecondaryAmmoType);
        }

        if (GEAmmo->Modifiers.Num() > 0)
        {
            AbilitySystemComponent->ApplyGameplayEffectToSelf(GEAmmo, 1.0f, AbilitySystemComponent->MakeEffectContext());
        }

        NewWeapon->Destroy();

        return false;
    }

    if (GetLocalRole() < ROLE_Authority)
    {
        return false;
    }

    Inventory.Weapons.Add(NewWeapon);
    NewWeapon->SetOwningCharacter(this);
    NewWeapon->AddAbilities();

    if (bEquipWeapon)
    {
        EquipWeapon(NewWeapon);
        ClientSyncCurrentWeapon(CurrentWeapon);
    }

    return true;
}

bool AHeroCharacter::RemoveWeaponFromInventory(ARxWeapon* WeaponToRemove)
{
    if (DoesWeaponExistInInventory(WeaponToRemove))
    {
        if (WeaponToRemove == CurrentWeapon)
        {
            UnEquipCurrentWeapon();
        }

        Inventory.Weapons.Remove(WeaponToRemove);
        WeaponToRemove->RemoveAbilities();
        WeaponToRemove->SetOwningCharacter(nullptr);
        WeaponToRemove->ResetWeapon();

        // Add parameter to drop weapon?

        return true;
    }

    return false;
}

void AHeroCharacter::RemoveAllWeaponsFromInventory()
{
    if (GetLocalRole() < ROLE_Authority)
    {
        return;
    }

    UnEquipCurrentWeapon();

    float radius     = 50.0f;
    float NumWeapons = Inventory.Weapons.Num();

    for (int32 i = Inventory.Weapons.Num() - 1; i >= 0; i--)
    {
        ARxWeapon* Weapon = Inventory.Weapons[i];
        RemoveWeaponFromInventory(Weapon);

        // Set the weapon up as a pickup

        float OffsetX = radius * FMath::Cos((i / NumWeapons) * 2.0f * PI);
        float OffsetY = radius * FMath::Sin((i / NumWeapons) * 2.0f * PI);
        Weapon->OnDropped(GetActorLocation() + FVector(OffsetX, OffsetY, 0.0f));
    }
}

void AHeroCharacter::EquipWeapon(ARxWeapon* NewWeapon)
{
    if (GetLocalRole() < ROLE_Authority)
    {
        ServerEquipWeapon(NewWeapon);
        SetCurrentWeapon(NewWeapon, CurrentWeapon);
        bChangedWeaponLocally = true;
    }
    else
    {
        SetCurrentWeapon(NewWeapon, CurrentWeapon);
    }
}

void AHeroCharacter::ServerEquipWeapon_Implementation(ARxWeapon* NewWeapon)
{
    EquipWeapon(NewWeapon);
}

bool AHeroCharacter::ServerEquipWeapon_Validate(ARxWeapon* NewWeapon)
{
    return true;
}

void AHeroCharacter::NextWeapon()
{
    if (Inventory.Weapons.Num() < 2)
    {
        return;
    }

    int32 CurrentWeaponIndex = Inventory.Weapons.Find(CurrentWeapon);
    UnEquipCurrentWeapon();

    if (CurrentWeaponIndex == INDEX_NONE)
    {
        EquipWeapon(Inventory.Weapons[0]);
    }
    else
    {
        EquipWeapon(Inventory.Weapons[(CurrentWeaponIndex + 1) % Inventory.Weapons.Num()]);
    }
}

void AHeroCharacter::PreviousWeapon()
{
    if (Inventory.Weapons.Num() < 2)
    {
        return;
    }

    int32 CurrentWeaponIndex = Inventory.Weapons.Find(CurrentWeapon);

    UnEquipCurrentWeapon();

    if (CurrentWeaponIndex == INDEX_NONE)
    {
        EquipWeapon(Inventory.Weapons[0]);
    }
    else
    {
        int32 IndexOfPrevWeapon = FMath::Abs(CurrentWeaponIndex - 1 + Inventory.Weapons.Num()) % Inventory.Weapons.Num();
        EquipWeapon(Inventory.Weapons[IndexOfPrevWeapon]);
    }
}

FName AHeroCharacter::GetWeaponAttachPoint()
{
    return WeaponAttachPoint;
}

int32 AHeroCharacter::GetPrimaryClipAmmo() const
{
    if (CurrentWeapon)
    {
        return CurrentWeapon->GetPrimaryClipAmmo();
    }

    return 0;
}

int32 AHeroCharacter::GetMaxPrimaryClipAmmo() const
{
    if (CurrentWeapon)
    {
        return CurrentWeapon->GetMaxPrimaryClipAmmo();
    }

    return 0;
}

int32 AHeroCharacter::GetPrimaryReserveAmmo() const
{
    if (CurrentWeapon && AS_Ammo)
    {
        FGameplayAttribute Attribute = AS_Ammo->GetReserveAmmoAttributeFromTag(CurrentWeapon->PrimaryAmmoType);
        if (Attribute.IsValid())
        {
            return AbilitySystemComponent->GetNumericAttribute(Attribute);
        }
    }

    return 0;
}

int32 AHeroCharacter::GetSecondaryClipAmmo() const
{
    if (CurrentWeapon)
    {
        return CurrentWeapon->GetSecondaryClipAmmo();
    }

    return 0;
}

int32 AHeroCharacter::GetMaxSecondaryClipAmmo() const
{
    if (CurrentWeapon)
    {
        return CurrentWeapon->GetMaxSecondaryClipAmmo();
    }

    return 0;
}

int32 AHeroCharacter::GetSecondaryReserveAmmo() const
{
    if (CurrentWeapon)
    {
        FGameplayAttribute Attribute = AS_Ammo->GetReserveAmmoAttributeFromTag(CurrentWeapon->SecondaryAmmoType);
        if (Attribute.IsValid())
        {
            return AbilitySystemComponent->GetNumericAttribute(Attribute);
        }
    }

    return 0;
}

int32 AHeroCharacter::GetNumWeapons() const
{
    return Inventory.Weapons.Num();
}

bool AHeroCharacter::IsAvailableForInteraction_Implementation(UPrimitiveComponent* InteractionComponent) const
{
    // Hero is available to be revived if knocked down and is not already being revived.
    // If you want multiple heroes reviving someone to speed it up, you would need to change GA_Interact
    // (outside the scope of this sample).
    if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown) && !AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::Interacting))
    {
        return true;
    }

    return IRxInteractable::IsAvailableForInteraction_Implementation(InteractionComponent);
}

float AHeroCharacter::GetInteractionDuration_Implementation(UPrimitiveComponent* InteractionComponent) const
{
    if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown))
    {
        return ReviveDuration;
    }

    return IRxInteractable::GetInteractionDuration_Implementation(InteractionComponent);
}

void AHeroCharacter::PreInteract_Implementation(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent)
{
    if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown) && HasAuthority())
    {
        AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(TAG::Ability::Revive));
    }
}

void AHeroCharacter::PostInteract_Implementation(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent)
{
    if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown) && HasAuthority())
    {
        AbilitySystemComponent->ApplyGameplayEffectToSelf(Cast<UGameplayEffect>(ReviveEffect->GetDefaultObject()), 1.0f, AbilitySystemComponent->MakeEffectContext());
    }
}

void AHeroCharacter::GetPreInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const
{
    if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown))
    {
        bShouldSync = true;
        Type        = EAbilityTaskNetSyncType::OnlyClientWait;
        return;
    }

    IRxInteractable::GetPreInteractSyncType_Implementation(bShouldSync, Type, InteractionComponent);
}

void AHeroCharacter::CancelInteraction_Implementation(UPrimitiveComponent* InteractionComponent)
{
    if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown) && HasAuthority())
    {
        FGameplayTagContainer CancelTags(TAG::Ability::Revive);
        AbilitySystemComponent->CancelAbilities(&CancelTags);
    }
}

FSimpleMulticastDelegate* AHeroCharacter::GetTargetCancelInteractionDelegate(UPrimitiveComponent* InteractionComponent)
{
    return &InteractionCanceledDelegate;
}

void AHeroCharacter::SendLocalInputToASC(bool IsPressed, const ERxAbilityInputID AbilityInputID)
{
    if (AbilitySystemComponent)
    {
        if (IsPressed)
        {
            AbilitySystemComponent->AbilityLocalInputPressed(static_cast<int32>(AbilityInputID));
        }
        else
        {
            AbilitySystemComponent->AbilityLocalInputReleased(static_cast<int32>(AbilityInputID));
        }
    }
}

/**
 * On the Server, Possession happens before BeginPlay.
 * On the Client, BeginPlay happens before Possession.
 * So we can't use BeginPlay to do anything with the AbilitySystemComponent because we don't have it until the PlayerState replicates from possession.
 */
void AHeroCharacter::BeginPlay()
{
    Super::BeginPlay();

    StartingFirstPersonMeshLocation = FirstPersonMesh->GetRelativeLocation();

    // Only needed for Heroes placed in world and when the player is the Server.
    // On respawn, they are set up in PossessedBy.
    // When the player a client, the floating status bars are all set up in OnRep_PlayerState.
    InitializeFloatingStatusBar();

    // CurrentWeapon is replicated only to Simulated clients so sync the current weapon manually
    if (GetLocalRole() == ROLE_AutonomousProxy)
    {
        ServerSyncCurrentWeapon();
    }

    // if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
    //{
    //	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
    //	{
    //		Subsystem->AddMappingContext(DefaultMappingContext, 0);
    //	}
    // }
}

void AHeroCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // Cancel being revived if killed
    // InteractionCanceledDelegate.Broadcast();
    Execute_InteractableCancelInteraction(this, GetThirdPersonMesh());

    Execute_TakedownableCancelTakedown(this, GetThirdPersonMesh());

    // Clear CurrentWeaponTag on the ASC. This happens naturally in UnEquipCurrentWeapon() but
    // that is only called on the server from hero death (the OnRep_CurrentWeapon() would have
    // handled it on the client but that is never called due to the hero being marked pending
    // destroy). This makes sure the client has it cleared.
    if (AbilitySystemComponent)
    {
        AbilitySystemComponent->RemoveLooseGameplayTag(CurrentWeaponTag);
        CurrentWeaponTag = TAG::Weapon::Equipped_None;
        AbilitySystemComponent->AddLooseGameplayTag(CurrentWeaponTag);
    }

    Super::EndPlay(EndPlayReason);
}

void AHeroCharacter::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    StartingThirdPersonCameraBoomArmLength = ThirdPersonCameraBoom->TargetArmLength;
    StartingThirdPersonCameraBoomLocation  = ThirdPersonCameraBoom->GetRelativeLocation();
    StartingThirdPersonMeshLocation        = GetMesh()->GetRelativeLocation();

    CharacterInitialSpawnDefaultInventory();

    if (WalkLeftRightAlphaCurve)
    {
        FOnTimelineFloat OnWalkingLeftRightTLCallback;
        OnWalkingLeftRightTLCallback.BindUFunction(this, "WalkLeftRightTLCallback");
        TL_Walking.AddInterpFloat(WalkLeftRightAlphaCurve, OnWalkingLeftRightTLCallback);
    }

    if (WalkFwdBwdAlphaCurve)
    {
        FOnTimelineFloat OnWalkingFwdBwdTLCallback;
        OnWalkingFwdBwdTLCallback.BindUFunction(this, "WalkFwdBwdTLCallback");
        TL_Walking.AddInterpFloat(WalkFwdBwdAlphaCurve, OnWalkingFwdBwdTLCallback);
    }

    if (WalkRollAlphaCurve)
    {
        FOnTimelineFloat OnWalkingRollTLCallback;
        OnWalkingRollTLCallback.BindUFunction(this, "WalkRollTLCallback");
    }

    FOnTimelineEvent UpdateWalkEvent;
    UpdateWalkEvent.BindUFunction(this, "WalkTLUpdateEvent");
    TL_Walking.SetTimelinePostUpdateFunc(UpdateWalkEvent);
}

void AHeroCharacter::CharacterInitialSpawnDefaultInventory_Implementation()
{
    // UE_LOG(LogTemp, Warning, TEXT("Called from %s with original CharacterInitialSpawnDefaultInventory implementation."), *GetName());
    // UE_LOG(LogTemp, Warning, TEXT("%s() original implementation called. Override this in BP instead!."), *FString(__FUNCTION__));
}

void AHeroCharacter::TogglePerspective()
{
    // If knocked down, always be in 3rd person
    if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown))
    {
        return;
    }

    bIsFirstPersonPerspective = !bIsFirstPersonPerspective;
    SetPerspective(bIsFirstPersonPerspective);
}

void AHeroCharacter::SetPerspective(bool InIsFirstPersonPerspective)
{
    // If knocked down, always be in 3rd person
    if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown) && InIsFirstPersonPerspective)
    {
        return;
    }

    // Only change perspective for the locally controlled player. Simulated proxies should stay in third person.
    // To swap cameras, deactivate current camera (defaults to ThirdPersonCamera), activate desired camera, and call PlayerController->SetViewTarget() on self
    ARxPlayerController* PC = GetController<ARxPlayerController>();
    if (PC && PC->IsLocalPlayerController())
    {
        if (InIsFirstPersonPerspective)
        {
            ThirdPersonCamera->Deactivate();
            FirstPersonCamera->Activate();
            PC->SetViewTarget(this);

            GetMesh()->SetVisibility(false, true);
            FirstPersonMesh->SetVisibility(true, true);
            FirstPersonLegMesh->SetVisibility(true, false); // footstep effect are attached to the fp leg, so we don't want to turn them invisible as well

            // Move third person mesh back so that the shadow doesn't look disconnected
            GetMesh()->SetRelativeLocation(StartingThirdPersonMeshLocation + FVector(InvisibleBodyMeshOffsetLength, 0.0f, 0.0f));
            FirstPersonLegMesh->SetRelativeLocation(StartingThirdPersonMeshLocation + FVector(InvisibleBodyMeshOffsetLength, 0.0f, 0.0f));
        }
        else
        {
            FirstPersonCamera->Deactivate();
            ThirdPersonCamera->Activate();
            PC->SetViewTarget(this);

            FirstPersonMesh->SetVisibility(false, true);
            FirstPersonLegMesh->SetVisibility(false, false); // footstep effect are attached to the fp leg, so we don't want to turn them invisible as well
            GetMesh()->SetVisibility(true, true);

            // Reset the third person mesh
            GetMesh()->SetRelativeLocation(StartingThirdPersonMeshLocation);
            FirstPersonLegMesh->SetRelativeLocation(StartingThirdPersonMeshLocation);
        }
    }
}

void AHeroCharacter::InitializeFloatingStatusBar()
{
    // Only create once
    if (UIFloatingStatusBar || !IsValid(AbilitySystemComponent))
    {
        return;
    }

    // Don't create for locally controlled player. We could add a game setting to toggle this later.
    if (IsPlayerControlled() && IsLocallyControlled())
    {
        return;
    }

    // Need a valid PlayerState
    if (!GetPlayerState())
    {
        return;
    }

    // Setup UI for Locally Owned Players only, not AI or the server's copy of the PlayerControllers
    ARxPlayerController* PC = Cast<ARxPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));
    if (PC && PC->IsLocalPlayerController())
    {
        if (UIFloatingStatusBarClass)
        {
            UIFloatingStatusBar = CreateWidget<UFloatingStatusBar>(PC, UIFloatingStatusBarClass);
            if (UIFloatingStatusBar && UIFloatingStatusBarComponent)
            {
                UIFloatingStatusBarComponent->SetWidget(UIFloatingStatusBar);

                // Setup the floating status bar
                UIFloatingStatusBar->SetHealthPercentage(GetHealth() / GetMaxHealth());
                UIFloatingStatusBar->SetManaPercentage(GetMana() / GetMaxMana());
                UIFloatingStatusBar->SetShieldPercentage(GetShield() / GetMaxShield());
                UIFloatingStatusBar->OwningCharacter = this;
                UIFloatingStatusBar->SetCharacterName(CharacterName);
            }
        }
    }
}

// Client only
void AHeroCharacter::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    ARxPlayerState* PS = GetPlayerState<ARxPlayerState>();
    if (PS)
    {
        // Set the ASC for clients. Server does this in PossessedBy.
        AbilitySystemComponent = Cast<URxAbilitySystemComponent>(PS->GetAbilitySystemComponent());

        // Init ASC Actor Info for clients. Server will init its ASC when it possesses a new Actor.
        AbilitySystemComponent->InitAbilityActorInfo(PS, this);

        // Bind player input to the AbilitySystemComponent. Also called in SetupPlayerInputComponent because of a potential race condition.
        BindASCInput();

        AbilitySystemComponent->AbilityFailedCallbacks.AddUObject(this, &ThisClass::OnAbilityActivationFailed);

        // Set the AttributeSetBase for convenience attribute functions
        AS_Base = PS->GetAttributeSetBase();

        AS_Ammo = PS->GetAmmoAttributeSet();

        // If we handle players disconnecting and rejoining in the future, we'll have to change this so that posession from rejoining doesn't reset attributes.
        // For now assume possession = spawn/respawn.
        InitializeAttributes();

        ARxPlayerController* PC = Cast<ARxPlayerController>(GetController());
        if (PC)
        {
            PC->CreateHUD();

            // setup FP animation if controlled by player (client only)
            WalkingTL->Play();
            UE_LOG(LogTemp, Log, TEXT("Play walkingTL from OnRep_PlayerState"));
        }

        if (CurrentWeapon)
        {
            // If current weapon repped before PlayerState, set tag on ASC
            AbilitySystemComponent->AddLooseGameplayTag(CurrentWeaponTag);
            // Update owning character and ASC just in case it repped before PlayerState
            CurrentWeapon->SetOwningCharacter(this);

            if (!PrimaryReserveAmmoChangedDelegateHandle.IsValid())
            {
                PrimaryReserveAmmoChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAS_Ammo::GetReserveAmmoAttributeFromTag(CurrentWeapon->PrimaryAmmoType)).AddUObject(this, &ThisClass::CurrentWeaponPrimaryReserveAmmoChanged);
            }
            if (!SecondaryReserveAmmoChangedDelegateHandle.IsValid())
            {
                SecondaryReserveAmmoChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAS_Ammo::GetReserveAmmoAttributeFromTag(CurrentWeapon->SecondaryAmmoType)).AddUObject(this, &ThisClass::CurrentWeaponSecondaryReserveAmmoChanged);
            }
        }

        if (AbilitySystemComponent->GetTagCount(TAG::State::Dead) > 0)
        {
            // Set Health/Mana/Stamina/Shield to their max. This is only for *Respawn*. It will be set (replicated) by the
            // Server, but we call it here just to be a little more responsive.
            SetHealth(GetMaxHealth());
            SetMana(GetMaxMana());
            SetStamina(GetMaxStamina());
            SetShield(GetMaxShield());
        }

        // Simulated on proxies don't have their PlayerStates yet when BeginPlay is called so we call it again here
        InitializeFloatingStatusBar();
    }
}

void AHeroCharacter::OnRep_Controller()
{
    Super::OnRep_Controller();

    SetupStartupPerspective();
}

void AHeroCharacter::BindASCInput()
{
    if (!bASCInputBound && IsValid(AbilitySystemComponent) && IsValid(InputComponent))
    {
        FTopLevelAssetPath AbilityEnumAssetPath = FTopLevelAssetPath(FName("/Script/GASShooter"), FName("ERxAbilityInputID"));
        AbilitySystemComponent->BindAbilityActivationToInputComponent(InputComponent, FGameplayAbilityInputBinds(FString("ConfirmTarget"),
                                                                                                                 FString("CancelTarget"), AbilityEnumAssetPath, static_cast<int32>(ERxAbilityInputID::Confirm), static_cast<int32>(ERxAbilityInputID::Cancel)));

        bASCInputBound = true;
    }
}

void AHeroCharacter::SpawnDefaultInventory()
{
    if (GetLocalRole() < ROLE_Authority)
    {
        return;
    }

    int32 NumWeaponClasses = DefaultInventoryWeaponClasses.Num();
    for (int32 i = 0; i < NumWeaponClasses; i++)
    {
        if (!DefaultInventoryWeaponClasses[i])
        {
            // An empty item was added to the Array in blueprint
            continue;
        }

        ARxWeapon* NewWeapon = GetWorld()->SpawnActorDeferred<ARxWeapon>(DefaultInventoryWeaponClasses[i], FTransform::Identity, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

        NewWeapon->bSpawnWithCollision = false;
        NewWeapon->FinishSpawning(FTransform::Identity);

        bool bEquipFirstWeapon = i == 0;
        AddWeaponToInventory(NewWeapon, bEquipFirstWeapon);
    }
}

void AHeroCharacter::SetupStartupPerspective()
{
    APlayerController* PC = Cast<APlayerController>(GetController());

    if (PC && PC->IsLocalController())
    {
        bIsFirstPersonPerspective = bStartInFirstPersonPerspective;
        SetPerspective(bIsFirstPersonPerspective);
    }
}

bool AHeroCharacter::DoesWeaponExistInInventory(ARxWeapon* InWeapon)
{
    // UE_LOG(LogTemp, Log, TEXT("%s InWeapon class %s"), *FString(__FUNCTION__), *InWeapon->GetClass()->GetName());

    for (ARxWeapon* Weapon : Inventory.Weapons)
    {
        if (Weapon && InWeapon && Weapon->GetClass() == InWeapon->GetClass())
        {
            return true;
        }
    }

    return false;
}

void AHeroCharacter::SetCurrentWeapon(ARxWeapon* NewWeapon, ARxWeapon* LastWeapon)
{
    if (NewWeapon == LastWeapon)
    {
        return;
    }

    // Cancel active weapon abilities
    if (AbilitySystemComponent)
    {
        FGameplayTagContainer AbilityTagsToCancel = FGameplayTagContainer(TAG::Ability::Weapon);
        AbilitySystemComponent->CancelAbilities(&AbilityTagsToCancel);
    }

    UnEquipWeapon(LastWeapon);

    if (NewWeapon)
    {
        if (AbilitySystemComponent)
        {
            // Clear out potential NoWeaponTag
            AbilitySystemComponent->RemoveLooseGameplayTag(CurrentWeaponTag);
        }

        // Weapons coming from OnRep_CurrentWeapon won't have the owner set
        CurrentWeapon = NewWeapon;
        CurrentWeapon->SetOwningCharacter(this);
        CurrentWeapon->Equip();
        CurrentWeaponTag = CurrentWeapon->WeaponTag;

        if (AbilitySystemComponent)
        {
            AbilitySystemComponent->AddLooseGameplayTag(CurrentWeaponTag);
        }

        ARxPlayerController* PC = GetController<ARxPlayerController>();
        if (PC && PC->IsLocalController())
        {
            PC->SetEquippedWeaponPrimaryIconFromSprite(CurrentWeapon->PrimaryIcon);
            PC->SetEquippedWeaponStatusText(CurrentWeapon->StatusText);
            PC->SetPrimaryClipAmmo(CurrentWeapon->GetPrimaryClipAmmo());
            PC->SetPrimaryReserveAmmo(GetPrimaryReserveAmmo());
            PC->SetHUDReticle(CurrentWeapon->GetPrimaryHUDReticleClass());
        }

        NewWeapon->OnPrimaryClipAmmoChanged.AddDynamic(this, &ThisClass::CurrentWeaponPrimaryClipAmmoChanged);
        NewWeapon->OnSecondaryClipAmmoChanged.AddDynamic(this, &ThisClass::CurrentWeaponSecondaryClipAmmoChanged);

        if (AbilitySystemComponent)
        {
            PrimaryReserveAmmoChangedDelegateHandle   = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAS_Ammo::GetReserveAmmoAttributeFromTag(CurrentWeapon->PrimaryAmmoType)).AddUObject(this, &ThisClass::CurrentWeaponPrimaryReserveAmmoChanged);
            SecondaryReserveAmmoChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAS_Ammo::GetReserveAmmoAttributeFromTag(CurrentWeapon->SecondaryAmmoType)).AddUObject(this, &ThisClass::CurrentWeaponSecondaryReserveAmmoChanged);
        }

        UAnimMontage* Equip1PMontage = CurrentWeapon->GetEquip1PMontage();
        if (Equip1PMontage && GetFirstPersonMesh() && GetFirstPersonMesh()->GetAnimInstance())
        {
            GetFirstPersonMesh()->GetAnimInstance()->Montage_Play(Equip1PMontage);
        }

        UAnimMontage* Equip3PMontage = CurrentWeapon->GetEquip3PMontage();
        if (Equip3PMontage && GetThirdPersonMesh() && GetThirdPersonMesh()->GetAnimInstance())
        {
            GetThirdPersonMesh()->GetAnimInstance()->Montage_Play(Equip3PMontage);
        }
    }
    else
    {
        // This will clear HUD, tags etc
        UnEquipCurrentWeapon();
    }
}

void AHeroCharacter::UnEquipWeapon(ARxWeapon* WeaponToUnEquip)
{
    // TODO this will run into issues when calling UnEquipWeapon explicitly and the WeaponToUnEquip == CurrentWeapon

    if (WeaponToUnEquip)
    {
        WeaponToUnEquip->OnPrimaryClipAmmoChanged.RemoveDynamic(this, &ThisClass::CurrentWeaponPrimaryClipAmmoChanged);
        WeaponToUnEquip->OnSecondaryClipAmmoChanged.RemoveDynamic(this, &ThisClass::CurrentWeaponSecondaryClipAmmoChanged);

        if (AbilitySystemComponent)
        {
            AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAS_Ammo::GetReserveAmmoAttributeFromTag(WeaponToUnEquip->PrimaryAmmoType)).Remove(PrimaryReserveAmmoChangedDelegateHandle);
            AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAS_Ammo::GetReserveAmmoAttributeFromTag(WeaponToUnEquip->SecondaryAmmoType)).Remove(SecondaryReserveAmmoChangedDelegateHandle);
        }

        WeaponToUnEquip->UnEquip();
    }
}

void AHeroCharacter::UnEquipCurrentWeapon()
{
    if (AbilitySystemComponent)
    {
        AbilitySystemComponent->RemoveLooseGameplayTag(CurrentWeaponTag);
        CurrentWeaponTag = TAG::Weapon::Equipped_None;
        AbilitySystemComponent->AddLooseGameplayTag(CurrentWeaponTag);
    }

    UnEquipWeapon(CurrentWeapon);
    CurrentWeapon = nullptr;

    ARxPlayerController* PC = GetController<ARxPlayerController>();
    if (PC && PC->IsLocalController())
    {
        PC->SetEquippedWeaponPrimaryIconFromSprite(nullptr);
        PC->SetEquippedWeaponStatusText(FText());
        PC->SetPrimaryClipAmmo(0);
        PC->SetPrimaryReserveAmmo(0);
        PC->SetHUDReticle(nullptr);
    }
}

void AHeroCharacter::InvokeAbility(const FInputActionValue& Value, ERxAbilityInputID Id, bool IsActive)
{
    if (IsAlive())
    {
        SendLocalInputToASC(IsActive, Id);
    }
}
// void AHeroCharacter::Move(const FInputActionValue& Value)
//{
//	if (IsAlive())
//	{
//		FVector2D MovementVector = Value.Get<FVector2D>();
//
//		if (Controller != nullptr)
//		{
//			const FRotator Rotation = Controller->GetControlRotation();
//			const FRotator YawRotation(0, Rotation.Yaw, 0);
//
//			FVector ForwardDirection;
//			FVector RightDirection;
//			FVector UpDirection;
//
//			FRotationMatrix(YawRotation).GetUnitAxes(ForwardDirection, RightDirection, UpDirection);
//
//			AddMovementInput(ForwardDirection, MovementVector.Y);
//			AddMovementInput(RightDirection, MovementVector.X);
//		}
//	}
// }
//
// void AHeroCharacter::Look(const FInputActionValue& Value)
//{
//	FVector2D LookAxisVector = Value.Get<FVector2D>();
//
//	if (Controller != nullptr)
//	{
//		AddControllerYawInput(LookAxisVector.X);
//		AddControllerPitchInput(LookAxisVector.Y);
//	}
// }

void AHeroCharacter::CurrentWeaponPrimaryClipAmmoChanged(int32 OldPrimaryClipAmmo, int32 NewPrimaryClipAmmo)
{
    ARxPlayerController* PC = GetController<ARxPlayerController>();
    if (PC && PC->IsLocalController())
    {
        PC->SetPrimaryClipAmmo(NewPrimaryClipAmmo);
    }
}

void AHeroCharacter::CurrentWeaponSecondaryClipAmmoChanged(int32 OldSecondaryClipAmmo, int32 NewSecondaryClipAmmo)
{
    ARxPlayerController* PC = GetController<ARxPlayerController>();
    if (PC && PC->IsLocalController())
    {
        PC->SetSecondaryClipAmmo(NewSecondaryClipAmmo);
    }
}

void AHeroCharacter::CurrentWeaponPrimaryReserveAmmoChanged(const FOnAttributeChangeData& Data)
{
    ARxPlayerController* PC = GetController<ARxPlayerController>();
    if (PC && PC->IsLocalController())
    {
        PC->SetPrimaryReserveAmmo(Data.NewValue);
    }
}

void AHeroCharacter::CurrentWeaponSecondaryReserveAmmoChanged(const FOnAttributeChangeData& Data)
{
    ARxPlayerController* PC = GetController<ARxPlayerController>();
    if (PC && PC->IsLocalController())
    {
        PC->SetSecondaryReserveAmmo(Data.NewValue);
    }
}

void AHeroCharacter::WeaponChangingDelayReplicationTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
    if (CallbackTag == TAG::Ability::Weapon_IsChangingDelayReplication)
    {
        if (NewCount < 1)
        {
            // We only replicate the current weapon to simulated proxies so manually sync it when the weapon changing delay replication
            // tag is removed. We keep the weapon changing tag on for ~1s after the equip montage to allow for activating changing weapon
            // again without the server trying to clobber the next locally predicted weapon.
            ClientSyncCurrentWeapon(CurrentWeapon);
        }
    }
}

void AHeroCharacter::OnRep_CurrentWeapon(ARxWeapon* LastWeapon)
{
    bChangedWeaponLocally = false;
    SetCurrentWeapon(CurrentWeapon, LastWeapon);
}

void AHeroCharacter::OnRep_Inventory()
{
    if (GetLocalRole() == ROLE_AutonomousProxy && Inventory.Weapons.Num() > 0 && !CurrentWeapon)
    {
        // Since we don't replicate the CurrentWeapon to the owning client, this is a way to ask the Server to sync
        // the CurrentWeapon after it's been spawned via replication from the Server.
        // The weapon spawning is replicated but the variable CurrentWeapon is not on the owning client.
        ServerSyncCurrentWeapon();
    }
}

void AHeroCharacter::OnAbilityActivationFailed(const UGameplayAbility* FailedAbility, const FGameplayTagContainer& FailTags)
{
    if (FailedAbility && FailedAbility->GetAssetTags().HasTagExact(TAG::Ability::Weapon_IsChanging))
    {
        if (bChangedWeaponLocally)
        {
            // Ask the Server to resync the CurrentWeapon that we predictively changed
            UE_LOG(LogTemp, Warning, TEXT("%s Weapon Changing ability activation failed. Syncing CurrentWeapon. %s. %s"), *FString(__FUNCTION__),
                   *URxBPFunctionLibrary::GetPlayerEditorWindowRole(GetWorld()), *FailTags.ToString());

            ServerSyncCurrentWeapon();
        }
    }
}

void AHeroCharacter::ServerSyncCurrentWeapon_Implementation()
{
    ClientSyncCurrentWeapon(CurrentWeapon);
}

bool AHeroCharacter::ServerSyncCurrentWeapon_Validate()
{
    return true;
}

void AHeroCharacter::ClientSyncCurrentWeapon_Implementation(ARxWeapon* InWeapon)
{
    ARxWeapon* LastWeapon = CurrentWeapon;
    CurrentWeapon         = InWeapon;
    OnRep_CurrentWeapon(LastWeapon);
}

bool AHeroCharacter::ClientSyncCurrentWeapon_Validate(ARxWeapon* InWeapon)
{
    return true;
}
////////////////////////////////////////////////////////////////////////////////// FP Procedural Animation Public Pure Getter (For AnimBP Property Access)

FVector AHeroCharacter::GetLocationLagPos() const
{
    return LocationLagPos;
}

FVector AHeroCharacter::GetWalkAnimPos() const
{
    return WalkAnimPos;
}

FRotator AHeroCharacter::GetWalkAnimRot() const
{
    return WalkAnimRot;
}

float AHeroCharacter::GetWalkAnimAlpha() const
{
    return WalkAnimAlpha;
}

// float AHeroCharacter::GetDipAlpha() const
//{
//	return DipAlpha;
// }

FVector AHeroCharacter::GetPitchOffsetPos() const
{
    return PitchOffsetPos;
}

FVector AHeroCharacter::GetCamRotOffset() const
{
    return CamRotOffset;
}

FRotator AHeroCharacter::GetCamRotCurrent() const
{
    return CamRotCurrent;
}

FRotator AHeroCharacter::GetCamRotRate() const
{
    return CamRotRate;
}

FRotator AHeroCharacter::GetInAirTilt() const
{
    return InAirTilt;
}

FVector AHeroCharacter::GetInAirOffset() const
{
    return InAirOffset;
}

FVector AHeroCharacter::GetCamOffsetCurrent() const
{
    return CamOffsetCurrent;
}

float AHeroCharacter::GetCamAnimAlpha() const
{
    return CamAnimAlpha;
}

float AHeroCharacter::GetADSAlpha() const
{
    return ADSAlpha;
}

float AHeroCharacter::GetADSAlphaInversed() const
{
    return ADSAlphaInversed;
}

float AHeroCharacter::GetADSAlphaLerp() const
{
    return ADSAlphaLerp;
}

float AHeroCharacter::GetHasWeaponAlpha() const
{
    return CurrentWeapon ? 1.f : 0.f;
}

float AHeroCharacter::GetCrouchAlpha() const
{
    return CrouchAlpha;
}

float AHeroCharacter::GetDipAlpha() const
{
    return DipAlpha;
}

FVector AHeroCharacter::GetADSOffset() const
{
    return CurrentWeapon ? CurrentWeapon->GetADSOffset() : FVector();
    ;
}

void AHeroCharacter::SetOffsetRootLocationOffset(FVector LocationOffset)
{
    Offset_Root->SetRelativeLocation(Offset_Root_LocationOffsetBase + LocationOffset);
}

////////////////////////////////////////////////////////////////////////////////// FP Procedural Animation
void AHeroCharacter::WalkLeftRightTLCallback(float val)
{
    WalkLeftRightAlpha = val;
}

void AHeroCharacter::WalkFwdBwdTLCallback(float val)
{
    WalkFwdBwdAlpha = val;
}

void AHeroCharacter::WalkRollTLCallback(float val)
{
    WalkRollAlpha = val;
}

// void AHeroCharacter::WalkTLFootstepCallback()
//{
//	if (MoveMode != ECustomMovementMode::Sliding && FootstepCue != nullptr)
//	{
//		float normalizedSpeed = UKismetMathLibrary::NormalizeToRange(GetVelocity().Length(), 0.f, BaseWalkSpeed);
//		float volumeMultiplier = FMath::Lerp(0.2f, 1.f, normalizedSpeed);
//		float pitchMultiplier = FMath::Lerp(0.8f, 1.f, normalizedSpeed);
//		UGameplayStatics::PlaySoundAtLocation(this, FootstepCue, GetActorLocation(), volumeMultiplier, pitchMultiplier);
//	}
//
//	if (MoveMode == ECustomMovementMode::Sprinting)
//	{
//		Dip(4.f, 0.35f);
//	}
// }

void AHeroCharacter::WalkTLUpdateEvent()
{

    // update walk anim position
    float lerpedWalkAnimPosX = FMath::Lerp(-0.4f, 0.4f, WalkLeftRightAlpha);
    float lerpedWalkAnimPosZ = FMath::Lerp(-0.35f, 0.2f, WalkFwdBwdAlpha);
    WalkAnimPos              = FVector(lerpedWalkAnimPosX, 0.f, lerpedWalkAnimPosZ);

    // update walk anim rotation
    float lerpedWalkAnimRotPitch = FMath::Lerp(1.f, -1.f, WalkRollAlpha);
    WalkAnimRot                  = FRotator(lerpedWalkAnimRotPitch, 0.f, 0.f);

    // get alpha of walking intensity
    float normalizedSpeed = UKismetMathLibrary::NormalizeToRange(GetVelocity().Length(), 0.f, BaseWalkSpeed);
    if (GetCharacterMovement()->MovementMode == EMovementMode::MOVE_Falling)
    {
        WalkAnimAlpha = 0.f;
    }
    else
    {
        WalkAnimAlpha = FMath::Clamp(normalizedSpeed, 0.f, 1.f); // had to clamp this because when sprinting, this would jump up beyond 1 and the footstep is too fast
    }

    float lerpedWalkAnimAlpha = FMath::Lerp(0.f, 1.65f, WalkAnimAlpha);
    WalkingTL->SetPlayRate(lerpedWalkAnimAlpha);

    // update location lag vars
    UpdateVelocityVars();

    // update look input vars
    UpdateLookInputVars(CamRotCurrent);

    // camera animation
    FVector camOffset;
    float camAnimAlpha;
    ProcCamAnim(camOffset, camAnimAlpha);
}

void AHeroCharacter::UpdateVelocityVars()
{
    float velocityDotForwardVec = FVector::DotProduct(GetVelocity(), GetActorForwardVector());
    float velocityDotRightVec   = FVector::DotProduct(GetVelocity(), GetActorRightVector());
    float velocityDotUpVec      = FVector::DotProduct(GetVelocity(), GetActorUpVector());

    float Y = velocityDotForwardVec / (BaseWalkSpeed * -1.f);
    float X = velocityDotRightVec / BaseWalkSpeed;
    float Z = velocityDotUpVec / GetCharacterMovement()->JumpZVelocity * -1.f;

    FVector resultingVec      = FVector(X, Y, Z);
    FVector scaledVec         = resultingVec * 2.f;
    FVector ClampedVectorSize = scaledVec.GetClampedToSize(0.f, 4.f);

    float deltaTime     = GetWorld()->DeltaTimeSeconds;
    float interpSpeed   = (1.f / deltaTime) / 6.f;
    FVector interpedVec = FMath::VInterpTo(LocationLagPos, ClampedVectorSize, deltaTime, interpSpeed);
    LocationLagPos      = interpedVec;

    FRotator oldRotator = Mesh_Root->GetRelativeRotation();
    float newRoll       = FMath::Lerp(0.f, LocationLagPos.X * 5.f, GetADSAlpha());
    Mesh_Root->SetRelativeRotation(FRotator(oldRotator.Pitch, oldRotator.Yaw, newRoll));

    interpSpeed            = (1.f / deltaTime) / 12.f;
    FRotator targetRInterp = FRotator((LocationLagPos.Z * -2.f), 0.f, 0.f);
    FRotator interpedRot   = FMath::RInterpTo(InAirTilt, targetRInterp, deltaTime, interpSpeed);
    InAirTilt              = interpedRot;

    FVector targetVInterp          = FVector((LocationLagPos.Z * -0.5f), 0.f, 0.f);
    FVector interpedInAirOffsetVec = FMath::VInterpTo(InAirOffset, targetVInterp, deltaTime, interpSpeed);
    InAirOffset                    = interpedInAirOffsetVec;
}

void AHeroCharacter::UpdateLookInputVars(FRotator CamRotPrev)
{
    // Step 1: determining how much to offset the viewmodel based
    // on our current camera pitch
    FRotator deltaRotator = UKismetMathLibrary::NormalizedDeltaRotator(GetControlRotation(), GetActorRotation());
    float normalizedPitch = UKismetMathLibrary::NormalizeToRange(deltaRotator.Pitch, -90.f, 90.f);
    float lerpedY         = FMath::Lerp(3.f, -3.f, normalizedPitch);
    float lerpedZ         = FMath::Lerp(2.f, -2.f, normalizedPitch);
    PitchOffsetPos        = FVector(0.f, lerpedY, lerpedZ);

    float normalizedFurther            = UKismetMathLibrary::NormalizeToRange(normalizedPitch, 0.f, 0.5f);
    float clampedNormalizedPitch       = FMath::Clamp(normalizedFurther, 0.f, 1.f);
    float lerpedClampedNormalizedPitch = FMath::Lerp(15.f, 0.f, clampedNormalizedPitch);
    FVector newRelativeLocation        = FVector(lerpedClampedNormalizedPitch, FP_Root->GetRelativeLocation().Y, FP_Root->GetRelativeLocation().Z);
    FP_Root->SetRelativeLocation(newRelativeLocation);

    // Step 2: finding the rotation rate of our camera and smoothing
    // the result to use for our weapon sway
    CamRotCurrent        = FirstPersonCamera->GetComponentRotation();
    FRotator deltaCamRot = UKismetMathLibrary::NormalizedDeltaRotator(CamRotCurrent, CamRotPrev);
    float deltaCamRotPitch, deltaCamRotYaw, deltaCamRotRoll;
    UKismetMathLibrary::BreakRotator(deltaCamRot, deltaCamRotRoll, deltaCamRotPitch, deltaCamRotYaw);
    float pitchInverse        = deltaCamRotPitch * -1.f;
    float clampedPitchInverse = FMath::Clamp(pitchInverse, -5.f, 5.f);
    float clampedYaw          = FMath::Clamp(deltaCamRotYaw, -5.f, 5.f);
    FRotator newRotator       = FRotator(0.f, clampedYaw, clampedPitchInverse);
    float deltaSeconds        = GetWorld()->DeltaTimeSeconds;
    // float weaponWeight = bHasWeapon ? FMath::Clamp(CurrentWeapon->WeaponSwaySpeed, 6.f, 80.f) : 6.f;
    // float interpSpeed = (1.f / deltaSeconds) / weaponWeight;
    float interpSpeed = (1.f / deltaSeconds) / 36.f;
    CamRotRate        = UKismetMathLibrary::RInterpTo(CamRotRate, newRotator, deltaSeconds, interpSpeed);

    // Step 3: figuring out the amount to offset our viewmodel by,
    // in order to counteract the rotation of our weapon sway
    float normalizedRoll = UKismetMathLibrary::NormalizeToRange(CamRotRate.Roll, -5.f, 5.f);
    float lerpedRoll     = FMath::Lerp(-10.f, 10.f, normalizedRoll);

    float normalizedYaw = UKismetMathLibrary::NormalizeToRange(CamRotRate.Yaw, -5.f, 5.f);
    float lerpedYaw     = FMath::Lerp(-6.f, 6.f, normalizedYaw);
    CamRotOffset        = FVector(lerpedYaw, 0.f, lerpedRoll);
}

void AHeroCharacter::ProcCamAnim(FVector& CamOffsetArg, float& CamAnimAlphaArg)
{
    FTransform spine_03_Transform     = FirstPersonMesh->GetSocketTransform(FName("spine_03"));
    FTransform hand_r_Transform       = FirstPersonMesh->GetSocketTransform(FName("hand_r"));
    FVector inversedTransformLocation = UKismetMathLibrary::InverseTransformLocation(spine_03_Transform, hand_r_Transform.GetLocation());
    FVector differenceVec             = PrevHandLoc - inversedTransformLocation;
    FVector swappedAxesVec            = FVector(differenceVec.Y, differenceVec.Z, differenceVec.X);
    CamOffset                         = swappedAxesVec * FVector(-1.f, 1.f, -1.f);
    FVector multipliedVec             = CamOffset * CamStrength;
    PrevHandLoc                       = inversedTransformLocation;

    UAnimInstance* meshAnimInstance = FirstPersonMesh->GetAnimInstance();
    bool isAnyMontagePlaying        = meshAnimInstance->IsAnyMontagePlaying();
    auto currentActiveMontage       = meshAnimInstance->GetCurrentActiveMontage();
    bool isMontageActive            = meshAnimInstance->Montage_IsActive(currentActiveMontage);
    float lowerSelectFloat          = isMontageActive ? 1.f : 0.f;
    float upperSelectFloat          = isAnyMontagePlaying ? lowerSelectFloat : 0.f;
    float deltaSeconds              = GetWorld()->DeltaTimeSeconds;
    float interpSpeed               = (1.f / deltaSeconds) / 24.f;
    FVector interpedVec             = UKismetMathLibrary::VInterpTo(CamOffsetCurrent, multipliedVec, deltaSeconds, interpSpeed);
    CamOffsetCurrent                = interpedVec.GetClampedToSize(0.f, 10.f);

    interpSpeed  = (1.f / deltaSeconds) / 60.f;
    CamAnimAlpha = UKismetMathLibrary::FInterpTo(CamAnimAlpha, upperSelectFloat, deltaSeconds, interpSpeed);

    CamOffsetArg    = CamOffsetCurrent;
    CamAnimAlphaArg = CamAnimAlpha;
}

void AHeroCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
    Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
    if (GetCharacterMovement()->MovementMode == EMovementMode::MOVE_Falling)
    {
        // change coyote time based on speed
        float normalizedSpeed = UKismetMathLibrary::NormalizeToRange(GetVelocity().Length(), 0.f, BaseWalkSpeed);
        float alpha           = FMath::Clamp(normalizedSpeed, 0.f, 1.f);
        float lerpedValue     = FMath::Lerp(0.25f, 1.f, alpha);
        float time            = CoyoteTime * lerpedValue;
        GetWorldTimerManager().SetTimer(CoyoteTimerHandle, this, &ThisClass::CoyoteTimePassed, time, true);
    }
}

// void AHeroCharacter::CustomUnCrouch()
//{
//	GetWorldTimerManager().SetTimer(UnCrouchTimerHandle, this, &ThisClass::OnCheckCanStand, (1.f / 30.f), true);
// }
//
// void AHeroCharacter::OnCheckCanStand()
//{
//	FVector SphereStart = FVector(GetActorLocation().X, GetActorLocation().Y, (GetActorLocation().Z + CrouchHalfHeight));
//
//	//float lerpedHeight = FMath::Lerp(0.f, (StandHalfHeight - CrouchHalfHeight), CrouchAlpha);
//	//float scaledLerpedHeight = lerpedHeight * 1.1f;
//	//float sphereEndZ = (GetActorLocation().Z + CrouchHalfHeight) + scaledLerpedHeight;
//
//	float sphereEndZ = SphereStart.Z + (StandHalfHeight * 1.2 - CrouchHalfHeight);
//	FVector SphereEnd = FVector(GetActorLocation().X, GetActorLocation().Y, sphereEndZ);
//	float sphereRadius = GetCapsuleComponent()->GetScaledCapsuleRadius() * 1.1f;
//	FCollisionShape Sphere{ FCollisionShape::MakeSphere(sphereRadius) };
//	FCollisionQueryParams Params = FCollisionQueryParams();
//	Params.AddIgnoredActor(this);
//	FHitResult HitResult;
//
//	bool isStuck = GetWorld()->SweepSingleByChannel(HitResult, SphereStart, SphereEnd, FQuat::Identity, ECollisionChannel::ECC_Visibility, Sphere, Params);
//	bool isFalling = GetCharacterMovement()->IsFalling();
//
//	if (!isStuck || isFalling)
//	{
//		SetIsCrouching(false);
//		StandUpFromCrouch();
//		GetWorld()->GetTimerManager().ClearTimer(UnCrouchTimerHandle);
//		UnCrouchTimerHandle.Invalidate();
//	}
// }
//
// bool AHeroCharacter::SetIsCrouching(bool newState)
//{
//	bIsCrouching = newState;
//	return bIsCrouching;
// }
//
// bool AHeroCharacter::GetIsCrouching() const
//{
//	return bIsCrouching;
// }

void AHeroCharacter::Landed(const FHitResult& Hit)
{
    Super::Landed(Hit);
    LandingDip();

    JumpsLeft = JumpsMax;

    // sequence 1
    // On landing, clear coyote timer
    GetWorld()->GetTimerManager().ClearTimer(CoyoteTimerHandle);
    CoyoteTimerHandle.Invalidate();

    //// sequence 2
    // if (CrouchKeyHeld && MoveMode == ECustomMovementMode::Sprinting)
    //{
    //	ForceStartSlide();
    // }
}

void AHeroCharacter::OnJumped_Implementation()
{
    Super::OnJumped_Implementation();

    JumpsLeft = FMath::Clamp(JumpsLeft - 1, 0, JumpsMax);
    Dip(5.f, 1.f);

    /*if (float remainingTime = GetWorld()->GetTimerManager().GetTimerRemaining(CoyoteTimerHandle); remainingTime > 0.f)
    {
            if (JumpCue != nullptr)
            {
                    float normalizedSpeed = UKismetMathLibrary::NormalizeToRange(GetVelocity().Length(), 0.f, BaseWalkSpeed);
                    UGameplayStatics::PlaySoundAtLocation(this, JumpCue, GetActorLocation());
            }
    }*/

    // On jump, clear coyote timer
    GetWorld()->GetTimerManager().ClearTimer(CoyoteTimerHandle);
    CoyoteTimerHandle.Invalidate();
}

bool AHeroCharacter::CanJumpInternal_Implementation() const
{
    bool canJump        = Super::CanJumpInternal_Implementation();
    float remainingTime = GetWorld()->GetTimerManager().GetTimerRemaining(CoyoteTimerHandle);

    // bool isSlideTLActive = SlideTL->IsActive();
    // bool selected = isSlideTLActive ? SlideTL->GetPlaybackPosition() > 0.25f : true;
    // return (canJump || remainingTime > 0.f || JumpsLeft > 0) && (!isTimerActive && selected);
    return (canJump || remainingTime > 0.f || JumpsLeft > 0);
}

void AHeroCharacter::CoyoteTimePassed()
{
    JumpsLeft -= 1;
}

void AHeroCharacter::LandingDip()
{
    float lastZVelocity      = GetCharacterMovement()->GetLastUpdateVelocity().Z;
    float ZVectorLength      = FVector(0.f, 0.f, lastZVelocity).Length();
    float jumpZVelocity      = GetCharacterMovement()->JumpZVelocity;
    float normalizedVelocity = UKismetMathLibrary::NormalizeToRange(ZVectorLength, 0.f, jumpZVelocity);
    float clampedVelocity    = FMath::Clamp(normalizedVelocity, 0.f, 1.f);
    Dip(3.f, clampedVelocity);
    /*if (LandCue != nullptr)
    {
            float normalizedSpeed = UKismetMathLibrary::NormalizeToRange(GetVelocity().Length(), 0.f, BaseWalkSpeed);
            UGameplayStatics::PlaySoundAtLocation(this, LandCue, GetActorLocation(), clampedVelocity);
    }*/
}

/// flinch for the fp viewmodel when damaged, unlike the 3p mesh hit react, this doesn't need to be multicasted since only the player will see it in fp
void AHeroCharacter::AddDamageIndicator(FVector SourceLocation)
{
    Super::AddDamageIndicator(SourceLocation);

    if (!GetWorldTimerManager().IsTimerActive(DamageFlinchTimer))
    {
        Dip(4.f, 0.5f);
        GetWorldTimerManager().SetTimer(DamageFlinchTimer, this, &ThisClass::ClearDamageFlinchTimer, 0.3f, false);
    }
}

void AHeroCharacter::ClearDamageFlinchTimer()
{
    GetWorldTimerManager().ClearTimer(DamageFlinchTimer);
    DamageFlinchTimer.Invalidate();
}

void AHeroCharacter::HandleAbilityInput(const FInputActionValue& Value, ERxAbilityInputID InputID)
{
}

void AHeroCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (TL_Walking.IsPlaying())
    {
        TL_Walking.TickTimeline(DeltaTime);
    }
}
