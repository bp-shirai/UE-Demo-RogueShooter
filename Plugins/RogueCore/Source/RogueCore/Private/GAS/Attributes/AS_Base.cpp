// Fill out your copyright notice in the Description page of Project Settings.

#include "GAS/Attributes/AS_Base.h"
#include "AbilitySystemComponent.h"
#include "Character/RxCharacterBase.h"
#include "GAS/RxGameplayTags.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "Player/RxPlayerController.h"

#include "GameplayEffect.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UAS_Base::UAS_Base()
{
}

void UAS_Base::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Health, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxHealth, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, HealthRegenRate, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Mana, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxMana, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, ManaRegenRate, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Stamina, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxStamina, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, StaminaRegenRate, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Shield, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxShield, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, ShieldRegenRate, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Armor, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MoveSpeed, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, CharacterLevel, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, XP, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, XPBounty, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Gold, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, GoldBounty, COND_None, REPNOTIFY_Always);
}

void UAS_Base::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
    // This is called whenever attributes change, so for max health/mana we want to scale the current totals to match
    Super::PreAttributeChange(Attribute, NewValue);

    // If a Max value changes, adjust current to keep Current % of Current to Max
    if (Attribute == GetMaxHealthAttribute()) // GetMaxHealthAttribute comes from the Macros defined at the top of the header
    {
        AdjustAttributeForMaxChange(Health, MaxHealth, NewValue, GetHealthAttribute());
    }
    else if (Attribute == GetMaxManaAttribute())
    {
        AdjustAttributeForMaxChange(Mana, MaxMana, NewValue, GetManaAttribute());
    }
    else if (Attribute == GetMaxStaminaAttribute())
    {
        AdjustAttributeForMaxChange(Stamina, MaxStamina, NewValue, GetStaminaAttribute());
    }
    else if (Attribute == GetMoveSpeedAttribute())
    {
        // Cannot slow less than 150 units/s and cannot boost more than 1000 units/s
        NewValue = FMath::Clamp<float>(NewValue, 150, 1000);
    }
}

