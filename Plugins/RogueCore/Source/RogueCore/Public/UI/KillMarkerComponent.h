// Copyright 2020 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "KillMarkerComponent.generated.h"

/**
 * 
 */
UCLASS()
class ROGUECORE_API UKillMarkerComponent : public UWidgetComponent
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void SetKillMarker(const FGameplayTagContainer& Tags);
};
