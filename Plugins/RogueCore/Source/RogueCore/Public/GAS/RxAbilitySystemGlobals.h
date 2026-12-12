// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemGlobals.h"
#include "RxAbilitySystemGlobals.generated.h"

/**
 * Child class of UAbilitySystemGlobals.
 * Do not try to get a reference to this or call into it during constructors of other UObjects. It will crash in packaged games.
 */
UCLASS()
class ROGUECORE_API URxAbilitySystemGlobals : public UAbilitySystemGlobals
{
    GENERATED_BODY()

public:
    URxAbilitySystemGlobals();

    /** Should allocate a project specific GameplayEffectContext struct. Caller is responsible for deallocation */
    virtual FGameplayEffectContext* AllocGameplayEffectContext() const override;
};