void UAS_Base::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
    Super::PostGameplayEffectExecute(Data);

    FGameplayEffectContextHandle Context    = Data.EffectSpec.GetContext();
    UAbilitySystemComponent* Source         = Context.GetOriginalInstigatorAbilitySystemComponent();
    const FGameplayTagContainer& SourceTags = *Data.EffectSpec.CapturedSourceTags.GetAggregatedTags();
    FGameplayTagContainer SpecAssetTags;
    Data.EffectSpec.GetAllAssetTags(SpecAssetTags);

    // Get the Target actor, which should be our owner
    AActor* TargetActor               = nullptr;
    AController* TargetController     = nullptr;
    ARxCharacterBase* TargetCharacter = nullptr;
    if (Data.Target.AbilityActorInfo.IsValid() && Data.Target.AbilityActorInfo->AvatarActor.IsValid())
    {
        TargetActor      = Data.Target.AbilityActorInfo->AvatarActor.Get();
        TargetController = Data.Target.AbilityActorInfo->PlayerController.Get();
        TargetCharacter  = Cast<ARxCharacterBase>(TargetActor);
    }

    // Get the Source actor
    AActor* SourceActor               = nullptr;
    AController* SourceController     = nullptr;
    ARxCharacterBase* SourceCharacter = nullptr;
    if (Source && Source->AbilityActorInfo.IsValid() && Source->AbilityActorInfo->AvatarActor.IsValid())
    {
        SourceActor      = Source->AbilityActorInfo->AvatarActor.Get();
        SourceController = Source->AbilityActorInfo->PlayerController.Get();
        if (SourceController == nullptr && SourceActor != nullptr)
        {
            if (APawn* Pawn = Cast<APawn>(SourceActor))
            {
                SourceController = Pawn->GetController();
            }
        }

        // Use the controller to find the source pawn
        if (SourceController)
        {
            SourceCharacter = Cast<ARxCharacterBase>(SourceController->GetPawn());
        }
        else
        {
            SourceCharacter = Cast<ARxCharacterBase>(SourceActor);
        }

        // Set the causer actor based on context if it's set
        if (Context.GetEffectCauser())
        {
            SourceActor = Context.GetEffectCauser();
        }
    }

    if (Data.EvaluatedData.Attribute == GetDamageAttribute())
    {
        // Store a local copy of the amount of damage done and clear the damage attribute
        const float LocalDamageDone = GetDamage();
        SetDamage(0.f);

        if (LocalDamageDone > 0.0f)
        {
            // If character was alive before damage is added, handle damage
            // This prevents damage being added to dead things and replaying death animations
            bool WasAlive = true;

            if (TargetCharacter)
            {
                WasAlive = TargetCharacter->IsAlive();
            }

            if (!TargetCharacter->IsAlive())
            {
                // UE_LOG(LogTemp, Warning, TEXT("%s() %s is NOT alive when receiving damage"), *FString(__FUNCTION__), *TargetCharacter->GetName());
            }

            // Apply the damage to shield first if it exists
            const float OldShield   = GetShield();
            float DamageAfterShield = LocalDamageDone - OldShield;
            if (OldShield > 0)
            {
                float NewShield = OldShield - LocalDamageDone;
                SetShield(FMath::Clamp<float>(NewShield, 0.0f, GetMaxShield()));
            }

            if (DamageAfterShield > 0)
            {
                // Apply the health change and then clamp it
                const float NewHealth = GetHealth() - DamageAfterShield;
                SetHealth(FMath::Clamp(NewHealth, 0.0f, GetMaxHealth()));
            }

            if (TargetCharacter && WasAlive)
            {
                // This is the log statement for damage received. Turned off for live games.
                // UE_LOG(LogTemp, Log, TEXT("%s() %s Damage Received: %f"), *FString(__FUNCTION__), *GetOwningActor()->GetName(), LocalDamageDone);

                // Play HitReact animation and sound with a multicast RPC.
                const FHitResult* Hit = Data.EffectSpec.GetContext().GetHitResult();

                if (Hit)
                {
                    ERxHitReactDirection HitDirection = TargetCharacter->GetHitReactDirection(Hit->Location);
                    switch (HitDirection)
                    {
                        case ERxHitReactDirection::Left:
                            TargetCharacter->PlayHitReact(TAG::Effect::HitReact_Left, SourceCharacter);
                            break;
                        case ERxHitReactDirection::Front:
                            TargetCharacter->PlayHitReact(TAG::Effect::HitReact_Front, SourceCharacter);
                            break;
                        case ERxHitReactDirection::Right:
                            TargetCharacter->PlayHitReact(TAG::Effect::HitReact_Right, SourceCharacter);
                            break;
                        case ERxHitReactDirection::Back:
                            TargetCharacter->PlayHitReact(TAG::Effect::HitReact_Back, SourceCharacter);
                            break;
                    }
                }
                else
                {
                    // No hit result. Default to front.
                    TargetCharacter->PlayHitReact(TAG::Effect::HitReact_Front, SourceCharacter);
                }

                // Show damage number for the Source player unless it was self damage
                if (SourceActor != TargetActor)
                {
                    ARxPlayerController* PC = Cast<ARxPlayerController>(SourceController);
                    if (PC)
                    {
                        FGameplayTagContainer DamageNumberTags;

                        if (Data.EffectSpec.GetDynamicAssetTags().HasTag(TAG::Effect::Damage_HeadShot))
                        {
                            DamageNumberTags.AddTagFast(TAG::Effect::Damage_HeadShot);
                        }
                        const FVector hitLocation = Hit ? FVector(
                                                              Hit->Location.X,
                                                              Hit->Location.Y,
                                                              Hit->Location.Z)
                                                        : FVector(0.f);

                        PC->ShowDamageNumber(LocalDamageDone, TargetCharacter, DamageNumberTags, hitLocation);
                    }
                }

                ARxPlayerController* OwnerPC = Cast<ARxPlayerController>(TargetController);
                if (OwnerPC)
                {
                    FVector sourceLocation = SourceActor ? SourceActor->GetActorLocation() : FVector(0.f);
                    OwnerPC->ShowDamageIndicator(sourceLocation);
                }

                if (!TargetCharacter->IsAlive())
                {
                    // TargetCharacter was alive before this damage and now is not alive, give XP and Gold bounties to Source.
                    // Don't give bounty to self.
                    if (SourceController != TargetController)
                    {
                        // Create a dynamic instant Gameplay Effect to give the bounties
                        UGameplayEffect* GEBounty = NewObject<UGameplayEffect>(GetTransientPackage(), FName(TEXT("Bounty")));
                        GEBounty->DurationPolicy  = EGameplayEffectDurationType::Instant;

                        int32 Idx = GEBounty->Modifiers.Num();
                        GEBounty->Modifiers.SetNum(Idx + 2);

                        FGameplayModifierInfo& InfoXP = GEBounty->Modifiers[Idx];
                        InfoXP.ModifierMagnitude      = FScalableFloat(GetXPBounty());
                        InfoXP.ModifierOp             = EGameplayModOp::Additive;
                        InfoXP.Attribute              = UAS_Base::GetXPAttribute();

                        FGameplayModifierInfo& InfoGold = GEBounty->Modifiers[Idx + 1];
                        InfoGold.ModifierMagnitude      = FScalableFloat(GetGoldBounty());
                        InfoGold.ModifierOp             = EGameplayModOp::Additive;
                        InfoGold.Attribute              = UAS_Base::GetGoldAttribute();

                        Source->ApplyGameplayEffectToSelf(GEBounty, 1.0f, Source->MakeEffectContext());

                        ARxPlayerController* PC = Cast<ARxPlayerController>(SourceController);
                        if (PC)
                        {
                            FGameplayTagContainer KillMarkerTags;

                            if (Data.EffectSpec.GetDynamicAssetTags().HasTag(TAG::Effect::Damage_HeadShot))
                            {
                                KillMarkerTags.AddTagFast(TAG::Effect::Damage_HeadShot);
                            }

                            PC->ShowKillMarker(KillMarkerTags, TargetCharacter->GetActorLocation());
                        }
                    }
                }
            }
        }
    }

    else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
    {
        // Handle other health changes.
        // Health loss should go through Damage.
        SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
    }
    else if (Data.EvaluatedData.Attribute == GetManaAttribute())
    {
        // Handle mana changes.
        SetMana(FMath::Clamp(GetMana(), 0.0f, GetMaxMana()));
    } // Mana
    else if (Data.EvaluatedData.Attribute == GetStaminaAttribute())
    {
        // Handle stamina changes.
        SetStamina(FMath::Clamp(GetStamina(), 0.0f, GetMaxStamina()));
    }
    else if (Data.EvaluatedData.Attribute == GetShieldAttribute())
    {
        // Handle shield changes.
        SetShield(FMath::Clamp(GetShield(), 0.0f, GetMaxShield()));
    }
}

