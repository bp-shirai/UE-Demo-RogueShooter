// Copyright 2020 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FloatingStatusBar.generated.h"

/**
 *
 */
UCLASS()
class ROGUECORE_API UFloatingStatusBar : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly)
    class ARxCharacterBase* OwningCharacter;

    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetHealthPercentage(float HealthPercentage);

    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetManaPercentage(float ManaPercentage);

    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetShieldPercentage(float ShieldPercentage);

    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SetCharacterName(const FText& NewName);

    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void PlayFadeIn();

    UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void PlayFadeOut();
};
