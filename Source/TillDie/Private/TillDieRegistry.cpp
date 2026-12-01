#include "TillDieRegistry.h"
#include "TillDieStrings.h"

#define TD_ENTITY_KEY(Name) FText::FromString(TEXT(Name))

namespace
{
	static TArray<FTDEntityDefinition> BuildEntities()
	{
		TArray<FTDEntityDefinition> Out;

		auto Make = [&Out](
			FName Id, const TCHAR* Name, const TCHAR* Lore,
			ETDEvidence A, ETDEvidence B, ETDEvidence C,
			ETDEntityTrait Trait, float Speed, float Aggression, float HuntSanity,
			const TCHAR* RoomFunction, FLinearColor Colour, const TCHAR* AudioProfile,
			const TCHAR* Behaviour, const TCHAR* Weakness)
		{
			FTDEntityDefinition Def;
			Def.Id = Id;
			Def.DisplayName = TD_ENTITY_KEY(Name);
			Def.Lore = TD_ENTITY_KEY(Lore);
			Def.Evidence = { A, B, C };
			Def.Trait = Trait;
			Def.BaseSpeed = Speed;
			Def.Aggression = Aggression;
			Def.HuntSanityThreshold = HuntSanity;
			Def.FavouriteRoomFunction = FName(RoomFunction);
			Def.AuraColour = Colour;
			Def.AudioProfile = FName(AudioProfile);
			Def.SignatureBehaviour = TD_ENTITY_KEY(Behaviour);
			Def.Weakness = TD_ENTITY_KEY(Weakness);
			Out.Add(Def);
		};

		Make(TEXT("warden_of_ash"), TEXT("Warden of Ash"),
			TEXT("The building's last caretaker never left. He still walks his rounds, and he resents being inspected."),
			ETDEvidence::Electromagnetic, ETDEvidence::Distortion, ETDEvidence::Apparition,
			ETDEntityTrait::Technophile, 118.f, 0.62f, 48.f, TEXT("Basement"),
			FLinearColor(1.f, 0.62f, 0.22f, 1.f), TEXT("AshWarden"),
			TEXT("Drains power from whatever device you carry, then manifests behind the interference."),
			TEXT("Kill the lights it feeds on: a dark room blinds it too."));

		Make(TEXT("hollow_bride"), TEXT("The Hollow Bride"),
			TEXT("A wedding that never happened. She keeps the bedroom exactly as it was, and punishes anyone who moves it."),
			ETDEvidence::Freezing, ETDEvidence::SpectralWriting, ETDEvidence::Apparition,
			ETDEntityTrait::Territorial, 108.f, 0.55f, 40.f, TEXT("Bedroom"),
			FLinearColor(0.85f, 0.9f, 1.f, 1.f), TEXT("HollowBride"),
			TEXT("Her room drops below zero and she will not follow you far from it."),
			TEXT("Lure her out, then work the opposite wing. She never chases past the stairs."));

		Make(TEXT("saltbound_child"), TEXT("Saltbound Child"),
			TEXT("A ring of salt on the cellar floor, and a small handprint on every wall at waist height."),
			ETDEvidence::UVResidue, ETDEvidence::MotionAnomaly, ETDEvidence::VoiceResponse,
			ETDEntityTrait::Wanderer, 138.f, 0.45f, 35.f, TEXT("Cellar"),
			FLinearColor(0.55f, 0.95f, 0.7f, 1.f), TEXT("SaltChild"),
			TEXT("Roams constantly and answers in a child's voice from the next room."),
			TEXT("It cannot cross a threshold that is closed. Shut doors behind you."));

		Make(TEXT("quiet_tenant"), TEXT("The Quiet Tenant"),
			TEXT("Apartment 3B has been vacant for nine years. The neighbours still complain about the footsteps."),
			ETDEvidence::Distortion, ETDEvidence::Disturbance, ETDEvidence::VoiceResponse,
			ETDEntityTrait::Deceiver, 112.f, 0.5f, 42.f, TEXT("Apartment"),
			FLinearColor(0.65f, 0.55f, 0.95f, 1.f), TEXT("QuietTenant"),
			TEXT("Imitates teammate voices and equipment alerts to pull players apart."),
			TEXT("Trust your eyes, not the radio. Confirm a voice visually before following it."));

		Make(TEXT("lampkeeper"), TEXT("The Lampkeeper"),
			TEXT("Every bulb in the building was replaced the week it died. None of them were ever paid for."),
			ETDEvidence::Electromagnetic, ETDEvidence::Disturbance, ETDEvidence::MotionAnomaly,
			ETDEntityTrait::Technophile, 122.f, 0.58f, 46.f, TEXT("Hallway"),
			FLinearColor(1.f, 0.9f, 0.45f, 1.f), TEXT("Lampkeeper"),
			TEXT("Hunts in light, retreats in darkness, and flickers every lamp it passes."),
			TEXT("Kill the breaker and it loses track of you within seconds."));

		Make(TEXT("the_murmur"), TEXT("The Murmur"),
			TEXT("Not one voice. A conversation between people who were never in the same room."),
			ETDEvidence::VoiceResponse, ETDEvidence::SpectralWriting, ETDEvidence::Disturbance,
			ETDEntityTrait::Mirror, 104.f, 0.4f, 33.f, TEXT("Chapel"),
			FLinearColor(0.7f, 0.85f, 0.85f, 1.f), TEXT("Murmur"),
			TEXT("Repeats the last sentence a player spoke, then answers it a second later."),
			TEXT("Speak rarely. Every word you say teaches it where you are."));

		Make(TEXT("pale_weaver"), TEXT("Pale Weaver"),
			TEXT("Silk across the windows, though no spider has lived here in decades."),
			ETDEvidence::UVResidue, ETDEvidence::Apparition, ETDEvidence::Freezing,
			ETDEntityTrait::Darkness, 96.f, 0.5f, 38.f, TEXT("Attic"),
			FLinearColor(0.92f, 0.92f, 0.86f, 1.f), TEXT("PaleWeaver"),
			TEXT("Only manifests in unlit rooms and drags the temperature down with it."),
			TEXT("It cannot manifest under direct flashlight beam. Sweep, do not stare."));

		Make(TEXT("the_still_man"), TEXT("The Still Man"),
			TEXT("He is always in the corner of the photograph. He is never in the room when you take it."),
			ETDEvidence::MotionAnomaly, ETDEvidence::Distortion, ETDEvidence::Freezing,
			ETDEntityTrait::Isolator, 132.f, 0.68f, 44.f, TEXT("Office"),
			FLinearColor(0.5f, 0.55f, 0.6f, 1.f), TEXT("StillMan"),
			TEXT("Ignores groups entirely and moves only toward players who are alone."),
			TEXT("Stay paired. Two players in a room make it passive."));

		Make(TEXT("cinder_sister"), TEXT("Cinder Sister"),
			TEXT("The fire report lists four rooms and no survivors. She disagrees with the report."),
			ETDEvidence::UVResidue, ETDEvidence::Disturbance, ETDEvidence::Electromagnetic,
			ETDEntityTrait::Aggressor, 145.f, 0.8f, 30.f, TEXT("Kitchen"),
			FLinearColor(1.f, 0.4f, 0.2f, 1.f), TEXT("CinderSister"),
			TEXT("Escalates fast, attacks early and throws anything not bolted down."),
			TEXT("Her hunts are short. Outlast the first thirty seconds and she cools."));

		Make(TEXT("the_long_guest"), TEXT("The Long Guest"),
			TEXT("Checked in for one night. The register has no checkout line."),
			ETDEvidence::SpectralWriting, ETDEvidence::MotionAnomaly, ETDEvidence::Distortion,
			ETDEntityTrait::Witness, 114.f, 0.42f, 36.f, TEXT("Lounge"),
			FLinearColor(0.75f, 0.7f, 0.5f, 1.f), TEXT("LongGuest"),
			TEXT("Follows at a fixed distance and never closes in unless observed directly."),
			TEXT("Break line of sight and it forgets you were ever there."));

		Make(TEXT("hollow_choir"), TEXT("Hollow Choir"),
			TEXT("Services were held at 3 a.m. for a congregation that was never recorded."),
			ETDEvidence::VoiceResponse, ETDEvidence::Apparition, ETDEvidence::Electromagnetic,
			ETDEntityTrait::Lurker, 126.f, 0.6f, 47.f, TEXT("Chapel"),
			FLinearColor(0.55f, 0.6f, 1.f, 1.f), TEXT("HollowChoir"),
			TEXT("Waits in the room players avoid, then follows the last one to leave."),
			TEXT("Every room must be checked. The one you skip is where it lives."));

		Make(TEXT("understory"), TEXT("The Understory"),
			TEXT("The building sank two feet in 1988. Something underneath took the space."),
			ETDEvidence::Freezing, ETDEvidence::UVResidue, ETDEvidence::VoiceResponse,
			ETDEntityTrait::Territorial, 120.f, 0.52f, 39.f, TEXT("Basement"),
			FLinearColor(0.45f, 0.8f, 0.55f, 1.f), TEXT("Understory"),
			TEXT("Beneath the floor, moving under your feet, louder the longer you stay still."),
			TEXT("Keep moving. It cannot track a player who never stops walking."));

		return Out;
	}

