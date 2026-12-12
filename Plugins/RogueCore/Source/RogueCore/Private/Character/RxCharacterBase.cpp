// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/RxCharacterBase.h"
#include "GAS/Attributes/AS_Base.h"
#include "GAS/RxAbilitySystemComponent.h"
#include "GAS/RxAbilitySystemGlobals.h"
#include "GAS/RxGameplayTags.h"
#include "GAS/Abilities/RxGameplayAbility.h"
#include "Character/RxCharacterMovementComponent.h"
#include "UI/DamageTextComponent.h"
#include "UI/DamageMarkerComponent.h"
#include "UI/KillMarkerComponent.h"
#include "UI/HUDDamageIndicator.h"
#include "UI/FloatingStatusBar.h"

#include "Components/CapsuleComponent.h"
#include "MotionWarpingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Sound/SoundCue.h"
#include "UObject/Object.h"

ARxCharacterBase::ARxCharacterBase(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer.SetDefaultSubobjectClass<URxCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
    PrimaryActorTick.bCanEverTick = false;

    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);

    bAlwaysRelevant = true;

    MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));

    if (!DamageNumberClass)
    {
        // UE_LOG(LogTemp, Error, TEXT("%s() Failed to find DamageNumberClass. If it was moved, please update the reference location in C++."), *FString(__FUNCTION__));
    }

    if (!DamageMarkerClass)
    {
        // UE_LOG(LogTemp, Error, TEXT("%s() Failed to find DamageMarkerClass. If it was moved, please update the reference location in C++."), *FString(__FUNCTION__));
    }

    if (!KillMarkerClass)
    {
        // UE_LOG(LogTemp, Error, TEXT("%s() Failed to find KillMarkerClass. If it was moved, please update the reference location in C++."), *FString(__FUNCTION__));
    }

    if (!DamageIndicatorClass)
    {
        // UE_LOG(LogTemp, Error, TEXT("%s() Failed to find DamageIndicatorClass. If it was moved, please update the reference location in C++."), *FString(__FUNCTION__));
    }
}

UAbilitySystemComponent* ARxCharacterBase::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}

bool ARxCharacterBase::IsAlive() const
{
    return GetHealth() > 0.f;
}

int32 ARxCharacterBase::GetAbilityLevel(ERxAbilityInputID AbilityID) const
{
    return 1; // TODO:
}

void ARxCharacterBase::RemoveCharacterAbilities()
{
    if (GetLocalRole() != ROLE_Authority || !IsValid(AbilitySystemComponent) || !AbilitySystemComponent->bCharacterAbilitiesGiven)
    {
        return;
    }

    // Remove any abilities added from a previous call. This checks to make sure the ability is in the startup 'CharacterAbilities' array.
    TArray<FGameplayAbilitySpecHandle> AbilitiesToRemove;
    for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
    {
        if ((Spec.SourceObject == this) && CharacterAbilities.Contains(Spec.Ability->GetClass()))
        {
            AbilitiesToRemove.Add(Spec.Handle);
        }
    }

    // Do in two passes so the removal happens after we have the full list
    for (int32 i = 0; i < AbilitiesToRemove.Num(); i++)
    {
        AbilitySystemComponent->ClearAbility(AbilitiesToRemove[i]);
    }

    AbilitySystemComponent->bCharacterAbilitiesGiven = false;
}

void ARxCharacterBase::Die()
{
    // Only runs on Server
    RemoveCharacterAbilities();

    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetCharacterMovement()->GravityScale = 0;
    GetCharacterMovement()->Velocity     = FVector{0};

    OnCharacterDied.Broadcast(this);

    if (IsValid(AbilitySystemComponent))
    {
        AbilitySystemComponent->CancelAllAbilities();

        FGameplayTagContainer EffectTagsToRemove;
        EffectTagsToRemove.AddTag(TAG::Effect::RemoveOnDeath);
        int32 NumEffectsRemoved = AbilitySystemComponent->RemoveActiveEffectsWithTags(EffectTagsToRemove);

        AbilitySystemComponent->AddLooseGameplayTag(TAG::State::Dead);
    }

    if (AM_Death)
    {
        PlayAnimMontage(AM_Death);
    }
    else
    {
        FinishDying();
    }
}

void ARxCharacterBase::FinishDying()
{
    Destroy();
}

void ARxCharacterBase::AddDamageNumber(float Damage, FGameplayTagContainer DamageNumberTags, FVector HitLocation)
{
    DamageNumberQueue.Add({Damage, HitLocation, DamageNumberTags});

    if (!GetWorldTimerManager().IsTimerActive(DamageNumberTimer))
    {
        GetWorldTimerManager().SetTimer(DamageNumberTimer, this, &ThisClass::ShowDamageNumber, 0.05f, true, 0.f);
    }
}

