// Fill out your copyright notice in the Description page of Project Settings.

#include "GAS/Interfaces/RxDamageable.h"
#include "GAS/RxGameplayTags.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

bool IRxDamageable::IsAvailableForTakedown_Implementation(UPrimitiveComponent* TakedownComponent) const
{
    return false;
}

float IRxDamageable::GetTakedownDuration_Implementation(UPrimitiveComponent* TakedownComponent) const
{
    return 0.0f;
}

void IRxDamageable::GetPreTakedownSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* TakedownComponent) const
{
    bShouldSync = false;
    Type        = EAbilityTaskNetSyncType::OnlyServerWait;
}

void IRxDamageable::GetPostTakedownSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* TakedownComponent) const
{
    bShouldSync = false;
    Type        = EAbilityTaskNetSyncType::OnlyServerWait;
}

FSimpleMulticastDelegate* IRxDamageable::GetTargetCancelTakedownDelegate(UPrimitiveComponent* TakedownComponent)
{
    return nullptr;
}

void IRxDamageable::RegisterTakedowner_Implementation(UPrimitiveComponent* TakedownComponent, AActor* TakedowningActor)
{
    if (Takedowners.Contains(TakedownComponent))
    {
        TArray<AActor*>& TakedowningActors = Takedowners[TakedownComponent];
        if (!TakedowningActors.Contains(TakedowningActor))
        {
            TakedowningActors.Add(TakedowningActor);
        }
    }
    else
    {
        TArray<AActor*> TakedowningActors;
        TakedowningActors.Add(TakedowningActor);
        Takedowners.Add(TakedownComponent, TakedowningActors);
    }
}

void IRxDamageable::UnregisterTakedowner_Implementation(UPrimitiveComponent* TakedownComponent, AActor* TakedowningActor)
{
    if (Takedowners.Contains(TakedownComponent))
    {
        TArray<AActor*>& TakedowningActors = Takedowners[TakedownComponent];
        TakedowningActors.Remove(TakedowningActor);
    }
}

void IRxDamageable::TakedownableCancelTakedown_Implementation(UPrimitiveComponent* TakedownComponent)
{
    if (Takedowners.Contains(TakedownComponent))
    {
        FGameplayTagContainer TakedownAbilityTag;
        TakedownAbilityTag.AddTag(TAG::Ability::Takedown);

        TArray<AActor*>& TakedowningActors = Takedowners[TakedownComponent];
        for (AActor* TakedowningActor : TakedowningActors)
        {
            UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TakedowningActor);

            if (ASC)
            {
                ASC->CancelAbilities(&TakedownAbilityTag);
            }
        }

        TakedowningActors.Empty();
    }
}

bool IRxDamageable::IsStatusBarAvailable_Implementation() const
{
    return false;
}

void IRxDamageable::FadeInStatusBar_Implementation() const
{
    return;
}

void IRxDamageable::FadeOutStatusBar_Implementation() const
{
    return;
}