// Fill out your copyright notice in the Description page of Project Settings.

#include "Player/RxPlayerController.h"

#include "GAS/RxAbilitySystemComponent.h"
#include "GAS/Attributes/AS_Ammo.h"
#include "GAS/Attributes/AS_Base.h"
#include "Character/HeroCharacter.h"
#include "Weapons/RxWeapon.h"
#include "Player/RxPlayerState.h"
#include "UI/HUDWidget.h"

#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/Pawn.h"

ARxPlayerController::ARxPlayerController() :
	RotArrayX { 0.f, 0.f, 0.f },
	RotArrayY { 0.f, 0.f, 0.f }
{
}

void ARxPlayerController::CreateHUD()
{
	// Only create once
	if (HUDWidget)
	{
		return;
	}

	if (!HUDWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("%s() Missing HUDWidgetClass. Please fill in on the Blueprint of the PlayerController."), *FString(__FUNCTION__));
		return;
	}

	// Only create a HUD for local player
	if (!IsLocalPlayerController())
	{
		return;
	}

	// Need a valid PlayerState to get attributes from
	ARxPlayerState* PS = GetPlayerState<ARxPlayerState>();
	if (!PS)
	{
		return;
	}

	HUDWidget = CreateWidget<UHUDWidget>(this, HUDWidgetClass);
	HUDWidget->AddToViewport();

	// Set attributes
	HUDWidget->SetCurrentHealth(PS->GetHealth());
	HUDWidget->SetMaxHealth(PS->GetMaxHealth());
	HUDWidget->SetHealthPercentage(PS->GetHealth() / PS->GetMaxHealth());
	HUDWidget->SetCurrentMana(PS->GetMana());
	HUDWidget->SetMaxMana(PS->GetMaxMana());
	HUDWidget->SetManaPercentage(PS->GetMana() / PS->GetMaxMana());
	HUDWidget->SetHealthRegenRate(PS->GetHealthRegenRate());
	HUDWidget->SetManaRegenRate(PS->GetManaRegenRate());
	HUDWidget->SetCurrentStamina(PS->GetStamina());
	HUDWidget->SetMaxStamina(PS->GetMaxStamina());
	HUDWidget->SetStaminaPercentage(PS->GetStamina() / PS->GetMaxStamina());
	HUDWidget->SetStaminaRegenRate(PS->GetStaminaRegenRate());
	HUDWidget->SetCurrentShield(PS->GetShield());
	HUDWidget->SetMaxShield(PS->GetMaxShield());
	HUDWidget->SetShieldRegenRate(PS->GetShieldRegenRate());
	HUDWidget->SetShieldPercentage(PS->GetShield() / PS->GetMaxShield());
	HUDWidget->SetExperience(PS->GetXP());
	HUDWidget->SetGold(PS->GetGold());
	HUDWidget->SetHeroLevel(PS->GetCharacterLevel());

	AHeroCharacter* Hero = GetPawn<AHeroCharacter>();
	if (Hero)
	{
		ARxWeapon* CurrentWeapon = Hero->GetCurrentWeapon();
		if (CurrentWeapon)
		{
			HUDWidget->SetEquippedWeaponSprite(CurrentWeapon->PrimaryIcon);
			HUDWidget->SetEquippedWeaponStatusText(CurrentWeapon->GetDefaultStatusText());
			HUDWidget->SetPrimaryClipAmmo(Hero->GetPrimaryClipAmmo());
			HUDWidget->SetReticle(CurrentWeapon->GetPrimaryHUDReticleClass());

			// PlayerState's Pawn isn't set up yet so we can't just call PS->GetPrimaryReserveAmmo()
			if (PS->GetAmmoAttributeSet())
			{
				FGameplayAttribute Attribute = PS->GetAmmoAttributeSet()->GetReserveAmmoAttributeFromTag(CurrentWeapon->PrimaryAmmoType);
				if (Attribute.IsValid())
				{
					HUDWidget->SetPrimaryReserveAmmo(PS->GetAbilitySystemComponent()->GetNumericAttribute(Attribute));
				}
			}
		}
	}
}

UHUDWidget* ARxPlayerController::GetHUD()
{
	return HUDWidget;
}

void ARxPlayerController::SetEquippedWeaponPrimaryIconFromSprite(UPaperSprite* InSprite)
{
	if (HUDWidget)
	{
		HUDWidget->SetEquippedWeaponSprite(InSprite);
	}
}

void ARxPlayerController::SetEquippedWeaponStatusText(const FText& StatusText)
{
	if (HUDWidget)
	{
		HUDWidget->SetEquippedWeaponStatusText(StatusText);
	}
}

void ARxPlayerController::SetPrimaryClipAmmo(int32 ClipAmmo)
{
	if (HUDWidget)
	{
		HUDWidget->SetPrimaryClipAmmo(ClipAmmo);
	}
}

