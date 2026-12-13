#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BaseDestructibleActor.generated.h"

class UStaticMeshComponent;
class UGeometryCollectionComponent;
class UNiagaraSystem;
class USoundBase;
class AScoreManager;
class AItemBase;

UCLASS()
class UNBUILT_API ABaseDestructibleActor : public AActor
{
	GENERATED_BODY()

public:
	ABaseDestructibleActor();

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Stats")
	bool IsBroken() const { return bIsBroken; }

protected:
	virtual void BeginPlay() override;

	virtual void HandleDestruction(AController* InstigatorController);

	void BreakGeometryCollection();
	void PlayDestructionEffects() const;
	void GrantRewards(AController* InstigatorController);
	void SpawnRandomItem();
	AScoreManager* GetScoreManager();

	// --- Components ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> IntactMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGeometryCollectionComponent> GCComponent;

	// --- Cache ---
	TWeakObjectPtr<AScoreManager> CachedScoreManager;

	// --- Stats ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0.1"))
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Stats")
	float CurrentHealth = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rewards")
	int32 ScoreValue = 100;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rewards")
	float XPValue = 50.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rewards")
	float WantedPointValue = 10.0f;

	// --- Destruction ---
	UPROPERTY(EditDefaultsOnly, Category = "Destruction", meta = (Units = "cm/s"))
	float LaunchSpeed = 1500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Destruction")
	float ImpulseOffsetZ = -100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Destruction", meta = (ClampMin = "0.01", Units = "s"))
	float LifeSpanAfterDestruction = 3.0f;

	// --- Drop ---
	UPROPERTY(EditDefaultsOnly, Category = "Drop")
	TArray<TSubclassOf<AItemBase>> DropItemClasses;

	UPROPERTY(EditDefaultsOnly, Category = "Drop", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ItemDropChance = 0.7f;

	// --- Effects ---
	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	TObjectPtr<UNiagaraSystem> DestructionEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	TObjectPtr<USoundBase> DestructionSound;

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	FVector EffectLocationOffset = FVector(0.0f, 0.0f, 100.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	FVector EffectScale = FVector::OneVector;

private:
	bool bIsBroken = false;
};