	static TArray<FTDEquipmentInfo> BuildEquipment()
	{
		TArray<FTDEquipmentInfo> Out;
		auto Add = [&Out](ETDEquipment Id, const TCHAR* NameKey, const TCHAR* DescKey, ETDEvidence Ev, int32 Price, bool bSupport, bool bPlaceable, int32 MaxTier)
		{
			FTDEquipmentInfo Info;
			Info.Id = Id;
			Info.NameKey = NameKey;
			Info.DescriptionKey = DescKey;
			Info.Evidence = Ev;
			Info.BasePrice = Price;
			Info.bSupportOnly = bSupport;
			Info.bPlaceable = bPlaceable;
			Info.MaxTier = MaxTier;
			Out.Add(Info);
		};

		Add(ETDEquipment::EMFReader, TEXT("EQ_EMF"), TEXT("Reads electromagnetic spikes. Level 5 means it is standing next to you."), ETDEvidence::Electromagnetic, 45, false, false, 3);
		Add(ETDEquipment::Thermometer, TEXT("EQ_THERMOMETER"), TEXT("Room temperature in real time. Anything under 3°C is evidence."), ETDEvidence::Freezing, 30, false, false, 3);
		Add(ETDEquipment::UVLight, TEXT("EQ_UV"), TEXT("Reveals residue left by hands, feet and symbols."), ETDEvidence::UVResidue, 55, false, false, 2);
		Add(ETDEquipment::SpiritBox, TEXT("EQ_SPIRITBOX"), TEXT("Sweeps radio bands and asks for a reply. Some entities answer."), ETDEvidence::VoiceResponse, 90, false, false, 3);
		Add(ETDEquipment::WritingBook, TEXT("EQ_BOOK"), TEXT("Place it and leave the room. Something may write in it."), ETDEvidence::SpectralWriting, 40, false, true, 2);
		Add(ETDEquipment::PhotoCamera, TEXT("EQ_PHOTO"), TEXT("Photographs evidence and manifestations. Flash disturbs the entity."), ETDEvidence::Apparition, 60, false, false, 3);
		Add(ETDEquipment::VideoCamera, TEXT("EQ_VIDEO"), TEXT("Placed camera with night vision and remote monitoring."), ETDEvidence::Apparition, 110, true, true, 3);
		Add(ETDEquipment::MotionSensor, TEXT("EQ_MOTION"), TEXT("Placed sensor. Alerts the team when something moves."), ETDEvidence::MotionAnomaly, 65, true, true, 2);
		Add(ETDEquipment::SoundSensor, TEXT("EQ_SOUND"), TEXT("Placed microphone. Detects knocks, whispers and movement."), ETDEvidence::Disturbance, 50, true, true, 3);
		Add(ETDEquipment::Flashlight, TEXT("EQ_FLASHLIGHT"), TEXT("Standard beam. Battery conscious."), ETDEvidence::None, 20, true, false, 3);
		Add(ETDEquipment::StrongFlashlight, TEXT("EQ_STRONG_FLASHLIGHT"), TEXT("Longer throw, wider beam, faster drain. Certain entities avoid it."), ETDEvidence::None, 85, true, false, 3);
		Add(ETDEquipment::Tripod, TEXT("EQ_TRIPOD"), TEXT("Mounts cameras and sensors. Placements no longer sit on the floor."), ETDEvidence::None, 35, true, true, 2);
		Add(ETDEquipment::WardCharm, TEXT("EQ_WARD"), TEXT("Burns cold when the entity is near and can seal one room for a short time."), ETDEvidence::None, 150, true, true, 2);

		return Out;
	}
}

