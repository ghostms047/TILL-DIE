#include "TillDieStrings.h"
#include "Internationalization/Internationalization.h"

namespace
{
	struct FEntry
	{
		const TCHAR* Key;
		const TCHAR* En;
		const TCHAR* Fa;
	};

	// Keep this table in sync with Localization/Game.csv.
	static const FEntry GEntries[] =
	{
		{ TEXT("GAME_TITLE"), TEXT("TILL DIE"), TEXT("TILL DIE") },
		{ TEXT("TAGLINE"), TEXT("Investigate. Survive. Escape."), TEXT("بررسی کن. زنده بمان. فرار کن.") },

		// Main menu
		{ TEXT("MENU_PLAY"), TEXT("Play"), TEXT("بازی") },
		{ TEXT("MENU_HOST"), TEXT("Host Game"), TEXT("میزبانی بازی") },
		{ TEXT("MENU_JOIN"), TEXT("Join Game"), TEXT("ورود به بازی") },
		{ TEXT("MENU_EQUIPMENT"), TEXT("Equipment"), TEXT("تجهیزات") },
		{ TEXT("MENU_JOURNAL"), TEXT("Journal"), TEXT("دفترچه") },
		{ TEXT("MENU_SETTINGS"), TEXT("Settings"), TEXT("تنظیمات") },
		{ TEXT("MENU_STATISTICS"), TEXT("Statistics"), TEXT("آمار") },
		{ TEXT("MENU_CREDITS"), TEXT("Credits"), TEXT("عوامل") },
		{ TEXT("MENU_EXIT"), TEXT("Exit"), TEXT("خروج") },
		{ TEXT("MENU_BACK"), TEXT("Back"), TEXT("بازگشت") },
		{ TEXT("MENU_CLOSE"), TEXT("Close"), TEXT("بستن") },
		{ TEXT("MENU_APPLY"), TEXT("Apply"), TEXT("اعمال") },
		{ TEXT("MENU_LEAVE"), TEXT("Leave"), TEXT("خروج") },

		// Host / join
		{ TEXT("HOST_TITLE"), TEXT("Host a LAN Investigation"), TEXT("میزبانی یک بررسی محلی") },
		{ TEXT("HOST_NAME"), TEXT("Host Name"), TEXT("نام میزبان") },
		{ TEXT("HOST_MAP"), TEXT("Location"), TEXT("مکان") },
		{ TEXT("HOST_DIFFICULTY"), TEXT("Difficulty"), TEXT("سختی") },
		{ TEXT("HOST_MAXPLAYERS"), TEXT("Maximum Players"), TEXT("حداکثر بازیکنان") },
		{ TEXT("HOST_CREATE"), TEXT("Create Lobby"), TEXT("ساخت اتاق") },
		{ TEXT("HOST_START"), TEXT("Start Investigation"), TEXT("شروع بررسی") },
		{ TEXT("HOST_KICK"), TEXT("Kick"), TEXT("اخراج") },
		{ TEXT("JOIN_TITLE"), TEXT("LAN Sessions"), TEXT("اتاق‌های شبکه محلی") },
		{ TEXT("JOIN_SCAN"), TEXT("Scan Again"), TEXT("جستجوی مجدد") },
		{ TEXT("JOIN_MANUAL"), TEXT("Enter Host IP"), TEXT("آدرس IP میزبان") },
		{ TEXT("JOIN_CONNECT"), TEXT("Connect"), TEXT("اتصال") },
		{ TEXT("JOIN_SEARCHING"), TEXT("Searching the local network..."), TEXT("در حال جستجوی شبکه محلی...") },
		{ TEXT("JOIN_NONE"), TEXT("No sessions found. Check Wi-Fi / hotspot and that the host clicked Create Lobby."), TEXT("اتاقی پیدا نشد. وای‌فای یا هات‌اسپات را بررسی کنید و مطمئن شوید میزبان اتاق ساخته است.") },
		{ TEXT("JOIN_FULL"), TEXT("That lobby is full."), TEXT("اتاق پر است.") },
		{ TEXT("JOIN_FAILED"), TEXT("Could not reach the host. Use the host IP shown on their screen."), TEXT("اتصال به میزبان ممکن نشد. آدرس IP نمایش‌داده‌شده را وارد کنید.") },
		{ TEXT("JOIN_BAD_VERSION"), TEXT("Version mismatch with the host."), TEXT("نسخه بازی با میزبان یکسان نیست.") },

		// Lobby
		{ TEXT("LOBBY_TITLE"), TEXT("Lobby"), TEXT("اتاق انتظار") },
		{ TEXT("LOBBY_READY"), TEXT("Ready"), TEXT("آماده") },
		{ TEXT("LOBBY_NOT_READY"), TEXT("Not Ready"), TEXT("آماده نیست") },
		{ TEXT("LOBBY_WAITING_HOST"), TEXT("Waiting for the host to start..."), TEXT("در انتظار شروع توسط میزبان...") },
		{ TEXT("LOBBY_LOADOUT"), TEXT("Loadout"), TEXT("بار تجهیزات") },
		{ TEXT("LOBBY_SLOT_EMPTY"), TEXT("Empty Slot"), TEXT("جای خالی") },
		{ TEXT("LOBBY_YOU"), TEXT("You"), TEXT("شما") },
		{ TEXT("LOBBY_HOST_TAG"), TEXT("Host"), TEXT("میزبان") },

		// Phases
		{ TEXT("PHASE_PREP"), TEXT("Preparation"), TEXT("آماده‌سازی") },
		{ TEXT("PHASE_INVESTIGATION"), TEXT("Investigation"), TEXT("بررسی") },
		{ TEXT("PHASE_EXTRACTION"), TEXT("Extraction"), TEXT("خروج") },
		{ TEXT("PHASE_RESULTS"), TEXT("Debrief"), TEXT("گزارش") },
		{ TEXT("HUD_OBJECTIVES"), TEXT("Objectives"), TEXT("اهداف") },
		{ TEXT("HUD_EVIDENCE"), TEXT("Evidence"), TEXT("شواهد") },
		{ TEXT("HUD_SANITY"), TEXT("Composure"), TEXT("تمرکز") },
		{ TEXT("HUD_POWER"), TEXT("Power"), TEXT("برق") },
		{ TEXT("HUD_BATTERY"), TEXT("Battery"), TEXT("باتری") },
		{ TEXT("HUD_TEAM"), TEXT("Team"), TEXT("تیم") },
		{ TEXT("HUD_EXIT_HINT"), TEXT("Return to the entrance van and interact to leave."), TEXT("به ون ورودی برگردید و برای خروج تعامل کنید.") },
		{ TEXT("HUD_HUNT"), TEXT("SOMETHING IS HUNTING"), TEXT("چیزی در حال شکار است") },
		{ TEXT("HUD_HIDE"), TEXT("Hide"), TEXT("پنهان شدن") },
		{ TEXT("HUD_HIDDEN"), TEXT("Hidden — stay quiet"), TEXT("پنهان — ساکت بمانید") },
		{ TEXT("HUD_SPECTATING"), TEXT("Spectating"), TEXT("تماشا") },
		{ TEXT("HUD_DEAD"), TEXT("You were taken. Spectating teammates."), TEXT("شما گرفته شدید. در حال تماشای هم‌تیمی‌ها.") },

		// Equipment
		{ TEXT("EQ_EMF"), TEXT("EMF Reader"), TEXT("دستگاه EMF") },
		{ TEXT("EQ_THERMOMETER"), TEXT("Thermometer"), TEXT("دماسنج") },
		{ TEXT("EQ_UV"), TEXT("UV Light"), TEXT("نور UV") },
		{ TEXT("EQ_SPIRITBOX"), TEXT("Echo Box"), TEXT("جعبه پژواک") },
		{ TEXT("EQ_BOOK"), TEXT("Spectral Notebook"), TEXT("دفترچه طیفی") },
		{ TEXT("EQ_PHOTO"), TEXT("Photo Camera"), TEXT("دوربین عکاسی") },
		{ TEXT("EQ_VIDEO"), TEXT("Video Camera"), TEXT("دوربین فیلم‌برداری") },
		{ TEXT("EQ_MOTION"), TEXT("Motion Sensor"), TEXT("حسگر حرکت") },
		{ TEXT("EQ_SOUND"), TEXT("Sound Sensor"), TEXT("حسگر صدا") },
		{ TEXT("EQ_FLASHLIGHT"), TEXT("Flashlight"), TEXT("چراغ‌قوه") },
		{ TEXT("EQ_STRONG_FLASHLIGHT"), TEXT("High-Power Flashlight"), TEXT("چراغ‌قوه قوی") },
		{ TEXT("EQ_TRIPOD"), TEXT("Tripod"), TEXT("سه‌پایه") },
		{ TEXT("EQ_WARD"), TEXT("Ward Charm"), TEXT("طلسم محافظ") },
		{ TEXT("EQ_TIER"), TEXT("Tier"), TEXT("سطح") },
		{ TEXT("EQ_UPGRADE"), TEXT("Upgrade"), TEXT("ارتقا") },
		{ TEXT("EQ_EQUIP"), TEXT("Equip"), TEXT("تجهیز") },
		{ TEXT("EQ_DROP"), TEXT("Drop"), TEXT("رها کردن") },
		{ TEXT("EQ_PLACE"), TEXT("Place"), TEXT("قرار دادن") },
		{ TEXT("EQ_TAKE"), TEXT("Take"), TEXT("برداشتن") },
		{ TEXT("EQ_PHOTO_TAKEN"), TEXT("Photograph saved to evidence."), TEXT("عکس در شواهد ذخیره شد.") },
		{ TEXT("EQ_BATTERY_DEAD"), TEXT("Battery depleted. Find a charger in the van."), TEXT("باتری تمام شد. شارژر را در ون پیدا کنید.") },
		{ TEXT("EQ_OWNED"), TEXT("Owned"), TEXT("خریداری‌شده") },
		{ TEXT("EQ_NOT_ENOUGH"), TEXT("Not enough funds."), TEXT("اعتبار کافی نیست.") },

		// Interactions
		{ TEXT("INT_OPEN"), TEXT("Open"), TEXT("باز کردن") },
		{ TEXT("INT_CLOSE"), TEXT("Close"), TEXT("بستن") },
		{ TEXT("INT_LIGHT_ON"), TEXT("Turn On"), TEXT("روشن کردن") },
		{ TEXT("INT_LIGHT_OFF"), TEXT("Turn Off"), TEXT("خاموش کردن") },
		{ TEXT("INT_PICKUP"), TEXT("Pick Up"), TEXT("برداشتن") },
		{ TEXT("INT_HIDE"), TEXT("Hide"), TEXT("پنهان شدن") },
		{ TEXT("INT_LEAVE_HIDE"), TEXT("Come Out"), TEXT("بیرون آمدن") },
		{ TEXT("INT_BREAKER"), TEXT("Reset Breaker"), TEXT("ریست فیوز") },
		{ TEXT("INT_EXIT"), TEXT("Leave Location"), TEXT("ترک مکان") },
		{ TEXT("INT_LOCKED"), TEXT("Locked"), TEXT("قفل است") },
		{ TEXT("INT_USE"), TEXT("Use"), TEXT("استفاده") },
		{ TEXT("INT_COLLECT"), TEXT("Collect Trace"), TEXT("جمع‌آوری اثر") },

		// Evidence
		{ TEXT("EV_ELECTROMAGNETIC"), TEXT("Electromagnetic Anomaly"), TEXT("ناهنجاری الکترومغناطیسی") },
		{ TEXT("EV_FREEZING"), TEXT("Freezing Cold"), TEXT("سرمای غیرعادی") },
		{ TEXT("EV_WRITING"), TEXT("Spectral Writing"), TEXT("نوشته طیفی") },
		{ TEXT("EV_UV"), TEXT("UV Residue"), TEXT("اثر UV") },
		{ TEXT("EV_APPARITION"), TEXT("Apparition"), TEXT("تجلی") },
		{ TEXT("EV_VOICE"), TEXT("Voice Response"), TEXT("پاسخ صوتی") },
		{ TEXT("EV_MOTION"), TEXT("Motion Anomaly"), TEXT("ناهنجاری حرکتی") },
		{ TEXT("EV_DISTORTION"), TEXT("Electronic Distortion"), TEXT("اختلال الکترونیکی") },
		{ TEXT("EV_DISTURBANCE"), TEXT("Kinetic Disturbance"), TEXT("اختلال حرکتی اجسام") },

		// Journal
		{ TEXT("JOURNAL_TITLE"), TEXT("Investigation Journal"), TEXT("دفترچه بررسی") },
		{ TEXT("JOURNAL_ENTITIES"), TEXT("Entities"), TEXT("موجودات") },
		{ TEXT("JOURNAL_EVIDENCE"), TEXT("Evidence"), TEXT("شواهد") },
		{ TEXT("JOURNAL_EQUIPMENT"), TEXT("Equipment"), TEXT("تجهیزات") },
		{ TEXT("JOURNAL_OBJECTIVES"), TEXT("Objectives"), TEXT("اهداف") },
		{ TEXT("JOURNAL_HISTORY"), TEXT("History"), TEXT("تاریخچه") },
		{ TEXT("JOURNAL_CONTROLS"), TEXT("Controls"), TEXT("کنترل‌ها") },
		{ TEXT("JOURNAL_TIPS"), TEXT("Tips"), TEXT("نکته‌ها") },
		{ TEXT("JOURNAL_MARK_CONFIRMED"), TEXT("Confirmed"), TEXT("تأیید شده") },
		{ TEXT("JOURNAL_MARK_POSSIBLE"), TEXT("Possible"), TEXT("احتمالی") },
		{ TEXT("JOURNAL_MARK_RULED"), TEXT("Ruled Out"), TEXT("رد شده") },
		{ TEXT("JOURNAL_NO_EVIDENCE"), TEXT("No evidence collected yet."), TEXT("هنوز شاهدی جمع نشده است.") },
		{ TEXT("JOURNAL_POSSIBLE_ENTITIES"), TEXT("Possible Entities"), TEXT("موجودات احتمالی") },
		{ TEXT("JOURNAL_LOCKED"), TEXT("Undiscovered"), TEXT("کشف‌نشده") },
		{ TEXT("JOURNAL_TIPS_TEXT"), TEXT("Listen before you move. Cold spots move. Photograph the apparition before it fades. Never split up during a hunt. A quiet room is not a safe room."), TEXT("قبل از حرکت گوش کنید. نقاط سرد جابه‌جا می‌شوند. پیش از محو شدن تجلی عکس بگیرید. در هنگام شکار هرگز جدا نشوید. اتاق ساکت، اتاق امن نیست.") },
		{ TEXT("JOURNAL_CONTROLS_TEXT"), TEXT("Left stick: move. Right side: look. Buttons: interact, sprint, crouch, equipment, flashlight, push-to-talk. All touch controls can be resized in Settings."), TEXT("اهرم چپ: حرکت. سمت راست: نگاه. دکمه‌ها: تعامل، دویدن، خم شدن، تجهیزات، چراغ‌قوه، صحبت. اندازه کنترل‌های لمسی در تنظیمات قابل تغییر است.") },

		// Objectives
		{ TEXT("OBJ_DETECT"), TEXT("Detect paranormal activity with the EMF reader"), TEXT("ناهنجاری را با دستگاه EMF شناسایی کنید") },
		{ TEXT("OBJ_PHOTO"), TEXT("Photograph a paranormal event"), TEXT("از یک رویداد فراطبیعی عکس بگیرید") },
		{ TEXT("OBJ_FINDOBJECT"), TEXT("Locate the resident's personal object"), TEXT("شیء شخصی ساکن را پیدا کنید") },
		{ TEXT("OBJ_TEMP"), TEXT("Record a reading below 3°C"), TEXT("دمای زیر ۳ درجه را ثبت کنید") },
		{ TEXT("OBJ_TRIGGER"), TEXT("Provoke a response through the Echo Box"), TEXT("با جعبه پژواک واکنشی برانگیزید") },
		{ TEXT("OBJ_SURVIVE"), TEXT("Survive a hunt"), TEXT("از یک شکار جان سالم به در ببرید") },
		{ TEXT("OBJ_ROOM"), TEXT("Identify the entity's favourite room"), TEXT("اتاق مورد علاقه موجود را شناسایی کنید") },
		{ TEXT("OBJ_POWER"), TEXT("Restore power at the breaker"), TEXT("برق را از جعبه فیوز وصل کنید") },
		{ TEXT("OBJ_CLEANSE"), TEXT("Cleanse a haunted room with the Ward Charm"), TEXT("اتاق تسخیرشده را با طلسم محافظ پاک کنید") },
		{ TEXT("OBJ_COMPLETE"), TEXT("Objective complete"), TEXT("هدف کامل شد") },

		// Results
		{ TEXT("RESULTS_TITLE"), TEXT("Investigation Debrief"), TEXT("گزارش بررسی") },
		{ TEXT("RESULTS_ENTITY"), TEXT("Entity identified"), TEXT("موجود شناسایی شد") },
		{ TEXT("RESULTS_EVIDENCE"), TEXT("Evidence"), TEXT("شواهد") },
		{ TEXT("RESULTS_OBJECTIVES"), TEXT("Objectives"), TEXT("اهداف") },
		{ TEXT("RESULTS_SURVIVED"), TEXT("Survived"), TEXT("زنده ماندید") },
		{ TEXT("RESULTS_DIED"), TEXT("Lost"), TEXT("از دست رفتید") },
		{ TEXT("RESULTS_MONEY"), TEXT("Payment"), TEXT("دستمزد") },
		{ TEXT("RESULTS_XP"), TEXT("Experience"), TEXT("تجربه") },
		{ TEXT("RESULTS_RATING"), TEXT("Rating"), TEXT("رتبه") },
		{ TEXT("RESULTS_CONTINUE"), TEXT("Return to Lobby"), TEXT("بازگشت به اتاق") },

		// Settings
		{ TEXT("SETTINGS_GRAPHICS"), TEXT("Graphics"), TEXT("گرافیک") },
		{ TEXT("SETTINGS_AUDIO"), TEXT("Audio"), TEXT("صدا") },
		{ TEXT("SETTINGS_CONTROLS"), TEXT("Controls"), TEXT("کنترل‌ها") },
		{ TEXT("SETTINGS_ACCESSIBILITY"), TEXT("Accessibility"), TEXT("دسترس‌پذیری") },
		{ TEXT("SETTINGS_QUALITY"), TEXT("Quality Preset"), TEXT("کیفیت کلی") },
		{ TEXT("SETTINGS_RESOLUTION"), TEXT("Resolution Scale"), TEXT("مقیاس رزولوشن") },
		{ TEXT("SETTINGS_FPS"), TEXT("FPS Limit"), TEXT("محدودیت فریم") },
		{ TEXT("SETTINGS_SHADOWS"), TEXT("Shadows"), TEXT("سایه‌ها") },
		{ TEXT("SETTINGS_EFFECTS"), TEXT("Effects"), TEXT("جلوه‌ها") },
		{ TEXT("SETTINGS_VIEWDIST"), TEXT("View Distance"), TEXT("فاصله دید") },
		{ TEXT("SETTINGS_AA"), TEXT("Anti-Aliasing"), TEXT("ضد لبه") },
		{ TEXT("SETTINGS_MASTER"), TEXT("Master Volume"), TEXT("صدای کل") },
		{ TEXT("SETTINGS_MUSIC"), TEXT("Music"), TEXT("موسیقی") },
		{ TEXT("SETTINGS_SFX"), TEXT("Effects Volume"), TEXT("صدای افکت‌ها") },
		{ TEXT("SETTINGS_VOICE"), TEXT("Voice Volume"), TEXT("صدای صحبت") },
		{ TEXT("SETTINGS_SENS"), TEXT("Look Sensitivity"), TEXT("حساسیت نگاه") },
		{ TEXT("SETTINGS_INVERT"), TEXT("Invert Y"), TEXT("وارونه کردن محور Y") },
		{ TEXT("SETTINGS_BUTTONS"), TEXT("Button Size"), TEXT("اندازه دکمه‌ها") },
		{ TEXT("SETTINGS_HUDOPACITY"), TEXT("HUD Opacity"), TEXT("شفافیت رابط") },
		{ TEXT("SETTINGS_VIBRATION"), TEXT("Vibration"), TEXT("لرزش") },
		{ TEXT("SETTINGS_SHAKE"), TEXT("Camera Shake"), TEXT("لرزش دوربین") },
		{ TEXT("SETTINGS_SUBTITLES"), TEXT("Subtitles"), TEXT("زیرنویس") },
		{ TEXT("SETTINGS_SUBTITLE_SCALE"), TEXT("Subtitle Size"), TEXT("اندازه زیرنویس") },
		{ TEXT("SETTINGS_BRIGHTNESS"), TEXT("Brightness"), TEXT("روشنایی") },
		{ TEXT("SETTINGS_LANGUAGE"), TEXT("Language"), TEXT("زبان") },
		{ TEXT("SETTINGS_PTT"), TEXT("Push To Talk"), TEXT("فشار برای صحبت") },
		{ TEXT("SETTINGS_MIC"), TEXT("Microphone Volume"), TEXT("صدای میکروفون") },
		{ TEXT("SETTINGS_MUTE"), TEXT("Mute Microphone"), TEXT("بی‌صدا کردن میکروفون") },
		{ TEXT("SETTINGS_QUALITY_LOW"), TEXT("Low"), TEXT("کم") },
		{ TEXT("SETTINGS_QUALITY_MED"), TEXT("Medium"), TEXT("متوسط") },
		{ TEXT("SETTINGS_QUALITY_HIGH"), TEXT("High"), TEXT("زیاد") },
		{ TEXT("SETTINGS_QUALITY_ULTRA"), TEXT("Ultra"), TEXT("حداکثر") },
		{ TEXT("SETTINGS_SAVED"), TEXT("Settings saved."), TEXT("تنظیمات ذخیره شد.") },

		// Stats
		{ TEXT("STATS_TITLE"), TEXT("Statistics"), TEXT("آمار") },
		{ TEXT("STATS_INVESTIGATIONS"), TEXT("Investigations"), TEXT("بررسی‌ها") },
		{ TEXT("STATS_EVIDENCE"), TEXT("Evidence Collected"), TEXT("شواهد جمع‌شده") },
		{ TEXT("STATS_MONEY"), TEXT("Funds"), TEXT("اعتبار") },
		{ TEXT("STATS_XP"), TEXT("Experience"), TEXT("تجربه") },
		{ TEXT("STATS_LEVEL"), TEXT("Level"), TEXT("سطح") },
		{ TEXT("STATS_DEATHS"), TEXT("Lost Investigations"), TEXT("بررسی‌های شکست‌خورده") },
		{ TEXT("STATS_HUNTS"), TEXT("Hunts Survived"), TEXT("شکارهای ازسرگذشته") },
		{ TEXT("STATS_PLAYTIME"), TEXT("Time Investigated"), TEXT("زمان بررسی") },

		// Credits (developer credit must stay verbatim)
		{ TEXT("CREDITS_TITLE"), TEXT("Credits"), TEXT("عوامل") },
		{ TEXT("CREDITS_CREATED_BY"), TEXT("Created by"), TEXT("ساخته شده توسط") },
		{ TEXT("CREDITS_ENGINE"), TEXT("Built with Unreal Engine 5"), TEXT("ساخته‌شده با موتور آنریل ۵") },
		{ TEXT("CREDITS_THANKS"), TEXT("Thank you for investigating."), TEXT("سپاس از اینکه بررسی کردید.") },

		// Errors / toast
		{ TEXT("ERR_HOST_LEFT"), TEXT("The host left the investigation."), TEXT("میزبان بررسی را ترک کرد.") },
		{ TEXT("ERR_CONNECTION"), TEXT("Connection lost."), TEXT("ارتباط قطع شد.") },
		{ TEXT("ERR_DISCONNECTED"), TEXT("Disconnected from the host."), TEXT("اتصال به میزبان قطع شد.") },
		{ TEXT("ERR_NETWORK"), TEXT("Network changed. Reconnect over the same Wi-Fi or hotspot."), TEXT("شبکه تغییر کرد. با همان وای‌فای یا هات‌اسپات دوباره وصل شوید.") },
		{ TEXT("ERR_NO_MIC"), TEXT("Microphone unavailable. Voice chat disabled."), TEXT("میکروفون در دسترس نیست. چت صوتی غیرفعال شد.") },
		{ TEXT("ERR_FULL"), TEXT("Lobby is full."), TEXT("اتاق پر است.") },
		{ TEXT("ERR_TIMEOUT"), TEXT("Connection timed out."), TEXT("زمان اتصال به پایان رسید.") },
		{ TEXT("NOTIFY_JOINED"), TEXT("joined the investigation."), TEXT("به بررسی پیوست.") },
		{ TEXT("NOTIFY_LEFT"), TEXT("left the investigation."), TEXT("بررسی را ترک کرد.") },
		{ TEXT("HOST_IP"), TEXT("Host IP"), TEXT("آی‌پی میزبان") },

		// Difficulty
		{ TEXT("DIFF_BEGINNER"), TEXT("Beginner"), TEXT("مبتدی") },
		{ TEXT("DIFF_STANDARD"), TEXT("Standard"), TEXT("استاندارد") },
		{ TEXT("DIFF_ADVANCED"), TEXT("Advanced"), TEXT("پیشرفته") },
		{ TEXT("DIFF_NIGHTMARE"), TEXT("Nightmare"), TEXT("کابوس") },

		// Ghost state feedback (subtitles, never exact state on high difficulty)
		{ TEXT("SUB_DOOR"), TEXT("A door moves somewhere in the building."), TEXT("دری در جایی از ساختمان حرکت کرد.") },
		{ TEXT("SUB_KNOCK"), TEXT("Three knocks, close by."), TEXT("سه ضربه، نزدیک.") },
		{ TEXT("SUB_WHISPER"), TEXT("A whisper you cannot place."), TEXT("نجوایی که نمی‌توان مکانش را یافت.") },
		{ TEXT("SUB_BREAKER"), TEXT("The lights die. Somewhere, a breaker trips."), TEXT("چراغ‌ها خاموش شدند. جایی فیوز پرید.") },
		{ TEXT("SUB_HUNT"), TEXT("It knows where you are. Move."), TEXT("می‌داند کجایی. حرکت کن.") },
		{ TEXT("SUB_SAFE"), TEXT("The air settles. For now."), TEXT("هوا آرام می‌شود. برای حالا.") },
		{ TEXT("SUB_FREEZE"), TEXT("Your breath fogs. The thermometer is dropping."), TEXT("نفست بخار می‌شود. دماسنج پایین می‌آید.") },
		{ TEXT("SUB_BOX"), TEXT("Static... then a word."), TEXT("خش‌خش... سپس یک کلمه.") },
		{ TEXT("SUB_PHOTO"), TEXT("The camera catches something it should not have."), TEXT("دوربین چیزی ثبت کرد که نباید.") },
		{ TEXT("SUB_WARD"), TEXT("The charm burns cold. The room quiets."), TEXT("طلسم سرد می‌سوزد. اتاق آرام می‌شود.") },
		{ TEXT("SUB_TEAMMATE_DOWN"), TEXT("went silent on the radio."), TEXT("روی بی‌سیم ساکت شد.") }
	};

