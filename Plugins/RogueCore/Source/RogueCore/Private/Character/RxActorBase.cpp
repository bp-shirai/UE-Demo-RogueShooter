// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/RxActorBase.h"
#include "AbilitySystemComponent.h"
#include "GAS/RxAbilitySystemComponent.h"

ARxActorBase::ARxActorBase()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates                   = true;

    // Create ability system component, and set it to be explicitly replicated
    AbilitySystemComponent = CreateDefaultSubobject<URxAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
    AbilitySystemComponent->SetIsReplicated(true);

    // Minimal mode means GameplayEffects are not replicated to anyone. Only GameplayTags and Attributes are replicated to clients.
    AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
}

void ARxActorBase::BeginPlay()
{
    Super::BeginPlay();

    AbilitySystemComponent->InitAbilityActorInfo(this, this);
}

UAbilitySystemComponent* ARxActorBase::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}
