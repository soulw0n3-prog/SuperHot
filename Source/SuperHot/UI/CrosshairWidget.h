// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/WidgetSwitcher.h"
#include "CrosshairWidget.generated.h"

UENUM(BlueprintType)
enum class ECrosshairState : uint8
{
	Default			UMETA(DisplayName = "0: Default"),
	Interact		UMETA(DisplayName = "1: Interact"),
	Punch			UMETA(DisplayName = "2: Punch"),
	WeaponReady		UMETA(DisplayName = "3: Weapon Ready"),
	WeaponCooldown	UMETA(DisplayName = "4: Weapon Cooldown"),
};

UCLASS()
class SUPERHOT_API UCrosshairWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void OnCrosshairStateChanged(ECrosshairState NewState);
	UPROPERTY(meta = (BindWidget))
	UWidgetSwitcher* CrosshairSwitcher;

	UPROPERTY(EditDefaultsOnly, Category = "Animation") float PopScale = 2.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Animation") float ScaleInterpSpeed = 15.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Animation") float CooldownDuration = 0.55f;

	UPROPERTY(EditDefaultsOnly, Category = "Animation") float CooldownTargetAngle = 90.0f;

	float CurrentScale = 1.0f;
	float CurrentAngle = 0.0f;
	ECrosshairState ActiveState = ECrosshairState::Default;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

};