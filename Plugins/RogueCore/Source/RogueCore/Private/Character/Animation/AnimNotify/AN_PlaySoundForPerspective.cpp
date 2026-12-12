// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Animation/AnimNotify/AN_PlaySoundForPerspective.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

#include "Character/HeroCharacter.h"


UAN_PlaySoundForPerspective::UAN_PlaySoundForPerspective()
{
	bPlayForFirstPersonPerspective = true;
}

void UAN_PlaySoundForPerspective::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	// Don't call Super to avoid call back in to blueprints
	USoundBase* SoundToPlay = Sound;

	if (SoundToPlay)
	{
		if (SoundToPlay->IsLooping())
		{
			UE_LOG(LogAudio, Warning, TEXT("PlaySound notify: Anim %s tried to spawn infinitely looping sound asset %s. Spawning suppressed."), *GetNameSafe(Animation), *GetNameSafe(SoundToPlay));
			return;
		}

		AHeroCharacter* OwningHero = Cast<AHeroCharacter>(MeshComp->GetOwner());

		if (!OwningHero)
		{
			// We're in the Montage Editor Window, always play the sounds

			if (bFollow)
			{
				UGameplayStatics::SpawnSoundAttached(SoundToPlay, MeshComp, AttachName, FVector(ForceInit), EAttachLocation::SnapToTarget, false, VolumeMultiplier, PitchMultiplier);
			}
			else
			{
				UGameplayStatics::PlaySoundAtLocation(MeshComp->GetWorld(), SoundToPlay, MeshComp->GetComponentLocation(), VolumeMultiplier, PitchMultiplier);
			}

			return;
		}

		// We won't replicate first person animations, but Server (Host as listen server) will still play them.
		// Avoid playing first person sounds for listen server.
		if (bPlayForFirstPersonPerspective && !OwningHero->IsLocallyControlled() && !OwningHero->IsPlayerControlled())
		{
			return;
		}

		// Always play third person sounds unless autonomous client is in first person. Play first person sounds if the OwningHero is in first person.
		// Simulated clients won't play first person animations so they will never play first person sounds.
		// Listen server won't play simulated first person sounds because of the check above.
		if ((!bPlayForFirstPersonPerspective && !OwningHero->IsLocallyControlled() && !OwningHero->IsPlayerControlled())
			|| bPlayForFirstPersonPerspective == OwningHero->IsInFirstPersonPerspective())
		{
			if (bFollow)
			{
				UGameplayStatics::SpawnSoundAttached(SoundToPlay, MeshComp, AttachName, FVector(ForceInit), EAttachLocation::SnapToTarget, false, VolumeMultiplier, PitchMultiplier);
			}
			else
			{
				UGameplayStatics::PlaySoundAtLocation(MeshComp->GetWorld(), SoundToPlay, MeshComp->GetComponentLocation(), VolumeMultiplier, PitchMultiplier);
			}
		}
	}
}
