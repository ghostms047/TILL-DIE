#include "TillDiePlayerState.h"
#include "TillDie.h"
#include "TillDieRegistry.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/GameStateBase.h"

ATDPlayerState::ATDPlayerState()
{
	Loadout.Reserve(FTDLibrary::LoadoutSlots);
}

void ATDPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDPlayerState, bReady);
	DOREPLIFETIME(ATDPlayerState, Loadout);
	DOREPLIFETIME(ATDPlayerState, Status);
	DOREPLIFETIME(ATDPlayerState, MissionMoney);
	DOREPLIFETIME(ATDPlayerState, bIsHost);
}

void ATDPlayerState::ServerSetReady_Implementation(bool bNewReady)
{
	bReady = bNewReady;
}

void ATDPlayerState::ServerSetLoadout_Implementation(const TArray<ETDEquipment>& NewLoadout)
{
	// Server-side validation: only owned, distinct, purchasable items.
	TArray<ETDEquipment> Sanitized;
	for (ETDEquipment Item : NewLoadout)
	{
		const FTDEquipmentInfo* Info = FTDLibrary::FindEquipment(Item);
		if (Info && Item != ETDEquipment::None && !Sanitized.Contains(Item) && Sanitized.Num() < FTDLibrary::LoadoutSlots)
		{
			Sanitized.Add(Item);
		}
	}
	if (Sanitized.Num() == 0)
	{
		Sanitized.Add(ETDEquipment::Flashlight);
	}
	Loadout = Sanitized;
}

void ATDPlayerState::ServerSetName_Implementation(const FString& NewName)
{
	SetPlayerName(NewName.Left(24));
}

void ATDPlayerState::SetStatus(ETDPlayerStatus NewStatus)
{
	if (HasAuthority())
	{
		Status = NewStatus;
		OnRep_Status();
	}
}

void ATDPlayerState::AddMissionMoney(int32 Amount)
{
	if (HasAuthority())
	{
		MissionMoney += Amount;
	}
}

void ATDPlayerState::SetMissionMoney(int32 Amount)
{
	if (HasAuthority())
	{
		MissionMoney = Amount;
	}
}

bool ATDPlayerState::IsHostPlayer() const
{
	return bIsHost;
}

void ATDPlayerState::OnRep_Ready() {}
void ATDPlayerState::OnRep_Status() {}

void ATDPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);
	if (ATDPlayerState* Other = Cast<ATDPlayerState>(PlayerState))
	{
		Other->bReady = bReady;
		Other->Loadout = Loadout;
		Other->Status = Status;
		Other->MissionMoney = MissionMoney;
	}
}
