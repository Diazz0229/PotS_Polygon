#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "POTSSurvivalTypes.generated.h"

UENUM(BlueprintType)
enum class EPOTSSurvivalStat : uint8
{
    Health UMETA(DisplayName = "Health"),
    Hunger UMETA(DisplayName = "Hunger"),
    Thirst UMETA(DisplayName = "Thirst"),
    Sanity UMETA(DisplayName = "Sanity"),
    Overheat UMETA(DisplayName = "Overheat"),
    Freezing UMETA(DisplayName = "Freezing"),
    Vigor UMETA(DisplayName = "Vigor"),
    Toxins UMETA(DisplayName = "Toxins"),
    Radiation UMETA(DisplayName = "Radiation"),
    PainShock UMETA(DisplayName = "Pain shock")
};

UENUM(BlueprintType)
enum class EPOTSSurvivalRiskDirection : uint8
{
    LowerIsWorse UMETA(DisplayName = "Lower value is worse"),
    HigherIsWorse UMETA(DisplayName = "Higher value is worse")
};

UENUM(BlueprintType)
enum class EPOTSSurvivalSeverity : uint8
{
    Normal,
    Warning,
    Critical,
    Depleted
};

UENUM(BlueprintType)
enum class EPOTSSurvivalAction : uint8
{
    Sprint,
    Melee,
    Jump
};

UENUM(BlueprintType)
enum class EPOTSStackPolicy : uint8
{
    RefreshDuration,
    AddStackAndRefresh,
    IgnoreIfPresent,
    Replace
};

/** One stat row in DT_POTS_SurvivalStats. Rows are keyed by arbitrary names; Stat identifies the stat. */
USTRUCT(BlueprintType)
struct POTS_POLYGON_API FPOTSSurvivalStatDefinition : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    EPOTSSurvivalStat Stat = EPOTSSurvivalStat::Health;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    FText Unit;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival", meta = (ClampMin = "0"))
    float Minimum = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival", meta = (ClampMin = "0.001"))
    float Maximum = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    float DefaultValue = 100.0f;

    /** Passive change during one game-hour. Positive restores/increases, negative spends. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    float NaturalDeltaPerGameHour = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    EPOTSSurvivalRiskDirection RiskDirection = EPOTSSurvivalRiskDirection::LowerIsWorse;

    /** Normalized 0..1 boundary. Warning is crossed first, Critical second. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival", meta = (ClampMin = "0", ClampMax = "1"))
    float WarningThreshold = 0.30f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival", meta = (ClampMin = "0", ClampMax = "1"))
    float CriticalThreshold = 0.10f;

    /** Gives UI a presentation-only effect named Survival.<Stat>.<Severity>. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    bool bCreateThresholdEffects = true;
};

USTRUCT(BlueprintType)
struct POTS_POLYGON_API FPOTSSurvivalStatState
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    EPOTSSurvivalStat Stat = EPOTSSurvivalStat::Health;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    float CurrentValue = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    float LastAppliedDelta = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    FName LastChangeSource = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    EPOTSSurvivalSeverity Severity = EPOTSSurvivalSeverity::Normal;
};

USTRUCT(BlueprintType)
struct POTS_POLYGON_API FPOTSSurvivalStatModifier
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    EPOTSSurvivalStat Stat = EPOTSSurvivalStat::Health;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    float ImmediateDeltaPerStack = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    float DeltaPerGameHourPerStack = 0.0f;
};

/** One effect row in DT_POTS_SurvivalEffects. The DataTable row name is the stable EffectId. */
USTRUCT(BlueprintType)
struct POTS_POLYGON_API FPOTSSurvivalEffectDefinition : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    FText DisplayName;

    /** Zero or negative means the effect has no automatic expiry. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    float DefaultDurationSeconds = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival", meta = (ClampMin = "1"))
    int32 MaxStacks = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    EPOTSStackPolicy StackPolicy = EPOTSStackPolicy::RefreshDuration;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    TArray<FPOTSSurvivalStatModifier> Modifiers;
};

USTRUCT(BlueprintType)
struct POTS_POLYGON_API FPOTSActiveSurvivalEffect
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    FName EffectId = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    FName SourceId = NAME_None;

    /** Negative means persistent. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    float RemainingSeconds = -1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    int32 Stacks = 1;

    /** Threshold effects are generated for UI and do not modify any stat. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    bool bThresholdEffect = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival")
    EPOTSSurvivalSeverity ThresholdSeverity = EPOTSSurvivalSeverity::Normal;
};

USTRUCT(BlueprintType)
struct POTS_POLYGON_API FPOTSPredictedSurvivalDelta
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival|Prediction")
    FGuid RequestId;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival|Prediction")
    EPOTSSurvivalStat Stat = EPOTSSurvivalStat::Health;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival|Prediction")
    float Delta = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival|Prediction")
    FName SourceId = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "POTS|Survival|Prediction")
    bool bServerConfirmed = false;
};
