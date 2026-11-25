#include "DreamSettingsUpscaler.h"
#include "DreamSettingsProvider.h"
#include "XeSSBlueprintLibrary.h"
#include "XeSSUtil.h"
#include "Features/IModularFeatures.h"
#include "HAL/IConsoleManager.h"
#include "Modules/ModuleManager.h"

#define LOCTEXT_NAMESPACE "DreamSettingsXeSS"
namespace
{
    const FName QualityId(TEXT("Graphics.XeSSQuality"));
    struct FMode { const TCHAR* Id; EXeSSQualityMode Mode; xess_quality_settings_t SDK; };
    const FMode Modes[]={
        {TEXT("native"),EXeSSQualityMode::AntiAliasing,XESS_QUALITY_SETTING_AA},
        {TEXT("ultraqualityplus"),EXeSSQualityMode::UltraQualityPlus,XESS_QUALITY_SETTING_ULTRA_QUALITY_PLUS},
        {TEXT("ultraquality"),EXeSSQualityMode::UltraQuality,XESS_QUALITY_SETTING_ULTRA_QUALITY},
        {TEXT("quality"),EXeSSQualityMode::Quality,XESS_QUALITY_SETTING_QUALITY},
        {TEXT("balanced"),EXeSSQualityMode::Balanced,XESS_QUALITY_SETTING_BALANCED},
        {TEXT("performance"),EXeSSQualityMode::Performance,XESS_QUALITY_SETTING_PERFORMANCE},
        {TEXT("ultraperformance"),EXeSSQualityMode::UltraPerformance,XESS_QUALITY_SETTING_ULTRA_PERFORMANCE}};
    const FMode* Find(const FString& Id) { for (const auto& M : Modes) if (Id==M.Id) return &M; return nullptr; }
    const FMode* Current()
    {
        const auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.XeSS.Quality"));
        if (C) for (const auto& M : Modes) if (XeSS::ToCVarInt(M.SDK)==C->GetInt()) return &M;
        return nullptr;
    }
}
class FDreamSettingsXeSS final : public IModuleInterface, public IDreamSettingsUpscaler
{
public:
    virtual void StartupModule() override { IModularFeatures::Get().RegisterModularFeature(FeatureName(),this); }
    virtual void ShutdownModule() override { IModularFeatures::Get().UnregisterModularFeature(FeatureName(),this); }
    virtual FName Id() const override { return TEXT("xess"); }
    virtual FText Label() const override { return FText::FromString(TEXT("Intel XeSS")); }
    virtual FDreamSettingsResult Availability() const override
    {
        return UXeSSBlueprintLibrary::IsXeSSSupported() ? FDreamSettingsResult{} : FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,
            LOCTEXT("Unsupported", "XeSS is not supported by the current graphics device, driver or rendering API."));
    }
    virtual bool IsEnabled() const override { return UXeSSBlueprintLibrary::GetXeSSQualityMode()!=EXeSSQualityMode::Off; }
    virtual FDreamSettingsResult SetEnabled(bool bEnabled) override
    {
        if (bEnabled) { const auto Result=Availability(); if (!Result.IsOk()) return Result; }
        TArray<TPair<IConsoleVariable*,EConsoleVariableFlags>> Priorities;
        for (const auto* Name : {TEXT("r.XeSS.Enabled"),TEXT("r.XeSS.Quality"),TEXT("r.ScreenPercentage")})
        {
            auto* C=IConsoleManager::Get().FindConsoleVariable(Name);
            if (!C || (C->GetFlags() & ECVF_SetByMask)>ECVF_SetByGameOverride)
                return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,LOCTEXT("Policy", "XeSS or render resolution is controlled by a higher-priority engine policy."));
            Priorities.Add({C,EConsoleVariableFlags(C->GetFlags() & ECVF_SetByMask)});
        }
        const auto* Mode=Current();
        UXeSSBlueprintLibrary::SetXeSSQualityMode(bEnabled ? (Mode ? Mode->Mode : EXeSSQualityMode::Quality) : EXeSSQualityMode::Off);
        // XeSS 3.2 raises these to SetByCode internally. This adapter retains the
        // pre-call policy so later quality selection, switching and undo remain legal.
        for (const auto& P : Priorities) if ((P.Key->GetFlags() & ECVF_SetByMask)==ECVF_SetByCode)
            P.Key->SetFlags(EConsoleVariableFlags((P.Key->GetFlags() & ECVF_FlagMask) | P.Value));
        return IsEnabled()==bEnabled ? FDreamSettingsResult{} : FDreamSettingsResult::Fail(EDreamSettingsError::Backend,LOCTEXT("Rejected", "XeSS did not accept the requested state."));
    }
    virtual TArray<FDreamUpscalerQuality> QualityModes(FIntPoint) const override
    {
        TArray<FDreamUpscalerQuality> Result; if (!Availability().IsOk()) return Result;
        const auto Supported=UXeSSBlueprintLibrary::GetSupportedXeSSQualityModes();
        for (const auto& M : Modes)
        {
            float Percent=100;
            if (Supported.Contains(M.Mode) && UXeSSBlueprintLibrary::GetXeSSQualityModeInformation(M.Mode,Percent))
                Result.Add({M.Id,DreamUpscalerQuality::Label(M.Id),Percent});
        }
        return Result;
    }
    virtual FDreamSettingsResult RegisterSettings(FDreamSettingsRegistry& Registry) override
    {
        FDreamSettingDefinition D; D.Id=QualityId; D.Category=TEXT("Graphics"); D.Kind=EDreamSettingKind::Choice; D.bHidden=true; D.Order=185;
        D.Default=FDreamSettingValue::Id(TEXT("quality"));
        for (const auto& M : Modes) D.Options.Add({M.Id,DreamUpscalerQuality::Label(M.Id)});
        return Registry.Register(D,MakeShared<FDreamCallbackSettingsProvider>(
            [](FDreamSettingValue& V)
            {
                if (const auto* M=Current()) { V=FDreamSettingValue::Id(M->Id); return FDreamSettingsResult{}; }
                return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,LOCTEXT("QualityUnavailable", "XeSS quality could not be read."));
            },
            [](const FDreamSettingValue& V)
            {
                auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.XeSS.Quality")); const auto* M=Find(V.Token);
                if (!C || !M || (C->GetFlags() & ECVF_SetByMask)>ECVF_SetByGameOverride)
                    return FDreamSettingsResult::Fail(EDreamSettingsError::Unavailable,LOCTEXT("QualityPolicy", "XeSS quality is controlled by an engine policy."));
                // Store inactive quality without enabling XeSS alongside another upscaler.
                C->Set(XeSS::ToCVarInt(M->SDK),ECVF_SetByGameOverride);
                return Current()==M ? FDreamSettingsResult{} : FDreamSettingsResult::Fail(EDreamSettingsError::Backend,LOCTEXT("QualityRejected", "XeSS rejected the requested quality."));
            }));
    }
    virtual TArray<FName> QualityDependencies() const override { return {QualityId,TEXT("Graphics.ResolutionScale")}; }
    virtual FString QualityFromValues(const FDreamSettingsValues& Values,FIntPoint Size) const override
    {
        const FString Id=Values.FindRef(QualityId).Token;
        for (const auto& M : QualityModes(Size)) if (M.Id==Id && FMath::Abs(M.ScreenPercentage-Values.FindRef(TEXT("Graphics.ResolutionScale")).Number)<0.05) return Id;
        return TEXT("custom");
    }
    virtual FDreamSettingsResult QualityChanges(const FString& Quality,FIntPoint Size,FDreamSettingsValues& Out) const override
    {
        auto Result=IDreamSettingsUpscaler::QualityChanges(Quality,Size,Out);
        if (Result.IsOk()) Out.Add(QualityId,FDreamSettingValue::Id(Quality));
        return Result;
    }
};
IMPLEMENT_MODULE(FDreamSettingsXeSS,DreamSettingsXeSS)
#undef LOCTEXT_NAMESPACE
