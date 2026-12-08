#include "Survival/POTSSurvivalComponent.h"

#include "Engine/DataTable.h"
#include "Net/UnrealNetwork.h"

namespace POTSSurvival
{
    static FPOTSSurvivalStatDefinition MakeDefinition(
        const EPOTSSurvivalStat Stat,
        const FText& Name,
        const float DefaultValue,
        const float NaturalDelta,
        const EPOTSSurvivalRiskDirection Direction,
        const float Warning,
        const float Critical)
    {
        FPOTSSurvivalStatDefinition Definition;
        Definition.Stat = Stat;
        Definition.DisplayName = Name;
        Definition.Unit = FText::FromString(TEXT("%"));
        Definition.Minimum = 0.0f;
        Definition.Maximum = 100.0f;
        Definition.DefaultValue = DefaultValue;
        Definition.NaturalDeltaPerGameHour = NaturalDelta;
        Definition.RiskDirection = Direction;
        Definition.WarningThreshold = Warning;
        Definition.CriticalThreshold = Critical;
        return Definition;
    }
}

UPOTSSurvivalComponent::UPOTSSurvivalComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.5f;
    SetIsReplicatedByDefault(true);
}

void UPOTSSurvivalComponent::BeginPlay()
{
    Super::BeginPlay();

    InitializeDefinitions();

    if (GetOwner() && GetOwner()->HasAuthority())
    {
        InitializeAuthoritativeState();
    }
}

void UPOTSSurvivalComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!GetOwner() || !GetOwner()->HasAuthority() || StatStates.IsEmpty())
    {
        return;
    }

    AdvanceEffects(DeltaTime);
    AdvanceNaturalAndEffectDeltas(DeltaTime);
}

void UPOTSSurvivalComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UPOTSSurvivalComponent, StatStates);
    DOREPLIFETIME(UPOTSSurvivalComponent, ActiveEffects);
}

void UPOTSSurvivalComponent::AddPredictedStatDelta(const FGuid& RequestId, const EPOTSSurvivalStat Stat, const float Delta, const FName SourceId)
{
    if (!RequestId.IsValid() || FMath::IsNearlyZero(Delta))
    {
        return;
    }

    if (PredictedDeltas.ContainsByPredicate([RequestId](const FPOTSPredictedSurvivalDelta& Candidate)
    {
        return Candidate.RequestId == RequestId;
    }))
    {
        return;
    }

    FPOTSPredictedSurvivalDelta& Prediction = PredictedDeltas.AddDefaulted_GetRef();
    Prediction.RequestId = RequestId;
    Prediction.Stat = Stat;
    Prediction.Delta = Delta;
    Prediction.SourceId = SourceId;
    OnSurvivalStateChanged.Broadcast(Stat);
}

void UPOTSSurvivalComponent::ResolvePredictedStatDelta(const FGuid& RequestId, const bool bAccepted)
{
    const int32 PredictionIndex = PredictedDeltas.IndexOfByPredicate([RequestId](const FPOTSPredictedSurvivalDelta& Candidate)
    {
        return Candidate.RequestId == RequestId;
    });

    if (PredictionIndex == INDEX_NONE)
    {
        return;
    }

    const EPOTSSurvivalStat Stat = PredictedDeltas[PredictionIndex].Stat;
    if (bAccepted)
    {
        PredictedDeltas[PredictionIndex].bServerConfirmed = true;
    }
    else
    {
        PredictedDeltas.RemoveAt(PredictionIndex);
    }

    OnSurvivalStateChanged.Broadcast(Stat);
}

bool UPOTSSurvivalComponent::AddStatDelta(const EPOTSSurvivalStat Stat, const float Delta, const FName SourceId)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !ApplyStatDeltaInternal(Stat, Delta, SourceId))
    {
        return false;
    }

    RebuildThresholdEffects();
    OnSurvivalStateChanged.Broadcast(Stat);
    return true;
}

