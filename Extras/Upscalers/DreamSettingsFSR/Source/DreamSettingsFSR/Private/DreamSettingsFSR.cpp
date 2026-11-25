#include "DreamSettingsUpscaler.h"
#include "DreamSettingsProvider.h"
#include "Features/IModularFeatures.h"
#include "FFXFSRTemporalUpscaling.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"

#define LOCTEXT_NAMESPACE "DreamSettingsFSR"
namespace
{
    const FName QualityId(TEXT("Graphics.FSRQuality"));
    const TCHAR* Modes[]={TEXT("native"),TEXT("quality"),TEXT("balanced"),TEXT("performance"),TEXT("ultraperformance")};
    FDreamSettingsResult Set(const TCHAR* Name,int Value)
    {
        auto* C=IConsoleManager::Get().FindConsoleVariable(Name);
        if (!C || (C->GetFlags() & ECVF_SetByMask)>ECVF_SetByGameOverride)
            return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,LOCTEXT("Policy", "FSR is controlled by an engine policy."));
        // FSR's own change callback writes screen percentage with SetByCode. Preserve
        // the prior policy priority so a subsequent user override/rollback can still apply.
        auto* Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
        const auto PreviousPriority=Scale ? EConsoleVariableFlags(Scale->GetFlags() & ECVF_SetByMask) : ECVF_SetByConstructor;
        if (Scale && PreviousPriority>ECVF_SetByGameOverride)
            return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,LOCTEXT("ScalePolicy", "Render resolution is controlled by a higher-priority engine policy."));
        C->Set(Value,ECVF_SetByGameOverride);
        if (Scale && (Scale->GetFlags() & ECVF_SetByMask)==ECVF_SetByCode)
            Scale->SetFlags(EConsoleVariableFlags((Scale->GetFlags() & ECVF_FlagMask) | PreviousPriority));
        return C->GetInt()==Value ? FDreamSettingsResult{} : FDreamSettingsResult::Fail(EDreamSettingsError::Backend,LOCTEXT("Rejected", "FSR rejected the requested setting."));
    }
    int Index(const FString& Id) { for (int I=0;I<UE_ARRAY_COUNT(Modes);++I) if (Id==Modes[I]) return I; return INDEX_NONE; }
}
class FDreamSettingsFSR final : public IModuleInterface, public IDreamSettingsUpscaler
{
    IFFXFSRTemporalUpscalingModule* Module=nullptr;
public:
    virtual void StartupModule() override
    {
        Module=FModuleManager::GetModulePtr<IFFXFSRTemporalUpscalingModule>(TEXT("FFXFSRTemporalUpscaling"));
        IModularFeatures::Get().RegisterModularFeature(FeatureName(),this);
    }
    virtual void ShutdownModule() override { IModularFeatures::Get().UnregisterModularFeature(FeatureName(),this); Module=nullptr; }
    virtual FName Id() const override { return TEXT("fsr"); }
    virtual FText Label() const override { return FText::FromString(TEXT("AMD FSR")); }
    virtual FDreamSettingsResult Availability() const override
    {
        if (!Module || !Module->GetFSRUpscaler() || !Module->IsPlatformSupported(GMaxRHIShaderPlatform))
            return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,LOCTEXT("Unsupported", "FSR is not supported by the active graphics API and shader platform."));
        return {};
    }
    virtual bool IsEnabled() const override
    { const auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.FidelityFX.FSR.Enabled")); return C && C->GetInt()!=0; }
    virtual FDreamSettingsResult SetEnabled(bool bEnabled) override
    {
        if (bEnabled) { const auto Result=Availability(); if (!Result.IsOk()) return Result; }
        return Set(TEXT("r.FidelityFX.FSR.Enabled"),bEnabled ? 1 : 0);
    }
    virtual TArray<FDreamUpscalerQuality> QualityModes(FIntPoint) const override
    {
        TArray<FDreamUpscalerQuality> Result; if (!Availability().IsOk()) return Result;
        for (int I=0;I<UE_ARRAY_COUNT(Modes);++I) Result.Add({Modes[I],DreamUpscalerQuality::Label(Modes[I]),Module->GetResolutionFraction(I)*100.f});
        return Result;
    }
    virtual FDreamSettingsResult RegisterSettings(FDreamSettingsRegistry& Registry) override
    {
        FDreamSettingDefinition D; D.Id=QualityId; D.Category=TEXT("Graphics"); D.Kind=EDreamSettingKind::Choice; D.bHidden=true; D.Order=185;
        D.Default=FDreamSettingValue::Id(TEXT("quality"));
        for (const auto* Id : Modes) D.Options.Add({Id,DreamUpscalerQuality::Label(Id)});
        return Registry.Register(D,MakeShared<FDreamCallbackSettingsProvider>(
            [](FDreamSettingValue& V)
            {
                const auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.FidelityFX.FSR.QualityMode"));
                if (!C || C->GetInt()<0 || C->GetInt()>=UE_ARRAY_COUNT(Modes)) return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,LOCTEXT("QualityUnavailable", "FSR quality could not be read."));
                V=FDreamSettingValue::Id(Modes[C->GetInt()]); return FDreamSettingsResult{};
            },
            [](const FDreamSettingValue& V) { return Set(TEXT("r.FidelityFX.FSR.QualityMode"),Index(V.Token)); }));
    }
    virtual TArray<FName> QualityDependencies() const override { return {QualityId,TEXT("Graphics.ResolutionScale")}; }
    virtual FString QualityFromValues(const FDreamSettingsValues& Values,FIntPoint) const override { return Values.FindRef(QualityId).Token; }
    virtual FDreamSettingsResult QualityChanges(const FString& Quality,FIntPoint Size,FDreamSettingsValues& Out) const override
    {
        auto Result=IDreamSettingsUpscaler::QualityChanges(Quality,Size,Out);
        if (Result.IsOk()) Out.Add(QualityId,FDreamSettingValue::Id(Quality));
        return Result;
    }
};
IMPLEMENT_MODULE(FDreamSettingsFSR,DreamSettingsFSR)
#undef LOCTEXT_NAMESPACE
