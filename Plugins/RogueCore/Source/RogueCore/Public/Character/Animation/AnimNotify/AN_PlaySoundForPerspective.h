// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify_PlaySound.h"
#include "AN_PlaySoundForPerspective.generated.h"

/**
 * AnimNotify to play a sound if the character is in the matching perspective (1st or 3rd).
 */
UCLASS(meta = (DisplayName = "Play Sound For Perspective"))
class ROGUECORE_API UAN_PlaySoundForPerspective : public UAnimNotify_PlaySound
{
	GENERATED_BODY()

public:
	UAN_PlaySoundForPerspective();

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "AnimNotify", meta = (ExposeOnSpawn = true))
	bool bPlayForFirstPersonPerspective;

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;
};