bool UPOTSSurvivalComponent::SetStatValue(const EPOTSSurvivalStat Stat, const float NewValue, const FName SourceId)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    const FPOTSSurvivalStatState* State = FindState(Stat);
    return State && AddStatDelta(Stat, NewValue - State->CurrentValue, SourceId);
}

bool UPOTSSurvivalComponent::ApplyEffect(const FName EffectId, const FName SourceId, const int32 RequestedStacks, const float DurationOverrideSeconds)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || EffectId.IsNone() || RequestedStacks <= 0)
    {
        return false;
    }

    const FPOTSSurvivalEffectDefinition* Definition = FindEffectDefinition(EffectId);
    if (!Definition)
    {
        return false;
    }

    const float RequestedDuration = DurationOverrideSeconds >= 0.0f ? DurationOverrideSeconds : Definition->DefaultDurationSeconds;
    const float RemainingSeconds = RequestedDuration > 0.0f ? RequestedDuration : -1.0f;
    FPOTSActiveSurvivalEffect* Existing = ActiveEffects.FindByPredicate([EffectId, SourceId](const FPOTSActiveSurvivalEffect& Candidate)
    {
        return !Candidate.bThresholdEffect && Candidate.EffectId == EffectId && Candidate.SourceId == SourceId;
    });

    int32 NewlyAppliedStacks = 0;
    if (!Existing)
    {
        FPOTSActiveSurvivalEffect& NewEffect = ActiveEffects.AddDefaulted_GetRef();
        NewEffect.EffectId = EffectId;
        NewEffect.SourceId = SourceId;
        NewEffect.RemainingSeconds = RemainingSeconds;
        NewEffect.Stacks = FMath::Clamp(RequestedStacks, 1, FMath::Max(1, Definition->MaxStacks));
        NewlyAppliedStacks = NewEffect.Stacks;
    }
    else
    {
        switch (Definition->StackPolicy)
        {
        case EPOTSStackPolicy::IgnoreIfPresent:
            return true;

        case EPOTSStackPolicy::RefreshDuration:
            Existing->RemainingSeconds = RemainingSeconds;
            break;

        case EPOTSStackPolicy::AddStackAndRefresh:
        {
            const int32 PreviousStacks = Existing->Stacks;
            Existing->Stacks = FMath::Clamp(Existing->Stacks + RequestedStacks, 1, FMath::Max(1, Definition->MaxStacks));
            Existing->RemainingSeconds = RemainingSeconds;
            NewlyAppliedStacks = Existing->Stacks - PreviousStacks;
            break;
        }

        case EPOTSStackPolicy::Replace:
            Existing->Stacks = FMath::Clamp(RequestedStacks, 1, FMath::Max(1, Definition->MaxStacks));
            Existing->RemainingSeconds = RemainingSeconds;
            NewlyAppliedStacks = Existing->Stacks;
            break;
        }
    }

    bool bChangedAStat = false;
    for (const FPOTSSurvivalStatModifier& Modifier : Definition->Modifiers)
    {
        bChangedAStat |= ApplyStatDeltaInternal(Modifier.Stat, Modifier.ImmediateDeltaPerStack * NewlyAppliedStacks, EffectId);
    }

    RebuildThresholdEffects();
    OnSurvivalEffectsChanged.Broadcast();
    if (bChangedAStat)
    {
        BroadcastAllStateChanges();
    }
    return true;
}

bool UPOTSSurvivalComponent::RemoveEffect(const FName EffectId, const FName SourceId)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    const int32 Removed = ActiveEffects.RemoveAll([EffectId, SourceId](const FPOTSActiveSurvivalEffect& Candidate)
    {
        return !Candidate.bThresholdEffect && Candidate.EffectId == EffectId && Candidate.SourceId == SourceId;
    });

    if (Removed == 0)
    {
        return false;
    }

    OnSurvivalEffectsChanged.Broadcast();
    return true;
}

float UPOTSSurvivalComponent::GetStatValue(const EPOTSSurvivalStat Stat) const
{
    const FPOTSSurvivalStatState* State = FindState(Stat);
    return State ? State->CurrentValue : 0.0f;
}

