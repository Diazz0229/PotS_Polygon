#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Survival/POTSSurvivalTypes.h"
#include "POTSSurvivalComponent.generated.h"

class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPOTSSurvivalStateChanged, EPOTSSurvivalStat, Stat);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPOTSSurvivalEffectsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPOTSHealthDepleted);

/**
 * Replicated P0 survival state. The server owns authoritative values; local predicted deltas only
 * affect the owning player's displayed value until the caller resolves the corresponding request.
 */
UCLASS(ClassGroup = (POTS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class POTS_POLYGON_API UPOTSSurvivalComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPOTSSurvivalComponent();

    /** Real seconds in one design game-hour. P0 source table: 600 seconds. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "POTS|Survival", meta = (ClampMin = "1.0"))
    float GameHourDurationSeconds = 600.0f;

    /** Optional. When empty, code uses the P0 defaults transcribed from the current balance table. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival|Data")
    TObjectPtr<UDataTable> StatDefinitionsDataTable;

    /** Optional effect data. The component itself works without rows. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POTS|Survival|Data")
    TObjectPtr<UDataTable> EffectDefinitionsDataTable;

    /** Current canonical state. Replicated to every client so teammates may inspect statuses. */
    UPROPERTY(ReplicatedUsing = OnRep_StatStates, BlueprintReadOnly, Category = "POTS|Survival")
    TArray<FPOTSSurvivalStatState> StatStates;

    UPROPERTY(ReplicatedUsing = OnRep_ActiveEffects, BlueprintReadOnly, Category = "POTS|Survival")
    TArray<FPOTSActiveSurvivalEffect> ActiveEffects;

    /** Owning client presentation offsets. Never replicated or trusted by the server. */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "POTS|Survival|Prediction")
    TArray<FPOTSPredictedSurvivalDelta> PredictedDeltas;

    UPROPERTY(BlueprintAssignable, Category = "POTS|Survival")
    FPOTSSurvivalStateChanged OnSurvivalStateChanged;

    UPROPERTY(BlueprintAssignable, Category = "POTS|Survival")
    FPOTSSurvivalEffectsChanged OnSurvivalEffectsChanged;

    /** Server-side death flow listens here. Fired once on transition to zero Health. */
    UPROPERTY(BlueprintAssignable, Category = "POTS|Survival")
    FPOTSHealthDepleted OnHealthDepleted;

    /** Adds immediate client-only feedback. Send the matching validated action to the server separately. */
    UFUNCTION(BlueprintCallable, Category = "POTS|Survival|Prediction")
    void AddPredictedStatDelta(const FGuid& RequestId, EPOTSSurvivalStat Stat, float Delta, FName SourceId);

    /** Call from the requesting client's response path. Accepted predictions are removed on the next stat replication. */
    UFUNCTION(BlueprintCallable, Category = "POTS|Survival|Prediction")
    void ResolvePredictedStatDelta(const FGuid& RequestId, bool bAccepted);

    /** Server-only canonical value update. P0 policy: gameplay validity was checked by the requesting client. */
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "POTS|Survival")
    bool AddStatDelta(EPOTSSurvivalStat Stat, float Delta, FName SourceId);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "POTS|Survival")
    bool SetStatValue(EPOTSSurvivalStat Stat, float NewValue, FName SourceId);

    /** Applies an effect row by id. Explicit duration below zero uses its DataTable default. */
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "POTS|Survival|Effects")
    bool ApplyEffect(FName EffectId, FName SourceId, int32 RequestedStacks = 1, float DurationOverrideSeconds = -1.0f);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "POTS|Survival|Effects")
    bool RemoveEffect(FName EffectId, FName SourceId);

    UFUNCTION(BlueprintPure, Category = "POTS|Survival")
    float GetStatValue(EPOTSSurvivalStat Stat) const;

    UFUNCTION(BlueprintPure, Category = "POTS|Survival|Prediction")
    float GetDisplayStatValue(EPOTSSurvivalStat Stat) const;

    UFUNCTION(BlueprintPure, Category = "POTS|Survival")
    float GetNormalizedStatValue(EPOTSSurvivalStat Stat) const;

    UFUNCTION(BlueprintPure, Category = "POTS|Survival")
    bool GetStatState(EPOTSSurvivalStat Stat, FPOTSSurvivalStatState& OutState) const;

    UFUNCTION(BlueprintPure, Category = "POTS|Survival")
    void GetAllStatStates(TArray<FPOTSSurvivalStatState>& OutStates) const;

    UFUNCTION(BlueprintPure, Category = "POTS|Survival|Effects")
    void GetActiveEffects(TArray<FPOTSActiveSurvivalEffect>& OutEffects) const;

    UFUNCTION(BlueprintPure, Category = "POTS|Survival|Effects")
    bool HasActiveEffect(FName EffectId) const;

    UFUNCTION(BlueprintPure, Category = "POTS|Survival|Actions")
    bool IsVigorDepleted() const;

    /** P0 has one mechanical fatigue gate: zero Vigor blocks sprint, melee, and jumping. */
    UFUNCTION(BlueprintPure, Category = "POTS|Survival|Actions")
    bool CanPerformSurvivalAction(EPOTSSurvivalAction Action) const;

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    TMap<EPOTSSurvivalStat, FPOTSSurvivalStatDefinition> StatDefinitions;
    bool bHealthDepletedLatched = false;

    UFUNCTION()
    void OnRep_StatStates();

    UFUNCTION()
    void OnRep_ActiveEffects();

    void InitializeDefinitions();
    void InitializeAuthoritativeState();
    void AddFallbackDefinitions();
    FPOTSSurvivalStatState* FindMutableState(EPOTSSurvivalStat Stat);
    const FPOTSSurvivalStatState* FindState(EPOTSSurvivalStat Stat) const;
    const FPOTSSurvivalStatDefinition* FindDefinition(EPOTSSurvivalStat Stat) const;
    const FPOTSSurvivalEffectDefinition* FindEffectDefinition(FName EffectId) const;
    bool ApplyStatDeltaInternal(EPOTSSurvivalStat Stat, float Delta, FName SourceId);
    void AdvanceNaturalAndEffectDeltas(float DeltaTime);
    void AdvanceEffects(float DeltaTime);
    void UpdateSeverity(FPOTSSurvivalStatState& State);
    void RebuildThresholdEffects();
    void BroadcastAllStateChanges() const;
};