void ARxCharacterBase::AddKillMarker(FGameplayTagContainer KillMarkerTags, FVector KillLocation)
{
    KillMarkerQueue.Add({KillLocation, KillMarkerTags});

    if (!GetWorldTimerManager().IsTimerActive(KillMarkerTimer))
    {
        GetWorldTimerManager().SetTimer(KillMarkerTimer, this, &ThisClass::ShowKillMarker, 0.1f, true, 0.f);
    }
}

void ARxCharacterBase::AddDamageIndicator(FVector SourceLocation)
{
    DamageIndicatorQueue.Add({SourceLocation});

    if (!GetWorldTimerManager().IsTimerActive(DamageIndicatorTimer))
    {
        GetWorldTimerManager().SetTimer(DamageIndicatorTimer, this, &ThisClass::ShowDamageIndicator, 0.1f, true, 0.f);
    }
}

bool ARxCharacterBase::IsInFirstPersonPerspective() const
{
    return bIsFirstPersonPerspective;
}

int32 ARxCharacterBase::GetCharacterLevel() const
{
    return 1; // TODO:
}

float ARxCharacterBase::GetHealth() const
{
    return IsValid(AS_Base) ? AS_Base->GetHealth() : 0.f;
}

float ARxCharacterBase::GetMaxHealth() const
{
    return IsValid(AS_Base) ? AS_Base->GetMaxHealth() : 0.f;
}

float ARxCharacterBase::GetMana() const
{
    return IsValid(AS_Base) ? AS_Base->GetMana() : 0.f;
}

float ARxCharacterBase::GetMaxMana() const
{
    return IsValid(AS_Base) ? AS_Base->GetMaxMana() : 0.f;
}

float ARxCharacterBase::GetStamina() const
{
    return IsValid(AS_Base) ? AS_Base->GetStamina() : 0.f;
}

float ARxCharacterBase::GetMaxStamina() const
{
    return IsValid(AS_Base) ? AS_Base->GetMaxStamina() : 0.f;
}

float ARxCharacterBase::GetShield() const
{
    return IsValid(AS_Base) ? AS_Base->GetShield() : 0.f;
}

float ARxCharacterBase::GetMaxShield() const
{
    return IsValid(AS_Base) ? AS_Base->GetMaxShield() : 0.f;
}

float ARxCharacterBase::GetMoveSpeed() const
{
    return IsValid(AS_Base) ? AS_Base->GetMoveSpeed() : 0.f;
}

float ARxCharacterBase::GetMoveSpeedBaseValue() const
{
    return IsValid(AS_Base) ? UAS_Base::GetMoveSpeedAttribute().GetGameplayAttributeData(AS_Base)->GetBaseValue() : 0.f;
}

ERxHitReactDirection ARxCharacterBase::GetHitReactDirection(const FVector& ImpactPoint)
{
    const FVector& ActorLocation = GetActorLocation();
    // PointPlaneDist is super cheap - 1 vector subtraction, 1 dot product.
    float DistanceToFrontBackPlane = FVector::PointPlaneDist(ImpactPoint, ActorLocation, GetActorRightVector());
    float DistanceToRightLeftPlane = FVector::PointPlaneDist(ImpactPoint, ActorLocation, GetActorForwardVector());

    if (FMath::Abs(DistanceToFrontBackPlane) <= FMath::Abs(DistanceToRightLeftPlane))
    {
        // Determine if Front or Back

        // Can see if it's left or right of Left/Right plane which would determine Front or Back
        if (DistanceToRightLeftPlane >= 0)
        {
            return ERxHitReactDirection::Front;
        }
        else
        {
            return ERxHitReactDirection::Back;
        }
    }
    else
    {
        // Determine if Right or Left

        if (DistanceToFrontBackPlane >= 0)
        {
            return ERxHitReactDirection::Right;
        }
        else
        {
            return ERxHitReactDirection::Left;
        }
    }
}

void ARxCharacterBase::PlayHitReact_Implementation(FGameplayTag HitDirection, AActor* DamageCauser)
{
    if (IsAlive())
    {
        if (HitDirection == TAG::Effect::HitReact_Left)
        {
            ShowHitReact.Broadcast(ERxHitReactDirection::Left);
        }
        else if (HitDirection == TAG::Effect::HitReact_Front)
        {
            ShowHitReact.Broadcast(ERxHitReactDirection::Front);
        }
        else if (HitDirection == TAG::Effect::HitReact_Right)
        {
            ShowHitReact.Broadcast(ERxHitReactDirection::Right);
        }
        else if (HitDirection == TAG::Effect::HitReact_Back)
        {
            ShowHitReact.Broadcast(ERxHitReactDirection::Back);
        }
    }
}

bool ARxCharacterBase::PlayHitReact_Validate(FGameplayTag HitDirection, AActor* DamageCauser)
{
    return false;
}