float UPOTSSurvivalComponent::GetDisplayStatValue(const EPOTSSurvivalStat Stat) const
{
    const FPOTSSurvivalStatDefinition* Definition = FindDefinition(Stat);
    float Result = GetStatValue(Stat);

    for (const FPOTSPredictedSurvivalDelta& Prediction : PredictedDeltas)
    {
        if (Prediction.Stat == Stat && !Prediction.bServerConfirmed)
        {
            Result += Prediction.Delta;
        }
    }

    return Definition ? FMath::Clamp(Result, Definition->Minimum, Definition->Maximum) : Result;
}

float UPOTSSurvivalComponent::GetNormalizedStatValue(const EPOTSSurvivalStat Stat) const
{
    const FPOTSSurvivalStatDefinition* Definition = FindDefinition(Stat);
    if (!Definition || FMath::IsNearlyEqual(Definition->Maximum, Definition->Minimum))
    {
        return 0.0f;
    }

    return FMath::Clamp((GetStatValue(Stat) - Definition->Minimum) / (Definition->Maximum - Definition->Minimum), 0.0f, 1.0f);
}

bool UPOTSSurvivalComponent::GetStatState(const EPOTSSurvivalStat Stat, FPOTSSurvivalStatState& OutState) const
{
    const FPOTSSurvivalStatState* State = FindState(Stat);
    if (!State)
    {
        return false;
    }

    OutState = *State;
    return true;
}

void UPOTSSurvivalComponent::GetAllStatStates(TArray<FPOTSSurvivalStatState>& OutStates) const
{
    OutStates = StatStates;
}

void UPOTSSurvivalComponent::GetActiveEffects(TArray<FPOTSActiveSurvivalEffect>& OutEffects) const
{
    OutEffects = ActiveEffects;
}

bool UPOTSSurvivalComponent::HasActiveEffect(const FName EffectId) const
{
    return ActiveEffects.ContainsByPredicate([EffectId](const FPOTSActiveSurvivalEffect& Candidate)
    {
        return Candidate.EffectId == EffectId;
    });
}

bool UPOTSSurvivalComponent::IsVigorDepleted() const
{
    const FPOTSSurvivalStatState* Vigor = FindState(EPOTSSurvivalStat::Vigor);
    const FPOTSSurvivalStatDefinition* Definition = FindDefinition(EPOTSSurvivalStat::Vigor);
    return Vigor && Definition && Vigor->CurrentValue <= Definition->Minimum;
}

bool UPOTSSurvivalComponent::CanPerformSurvivalAction(const EPOTSSurvivalAction Action) const
{
    switch (Action)
    {
    case EPOTSSurvivalAction::Sprint:
    case EPOTSSurvivalAction::Melee:
    case EPOTSSurvivalAction::Jump:
        return !IsVigorDepleted();
    default:
        return true;
    }
}

void UPOTSSurvivalComponent::OnRep_StatStates()
{
    PredictedDeltas.RemoveAll([](const FPOTSPredictedSurvivalDelta& Prediction)
    {
        return Prediction.bServerConfirmed;
    });
    BroadcastAllStateChanges();
}

void UPOTSSurvivalComponent::OnRep_ActiveEffects()
{
    OnSurvivalEffectsChanged.Broadcast();
}

void UPOTSSurvivalComponent::InitializeDefinitions()
{
    StatDefinitions.Reset();
    AddFallbackDefinitions();

    if (!StatDefinitionsDataTable)
    {
        return;
    }

    TArray<FPOTSSurvivalStatDefinition*> Rows;
    StatDefinitionsDataTable->GetAllRows(TEXT("UPOTSSurvivalComponent::InitializeDefinitions"), Rows);
    for (const FPOTSSurvivalStatDefinition* Row : Rows)
    {
        if (Row)
        {
            StatDefinitions.Add(Row->Stat, *Row);
        }
    }
}

