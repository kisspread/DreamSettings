#include "SettingsHost.h"
#include "Modules/ModuleManager.h"
#include "DreamSettingsViewModel.h"
#include "DreamSettingsDetails.h"
#include "DreamSettingsLayout.h"
#include "DreamSettingsSubsystem.h"
#include "DreamSettingsInputUserSettings.h"
#include "EnhancedInputSubsystems.h"
#include "DreamSettingsScalePolicy.h"
#include "Core/DreamScreenUISubsystem.h"
#include "Core/DreamUserWidget.h"
#include "Core/DreamUIFontData_FreeTypeRender.h"
#include "Core/Components/DreamCanvas.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Slate/SlateViewportProvider.h"
#include "Widgets/SWindow.h"
#include "RenderingThread.h"
#include "RHICommandList.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UObjectIterator.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,SettingsHost,"SettingsHost");

struct FSettingsHostProbe
{
    double Started=FPlatformTime::Seconds();
    float OriginalGamma=0;
    int32 Phase=0,Rows=0;
    uint64 QuietFrame=0;
    FString ScreenClass;
    FString CalibrationClass;
    bool AuthoringModuleLoaded=false;
    bool InputSettingsReady=false;
    FString Culture;
    bool CultureStaged=false;
    FSlateRenderer* Renderer=nullptr;
    TSharedPtr<SWindow> Window;
    FDelegateHandle Handle;
    TAtomic<bool> Requested{false},Done{false};
    bool CapturePending=false;
    TArray<FColor> Pixels;
    FIntPoint Size=FIntPoint::ZeroValue;
};

