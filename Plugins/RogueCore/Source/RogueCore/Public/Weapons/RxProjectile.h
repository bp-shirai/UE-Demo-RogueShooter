
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "RxProjectile.generated.h"

UCLASS()
class ROGUECORE_API ARxProjectile : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ARxProjectile();

protected:
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "PBProjectile")
	class UProjectileMovementComponent* ProjectileMovement;
};