void UPOTSSurvivalComponent::InitializeAuthoritativeState()
{
    StatStates.Reset();
    ActiveEffects.Reset();

    for (const TPair<EPOTSSurvivalStat, FPOTSSurvivalStatDefinition>& Pair : StatDefinitions)
    {
        FPOTSSurvivalStatState& State = StatStates.AddDefaulted_GetRef();
        State.Stat = Pair.Key;
        State.CurrentValue = FMath::Clamp(Pair.Value.DefaultValue, Pair.Value.Minimum, Pair.Value.Maximum);
        State.LastAppliedDelta = 0.0f;
        State.LastChangeSource = TEXT("Survival.Initialization");
        UpdateSeverity(State);
    }

    RebuildThresholdEffects();
    BroadcastAllStateChanges();
    OnSurvivalEffectsChanged.Broadcast();
}

void UPOTSSurvivalComponent::AddFallbackDefinitions()
{
    using namespace POTSSurvival;

    StatDefinitions.Add(EPOTSSurvivalStat::Health, MakeDefinition(EPOTSSurvivalStat::Health, FText::FromString(TEXT("Health")), 100.0f, 5.0f, EPOTSSurvivalRiskDirection::LowerIsWorse, 0.30f, 0.10f));
    StatDefinitions.Add(EPOTSSurvivalStat::Hunger, MakeDefinition(EPOTSSurvivalStat::Hunger, FText::FromString(TEXT("Hunger")), 100.0f, -2.0f, EPOTSSurvivalRiskDirection::LowerIsWorse, 0.30f, 0.10f));
    StatDefinitions.Add(EPOTSSurvivalStat::Thirst, MakeDefinition(EPOTSSurvivalStat::Thirst, FText::FromString(TEXT("Thirst")), 100.0f, -2.1f, EPOTSSurvivalRiskDirection::LowerIsWorse, 0.30f, 0.10f));
    StatDefinitions.Add(EPOTSSurvivalStat::Sanity, MakeDefinition(EPOTSSurvivalStat::Sanity, FText::FromString(TEXT("Sanity")), 100.0f, 1.4f, EPOTSSurvivalRiskDirection::LowerIsWorse, 0.30f, 0.10f));
    StatDefinitions.Add(EPOTSSurvivalStat::Overheat, MakeDefinition(EPOTSSurvivalStat::Overheat, FText::FromString(TEXT("Overheat")), 0.0f, 0.0f, EPOTSSurvivalRiskDirection::HigherIsWorse, 0.30f, 0.70f));
    StatDefinitions.Add(EPOTSSurvivalStat::Freezing, MakeDefinition(EPOTSSurvivalStat::Freezing, FText::FromString(TEXT("Freezing")), 0.0f, 0.0f, EPOTSSurvivalRiskDirection::HigherIsWorse, 0.30f, 0.70f));
    StatDefinitions.Add(EPOTSSurvivalStat::Vigor, MakeDefinition(EPOTSSurvivalStat::Vigor, FText::FromString(TEXT("Vigor")), 100.0f, 50.0f, EPOTSSurvivalRiskDirection::LowerIsWorse, 0.30f, 0.10f));
    StatDefinitions.Add(EPOTSSurvivalStat::Toxins, MakeDefinition(EPOTSSurvivalStat::Toxins, FText::FromString(TEXT("Toxins")), 0.0f, -4.2f, EPOTSSurvivalRiskDirection::HigherIsWorse, 0.30f, 0.70f));
    StatDefinitions.Add(EPOTSSurvivalStat::Radiation, MakeDefinition(EPOTSSurvivalStat::Radiation, FText::FromString(TEXT("Radiation")), 0.0f, -0.5f, EPOTSSurvivalRiskDirection::HigherIsWorse, 0.30f, 0.70f));
    StatDefinitions.Add(EPOTSSurvivalStat::PainShock, MakeDefinition(EPOTSSurvivalStat::PainShock, FText::FromString(TEXT("Pain shock")), 0.0f, -16.7f, EPOTSSurvivalRiskDirection::HigherIsWorse, 0.30f, 0.70f));
}