bool ARxCharacterBase::IsAvailableForTakedown_Implementation(UPrimitiveComponent* TakedownComponent) const
{
    // Pawn is available to be takendown if HP is less than 25% and is not already being takendown.
    const float HPRatio = GetHealth() / GetMaxHealth();
    if (
        IsValid(AbilitySystemComponent) &&
        bCanEverBeTakenDown &&
        (HPRatio <= 0.25f) &&
        !AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::BeingTakendown) &&
        !AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown))
    {
        return true;
    }

    return IRxDamageable::IsAvailableForTakedown_Implementation(TakedownComponent);
}

float ARxCharacterBase::GetTakedownDuration_Implementation(UPrimitiveComponent* TakedownComponent) const
{
    return IRxDamageable::GetTakedownDuration_Implementation(TakedownComponent);
}

void ARxCharacterBase::PreTakedown_Implementation(AActor* Takedowner, UPrimitiveComponent* TakedownComponent)
{
    const float HPRatio = GetHealth() / GetMaxHealth();
    if (IsValid(AbilitySystemComponent) && (HPRatio <= 0.25f) && HasAuthority())
    {
        // AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(FGameplayTag::RequestGameplayTag("Ability.TakenDown")));

        FGameplayEventData EventData;
        EventData.Instigator = Takedowner;
        UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, TAG::Ability::Takedown, EventData);
    }
}

void ARxCharacterBase::PostTakedown_Implementation(AActor* Takedowner, UPrimitiveComponent* TakedownComponent)
{
    const float HPRatio = GetHealth() / GetMaxHealth();
    if (IsValid(AbilitySystemComponent) && (HPRatio <= 0.25f) && HasAuthority())
    {
        FGameplayEffectSpecHandle EffectSpecHandle = AbilitySystemComponent->MakeOutgoingSpec(TakendownEffect, 1.f, AbilitySystemComponent->MakeEffectContext());
        if (EffectSpecHandle.IsValid())
        {
            FGameplayEffectSpec* EffectSpec = EffectSpecHandle.Data.Get();
            EffectSpec->SetSetByCallerMagnitude(TAG::Data::Damage, GetMaxHealth());
            AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*EffectSpec);
        }
    }
}

void ARxCharacterBase::GetPreTakedownSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* TakedownComponent) const
{
    const float HPRatio = GetHealth() / GetMaxHealth();
    if (IsValid(AbilitySystemComponent) && (HPRatio <= 0.25f))
    {
        bShouldSync = true;
        Type        = EAbilityTaskNetSyncType::OnlyClientWait;
        return;
    }

    IRxDamageable::GetPreTakedownSyncType_Implementation(bShouldSync, Type, TakedownComponent);
}

void ARxCharacterBase::CancelTakedown_Implementation(UPrimitiveComponent* TakedownComponent)
{
    const float HPRatio = GetHealth() / GetMaxHealth();
    if (IsValid(AbilitySystemComponent) && (HPRatio <= 0.25f) && HasAuthority())
    {
        FGameplayTagContainer CancelTags(TAG::Ability::Takedown);
        AbilitySystemComponent->CancelAbilities(&CancelTags);
    }
}

FSimpleMulticastDelegate* ARxCharacterBase::GetTargetCancelTakedownDelegate(UPrimitiveComponent* TakedownComponent)
{
    return &TakedownCanceledDelegate;
}

bool ARxCharacterBase::IsStatusBarAvailable_Implementation() const
{
    if (UIFloatingStatusBar)
    {
        return true;
    }

    return false;
}

void ARxCharacterBase::FadeInStatusBar_Implementation() const
{
    if (UIFloatingStatusBar)
    {
        UIFloatingStatusBar->PlayFadeIn();
    }
}

void ARxCharacterBase::FadeOutStatusBar_Implementation() const
{
    if (UIFloatingStatusBar)
    {
        UIFloatingStatusBar->PlayFadeOut();
    }
}

void ARxCharacterBase::BeginPlay()
{
    Super::BeginPlay();
}

void ARxCharacterBase::AddCharacterAbilities()
{
    // Grant abilities, but only on the server
    if (GetLocalRole() != ROLE_Authority || !IsValid(AbilitySystemComponent) || AbilitySystemComponent->bCharacterAbilitiesGiven)
    {
        return;
    }

    for (TSubclassOf<URxGameplayAbility>& StartupAbility : CharacterAbilities)
    {
        AbilitySystemComponent->GiveAbility(
            FGameplayAbilitySpec(StartupAbility, GetAbilityLevel(StartupAbility.GetDefaultObject()->AbilityID), static_cast<int32>(StartupAbility.GetDefaultObject()->AbilityInputID), this));
    }

    AbilitySystemComponent->bCharacterAbilitiesGiven = true;
}

