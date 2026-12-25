#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SuperHotPlayerController.generated.h"

class UUserWidget;

UCLASS()
class SUPERHOT_API ASuperHotPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Intro UI")
	void ShowIntroScreen();

	UFUNCTION(BlueprintCallable, Category = "Intro UI")
	void HideIntroScreen();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Intro UI")
	TSubclassOf<UUserWidget> IntroScreenWidgetClass;

private:
	UPROPERTY()
	UUserWidget* ActiveIntroWidget = nullptr;
};