const TArray<FTDEntityDefinition>& FTDLibrary::Entities()
{
	static const TArray<FTDEntityDefinition> Data = BuildEntities();
	return Data;
}

const FTDEntityDefinition* FTDLibrary::FindEntity(FName Id)
{
	return Entities().FindByPredicate([Id](const FTDEntityDefinition& Def) { return Def.Id == Id; });
}

TArray<FName> FTDLibrary::FilterEntities(const TMap<uint8, ETDEvidenceMark>& Marks, int32 MinimumConfirmed)
{
	TArray<FName> Out;
	for (const FTDEntityDefinition& Def : Entities())
	{
		int32 ConfirmedMatches = 0;
		bool bCompatible = true;

		for (int32 Index = 1; Index < static_cast<int32>(ETDEvidence::Count); ++Index)
		{
			const ETDEvidenceMark Mark = Marks.Contains(Index) ? Marks[Index] : ETDEvidenceMark::Unknown;
			const bool bHasEvidence = Def.Evidence.Contains(static_cast<ETDEvidence>(Index));

			if (Mark == ETDEvidenceMark::Confirmed && !bHasEvidence) { bCompatible = false; break; }
			if (Mark == ETDEvidenceMark::RuledOut && bHasEvidence) { bCompatible = false; break; }
			if (Mark == ETDEvidenceMark::Possible && !bHasEvidence) { bCompatible = false; break; }
			if (bHasEvidence && Mark == ETDEvidenceMark::Confirmed) { ++ConfirmedMatches; }
		}

		if (bCompatible && ConfirmedMatches >= MinimumConfirmed)
		{
			Out.Add(Def.Id);
		}
	}
	return Out;
}

