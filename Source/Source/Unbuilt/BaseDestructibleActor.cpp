// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseDestructibleActor.h"
#include "Components/StaticMeshComponent.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Field/FieldSystemObjects.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "ItemBase.h"
#include "ScoreManager.h"
#include "UnbuiltCharacter.h"

ABaseDestructibleActor::ABaseDestructibleActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	IntactMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IntactMeshComponent"));
	IntactMeshComponent->SetupAttachment(SceneRoot);
	IntactMeshComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	GCComponent = CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("GeometryCollectionComponent"));
	GCComponent->SetupAttachment(SceneRoot);
	GCComponent->SetVisibility(false);
	GCComponent->SetSimulatePhysics(false);
	GCComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABaseDestructibleActor::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
}

AScoreManager* ABaseDestructibleActor::GetScoreManager()
{
	if (!CachedScoreManager.IsValid())
	{
		CachedScoreManager = Cast<AScoreManager>(
			UGameplayStatics::GetActorOfClass(this, AScoreManager::StaticClass()));
	}
	return CachedScoreManager.Get();
}

float ABaseDestructibleActor::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	UE_LOG(LogTemp, Warning, TEXT("TakeDamage Called! Damage: %f, Causer: %s"),
		DamageAmount, DamageCauser ? *DamageCauser->GetName() : TEXT("None"));

	if (bIsBroken)
	{
		return 0.0f;
	}

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage <= 0.0f)
	{
		return ActualDamage;
	}

	CurrentHealth = FMath::Max(CurrentHealth - ActualDamage, 0.0f);
	if (CurrentHealth <= 0.0f)
	{
		HandleDestruction(EventInstigator);
	}

	return ActualDamage;
}

void ABaseDestructibleActor::HandleDestruction(AController* InstigatorController)
{
	if (bIsBroken)
	{
		return;
	}
	bIsBroken = true;
	SetCanBeDamaged(false);

	IntactMeshComponent->SetVisibility(false);
	IntactMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BreakGeometryCollection();
	PlayDestructionEffects();
	GrantRewards(InstigatorController);

	// タイマーの代わりに LifeSpan を使う(0 だと無期限になるため下限を設ける)
	SetLifeSpan(FMath::Max(LifeSpanAfterDestruction, 0.01f));
}

void ABaseDestructibleActor::BreakGeometryCollection()
{
	if (!GCComponent)
	{
		return;
	}

	GCComponent->SetHiddenInGame(false);
	GCComponent->SetVisibility(true,true);

	// コリジョンを確実に QueryAndPhysics に設定
	GCComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GCComponent->SetSimulatePhysics(true);

	// 全ての剛体を強制的にスリープ解除
	GCComponent->WakeAllRigidBodies();

	// 有効なクラスターを崩す
	GCComponent->CrumbleActiveClusters();

	// 破片を放射状に飛ばす
	const FVector Origin = GetActorLocation() + FVector(0.0f, 0.0f, ImpulseOffsetZ);
	URadialVector* VelocityField = NewObject<URadialVector>(this);
	VelocityField->SetRadialVector(LaunchSpeed, Origin);

	GCComponent->ApplyPhysicsField(
		true,
		EGeometryCollectionPhysicsTypeEnum::Chaos_LinearVelocity,
		nullptr,
		VelocityField);
}

void ABaseDestructibleActor::PlayDestructionEffects() const
{
	const FVector EffectLocation = GetActorLocation() + EffectLocationOffset;

	if (DestructionEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), DestructionEffect, EffectLocation, FRotator::ZeroRotator, EffectScale);
	}

	if (DestructionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DestructionSound, EffectLocation);
	}
}

void ABaseDestructibleActor::GrantRewards(AController* InstigatorController)
{
	// ScoreManager が存在しないマップ(タイトル等)では報酬なし
	AScoreManager* ScoreManager = GetScoreManager();
	if (!ScoreManager)
	{
		return;
	}

	ScoreManager->AddScore(ScoreValue);
	ScoreManager->AddWantedPoint(WantedPointValue);

	if (InstigatorController)
	{
		if (AUnbuiltCharacter* Character = Cast<AUnbuiltCharacter>(InstigatorController->GetPawn()))
		{
			Character->AddExperience(XPValue);
		}
	}

	SpawnRandomItem();
}

void ABaseDestructibleActor::SpawnRandomItem()
{
	UWorld* World = GetWorld();
	if (!World || DropItemClasses.IsEmpty() || FMath::FRand() >= ItemDropChance)
	{
		return;
	}

	const TSubclassOf<AItemBase> SelectedItemClass =
		DropItemClasses[FMath::RandRange(0, DropItemClasses.Num() - 1)];
	if (!SelectedItemClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	World->SpawnActor<AItemBase>(
		SelectedItemClass,
		GetActorLocation() + FVector(0.0f, 0.0f, 50.0f),
		FRotator::ZeroRotator,
		SpawnParams);
}