FPOTSSurvivalStatState* UPOTSSurvivalComponent::FindMutableState(const EPOTSSurvivalStat Stat)
{
    return StatStates.FindByPredicate([Stat](const FPOTSSurvivalStatState& Candidate)
    {
        return Candidate.Stat == Stat;
    });
}

const FPOTSSurvivalStatState* UPOTSSurvivalComponent::FindState(const EPOTSSurvivalStat Stat) const
{
    return StatStates.FindByPredicate([Stat](const FPOTSSurvivalStatState& Candidate)
    {
        return Candidate.Stat == Stat;
    });
}

const FPOTSSurvivalStatDefinition* UPOTSSurvivalComponent::FindDefinition(const EPOTSSurvivalStat Stat) const
{
    return StatDefinitions.Find(Stat);
}

const FPOTSSurvivalEffectDefinition* UPOTSSurvivalComponent::FindEffectDefinition(const FName EffectId) const
{
    return EffectDefinitionsDataTable ? EffectDefinitionsDataTable->FindRow<FPOTSSurvivalEffectDefinition>(EffectId, TEXT("UPOTSSurvivalComponent::FindEffectDefinition")) : nullptr;
}

bool UPOTSSurvivalComponent::ApplyStatDeltaInternal(const EPOTSSurvivalStat Stat, const float Delta, const FName SourceId)
{
    if (FMath::IsNearlyZero(Delta))
    {
        return false;
    }

    FPOTSSurvivalStatState* State = FindMutableState(Stat);
    const FPOTSSurvivalStatDefinition* Definition = FindDefinition(Stat);
    if (!State || !Definition)
    {
        return false;
    }

    const float PreviousValue = State->CurrentValue;
    State->CurrentValue = FMath::Clamp(PreviousValue + Delta, Definition->Minimum, Definition->Maximum);
    State->LastAppliedDelta = State->CurrentValue - PreviousValue;
    State->LastChangeSource = SourceId;
    UpdateSeverity(*State);

    if (Stat == EPOTSSurvivalStat::Health)
    {
        if (State->CurrentValue <= Definition->Minimum)
        {
            if (!bHealthDepletedLatched)
            {
                bHealthDepletedLatched = true;
                OnHealthDepleted.Broadcast();
            }
        }
        else
        {
            bHealthDepletedLatched = false;
        }
    }

    return !FMath::IsNearlyZero(State->LastAppliedDelta);
}

void UPOTSSurvivalComponent::AdvanceNaturalAndEffectDeltas(const float DeltaTime)
{
    const float HourFraction = DeltaTime / FMath::Max(1.0f, GameHourDurationSeconds);
    bool bAnyStatChanged = false;

    for (const TPair<EPOTSSurvivalStat, FPOTSSurvivalStatDefinition>& Pair : StatDefinitions)
    {
        bAnyStatChanged |= ApplyStatDeltaInternal(Pair.Key, Pair.Value.NaturalDeltaPerGameHour * HourFraction, TEXT("Survival.Natural"));
    }

    for (const FPOTSActiveSurvivalEffect& Effect : ActiveEffects)
    {
        if (Effect.bThresholdEffect)
        {
            continue;
        }

        const FPOTSSurvivalEffectDefinition* Definition = FindEffectDefinition(Effect.EffectId);
        if (!Definition)
        {
            continue;
        }

        for (const FPOTSSurvivalStatModifier& Modifier : Definition->Modifiers)
        {
            const float Delta = Modifier.DeltaPerGameHourPerStack * Effect.Stacks * HourFraction;
            bAnyStatChanged |= ApplyStatDeltaInternal(Modifier.Stat, Delta, Effect.EffectId);
        }
    }

    if (bAnyStatChanged)
    {
        RebuildThresholdEffects();
        BroadcastAllStateChanges();
    }
}