ASettingsHostGameMode::ASettingsHostGameMode()
{
    PlayerControllerClass=ASettingsHostController::StaticClass();
}
ASettingsHostController::ASettingsHostController()
{
    PrimaryActorTick.bCanEverTick=true;
}
void ASettingsHostController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    if (FParse::Param(FCommandLine::Get(),TEXT("SettingsHostSmoke")))
    {
        Probe=MakeShared<FSettingsHostProbe,ESPMode::ThreadSafe>();
        if (!FParse::Value(FCommandLine::Get(),TEXT("culture="),Probe->Culture))
            Probe->Culture=FInternationalization::Get().GetCurrentLanguage()->GetName();
    }
    OpenSettings();
}
void ASettingsHostController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::F10, IE_Pressed, this, &ASettingsHostController::OpenSettings);
}
bool ASettingsHostController::ApplyCatalogueCustomization(FDreamSettingsResult& Out)
{
    auto* Subsystem=GetLocalPlayer()->GetGameInstance()->GetSubsystem<UDreamSettingsSubsystem>();
    if (!Subsystem) { Out=FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,FText::FromString(TEXT("No settings subsystem"))); return false; }
    FDreamSettingsCatalogOverride Override;
    Override.HiddenSettings.Add(TEXT("Display.VSync"));
    Override.SettingLabels.Add(TEXT("Display.FrameRateLimit"),FText::FromString(TEXT("Frame cap")));
    Override.CategoryLabels.Add(TEXT("Display"),FText::FromString(TEXT("Video")));
    Override.CategoryContent.Add(TEXT("Display"),EDreamSettingCategoryContent::DisplayInformation|EDreamSettingCategoryContent::ScenePreview);
    Out=Subsystem->ApplyCatalogOverride(Override);
    return Out.IsOk();
}
void ASettingsHostController::OpenSettings()
{
    if (Screen || !GetLocalPlayer()) return;
    TSubclassOf<UDreamUserWidget> Class; UDreamSettingsPresentation* Help=nullptr;
    const auto Result=GetDefault<UDreamSettingsLayout>()->Resolve(Class,Help);
    if (!Result.IsOk()) { UE_LOG(LogTemp,Error,TEXT("Settings host: %s"),*Result.Message.ToString()); return; }
    Presenter=NewObject<UDreamSettingsViewModel>(this);
    Presenter->SetPresentation(Help);
    GetDefault<UDreamSettingsLayout>()->ConfigureViewModel(Presenter);
    if (Probe)
    {
        // A real host edits the catalogue before its first page; the probe proves that path works.
        FDreamSettingsResult Customized;
        if (!ApplyCatalogueCustomization(Customized))
        { UE_LOG(LogTemp,Error,TEXT("Settings host customization: %s"),*Customized.Message.ToString()); return; }
        Presenter->ConfigureVisibleCategories({TEXT("Display"),TEXT("Graphics")},TEXT("Display"));
    }
    Presenter->Initialize(GetLocalPlayer());
    Presenter->OnClosed.AddUObject(this,&ASettingsHostController::CloseSettings);
    auto* UI=UDreamScreenUISubsystem::Get(GetWorld());
    auto* Root=UI->GetOrCreateScreenRoot(this);
    if (auto* Canvas=UI->GetScreenCanvas(this); Canvas && !Root->GetComponent<UDreamSettingsScalePolicy>())
    {
        Canvas->SetScaleMode(EDreamCanvasScaleMode::ScaleWithScreenSize);
        Canvas->SetReferenceResolution(FVector2D(1280,720));
        Root->AddComponent<UDreamSettingsScalePolicy>()->BindPlayer(GetLocalPlayer());
    }
    Screen=CreateDreamWidget(GetWorld(),Class,Root,[this](UDreamUserWidget* Widget)
    {
        Widget->SetAnchorMin(FVector2D::ZeroVector); Widget->SetAnchorMax(FVector2D(1,1));
        Widget->SetAnchoredPosition(FVector2D::ZeroVector); Widget->SetSizeDelta(FVector2D::ZeroVector);
        Widget->SetViewModel(TEXT("Settings"),Presenter);
    });
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)); SetShowMouseCursor(true);
}
void ASettingsHostController::CloseSettings()
{
    if (Presenter) Presenter->Shutdown();
    if (Screen) Screen->DestroyWidget();
    Presenter=nullptr; Screen=nullptr;
    SetInputMode(FInputModeGameOnly()); SetShowMouseCursor(false);
}
void ASettingsHostController::FinishProbe(bool Success,const FString& Message)
{
    if (!Probe) return;
    auto State=Probe;
    if (State->Renderer && State->Handle.IsValid())
    { State->Renderer->OnBackBufferReadyToPresent().Remove(State->Handle); FlushRenderingCommands(); }
    if (Presenter && Presenter->GetSession())
    {
        Success=Presenter->GetSession()->Revert().IsOk() && Success;
        if (State->Phase>0) Success=FMath::IsNearlyEqual(GEngine->DisplayGamma,State->OriginalGamma,.001f) && Success;
        Presenter->CloseDetails(); Presenter->RequestClose();
    }
    const FString Culture=State->Culture;
    Success=Success && Screen==nullptr;
    const FString Output=FPaths::ProjectSavedDir()/TEXT("Smoke");
    IFileManager::Get().MakeDirectory(*Output,true);
    auto Report=MakeShared<FJsonObject>();
    Report->SetBoolField(TEXT("success"),Success); Report->SetStringField(TEXT("message"),Message);
    Report->SetStringField(TEXT("culture"),Culture); Report->SetStringField(TEXT("screen"),State->ScreenClass);
    Report->SetNumberField(TEXT("display_rows"),State->Rows);
    Report->SetStringField(TEXT("calibration_class"),State->CalibrationClass);
    Report->SetBoolField(TEXT("dreamshader_runtime_loaded"),State->AuthoringModuleLoaded);
    Report->SetBoolField(TEXT("input_settings_ready"),State->InputSettingsReady);
    Report->SetBoolField(TEXT("settings_closed"),Screen==nullptr);
    FString JSON; FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&JSON));
    FFileHelper::SaveStringToFile(JSON,*(Output/(TEXT("neutral-")+Culture+TEXT(".json"))),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    UE_LOG(LogTemp,Display,TEXT("Independent settings smoke: %s (%s)"),Success ? TEXT("PASS") : TEXT("FAIL"),*Message);
    Probe.Reset();
    FPlatformMisc::RequestExitWithStatus(false,Success ? 0 : 1);
}
void ASettingsHostController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Probe) return;
    if (FPlatformTime::Seconds()-Probe->Started>90) { FinishProbe(false,TEXT("Timed out waiting for packaged UI/font/image resources")); return; }
    if (!Presenter || !Screen || !Presenter->GetSession()) { FinishProbe(false,TEXT("Reusable settings page did not initialize")); return; }
    if (Presenter->PreparingText) return;
    if (!Probe->CultureStaged)
    {
        // A saved player preference legitimately overrides the engine command line at startup.
        // Exercise the public preview path and require the requested smoke language explicitly.
        if (!Presenter->GetSession()->Stage(TEXT("Localization.Culture"),FDreamSettingValue::Id(Probe->Culture)).IsOk())
        { FinishProbe(false,TEXT("Requested smoke language is not available")); return; }
        Probe->CultureStaged=true; return;
    }
    if (Probe->Phase==0)
    {
        Probe->ScreenClass=Screen->GetClass()->GetPathName(); Probe->Rows=Presenter->Rows.Num();
        if (!Probe->ScreenClass.StartsWith(TEXT("/DreamSettings/")) || Probe->Rows<5)
        { FinishProbe(false,TEXT("Page depends on a host widget or has no engine setting rows")); return; }
        // The probe's catalogue edit must reach the real page: two tabs, renamed first tab, hidden VSync row.
        TArray<FString> Tabs;
        for (const auto& Category : Presenter->Categories) Tabs.Add(Category->Id.ToString());
        const bool bCustomized=Tabs==TArray<FString>({TEXT("Display"),TEXT("Graphics")})
            && Presenter->CategoryTitle.ToString()==TEXT("Video")
            && !Presenter->Rows.ContainsByPredicate([](const auto& Row){ return Row->GetSettingId()==FName(TEXT("Display.VSync")); });
        if (!bCustomized) { FinishProbe(false,TEXT("Host catalogue customization did not reach the page")); return; }
        const auto* Enhanced=GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
        Probe->InputSettingsReady=Enhanced && Cast<UDreamSettingsInputUserSettings>(Enhanced->GetUserSettings());
        if (!Probe->InputSettingsReady) { FinishProbe(false,TEXT("Enhanced Input did not initialize the portable user settings class")); return; }
        auto* Calibration=LoadObject<UMaterial>(nullptr,TEXT("/DreamSettings/UI/M_HDRCalibration.M_HDRCalibration"));
        Probe->AuthoringModuleLoaded=FModuleManager::Get().IsModuleLoaded(TEXT("DreamShader"));
        Probe->CalibrationClass=Calibration ? Calibration->GetClass()->GetPathName() : FString();
        float OutputEnabled=-1;
        if (!Calibration || Calibration->GetClass()!=UMaterial::StaticClass() || Calibration->MaterialDomain!=MD_UI
            || !Calibration->GetScalarParameterValue(FMaterialParameterInfo(TEXT("OutputEnabled")),OutputEnabled)
            || OutputEnabled!=0 || Probe->AuthoringModuleLoaded)
        { FinishProbe(false,TEXT("Portable calibration material is missing, unsafe by default, or requires the authoring module")); return; }
        auto* Backdrop=LoadObject<UMaterial>(nullptr,TEXT("/DreamSettings/UI/M_SettingsBackdrop.M_SettingsBackdrop"));
        float LightStrength=-1;
        if (!Backdrop || Backdrop->GetClass()!=UMaterial::StaticClass() || Backdrop->MaterialDomain!=MD_UI
            || !Backdrop->GetScalarParameterValue(FMaterialParameterInfo(TEXT("LightStrength")),LightStrength)
            || !FMath::IsNearlyEqual(LightStrength,.35f) || FModuleManager::Get().IsModuleLoaded(TEXT("DreamShader")))
        { FinishProbe(false,TEXT("Default backdrop is missing or needs the authoring module")); return; }
        Probe->OriginalGamma=GEngine->DisplayGamma;
        const double Value=FMath::IsNearlyEqual(Probe->OriginalGamma,2.35f) ? 2.25 : 2.35;
        if (!Presenter->GetSession()->Stage(TEXT("Display.Gamma"),Value).IsOk() || !FMath::IsNearlyEqual(double(GEngine->DisplayGamma),Value,.001))
        { FinishProbe(false,TEXT("Independent native gamma preview failed")); return; }
        Presenter->SelectCategory(TEXT("Display")); Presenter->SetDetailsSetting(TEXT("Display.Gamma")); Presenter->OpenDetails();
        Probe->Phase=1; return;
    }
    if (!Presenter->ShowDetails || !Presenter->Details->HasImage) return;
    for (TObjectIterator<UDreamUIFontData_FreeTypeRender> It;It;++It)
        if (IsValid(*It) && It->GetPendingAsyncGlyphCount()>0) { Probe->QuietFrame=0; return; }
    if (!Probe->QuietFrame) Probe->QuietFrame=GFrameCounter;
    if (GFrameCounter<Probe->QuietFrame+3) return;
    const FString Culture=FInternationalization::Get().GetCurrentLanguage()->GetName();
    if (Culture!=Probe->Culture) { FinishProbe(false,TEXT("Requested smoke language was not activated")); return; }
    if (Culture.StartsWith(TEXT("zh")) && !Presenter->Details->ValueText.ToString().StartsWith(TEXT("已选值")))
    { FinishProbe(false,TEXT("Compiled Chinese plugin localization is missing")); return; }
    if (!Probe->CapturePending)
    {
        Probe->Renderer=FSlateApplication::Get().GetRenderer(); Probe->Window=GetWorld()->GetGameViewport()->GetWindow();
        if (!Probe->Renderer || !Probe->Window) { FinishProbe(false,TEXT("No game backbuffer")); return; }
        Probe->Handle=Probe->Renderer->OnBackBufferReadyToPresent().AddLambda([State=Probe](SWindow& Drawn,ISlateViewportProvider& Provider)
        {
            if (&Drawn!=State->Window.Get() || !State->Requested.Exchange(false)) return;
            if (auto* Texture=Provider.GetBackBufferResource())
            {
                const auto Size=Texture->GetSizeXYZ(); State->Size=FIntPoint(Size.X,Size.Y);
                FReadSurfaceDataFlags Flags(RCM_UNorm); Flags.SetLinearToGamma(false);
                FRHICommandListExecutor::GetImmediateCommandList().ReadSurfaceData(Texture,FIntRect(0,0,Size.X,Size.Y),State->Pixels,Flags);
            }
            State->Done.Store(true);
        });
        Probe->Requested.Store(true); Probe->CapturePending=true; return;
    }
    if (!Probe->Done.Load()) return;
    if (Probe->Size.X<=0 || Probe->Pixels.Num()!=Probe->Size.X*Probe->Size.Y)
    { FinishProbe(false,TEXT("Backbuffer capture was empty")); return; }
    const FString Output=FPaths::ProjectSavedDir()/TEXT("Smoke"); IFileManager::Get().MakeDirectory(*Output,true);
    TArray64<uint8> PNG; FImageUtils::PNGCompressImageArray(Probe->Size.X,Probe->Size.Y,Probe->Pixels,PNG);
    const bool Saved=FFileHelper::SaveArrayToFile(PNG,*(Output/(TEXT("neutral-")+Culture+TEXT(".png"))));
    FinishProbe(Saved,TEXT("Plugin-only page, native preview/revert, help image, localization and final backbuffer"));
}
void ASettingsHostController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Probe && Probe->Renderer && Probe->Handle.IsValid())
    { Probe->Renderer->OnBackBufferReadyToPresent().Remove(Probe->Handle); FlushRenderingCommands(); }
    Probe.Reset(); CloseSettings(); Super::EndPlay(Reason);
}