const TArray<FTDEquipmentInfo>& FTDLibrary::Equipment()
{
	static const TArray<FTDEquipmentInfo> Data = BuildEquipment();
	return Data;
}

const FTDEquipmentInfo* FTDLibrary::FindEquipment(ETDEquipment Id)
{
	return Equipment().FindByPredicate([Id](const FTDEquipmentInfo& Info) { return Info.Id == Id; });
}

FString FTDLibrary::EquipmentName(ETDEquipment Id)
{
	if (const FTDEquipmentInfo* Info = FindEquipment(Id))
	{
		return FTDStrings::GetRaw(Info->NameKey);
	}
	return FString();
}

FString FTDLibrary::EquipmentDescription(ETDEquipment Id)
{
	if (const FTDEquipmentInfo* Info = FindEquipment(Id))
	{
		return FTDStrings::GetRaw(Info->DescriptionKey);
	}
	return FString();
}

int32 FTDLibrary::UpgradePrice(ETDEquipment Id, int32 TargetTier)
{
	const FTDEquipmentInfo* Info = FindEquipment(Id);
	if (!Info || TargetTier < 2 || TargetTier > Info->MaxTier)
	{
		return 0;
	}
	const float Multiplier = TargetTier == 2 ? 1.6f : 3.2f;
	return FMath::RoundToInt(Info->BasePrice * Multiplier);
}

FString FTDLibrary::EvidenceName(ETDEvidence Evidence)
{
	switch (Evidence)
	{
	case ETDEvidence::Electromagnetic: return FTDStrings::GetRaw(TEXT("EV_ELECTROMAGNETIC"));
	case ETDEvidence::Freezing: return FTDStrings::GetRaw(TEXT("EV_FREEZING"));
	case ETDEvidence::SpectralWriting: return FTDStrings::GetRaw(TEXT("EV_WRITING"));
	case ETDEvidence::UVResidue: return FTDStrings::GetRaw(TEXT("EV_UV"));
	case ETDEvidence::Apparition: return FTDStrings::GetRaw(TEXT("EV_APPARITION"));
	case ETDEvidence::VoiceResponse: return FTDStrings::GetRaw(TEXT("EV_VOICE"));
	case ETDEvidence::MotionAnomaly: return FTDStrings::GetRaw(TEXT("EV_MOTION"));
	case ETDEvidence::Distortion: return FTDStrings::GetRaw(TEXT("EV_DISTORTION"));
	case ETDEvidence::Disturbance: return FTDStrings::GetRaw(TEXT("EV_DISTURBANCE"));
	default: return FString();
	}
}

