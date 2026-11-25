#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "DreamSettingsModel.h"
#include "SettingsHost.generated.h"

class UDreamSettingsViewModel;
class UDreamUserWidget;
struct FSettingsHostProbe;

/** Opens the shipped settings page from a standalone game. */
UCLASS()
class ASettingsHostController : public APlayerController
{
    GENERATED_BODY()
public:
    ASettingsHostController();
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UFUNCTION(Exec) void OpenSettings();
private:
    void CloseSettings();
    /** A host's own catalogue edit: hide one built-in row, rename a tab, and embed two tabs only. */
    bool ApplyCatalogueCustomization(FDreamSettingsResult& Out);
    void FinishProbe(bool Success,const FString& Message);
    UPROPERTY(Transient) TObjectPtr<UDreamSettingsViewModel> Presenter;
    UPROPERTY(Transient) TObjectPtr<UDreamUserWidget> Screen;
    TSharedPtr<FSettingsHostProbe,ESPMode::ThreadSafe> Probe;
};

UCLASS()
class ASettingsHostGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASettingsHostGameMode();
};