void ARxPlayerController::SetPrimaryReserveAmmo(int32 ReserveAmmo)
{
	if (HUDWidget)
	{
		HUDWidget->SetPrimaryReserveAmmo(ReserveAmmo);
	}
}

void ARxPlayerController::SetSecondaryClipAmmo(int32 SecondaryClipAmmo)
{
	if (HUDWidget)
	{
		HUDWidget->SetSecondaryClipAmmo(SecondaryClipAmmo);
	}
}

void ARxPlayerController::SetSecondaryReserveAmmo(int32 SecondaryReserveAmmo)
{
	if (HUDWidget)
	{
		HUDWidget->SetSecondaryReserveAmmo(SecondaryReserveAmmo);
	}
}

void ARxPlayerController::SetHUDReticle(TSubclassOf<UHUDReticle> ReticleClass)
{
	// !GetWorld()->bIsTearingDown Stops an error when quitting PIE while targeting when the EndAbility resets the HUD reticle
	if (HUDWidget && GetWorld() && !GetWorld()->bIsTearingDown)
	{
		HUDWidget->SetReticle(ReticleClass);
	}
}

void ARxPlayerController::ShowDamageNumber_Implementation(float DamageAmount, ARxCharacterBase* TargetCharacter, FGameplayTagContainer DamageNumberTags, FVector HitLocation)
{
	if (IsValid(TargetCharacter))
	{
		TargetCharacter->AddDamageNumber(DamageAmount, DamageNumberTags, HitLocation);
	}
}

bool ARxPlayerController::ShowDamageNumber_Validate(float DamageAmount, ARxCharacterBase* TargetCharacter, FGameplayTagContainer DamageNumberTags, FVector HitLocation)
{
	return true;
}

void ARxPlayerController::ShowKillMarker_Implementation(FGameplayTagContainer KillMarkerTag, FVector KillLocation)
{
	GetPawn<ARxCharacterBase>()->AddKillMarker(KillMarkerTag, KillLocation);
}

bool ARxPlayerController::ShowKillMarker_Validate(FGameplayTagContainer KillMarkerTag, FVector KillLocation)
{
	return true;
}

void ARxPlayerController::ShowDamageIndicator_Implementation(FVector SourceLocation)
{
	if (ARxCharacterBase* HeroCharacter = GetPawn<ARxCharacterBase>())
	{
		HeroCharacter->AddDamageIndicator(SourceLocation);
	}
}

bool ARxPlayerController::ShowDamageIndicator_Validate(FVector SourceLocation)
{
	return true;
}

void ARxPlayerController::SetRespawnCountdown_Implementation(float RespawnTimeRemaining)
{
	if (HUDWidget)
	{
		HUDWidget->SetRespawnCountdown(RespawnTimeRemaining);
	}
}

bool ARxPlayerController::SetRespawnCountdown_Validate(float RespawnTimeRemaining)
{
	return true;
}

void ARxPlayerController::ClientSetControlRotation_Implementation(FRotator NewRotation)
{
	SetControlRotation(NewRotation);
}

bool ARxPlayerController::ClientSetControlRotation_Validate(FRotator NewRotation)
{
	return true;
}

void ARxPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ARxPlayerState* PS = GetPlayerState<ARxPlayerState>();
	if (PS)
	{
		// Init ASC with PS (Owner) and our new Pawn (AvatarActor)
		PS->GetAbilitySystemComponent()->InitAbilityActorInfo(PS, InPawn);
	}
}

void ARxPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// For edge cases where the PlayerState is repped before the Hero is possessed.
	CreateHUD();
}

void ARxPlayerController::Kill()
{
	ServerKill();
}

void ARxPlayerController::ServerKill_Implementation()
{
	ARxPlayerState* PS = GetPlayerState<ARxPlayerState>();
	if (PS)
	{
		PS->GetAttributeSetBase()->SetHealth(0.0f);
	}
}

bool ARxPlayerController::ServerKill_Validate()
{
	return true;
}

void ARxPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// get the enhanced input subsystem
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		// add the mapping context so we get controls
		Subsystem->AddMappingContext(InputMappingContext, 0);

		UE_LOG(LogTemp, Warning, TEXT("BeginPlay"));
	}
}

void ARxPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Move);
		//EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &ThisClass::StopMove);

		// Looking
		EnhancedInputComponent->BindAction(LookMouseAction, ETriggerEvent::Triggered, this, &ThisClass::Input_LookMouse);
		EnhancedInputComponent->BindAction(LookStickAction, ETriggerEvent::Triggered, this, &ThisClass::Input_LookStick);

		// Crouch
		//EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ThisClass::Input_Crouch);
		//EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &ThisClass::Input_CrouchRelease);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ARxPlayerController::Input_Move(const FInputActionValue& InputActionValue)
{
	AHeroCharacter* HeroCharacter = GetPawn<AHeroCharacter>();
	AController* Controller = HeroCharacter ? HeroCharacter->GetController() : nullptr;

	if (Controller && HeroCharacter->IsAlive())
	{
		const FVector2D Value = InputActionValue.Get<FVector2D>();
		const FRotator MovementRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);

		if (Value.X != 0.0f)
		{
			const FVector MovementDirection = MovementRotation.RotateVector(FVector::RightVector);
			HeroCharacter->AddMovementInput(MovementDirection, Value.X);
		}

		if (Value.Y != 0.0f)
		{
			const FVector MovementDirection = MovementRotation.RotateVector(FVector::ForwardVector);
			HeroCharacter->AddMovementInput(MovementDirection, Value.Y);
		}
	}
}

void ARxPlayerController::Input_LookMouse(const FInputActionValue& InputActionValue)
{
	AHeroCharacter* HeroCharacter = GetPawn<AHeroCharacter>();

	if (!HeroCharacter)
	{
		return;
	}
	float LookScaleModifier = 1.f;
	LookScaleModifier *= FMath::Lerp(1.f, ADSSensitivityScale, HeroCharacter->GetADSAlpha());
	const FVector2D Value = InputActionValue.Get<FVector2D>() * LookScaleModifier;

	// Supposedly, this "last three frames average" would help smooth out the look control.
	// but I can't feel the difference, but idk i'll keep using it until someone notices.

	/*if (Value.X != 0.0f)
	{
		HeroCharacter->AddControllerYawInput(Value.X);
	}*/

	RotArrayX[RotCacheIndex] = Value.X;
	float result = 0.f;
	for (int i = 0; i < MaxRotCache; i++)
	{
		result += RotArrayX[i];
	}
	HeroCharacter->AddControllerYawInput(result / MaxRotCache);

	/*if (Value.Y != 0.0f)
	{
		HeroCharacter->AddControllerPitchInput(Value.Y);
	}*/

	RotArrayY[RotCacheIndex] = Value.Y;
	result = 0.f;
	for (int i = 0; i < MaxRotCache; i++)
	{
		result += RotArrayY[i];
	}
	HeroCharacter->AddControllerPitchInput(result / MaxRotCache);

	RotCacheIndex++;
	RotCacheIndex %= MaxRotCache;

	ARxWeapon* currentWeapon = HeroCharacter->GetCurrentWeapon();
	if (currentWeapon && currentWeapon->bIsRecoilPitchRecoveryActive)
	{
		FRotator currentRotation = GetControlRotation();
		FRotator checkpointRotation = currentWeapon->RecoilCheckpoint;

		FRotator deltaRot = (currentRotation - checkpointRotation).GetNormalized();

		if (Value.Y < 0.f)
		{
			currentWeapon->bIsRecoilPitchRecoveryActive = false;
			currentWeapon->bIsRecoilNeutral = true;
			return;
		}

		if (deltaRot.Pitch < 0.f)
		{
			currentWeapon->bUpdateRecoilPitchCheckpointInNextShot = true;
		}

		if (Value.X != 0.f)
		{
			if (currentWeapon->bIsRecoilYawRecoveryActive)
			{
				currentWeapon->bIsRecoilYawRecoveryActive = false;
			}

			currentWeapon->bUpdateRecoilYawCheckpointInNextShot = true;
		}

	}
}

void ARxPlayerController::Input_LookStick(const FInputActionValue& InputActionValue)
{
	AHeroCharacter* HeroCharacter = GetPawn<AHeroCharacter>();

	if (!HeroCharacter)
	{
		return;
	}
	float LookScaleModifier = 1.f;
	LookScaleModifier *= FMath::Lerp(1.f, ADSSensitivityScale, HeroCharacter->GetADSAlpha());
	const FVector2D Value = InputActionValue.Get<FVector2D>() * LookScaleModifier;

	const UWorld* World = GetWorld();
	check(World);

	if (Value.X != 0.0f)
	{
		HeroCharacter->AddControllerYawInput(Value.X * 1.f * World->GetDeltaSeconds());
	}

	if (Value.Y != 0.0f)
	{
		HeroCharacter->AddControllerPitchInput(Value.Y * 1.f * World->GetDeltaSeconds());
	}
}

//void ARxPlayerController::Input_Crouch(const FInputActionValue& InputActionValue)
//{
//	if (AGSHeroCharacter* HeroCharacter = GetPawn<AGSHeroCharacter>())
//	{
//		HeroCharacter->Crouch();
//	}
//}
//
//void ARxPlayerController::Input_CrouchRelease(const FInputActionValue& InputActionValue)
//{
//	if (AGSHeroCharacter* HeroCharacter = GetPawn<AGSHeroCharacter>())
//	{
//		HeroCharacter->UnCrouch();
//	}
//}
