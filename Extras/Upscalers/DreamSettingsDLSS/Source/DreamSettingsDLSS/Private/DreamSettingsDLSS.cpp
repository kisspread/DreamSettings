#include "DreamSettingsUpscaler.h"
#include "DLSSLibrary.h"
#include "Features/IModularFeatures.h"
#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "DreamSettingsDLSS"
class FDreamSettingsDLSS final : public IModuleInterface, public IDreamSettingsUpscaler
{
public:
    virtual void StartupModule() override { IModularFeatures::Get().RegisterModularFeature(FeatureName(),this); }
    virtual void ShutdownModule() override { IModularFeatures::Get().UnregisterModularFeature(FeatureName(),this); }
    virtual FName Id() const override { return TEXT("dlss"); }
    virtual FText Label() const override { return FText::FromString(TEXT("NVIDIA DLSS")); }
    virtual FDreamSettingsResult Availability() const override
    {
        const auto Support=UDLSSLibrary::QueryDLSSSupport();
        if (Support==UDLSSSupport::Supported) return {};
        FText Reason=LOCTEXT("Unsupported", "DLSS is unavailable on this graphics device or rendering API.");
        if (Support==UDLSSSupport::NotSupportedIncompatibleHardware) Reason=LOCTEXT("Hardware", "DLSS requires a supported NVIDIA RTX graphics card.");
        else if (Support==UDLSSSupport::NotSupportedDriverOutOfDate)
        {
            int Major=0,Minor=0; UDLSSLibrary::GetDLSSMinimumDriverVersion(Major,Minor);
            Reason=FText::Format(LOCTEXT("Driver", "DLSS requires NVIDIA driver {0}.{1} or later."),FText::AsNumber(Major),FText::AsNumber(Minor));
        }
        else if (Support==UDLSSSupport::NotSupportedOperatingSystemOutOfDate) Reason=LOCTEXT("OS", "Update Windows to use DLSS.");
        else if (Support==UDLSSSupport::NotSupportedIncompatibleAPICaptureToolActive) Reason=LOCTEXT("Capture", "The active graphics capture tool prevents DLSS from running.");
        return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,Reason);
    }
    virtual bool IsEnabled() const override { return UDLSSLibrary::IsDLSSEnabled(); }
    virtual FDreamSettingsResult SetEnabled(bool bEnabled) override
    {
        if (bEnabled) { const auto Result=Availability(); if (!Result.IsOk()) return Result; }
        const auto* Enable=IConsoleManager::Get().FindConsoleVariable(TEXT("r.NGX.DLSS.Enable"));
        if (!Enable || (Enable->GetFlags() & ECVF_SetByMask)>ECVF_SetByGameOverride)
            return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,LOCTEXT("Policy", "DLSS is controlled by a higher-priority engine policy."));
        UDLSSLibrary::EnableDLSS(bEnabled);
        return IsEnabled()==bEnabled ? FDreamSettingsResult{} : FDreamSettingsResult::Fail(EDreamSettingsError::Backend,LOCTEXT("Rejected", "DLSS did not accept the requested state."));
    }
    virtual TArray<FDreamUpscalerQuality> QualityModes(FIntPoint Size) const override
    {
        TArray<FDreamUpscalerQuality> Result;
        if (!Availability().IsOk() || Size.GetMin()<=0) return Result;
        for (const auto Mode : UDLSSLibrary::GetSupportedDLSSModes())
        {
            FString Id;
            switch (Mode)
            {
            case UDLSSMode::DLAA: Id=TEXT("native"); break;
            case UDLSSMode::UltraQuality: Id=TEXT("ultraquality"); break;
            case UDLSSMode::Quality: Id=TEXT("quality"); break;
            case UDLSSMode::Balanced: Id=TEXT("balanced"); break;
            case UDLSSMode::Performance: Id=TEXT("performance"); break;
            case UDLSSMode::UltraPerformance: Id=TEXT("ultraperformance"); break;
            default: continue;
            }
            bool bSupported=false,bFixed=false; float Percent=100,Min=0,Max=100,Sharpness=0;
            UDLSSLibrary::GetDLSSModeInformation(Mode,FVector2D(Size),bSupported,Percent,bFixed,Min,Max,Sharpness);
            if (bSupported) Result.Add({Id,DreamUpscalerQuality::Label(Id),Percent});
        }
        return Result;
    }
};
IMPLEMENT_MODULE(FDreamSettingsDLSS,DreamSettingsDLSS)
#undef LOCTEXT_NAMESPACE