void ARxCharacterBase::InitializeAttributes()
{
    if (!IsValid(AbilitySystemComponent))
    {
        return;
    }

    if (!DefaultAttributes)
    {
        UE_LOG(LogTemp, Error, TEXT("%s() Missing DefaultAttributes for %s. Please fill in the character's Blueprint."), *FString(__FUNCTION__), *GetName());
        return;
    }

    // Can run on Server and Client
    FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
    EffectContext.AddSourceObject(this);

    FGameplayEffectSpecHandle NewHandle = AbilitySystemComponent->MakeOutgoingSpec(DefaultAttributes, GetCharacterLevel(), EffectContext);
    if (NewHandle.IsValid())
    {
        FActiveGameplayEffectHandle ActiveGEHandle = AbilitySystemComponent->BP_ApplyGameplayEffectSpecToSelf(NewHandle);
    }
}

void ARxCharacterBase::AddStartupEffects()
{
    if (GetLocalRole() != ROLE_Authority || !IsValid(AbilitySystemComponent) || AbilitySystemComponent->bStartupEffectsApplied)
    {
        return;
    }

    FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
    EffectContext.AddSourceObject(this);

    for (TSubclassOf<UGameplayEffect> GameplayEffect : StartupEffects)
    {
        FGameplayEffectSpecHandle NewHandle = AbilitySystemComponent->MakeOutgoingSpec(GameplayEffect, GetCharacterLevel(), EffectContext);
        if (NewHandle.IsValid())
        {
            FActiveGameplayEffectHandle ActiveGEHandle = AbilitySystemComponent->BP_ApplyGameplayEffectSpecToTarget(NewHandle, AbilitySystemComponent);
        }
    }

    AbilitySystemComponent->bStartupEffectsApplied = true;
}

void ARxCharacterBase::ShowDamageNumber()
{
    if (DamageNumberQueue.Num() > 0 && IsValid(this))
    {
        UDamageTextComponent* DamageText = NewObject<UDamageTextComponent>(this, DamageNumberClass);
        DamageText->RegisterComponent();
        DamageText->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
        DamageText->SetDamageText(DamageNumberQueue[0].DamageAmount, DamageNumberQueue[0].Tags);

        UDamageMarkerComponent* DamageMarker = NewObject<UDamageMarkerComponent>(this, DamageMarkerClass);
        DamageMarker->RegisterComponent();
        DamageMarker->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
        DamageMarker->SetRelativeLocation(GetRootComponent()->GetComponentTransform().InverseTransformPosition(DamageNumberQueue[0].HitLocation));
        DamageMarker->SetDamageMarker(DamageNumberQueue[0].Tags);

        if (DamageNumberQueue.Num() < 1)
        {
            GetWorldTimerManager().ClearTimer(DamageNumberTimer);
        }

        DamageNumberQueue.RemoveAt(0);
    }
}

void ARxCharacterBase::ShowKillMarker()
{
    if (KillMarkerQueue.Num() > 0 && IsValid(this))
    {
        UKillMarkerComponent* KillMarker = NewObject<UKillMarkerComponent>(this, KillMarkerClass);
        KillMarker->RegisterComponent();
        KillMarker->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
        KillMarker->SetRelativeLocation(GetRootComponent()->GetComponentTransform().InverseTransformPosition(KillMarkerQueue[0].KilledLocation));
        KillMarker->SetKillMarker(KillMarkerQueue[0].Tags);

        if (KillMarkerQueue.Num() < 1)
        {
            GetWorldTimerManager().ClearTimer(KillMarkerTimer);
        }

        KillMarkerQueue.RemoveAt(0);
    }
}

void ARxCharacterBase::ShowDamageIndicator()
{
    if (DamageIndicatorQueue.Num() > 0 && IsValid(this))
    {
        UHUDDamageIndicator* DamageIndicator = CreateWidget<UHUDDamageIndicator>(GetLocalViewingPlayerController(), DamageIndicatorClass);
        DamageIndicator->HitLocation         = DamageIndicatorQueue[0].SourceLocation;
        DamageIndicator->AddToViewport();

        if (DamageIndicatorQueue.Num() < 1)
        {
            GetWorldTimerManager().ClearTimer(DamageIndicatorTimer);
        }

        DamageIndicatorQueue.RemoveAt(0);
    }
}

void ARxCharacterBase::SetHealth(float Health)
{
    if (IsValid(AS_Base)) AS_Base->SetHealth(Health);
}

void ARxCharacterBase::SetMana(float Mana)
{
    if (IsValid(AS_Base)) AS_Base->SetMana(Mana);
}

void ARxCharacterBase::SetStamina(float Stamina)
{
    if (IsValid(AS_Base)) AS_Base->SetStamina(Stamina);
}

void ARxCharacterBase::SetShield(float Shield)
{
    if (IsValid(AS_Base)) AS_Base->SetShield(Shield);
}
