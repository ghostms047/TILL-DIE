#include "TillDieGameState.h"
#include "TillDieWorldObjects.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"

ATDGameState::ATDGameState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ATDGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDGameState, Phase);
	DOREPLIFETIME(ATDGameState, PhaseTimeLeft);
	DOREPLIFETIME(ATDGameState, MissionConfig);
	DOREPLIFETIME(ATDGameState, EntityActor);
	DOREPLIFETIME(ATDGameState, EvidenceMask);
	DOREPLIFETIME(ATDGameState, Objectives);
	DOREPLIFETIME(ATDGameState, bHuntActive);
	DOREPLIFETIME(ATDGameState, bHuntWarning);
	DOREPLIFETIME(ATDGameState, HuntTimeLeft);
	DOREPLIFETIME(ATDGameState, bPowerOn);
	DOREPLIFETIME(ATDGameState, FavouriteRoomFunction);
	DOREPLIFETIME(ATDGameState, ElapsedSeconds);
	DOREPLIFETIME(ATDGameState, bHideEntityIdentity);
	DOREPLIFETIME(ATDGameState, SubtitleKey);
	DOREPLIFETIME(ATDGameState, SubtitleAge);
}

void ATDGameState::SetPhase(ETDMatchPhase NewPhase)
{
	Phase = NewPhase;
	OnRep_Phase();
}

void ATDGameState::OnRep_Phase()
{
	OnPhaseChanged.Broadcast(Phase);
}

void ATDGameState::ServerSetEntity(ATDEntity* InEntity)
{
	if (HasAuthority())
	{
		EntityActor = InEntity;
	}
}

bool ATDGameState::HasEvidence(ETDEvidence Evidence) const
{
	const int32 Index = static_cast<int32>(Evidence);
	if (Index <= 0 || Index >= static_cast<int32>(ETDEvidence::Count))
	{
		return false;
	}
	return (EvidenceMask & (1 << (Index - 1))) != 0;
}

int32 ATDGameState::GetEvidenceCount() const
{
	int32 Count = 0;
	for (int32 Index = 1; Index < static_cast<int32>(ETDEvidence::Count); ++Index)
	{
		if (HasEvidence(static_cast<ETDEvidence>(Index)))
		{
			++Count;
		}
	}
	return Count;
}

void ATDGameState::ServerAddEvidence(ETDEvidence Evidence)
{
	if (!HasAuthority())
	{
		return;
	}
	const int32 Index = static_cast<int32>(Evidence);
	if (Index <= 0 || Index >= static_cast<int32>(ETDEvidence::Count))
	{
		return;
	}

	const uint16 Bit = static_cast<uint16>(1 << (Index - 1));
	if ((EvidenceMask & Bit) != 0)
	{
		return;
	}

	EvidenceMask |= Bit;
	OnRep_Evidence();
}

void ATDGameState::OnRep_Evidence()
{
	OnEvidenceChanged.Broadcast(EvidenceMask);
}

void ATDGameState::ServerCompleteObjective(int32 Index)
{
	if (!HasAuthority() || !Objectives.IsValidIndex(Index) || Objectives[Index].bCompleted)
	{
		return;
	}
	Objectives[Index].bCompleted = true;
}

void ATDGameState::ServerShowSubtitle(FName Key)
{
	if (!HasAuthority())
	{
		return;
	}
	SubtitleKey = Key;
	SubtitleAge = 0.f;
}

void ATDGameState::ServerResetMission()
{
	if (!HasAuthority())
	{
		return;
	}

	EvidenceMask = 0;
	Objectives.Reset();
	bHuntActive = false;
	bHuntWarning = false;
	HuntTimeLeft = 0.f;
	ElapsedSeconds = 0.f;
	EntityActor = nullptr;
	SubtitleKey = NAME_None;
	SubtitleAge = 100.f;
	OnRep_Evidence();
}

void ATDGameState::SetHuntState(bool bActive, bool bWarning, float TimeLeft)
{
	if (!HasAuthority())
	{
		return;
	}
	bHuntActive = bActive;
	bHuntWarning = bWarning;
	HuntTimeLeft = FMath::Max(0.f, TimeLeft);
}

bool ATDGameState::IsLocationLitAt(FVector Location) const
{
	for (TActorIterator<ATDRoomLight> It(GetWorld()); It; ++It)
	{
		if (!It->IsEmitting())
		{
			continue;
		}
		if (FVector::DistSquared(It->GetActorLocation(), Location) < FMath::Square(720.f))
		{
			return true;
		}
	}
	return false;
}