	static TMap<FString, const FEntry*>& GetLookup()
	{
		static TMap<FString, const FEntry*> Lookup = []()
		{
			TMap<FString, const FEntry*> Result;
			for (const FEntry& Entry : GEntries)
			{
				Result.Add(FString(Entry.Key), &Entry);
			}
			return Result;
		}();
		return Lookup;
	}

	static FString GLanguage = TEXT("en");
}

FText FTDStrings::Get(const TCHAR* Key)
{
	return FText::FromString(GetRaw(FString(Key)));
}

FString FTDStrings::GetRaw(const FString& Key)
{
	if (const FEntry* const* Found = GetLookup().Find(Key))
	{
		const FEntry* Entry = *Found;
		return GetLanguage() == TEXT("fa") ? FString(Entry->Fa) : FString(Entry->En);
	}
	UE_LOG(LogTemp, Warning, TEXT("[TILLDIE] Missing localized string key: %s"), *Key);
	return Key;
}

void FTDStrings::SetLanguage(const FString& LanguageCode)
{
	GLanguage = LanguageCode.StartsWith(TEXT("fa")) ? TEXT("fa") : TEXT("en");
}

const FString& FTDStrings::GetLanguage()
{
	return GLanguage;
}

void FTDStrings::SyncFromCulture()
{
	const FString Culture = FInternationalization::Get().GetCurrentCulture()->GetName();
	SetLanguage(Culture);
}

bool FTDStrings::IsRightToLeft(const FString& LanguageCode)
{
	return LanguageCode.StartsWith(TEXT("fa")) || LanguageCode.StartsWith(TEXT("ar")) || LanguageCode.StartsWith(TEXT("he"));
}
