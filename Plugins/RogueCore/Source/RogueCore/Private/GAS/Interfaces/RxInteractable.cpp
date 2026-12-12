// Fill out your copyright notice in the Description page of Project Settings.

#include "GAS/Interfaces/RxInteractable.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

#include "GAS/RxGameplayTags.h"

bool IRxInteractable::IsAvailableForInteraction_Implementation(UPrimitiveComponent* InteractionComponent) const
{
    return false;
}

float IRxInteractable::GetInteractionDuration_Implementation(UPrimitiveComponent* InteractionComponent) const
{
    return 0.0f;
}

void IRxInteractable::GetPreInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const
{
    bShouldSync = false;
    Type        = EAbilityTaskNetSyncType::OnlyServerWait;
}

void IRxInteractable::GetPostInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const
{
    bShouldSync = false;
    Type        = EAbilityTaskNetSyncType::OnlyServerWait;
}

FSimpleMulticastDelegate* IRxInteractable::GetTargetCancelInteractionDelegate(UPrimitiveComponent* InteractionComponent)
{
    return nullptr;
}

void IRxInteractable::RegisterInteracter_Implementation(UPrimitiveComponent* InteractionComponent, AActor* InteractingActor)
{
    if (Interacters.Contains(InteractionComponent))
    {
        TArray<AActor*>& InteractingActors = Interacters[InteractionComponent];
        if (!InteractingActors.Contains(InteractingActor))
        {
            InteractingActors.Add(InteractingActor);
        }
    }
    else
    {
        TArray<AActor*> InteractingActors;
        InteractingActors.Add(InteractingActor);
        Interacters.Add(InteractionComponent, InteractingActors);
    }
}

void IRxInteractable::UnregisterInteracter_Implementation(UPrimitiveComponent* InteractionComponent, AActor* InteractingActor)
{
    if (Interacters.Contains(InteractionComponent))
    {
        TArray<AActor*>& InteractingActors = Interacters[InteractionComponent];
        InteractingActors.Remove(InteractingActor);
    }
}

void IRxInteractable::InteractableCancelInteraction_Implementation(UPrimitiveComponent* InteractionComponent)
{
    if (Interacters.Contains(InteractionComponent))
    {
        FGameplayTagContainer InteractAbilityTagContainer;
        InteractAbilityTagContainer.AddTag(TAG::State::Interacting);

        TArray<AActor*>& InteractingActors = Interacters[InteractionComponent];
        for (AActor* InteractingActor : InteractingActors)
        {
            UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InteractingActor);

            if (ASC)
            {
                ASC->CancelAbilities(&InteractAbilityTagContainer);
            }
        }

        InteractingActors.Empty();
    }
}
