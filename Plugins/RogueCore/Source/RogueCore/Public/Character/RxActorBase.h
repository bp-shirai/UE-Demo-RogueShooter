// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemInterface.h"
#include "RxActorBase.generated.h"

class URxAbilitySystemComponent;

/**
 * Base AActor class that has an AbilitySystemComponent but does not inherit from ACharacter.
 */
UCLASS()
class ROGUECORE_API ARxActorBase : public AActor, public IAbilitySystemInterface
{
    GENERATED_BODY()

public:
    ARxActorBase();

    // Implement IAbilitySystemInterface
    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY()
    TObjectPtr<URxAbilitySystemComponent> AbilitySystemComponent;

};