void UPOTSSurvivalComponent::AdvanceEffects(const float DeltaTime)
{
    bool bEffectsChanged = false;
    for (int32 Index = ActiveEffects.Num() - 1; Index >= 0; --Index)
    {
        FPOTSActiveSurvivalEffect& Effect = ActiveEffects[Index];
        if (Effect.bThresholdEffect || Effect.RemainingSeconds < 0.0f)
        {
            continue;
        }

        Effect.RemainingSeconds -= DeltaTime;
        if (Effect.RemainingSeconds <= 0.0f)
        {
            ActiveEffects.RemoveAt(Index);
            bEffectsChanged = true;
        }
    }

    if (bEffectsChanged)
    {
        OnSurvivalEffectsChanged.Broadcast();
    }
}

void UPOTSSurvivalComponent::UpdateSeverity(FPOTSSurvivalStatState& State)
{
    const FPOTSSurvivalStatDefinition* Definition = FindDefinition(State.Stat);
    if (!Definition || FMath::IsNearlyEqual(Definition->Maximum, Definition->Minimum))
    {
        State.Severity = EPOTSSurvivalSeverity::Normal;
        return;
    }

    const float Normalized = FMath::Clamp((State.CurrentValue - Definition->Minimum) / (Definition->Maximum - Definition->Minimum), 0.0f, 1.0f);
    if (Definition->RiskDirection == EPOTSSurvivalRiskDirection::LowerIsWorse)
    {
        State.Severity = Normalized <= 0.0f ? EPOTSSurvivalSeverity::Depleted
            : Normalized <= Definition->CriticalThreshold ? EPOTSSurvivalSeverity::Critical
            : Normalized <= Definition->WarningThreshold ? EPOTSSurvivalSeverity::Warning
            : EPOTSSurvivalSeverity::Normal;
    }
    else
    {
        State.Severity = Normalized >= 1.0f ? EPOTSSurvivalSeverity::Depleted
            : Normalized >= Definition->CriticalThreshold ? EPOTSSurvivalSeverity::Critical
            : Normalized >= Definition->WarningThreshold ? EPOTSSurvivalSeverity::Warning
            : EPOTSSurvivalSeverity::Normal;
    }
}

void UPOTSSurvivalComponent::RebuildThresholdEffects()
{
    const int32 RemovedThresholds = ActiveEffects.RemoveAll([](const FPOTSActiveSurvivalEffect& Effect)
    {
        return Effect.bThresholdEffect;
    });

    int32 AddedThresholds = 0;
    for (const FPOTSSurvivalStatState& State : StatStates)
    {
        const FPOTSSurvivalStatDefinition* Definition = FindDefinition(State.Stat);
        if (!Definition || !Definition->bCreateThresholdEffects || State.Severity == EPOTSSurvivalSeverity::Normal)
        {
            continue;
        }

        FPOTSActiveSurvivalEffect& Threshold = ActiveEffects.AddDefaulted_GetRef();
        Threshold.EffectId = FName(*FString::Printf(TEXT("Survival.%s.%s"),
            *StaticEnum<EPOTSSurvivalStat>()->GetNameStringByValue(static_cast<int64>(State.Stat)),
            *StaticEnum<EPOTSSurvivalSeverity>()->GetNameStringByValue(static_cast<int64>(State.Severity))));
        Threshold.SourceId = TEXT("Survival.Threshold");
        Threshold.RemainingSeconds = -1.0f;
        Threshold.Stacks = 1;
        Threshold.bThresholdEffect = true;
        Threshold.ThresholdSeverity = State.Severity;
        ++AddedThresholds;
    }

    if (RemovedThresholds > 0 || AddedThresholds > 0)
    {
        OnSurvivalEffectsChanged.Broadcast();
    }
}

void UPOTSSurvivalComponent::BroadcastAllStateChanges() const
{
    for (const FPOTSSurvivalStatState& State : StatStates)
    {
        OnSurvivalStateChanged.Broadcast(State.Stat);
    }
}