FString FTDLibrary::EvidenceDescription(ETDEvidence Evidence)
{
	switch (Evidence)
	{
	case ETDEvidence::Electromagnetic: return TEXT("A field strong enough to bend a needle. The EMF reader spikes near it.");
	case ETDEvidence::Freezing: return TEXT("Air cold enough to fog breath. Thermometer under 3°C in the entity's room.");
	case ETDEvidence::SpectralWriting: return TEXT("Writing appears in a closed notebook left alone in a haunted room.");
	case ETDEvidence::UVResidue: return TEXT("Handprints, footprints or sigils visible only under UV light.");
	case ETDEvidence::Apparition: return TEXT("A visible manifestation. Photograph it before it fades.");
	case ETDEvidence::VoiceResponse: return TEXT("A direct answer through the Echo Box, not radio bleed.");
	case ETDEvidence::MotionAnomaly: return TEXT("A placed motion sensor trips with nobody in the room.");
	case ETDEvidence::Distortion: return TEXT("Electronics fail, cameras tear and audio degrades around it.");
	case ETDEvidence::Disturbance: return TEXT("Objects move on their own. Thrown, knocked over or dragged.");
	default: return FString();
	}
}

FLinearColor FTDLibrary::EvidenceColour(ETDEvidence Evidence)
{
	switch (Evidence)
	{
	case ETDEvidence::Electromagnetic: return FLinearColor(0.95f, 0.65f, 0.2f, 1.f);
	case ETDEvidence::Freezing: return FLinearColor(0.55f, 0.85f, 1.f, 1.f);
	case ETDEvidence::SpectralWriting: return FLinearColor(0.85f, 0.85f, 0.7f, 1.f);
	case ETDEvidence::UVResidue: return FLinearColor(0.6f, 0.4f, 1.f, 1.f);
	case ETDEvidence::Apparition: return FLinearColor(0.8f, 0.9f, 0.95f, 1.f);
	case ETDEvidence::VoiceResponse: return FLinearColor(0.6f, 1.f, 0.75f, 1.f);
	case ETDEvidence::MotionAnomaly: return FLinearColor(1.f, 0.9f, 0.5f, 1.f);
	case ETDEvidence::Distortion: return FLinearColor(0.9f, 0.5f, 0.35f, 1.f);
	case ETDEvidence::Disturbance: return FLinearColor(0.7f, 0.7f, 0.85f, 1.f);
	default: return FLinearColor(0.6f, 0.6f, 0.6f, 1.f);
	}
}

FString FTDLibrary::DifficultyName(ETDDifficulty Difficulty)
{
	switch (Difficulty)
	{
	case ETDDifficulty::Beginner: return FTDStrings::GetRaw(TEXT("DIFF_BEGINNER"));
	case ETDDifficulty::Advanced: return FTDStrings::GetRaw(TEXT("DIFF_ADVANCED"));
	case ETDDifficulty::Nightmare: return FTDStrings::GetRaw(TEXT("DIFF_NIGHTMARE"));
	default: return FTDStrings::GetRaw(TEXT("DIFF_STANDARD"));
	}
}

FTDDifficultyProfile FTDLibrary::DifficultyProfile(ETDDifficulty Difficulty)
{
	FTDDifficultyProfile Profile;
	Profile.Difficulty = Difficulty;
	switch (Difficulty)
	{
	case ETDDifficulty::Beginner:
		Profile.AggressionScale = 0.6f;
		Profile.SanityDrainScale = 0.7f;
		Profile.HuntChanceScale = 0.55f;
		Profile.RewardScale = 0.8f;
		Profile.EvidenceClarity = 1.35f;
		Profile.StartingBatteryCells = 3;
		Profile.bShowEntityInJournal = true;
		break;
	case ETDDifficulty::Standard:
		Profile.AggressionScale = 1.f;
		Profile.SanityDrainScale = 1.f;
		Profile.HuntChanceScale = 0.9f;
		Profile.RewardScale = 1.1f;
		Profile.EvidenceClarity = 1.f;
		Profile.StartingBatteryCells = 2;
		Profile.bShowEntityInJournal = true;
		break;
	case ETDDifficulty::Advanced:
		Profile.AggressionScale = 1.25f;
		Profile.SanityDrainScale = 1.25f;
		Profile.HuntChanceScale = 1.3f;
		Profile.RewardScale = 1.4f;
		Profile.EvidenceClarity = 0.85f;
		Profile.StartingBatteryCells = 2;
		Profile.bShowEntityInJournal = true;
		break;
	case ETDDifficulty::Nightmare:
		Profile.AggressionScale = 1.6f;
		Profile.SanityDrainScale = 1.5f;
		Profile.HuntChanceScale = 1.6f;
		Profile.RewardScale = 1.9f;
		Profile.EvidenceClarity = 0.65f;
		Profile.StartingBatteryCells = 1;
		Profile.bShowEntityInJournal = false;
		break;
	default:
		break;
	}
	return Profile;
}