void UAS_Base::AdjustAttributeForMaxChange(FGameplayAttributeData& AffectedAttribute, const FGameplayAttributeData& MaxAttribute, float NewMaxValue, const FGameplayAttribute& AffectedAttributeProperty)
{
    UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
    const float CurrentMaxValue  = MaxAttribute.GetCurrentValue();
    if (!FMath::IsNearlyEqual(CurrentMaxValue, NewMaxValue) && ASC)
    {
        // Change current value to maintain the current Val / Max percent
        const float CurrentValue = AffectedAttribute.GetCurrentValue();
        float NewDelta           = (CurrentMaxValue > 0.f) ? (CurrentValue * NewMaxValue / CurrentMaxValue) - CurrentValue : NewMaxValue;

        ASC->ApplyModToAttributeUnsafe(AffectedAttributeProperty, EGameplayModOp::Additive, NewDelta);
    }
}

void UAS_Base::OnRep_Health(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Health, OldValue);
}

void UAS_Base::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHealth, OldValue);
}

void UAS_Base::OnRep_HealthRegenRate(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, HealthRegenRate, OldValue);
}

void UAS_Base::OnRep_Mana(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Mana, OldValue);
}

void UAS_Base::OnRep_MaxMana(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxMana, OldValue);
}

void UAS_Base::OnRep_ManaRegenRate(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, ManaRegenRate, OldValue);
}

void UAS_Base::OnRep_Stamina(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Stamina, OldValue);
}

void UAS_Base::OnRep_MaxStamina(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxStamina, OldValue);
}

void UAS_Base::OnRep_StaminaRegenRate(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, StaminaRegenRate, OldValue);
}

void UAS_Base::OnRep_Shield(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Shield, OldValue);
}

void UAS_Base::OnRep_MaxShield(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxShield, OldValue);
}

void UAS_Base::OnRep_ShieldRegenRate(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, ShieldRegenRate, OldValue);
}

void UAS_Base::OnRep_Armor(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Armor, OldValue);
}

void UAS_Base::OnRep_MoveSpeed(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MoveSpeed, OldValue);
}

void UAS_Base::OnRep_CharacterLevel(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, CharacterLevel, OldValue);
}

void UAS_Base::OnRep_XP(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, XP, OldValue);
}

void UAS_Base::OnRep_XPBounty(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, XPBounty, OldValue);
}

void UAS_Base::OnRep_Gold(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Gold, OldValue);
}

void UAS_Base::OnRep_GoldBounty(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, GoldBounty, OldValue);
}