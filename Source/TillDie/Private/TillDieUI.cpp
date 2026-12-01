#include "TillDieUI.h"
#include "TillDie.h"
#include "TillDiePlayerController.h"
#include "TillDiePlayerState.h"
#include "TillDieGameInstance.h"
#include "TillDieGameState.h"
#include "TillDieCharacter.h"
#include "TillDieEquipment.h"
#include "TillDieEntity.h"
#include "TillDieRegistry.h"
#include "TillDieLocations.h"
#include "TillDieStrings.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SNullWidget.h"
#include "Misc/Attribute.h"
#include "Rendering/DrawElements.h"

namespace
{
	const FLinearColor TD_Text(0.82f, 0.84f, 0.88f, 1.f);
	const FLinearColor TD_Dim(0.55f, 0.57f, 0.62f, 1.f);
	const FLinearColor TD_Accent(0.85f, 0.62f, 0.28f, 1.f);
	const FLinearColor TD_Danger(0.85f, 0.2f, 0.18f, 1.f);

	FSlateBrush MakeBrush(const FLinearColor& Colour, const FLinearColor& Outline = FLinearColor::Transparent)
	{
		FSlateBrush Brush = *FCoreStyle::Get().GetBrush("WhiteBrush");
		Brush.TintColor = FSlateColor(Colour);
		if (Outline.A > 0.f)
		{
			Brush.OutlineSettings.Color = FSlateColor(Outline);
			Brush.OutlineSettings.Width = 1.f;
		}
		return Brush;
	}

	const FButtonStyle& MenuButtonStyle()
	{
		static FButtonStyle Style = []()
		{
			FButtonStyle Result;
			Result.SetNormal(MakeBrush(FLinearColor(0.055f, 0.06f, 0.07f, 0.95f), FLinearColor(0.22f, 0.23f, 0.26f, 1.f)));
			Result.SetHovered(MakeBrush(FLinearColor(0.11f, 0.12f, 0.14f, 0.98f), FLinearColor(0.42f, 0.32f, 0.18f, 1.f)));
			Result.SetPressed(MakeBrush(FLinearColor(0.17f, 0.18f, 0.21f, 1.f)));
			Result.SetNormalPadding(FMargin(20.f, 13.f));
			Result.SetPressedPadding(FMargin(20.f, 14.f, 20.f, 12.f));
			return Result;
		}();
		return Style;
	}

	const FButtonStyle& TouchButtonStyle()
	{
		static FButtonStyle Style = []()
		{
			FButtonStyle Result;
			Result.SetNormal(MakeBrush(FLinearColor(0.06f, 0.07f, 0.08f, 0.55f), FLinearColor(0.45f, 0.47f, 0.5f, 0.7f)));
			Result.SetHovered(MakeBrush(FLinearColor(0.12f, 0.13f, 0.15f, 0.7f), FLinearColor(0.7f, 0.55f, 0.3f, 0.9f)));
			Result.SetPressed(MakeBrush(FLinearColor(0.2f, 0.18f, 0.12f, 0.85f), FLinearColor(0.85f, 0.62f, 0.28f, 1.f)));
			Result.SetNormalPadding(FMargin(6.f, 6.f));
			Result.SetPressedPadding(FMargin(6.f, 7.f, 6.f, 5.f));
			return Result;
		}();
		return Style;
	}

	FText Key(const TCHAR* TextKey)
	{
		return FTDStrings::Get(TextKey);
	}

	const FSlateBrush* TDMenuBrush()
	{
		static const FSlateBrush Brush = [](){ FSlateBrush B = *FCoreStyle::Get().GetBrush("WhiteBrush"); B.TintColor = FSlateColor(FLinearColor(0.008f, 0.009f, 0.012f, 0.985f)); return B; }();
		return &Brush;
	}

	const FSlateBrush* TDPanelBrush()
	{
		static const FSlateBrush Brush = [](){ FSlateBrush B = *FCoreStyle::Get().GetBrush("WhiteBrush"); B.TintColor = FSlateColor(FLinearColor(0.03f, 0.035f, 0.04f, 0.9f)); B.OutlineSettings.Color = FSlateColor(FLinearColor(0.16f, 0.17f, 0.19f, 1.f)); B.OutlineSettings.Width = 1.f; return B; }();
		return &Brush;
	}

	const FSlateBrush* TDHudBrush()
	{
		static const FSlateBrush Brush = [](){ FSlateBrush B = *FCoreStyle::Get().GetBrush("WhiteBrush"); B.TintColor = FSlateColor(FLinearColor(0.012f, 0.014f, 0.018f, 0.55f)); return B; }();
		return &Brush;
	}

	FString EvidenceLabel(ETDEvidence Evidence)
	{
		return FTDLibrary::EvidenceName(Evidence);
	}
}

// ---------------------------------------------------------------------------
// Touch widgets
// ---------------------------------------------------------------------------

/** Analog stick. Sends a normalised axis to the controller every time it moves. */
class STDVirtualJoystick : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(STDVirtualJoystick) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ATDPlayerController>, PlayerController)
		SLATE_ARGUMENT(float, Diameter)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Controller = InArgs._PlayerController;
		Diameter = InArgs._Diameter;
		SetVisibility(EVisibility::Visible);
	}

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D(Diameter, Diameter);
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const FVector2D LocalSize = AllottedGeometry.GetLocalSize();
		const float Radius = static_cast<float>(FMath::Min(LocalSize.X, LocalSize.Y)) * 0.5f;
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		if (!White)
		{
			return LayerId;
		}

		const FMargin Outline(1.f);

		// Base ring.
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(FVector2f(Radius * 2.f - 4.f, Radius * 2.f - 4.f), FSlateLayoutTransform(FVector2f(2.f, 2.f))),
			White, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, 0.055f));

		// Knob.
		const float KnobSize = Radius * 0.78f;
		const FVector2D KnobCentre = FVector2D(Radius, Radius) + KnobOffset;
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(FVector2f(KnobSize, KnobSize), FSlateLayoutTransform(FVector2f(KnobCentre.X - KnobSize * 0.5f, KnobCentre.Y - KnobSize * 0.5f))),
			White, ESlateDrawEffect::None, FLinearColor(0.9f, 0.72f, 0.4f, bActive ? 0.4f : 0.22f));

		(void)Outline;
		return LayerId + 2;
	}

	virtual FReply OnTouchStarted(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		bActive = true;
		UpdateAxis(MyGeometry, InTouchEvent.GetScreenSpacePosition());
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	virtual FReply OnTouchMoved(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		if (bActive)
		{
			UpdateAxis(MyGeometry, InTouchEvent.GetScreenSpacePosition());
		}
		return FReply::Handled();
	}

	virtual FReply OnTouchEnded(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		Release();
		return FReply::Handled().ReleaseMouseCapture();
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			bActive = true;
			UpdateAxis(MyGeometry, MouseEvent.GetScreenSpacePosition());
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		return FReply::Unhandled();
	}

	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (bActive && HasMouseCapture())
		{
			UpdateAxis(MyGeometry, MouseEvent.GetScreenSpacePosition());
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (bActive)
		{
			Release();
			return FReply::Handled().ReleaseMouseCapture();
		}
		return FReply::Unhandled();
	}

private:
	void UpdateAxis(const FGeometry& MyGeometry, const FVector2D& ScreenPosition)
	{
		const FVector2D LocalSize = MyGeometry.GetLocalSize();
		const FVector2D Centre = LocalSize * 0.5f;
		const FVector2D Local = MyGeometry.AbsoluteToLocal(ScreenPosition);
		FVector2D Delta = Local - Centre;

		const float Radius = static_cast<float>(FMath::Min(LocalSize.X, LocalSize.Y)) * 0.5f;
		if (Delta.SizeSquared() > Radius * Radius)
		{
			Delta = Delta.GetSafeNormal() * Radius;
		}

		KnobOffset = Delta;
		const FVector2D Axis = Delta / FMath::Max(1.f, Radius);
		if (ATDPlayerController* PC = Controller.Get())
		{
			PC->TouchMove(FVector2D(Axis.X, -Axis.Y));
		}
	}

	void Release()
	{
		bActive = false;
		KnobOffset = FVector2D::ZeroVector;
		if (ATDPlayerController* PC = Controller.Get())
		{
			PC->TouchMove(FVector2D::ZeroVector);
		}
	}

	TWeakObjectPtr<ATDPlayerController> Controller;
	float Diameter = 220.f;
	mutable FVector2D KnobOffset = FVector2D::ZeroVector;
	bool bActive = false;
};

/** Right-hand look area. Dragging sends pixel deltas to the controller. */
class STDLookArea : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(STDLookArea) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ATDPlayerController>, PlayerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Controller = InArgs._PlayerController;
		SetVisibility(EVisibility::Visible);
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&, int32 LayerId, const FWidgetStyle&, bool) const override
	{
		return LayerId;
	}

	virtual FReply OnTouchStarted(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		bTracking = true;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	virtual FReply OnTouchMoved(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		if (bTracking)
		{
			if (ATDPlayerController* PC = Controller.Get())
			{
				PC->ApplyLookDelta(InTouchEvent.GetCursorDelta());
			}
		}
		return FReply::Handled();
	}

	virtual FReply OnTouchEnded(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override
	{
		bTracking = false;
		return FReply::Handled().ReleaseMouseCapture();
	}

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			bTracking = true;
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		return FReply::Unhandled();
	}

	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		if (bTracking && HasMouseCapture())
		{
			if (ATDPlayerController* PC = Controller.Get())
			{
				PC->ApplyLookDelta(MouseEvent.GetCursorDelta());
			}
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		bTracking = false;
		return FReply::Handled().ReleaseMouseCapture();
	}

private:
	TWeakObjectPtr<ATDPlayerController> Controller;
	bool bTracking = false;
};

// ---------------------------------------------------------------------------
// STillDieRoot
// ---------------------------------------------------------------------------

void STillDieRoot::Construct(const FArguments& InArgs)
{
	Controller = InArgs._OwningController;
	CurrentPage = IsLobby() ? ETDPage::Lobby : ETDPage::Main;

	LoadoutInitialised = 0;

	ChildSlot
	[
		SNew(SOverlay)

		// HUD (hidden while a menu is open).
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			BuildHUD()
		]

		// Menu layer.
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(MenuLayer, SOverlay)
			.Visibility_Lambda([this]() { return GetMenuVisibility(); })
		]
	];

	RefreshMenu();
}

STillDieRoot::~STillDieRoot()
{
	if (ATDGameInstance* GameInstance = GetGI())
	{
		GameInstance->OnSessionsUpdated.RemoveAll(this);
	}
}

ATDPlayerController* STillDieRoot::GetPC() const
{
	return Controller.Get();
}

ATDGameInstance* STillDieRoot::GetGI() const
{
	const ATDPlayerController* PC = GetPC();
	return PC ? PC->GetGameInstance<ATDGameInstance>() : nullptr;
}

ATDGameState* STillDieRoot::GetGS() const
{
	const ATDPlayerController* PC = GetPC();
	return PC && PC->GetWorld() ? PC->GetWorld()->GetGameState<ATDGameState>() : nullptr;
}

ATDCharacter* STillDieRoot::GetCharacter() const
{
	const ATDPlayerController* PC = GetPC();
	return PC ? Cast<ATDCharacter>(PC->GetPawn()) : nullptr;
}

bool STillDieRoot::IsInMission() const
{
	const ATDGameState* GS = GetGS();
	if (!GS)
	{
		return false;
	}
	const ETDMatchPhase Phase = GS->GetPhase();
	return Phase == ETDMatchPhase::Preparation || Phase == ETDMatchPhase::Investigation || Phase == ETDMatchPhase::Extraction;
}

bool STillDieRoot::IsLobby() const
{
	const ATDGameState* GS = GetGS();
	if (!GS || GS->GetPhase() != ETDMatchPhase::Lobby)
	{
		return false;
	}
	const ATDPlayerController* PC = GetPC();
	const ATDGameInstance* GameInstance = GetGI();
	const bool bHosting = GameInstance && GameInstance->IsHosting();
	const bool bClient = PC && PC->GetNetMode() == NM_Client;
	return bHosting || bClient;
}

// ---------------------------------------------------------------------------
// Widget helpers
// ---------------------------------------------------------------------------

TSharedRef<SWidget> STillDieRoot::MakeTextBlock(const FText& Text, int32 Size, FLinearColor Colour, bool bBold)
{
	return SNew(STextBlock)
		.Text(Text)
		.Font(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size))
		.ColorAndOpacity(FSlateColor(Colour))
		.AutoWrapText(true);
}

TSharedRef<SWidget> STillDieRoot::MakeMenuButton(const TCHAR* LabelKey, TFunction<void()> OnClicked, bool bPrimary)
{
	return SNew(SBox)
		.Padding(FMargin(0.f, 5.f))
		[
			SNew(SButton)
			.ButtonStyle(&MenuButtonStyle())
			.OnClicked_Lambda([OnClicked]()
			{
				OnClicked();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(Key(LabelKey))
				.Font(FCoreStyle::GetDefaultFontStyle(bPrimary ? "Bold" : "Regular", bPrimary ? 21 : 18))
				.ColorAndOpacity(FSlateColor(bPrimary ? TD_Accent : TD_Text))
			]
		];
}

TSharedRef<SWidget> STillDieRoot::MakeSmallButton(const FText& Label, TFunction<void()> OnClicked)
{
	return SNew(SButton)
		.ButtonStyle(&MenuButtonStyle())
		.OnClicked_Lambda([OnClicked]()
		{
			OnClicked();
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
			.ColorAndOpacity(FSlateColor(TD_Text))
		];
}

TSharedRef<SWidget> STillDieRoot::MakeTouchButton(const TCHAR* LabelKey, TFunction<void()> OnPressed, TFunction<void()> OnReleased, FLinearColor Tint)
{
	const float Scale = GetGI() ? GetGI()->Settings.TouchButtonScale : 1.f;
	const float Size = FMath::Clamp(86.f * Scale, 54.f, 132.f);

	return SNew(SBox)
		.WidthOverride(Size)
		.HeightOverride(Size)
		.Padding(FMargin(5.f))
		[
			SNew(SButton)
			.ButtonStyle(&TouchButtonStyle())
			.OnPressed_Lambda([OnPressed]()
			{
				if (OnPressed) { OnPressed(); }
			})
			.OnReleased_Lambda([OnReleased]()
			{
				if (OnReleased) { OnReleased(); }
			})
			[
				SNew(STextBlock)
				.Text(Key(LabelKey))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", FMath::RoundToInt(11.f * Scale)))
				.ColorAndOpacity(FSlateColor(Tint))
				.Justification(ETextJustify::Center)
				.AutoWrapText(true)
			]
		];
}

TSharedRef<SWidget> STillDieRoot::MakeSliderRow(const TCHAR* LabelKey, TFunction<float()> Getter, TFunction<void(float)> Setter, float Min, float Max)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(0.5f)
		.VAlign(VAlign_Center)
		[
			MakeTextBlock(Key(LabelKey), 15, TD_Text)
		]
		+ SHorizontalBox::Slot()
		.FillWidth(0.5f)
		.VAlign(VAlign_Center)
		[
			SNew(SSlider)
			.Value_Lambda([Getter]() { return Getter(); })
			.MinValue(Min)
			.MaxValue(Max)
			.OnValueChanged_Lambda([Setter](float Value) { Setter(Value); })
		];
}

TSharedRef<SWidget> STillDieRoot::MakeToggleRow(const TCHAR* LabelKey, TFunction<bool()> Getter, TFunction<void(bool)> Setter)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(0.7f)
		.VAlign(VAlign_Center)
		[
			MakeTextBlock(Key(LabelKey), 15, TD_Text)
		]
		+ SHorizontalBox::Slot()
		.FillWidth(0.3f)
		.VAlign(VAlign_Center)
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([Getter]() { return Getter() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([Setter](ECheckBoxState State) { Setter(State == ECheckBoxState::Checked); })
		];
}

TSharedRef<SWidget> STillDieRoot::MakeValueRow(const TCHAR* LabelKey, TFunction<FText()> ValueGetter, TFunction<void(int32)> OnStep)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(0.45f)
		.VAlign(VAlign_Center)
		[
			MakeTextBlock(Key(LabelKey), 15, TD_Text)
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			MakeSmallButton(FText::FromString(TEXT("-")), [OnStep]() { OnStep(-1); })
		]
		+ SHorizontalBox::Slot()
		.FillWidth(0.25f)
		.VAlign(VAlign_Center)
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text_Lambda([ValueGetter]() { return ValueGetter(); })
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
			.ColorAndOpacity(FSlateColor(TD_Accent))
			.Justification(ETextJustify::Center)
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			MakeSmallButton(FText::FromString(TEXT("+")), [OnStep]() { OnStep(1); })
		];
}

TSharedRef<SWidget> STillDieRoot::MakeSectionHeader(const TCHAR* LabelKey)
{
	return SNew(SBox)
		.Padding(FMargin(0.f, 16.f, 0.f, 6.f))
		[
			SNew(STextBlock)
			.Text(Key(LabelKey))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			.ColorAndOpacity(FSlateColor(TD_Accent))
		];
}

TSharedRef<SWidget> STillDieRoot::BuildMenuFrame(const FText& Title, TSharedRef<SWidget> Body, bool bShowBack)
{
	return SNew(SBorder)
		.BorderImage(TDMenuBrush())
		.Padding(0.f)
		[
			SNew(SScaleBox)
			.Stretch(EStretch::ScaleToFit)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(960.f)
				.HeightOverride(700.f)
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(36.f, 26.f, 36.f, 6.f))
					[
						SNew(STextBlock)
						.Text(Title)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 30))
						.ColorAndOpacity(FSlateColor(TD_Text))
					]

					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					.Padding(FMargin(36.f, 6.f))
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							Body
						]
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(36.f, 8.f, 36.f, 26.f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							bShowBack ? MakeMenuButton(TEXT("MENU_BACK"), [this]() { SetPage(static_cast<uint8>(ETDPage::Main)); }) : SNullWidget::NullWidget
						]
						+ SHorizontalBox::Slot()
						.FillWidth(1.f)
						[
							SNullWidget::NullWidget
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("TILL DIE  v0.1.0   |   GHOST   |   @Mah_S_5"))))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
							.ColorAndOpacity(FSlateColor(TD_Dim))
						]
					]
				]
			]
		];
}

// ---------------------------------------------------------------------------
// Menu pages
// ---------------------------------------------------------------------------

TSharedRef<SWidget> STillDieRoot::BuildMainMenuPage()
{
	const ATDGameInstance* GameInstance = GetGI();

	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 0.f, 0.f, 4.f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("TILL DIE")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 54))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.84f, 0.78f)))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 0.f, 0.f, 24.f))
		[
			SNew(STextBlock)
			.Text(Key(TEXT("TAGLINE")))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
			.ColorAndOpacity(FSlateColor(TD_Dim))
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_PLAY"), [this]() { SetPage(static_cast<uint8>(ETDPage::Host)); }, true)]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_HOST"), [this]() { SetPage(static_cast<uint8>(ETDPage::Host)); })]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_JOIN"), [this]() { SetPage(static_cast<uint8>(ETDPage::Join)); })]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_EQUIPMENT"), [this]() { SetPage(static_cast<uint8>(ETDPage::Equipment)); })]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_JOURNAL"), [this]() { SetPage(static_cast<uint8>(ETDPage::Journal)); })]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_SETTINGS"), [this]() { SetPage(static_cast<uint8>(ETDPage::Settings)); })]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_STATISTICS"), [this]() { SetPage(static_cast<uint8>(ETDPage::Stats)); })]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_CREDITS"), [this]() { SetPage(static_cast<uint8>(ETDPage::Credits)); })]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeMenuButton(TEXT("MENU_EXIT"), [this]()
			{
				if (ATDPlayerController* PC = GetPC())
				{
					UKismetSystemLibrary::QuitGame(PC->GetWorld(), PC, EQuitPreference::Quit, false);
				}
			})
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 22.f, 0.f, 0.f))
		[
			MakeTextBlock(GameInstance
				? FText::FromString(FString::Printf(TEXT("%s  •  LV %d  •  %d"), *GameInstance->GetPlayerName(), GameInstance->Profile.Level, GameInstance->Profile.Money))
				: FText::GetEmpty(), 14, TD_Dim)
		];

	return BuildMenuFrame(Key(TEXT("MENU_PLAY")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildHostPage()
{
	ATDGameInstance* GameInstance = GetGI();
	if (const ATDGameState* GS = GetGS())
	{
		HostMapIndex = GS->GetMissionConfig().MapIndex;
		HostDifficulty = GS->GetMissionConfig().Difficulty;
	}

	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("HOST_NAME"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SEditableTextBox)
			.Text(GameInstance ? FText::FromString(GameInstance->GetPlayerName()) : FText::GetEmpty())
			.OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type)
			{
				if (ATDGameInstance* GI = GetGI())
				{
					GI->SetPlayerName(NewText.ToString());
				}
			})
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("HOST_MAP"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("<")), [this]()
			{
				HostMapIndex = (HostMapIndex + FTDLocations::Count() - 1) % FTDLocations::Count();
				RefreshMenu();
			})]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return FText::FromString(FTDLocations::NameOf(static_cast<uint8>(HostMapIndex))); })
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
				.ColorAndOpacity(FSlateColor(TD_Text))
			]
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT(">")), [this]()
			{
				HostMapIndex = (HostMapIndex + 1) % FTDLocations::Count();
				RefreshMenu();
			})]
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("HOST_DIFFICULTY"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("<")), [this]()
			{
				HostDifficulty = static_cast<ETDDifficulty>((static_cast<int32>(HostDifficulty) + 3) % 4);
				RefreshMenu();
			})]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return FText::FromString(FTDLibrary::DifficultyName(HostDifficulty)); })
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
				.ColorAndOpacity(FSlateColor(TD_Accent))
			]
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT(">")), [this]()
			{
				HostDifficulty = static_cast<ETDDifficulty>((static_cast<int32>(HostDifficulty) + 1) % 4);
				RefreshMenu();
			})]
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("HOST_MAXPLAYERS"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("-")), [this]()
			{
				HostMaxPlayers = FMath::Max(1, HostMaxPlayers - 1);
				RefreshMenu();
			})]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return FText::AsNumber(HostMaxPlayers); })
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
				.ColorAndOpacity(FSlateColor(TD_Text))
			]
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("+")), [this]()
			{
				HostMaxPlayers = FMath::Min(TD_MAX_PLAYERS, HostMaxPlayers + 1);
				RefreshMenu();
			})]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 24.f, 0.f, 0.f))
		[
			MakeMenuButton(TEXT("HOST_CREATE"), [this]()
			{
				if (ATDPlayerController* PC = GetPC())
				{
					PC->RequestHost(static_cast<uint8>(HostMapIndex), HostDifficulty, HostMaxPlayers);
				}
			}, true)
		];

	return BuildMenuFrame(Key(TEXT("HOST_TITLE")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildJoinPage()
{
	ATDGameInstance* GameInstance = GetGI();

	if (GameInstance)
	{
		GameInstance->OnSessionsUpdated.RemoveAll(this);
		GameInstance->OnSessionsUpdated.AddSP(this, &STillDieRoot::RefreshJoinList);
		GameInstance->StartLanDiscovery();
	}

	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeSmallButton(Key(TEXT("JOIN_SCAN")), [this]()
				{
					if (ATDGameInstance* GI = GetGI())
					{
						GI->StartLanDiscovery();
					}
					RefreshJoinList();
				})
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNullWidget::NullWidget
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 10.f))
		[
			SNew(SBox)
			.MinDesiredHeight(210.f)
			[
				SAssignNew(JoinList, SScrollBox)
			]
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("JOIN_MANUAL"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(ManualAddress))
				.HintText(FText::FromString(TEXT("192.168.1.10")))
				.OnTextChanged_Lambda([this](const FText& NewText) { ManualAddress = NewText.ToString(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.f, 0.f, 0.f, 0.f))
			[
				MakeMenuButton(TEXT("JOIN_CONNECT"), [this]()
				{
					if (ATDPlayerController* PC = GetPC())
					{
						PC->RequestJoin(ManualAddress);
					}
				}, true)
			]
		];

	RefreshJoinList();
	return BuildMenuFrame(Key(TEXT("JOIN_TITLE")), Body);
}

void STillDieRoot::RefreshJoinList()
{
	if (!JoinList.IsValid())
	{
		return;
	}

	JoinList->ClearChildren();
	const ATDGameInstance* GameInstance = GetGI();
	if (!GameInstance)
	{
		return;
	}

	const TArray<FTDSessionInfo>& Sessions = GameInstance->GetSessions();
	if (Sessions.Num() == 0)
	{
		JoinList->AddSlot()
		.Padding(FMargin(0.f, 12.f))
		[
			MakeTextBlock(Key(TEXT("JOIN_NONE")), 15, TD_Dim)
		];
		return;
	}

	for (const FTDSessionInfo& Session : Sessions)
	{
		const FString Line = FString::Printf(TEXT("%s   •   %s   •   %d/%d   •   %s   •   %d ms"),
			*Session.HostName, *Session.MapName, Session.Players, Session.MaxPlayers,
			*FTDLibrary::DifficultyName(static_cast<ETDDifficulty>(Session.Difficulty)), Session.PingMs);

		const FString Address = Session.Address;

		JoinList->AddSlot()
		.Padding(FMargin(0.f, 4.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				MakeTextBlock(FText::FromString(Line), 14, TD_Text)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeSmallButton(Key(TEXT("JOIN_CONNECT")), [this, Address]()
				{
					if (ATDPlayerController* PC = GetPC())
					{
						PC->RequestJoin(Address);
					}
				})
			]
		];
	}
}

TSharedRef<SWidget> STillDieRoot::BuildEquipmentPage()
{
	ATDGameInstance* GameInstance = GetGI();
	if (!GameInstance)
	{
		return BuildMenuFrame(Key(TEXT("MENU_EQUIPMENT")), SNullWidget::NullWidget);
	}

	RefreshLoadoutFromPlayer();

	const bool bLobbyPhase = !IsInMission();

	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("%s: %d      %s %d / %d"),
					*FTDStrings::GetRaw(TEXT("STATS_MONEY")), GameInstance->GetMoney(),
					*FTDStrings::GetRaw(TEXT("LOBBY_LOADOUT")), Loadout.Num(), FTDLibrary::LoadoutSlots)))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
				.ColorAndOpacity(FSlateColor(TD_Accent))
			]
		];

	for (const FTDEquipmentInfo& Info : FTDLibrary::Equipment())
	{
		const int32 Tier = GameInstance->GetTier(Info.Id);
		const int32 Price = GameInstance->GetPriceForNextTier(Info.Id);
		const bool bEquipped = Loadout.Contains(Info.Id);
		const bool bCanBuy = Price > 0 && GameInstance->GetMoney() >= Price;

		FString Title = FString::Printf(TEXT("%s   [%s %d]"), *FTDLibrary::EquipmentName(Info.Id), *FTDStrings::GetRaw(TEXT("EQ_TIER")), Tier);
		if (bEquipped)
		{
			Title += TEXT("   •   ") + FTDStrings::GetRaw(TEXT("EQ_EQUIP"));
		}

		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[MakeTextBlock(FText::FromString(Title), 15, bEquipped ? TD_Accent : TD_Text, true)]
				+ SVerticalBox::Slot().AutoHeight()[MakeTextBlock(FText::FromString(FTDLibrary::EquipmentDescription(Info.Id)), 12, TD_Dim)]
			];

		if (bLobbyPhase && Tier > 0)
		{
			const ETDEquipment EquipId = Info.Id;
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(6.f))
			[
				MakeSmallButton(FText::FromString(bEquipped ? TEXT("-") : TEXT("+")), [this, EquipId]()
				{
					if (Loadout.Contains(EquipId))
					{
						Loadout.Remove(EquipId);
					}
					else if (Loadout.Num() < FTDLibrary::LoadoutSlots)
					{
						Loadout.Add(EquipId);
					}
					if (ATDPlayerController* PC = GetPC())
					{
						PC->RequestLoadout(Loadout);
					}
					RefreshMenu();
				})
			];
		}

		if (bLobbyPhase && Price > 0)
		{
			const ETDEquipment BuyId = Info.Id;
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(6.f))
			[
				SNew(SBox)
				.IsEnabled(bCanBuy)
				[
					MakeSmallButton(FText::FromString(FString::Printf(TEXT("%s  %d"), *FTDStrings::GetRaw(TEXT("EQ_UPGRADE")), Price)), [this, BuyId]()
					{
						if (ATDPlayerController* PC = GetPC())
						{
							PC->RequestEquipmentPurchase(BuyId);
						}
						RefreshMenu();
					})
				]
			];
		}

		Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f))
		[
			SNew(SBorder)
			.BorderImage(TDPanelBrush())
			.Padding(FMargin(12.f, 8.f))
			[
				Row
			]
		];
	}

	return BuildMenuFrame(Key(TEXT("MENU_EQUIPMENT")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildJournalPage()
{
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	ATDGameState* GS = GetGS();

	// ---------------------------------------------------------- evidence marks
	Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("JOURNAL_EVIDENCE"))];

	for (int32 Index = 1; Index < static_cast<int32>(ETDEvidence::Count); ++Index)
	{
		const ETDEvidence Evidence = static_cast<ETDEvidence>(Index);
		const ETDEvidenceMark Mark = JournalMarks.Contains(Index) ? JournalMarks[Index] : ETDEvidenceMark::Unknown;
		const bool bPresent = GS && GS->HasEvidence(Evidence);

		FString MarkName;
		switch (Mark)
		{
		case ETDEvidenceMark::Confirmed: MarkName = FTDStrings::GetRaw(TEXT("JOURNAL_MARK_CONFIRMED")); break;
		case ETDEvidenceMark::Possible: MarkName = FTDStrings::GetRaw(TEXT("JOURNAL_MARK_POSSIBLE")); break;
		case ETDEvidenceMark::RuledOut: MarkName = FTDStrings::GetRaw(TEXT("JOURNAL_MARK_RULED")); break;
		default: break;
		}

		const FString Label = FString::Printf(TEXT("%s%s%s"),
			*EvidenceLabel(Evidence),
			bPresent ? TEXT("   [RECORDED]") : TEXT(""),
			MarkName.IsEmpty() ? TEXT("") : *FString::Printf(TEXT("   (%s)"), *MarkName));

		const uint8 MarkIndex = static_cast<uint8>(Index);
		Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 3.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				MakeTextBlock(FText::FromString(Label), 14, bPresent ? TD_Accent : TD_Text)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeSmallButton(FText::FromString(TEXT("✓")), [this, MarkIndex]()
				{
					JournalMarks.Add(MarkIndex, ETDEvidenceMark::Confirmed);
					RefreshMenu();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeSmallButton(FText::FromString(TEXT("?")), [this, MarkIndex]()
				{
					JournalMarks.Add(MarkIndex, ETDEvidenceMark::Possible);
					RefreshMenu();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeSmallButton(FText::FromString(TEXT("✕")), [this, MarkIndex]()
				{
					JournalMarks.Add(MarkIndex, ETDEvidenceMark::RuledOut);
					RefreshMenu();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeSmallButton(FText::FromString(TEXT("•")), [this, MarkIndex]()
				{
					JournalMarks.Remove(MarkIndex);
					RefreshMenu();
				})
			]
		];
	}

	// -------------------------------------------------------- possible entities
	const TArray<FName> Possible = FTDLibrary::FilterEntities(JournalMarks);
	Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("JOURNAL_POSSIBLE_ENTITIES"))];
	Body->AddSlot().AutoHeight()
	[
		MakeTextBlock(FText::FromString(FString::Printf(TEXT("%d / %d"), Possible.Num(), FTDLibrary::Entities().Num())), 16, TD_Accent, true)
	];

	if (Possible.Num() > 0)
	{
		for (const FName& Id : Possible)
		{
			if (const FTDEntityDefinition* Def = FTDLibrary::FindEntity(Id))
			{
				Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f))
				[
					MakeTextBlock(FText::FromString(Def->DisplayName.ToString()), 14, TD_Text)
				];
			}
		}
	}

	// -------------------------------------------------------------- entity db
	Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("JOURNAL_ENTITIES"))];
	for (const FTDEntityDefinition& Entity : FTDLibrary::Entities())
	{
		FString EvidenceList;
		for (ETDEvidence Evidence : Entity.Evidence)
		{
			if (!EvidenceList.IsEmpty())
			{
				EvidenceList += TEXT(", ");
			}
			EvidenceList += EvidenceLabel(Evidence);
		}

		Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f))
		[
			SNew(SBorder)
			.BorderImage(TDPanelBrush())
			.Padding(FMargin(10.f, 6.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[MakeTextBlock(Entity.DisplayName, 15, TD_Accent, true)]
				+ SVerticalBox::Slot().AutoHeight()[MakeTextBlock(FText::FromString(EvidenceList), 12, TD_Dim)]
				+ SVerticalBox::Slot().AutoHeight()[MakeTextBlock(Entity.Lore, 12, TD_Dim)]
				+ SVerticalBox::Slot().AutoHeight()[MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s: %s"), *FTDStrings::GetRaw(TEXT("JOURNAL_TIPS")), *Entity.SignatureBehaviour.ToString())), 12, TD_Text)]
				+ SVerticalBox::Slot().AutoHeight()[MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s: %s"), *FTDStrings::GetRaw(TEXT("EQ_WARD")), *Entity.Weakness.ToString())), 12, TD_Text)]
			]
		];
	}

	// ---------------------------------------------------------------- current
	if (GS)
	{
		Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("JOURNAL_OBJECTIVES"))];
		for (const FTDObjective& Objective : GS->GetObjectives())
		{
			const FString Text = FString::Printf(TEXT("%s  %s"),
				Objective.bCompleted ? TEXT("[x]") : TEXT("[ ]"),
				*FTDStrings::GetRaw(Objective.DescriptionKey.ToString()));
			Body->AddSlot().AutoHeight()[MakeTextBlock(FText::FromString(Text), 14, Objective.bCompleted ? TD_Accent : TD_Text)];
		}
	}

	Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("JOURNAL_CONTROLS"))];
	Body->AddSlot().AutoHeight()[MakeTextBlock(Key(TEXT("JOURNAL_CONTROLS_TEXT")), 13, TD_Dim)];
	Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("JOURNAL_TIPS"))];
	Body->AddSlot().AutoHeight()[MakeTextBlock(Key(TEXT("JOURNAL_TIPS_TEXT")), 13, TD_Dim)];

	return BuildMenuFrame(Key(TEXT("JOURNAL_TITLE")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildSettingsPage()
{
	ATDGameInstance* GameInstance = GetGI();
	if (!GameInstance)
	{
		return BuildMenuFrame(Key(TEXT("MENU_SETTINGS")), SNullWidget::NullWidget);
	}

	FTDProfileSettings* SettingsPtr = &GameInstance->Settings;

	auto Apply = [this]()
	{
		if (ATDGameInstance* GI = GetGI())
		{
			GI->SaveProfile();
		}
		if (ATDPlayerController* PC = GetPC())
		{
			PC->SaveSettings();
		}
	};

	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("SETTINGS_GRAPHICS"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)[MakeTextBlock(Key(TEXT("SETTINGS_QUALITY")), 15, TD_Text)]
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("-")), [this, SettingsPtr]() { SettingsPtr->Quality = FMath::Max(0, SettingsPtr->Quality - 1); GetGI()->ApplySettingsToEngine(); RefreshMenu(); })]
			+ SHorizontalBox::Slot().FillWidth(0.25f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					const TCHAR* Names[] = { TEXT("SETTINGS_QUALITY_LOW"), TEXT("SETTINGS_QUALITY_MED"), TEXT("SETTINGS_QUALITY_HIGH"), TEXT("SETTINGS_QUALITY_ULTRA") };
					const int32 Index = FMath::Clamp(GetGI()->Settings.Quality, 0, 3);
					return Key(Names[Index]);
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
				.ColorAndOpacity(FSlateColor(TD_Accent))
			]
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("+")), [this, SettingsPtr]() { SettingsPtr->Quality = FMath::Min(3, SettingsPtr->Quality + 1); GetGI()->ApplySettingsToEngine(); RefreshMenu(); })]
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeValueRow(TEXT("SETTINGS_FPS"), [this]() { return FText::AsNumber(GetGI()->Settings.FrameRateLimit); },
				[this, Apply](int32 Step)
				{
					static const int32 Options[] = { 30, 45, 60, 90, 120 };
					int32 Index = 2;
					for (int32 i = 0; i < 5; ++i) { if (Options[i] == GetGI()->Settings.FrameRateLimit) { Index = i; } }
					Index = FMath::Clamp(Index + Step, 0, 4);
					GetGI()->Settings.FrameRateLimit = Options[Index];
					Apply();
					RefreshMenu();
				})
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_RESOLUTION"),
				[this]() { return GetGI()->Settings.ResolutionScale / 100.f; },
				[this, Apply](float Value) { GetGI()->Settings.ResolutionScale = FMath::RoundToFloat(Value * 100.f / 5.f) * 5.f; Apply(); },
				0.5f, 1.f)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeValueRow(TEXT("SETTINGS_SHADOWS"), [this]() { return FText::AsNumber(GetGI()->Settings.ShadowQuality); },
				[this, SettingsPtr, Apply](int32 Step) { SettingsPtr->ShadowQuality = FMath::Clamp(SettingsPtr->ShadowQuality + Step, 0, 3); Apply(); RefreshMenu(); })
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeValueRow(TEXT("SETTINGS_EFFECTS"), [this]() { return FText::AsNumber(GetGI()->Settings.EffectsQuality); },
				[this, SettingsPtr, Apply](int32 Step) { SettingsPtr->EffectsQuality = FMath::Clamp(SettingsPtr->EffectsQuality + Step, 0, 3); Apply(); RefreshMenu(); })
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeValueRow(TEXT("SETTINGS_VIEWDIST"), [this]() { return FText::AsNumber(GetGI()->Settings.ViewDistanceQuality); },
				[this, SettingsPtr, Apply](int32 Step) { SettingsPtr->ViewDistanceQuality = FMath::Clamp(SettingsPtr->ViewDistanceQuality + Step, 0, 3); Apply(); RefreshMenu(); })
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("SETTINGS_AUDIO"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_MASTER"), [this]() { return GetGI()->Settings.MasterVolume; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->MasterVolume = Value; Apply(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_MUSIC"), [this]() { return GetGI()->Settings.MusicVolume; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->MusicVolume = Value; Apply(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_SFX"), [this]() { return GetGI()->Settings.EffectsVolume; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->EffectsVolume = Value; Apply(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_VOICE"), [this]() { return GetGI()->Settings.VoiceVolume; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->VoiceVolume = Value; Apply(); })
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("SETTINGS_CONTROLS"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_SENS"), [this]() { return GetGI()->Settings.LookSensitivity; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->LookSensitivity = Value; Apply(); }, 0.2f, 2.f)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_BUTTONS"), [this]() { return GetGI()->Settings.TouchButtonScale; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->TouchButtonScale = Value; Apply(); RefreshMenu(); }, 0.7f, 1.4f)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_HUDOPACITY"), [this]() { return GetGI()->Settings.HudOpacity; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->HudOpacity = Value; Apply(); }, 0.2f, 1.f)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(TEXT("SETTINGS_INVERT"), [this]() { return GetGI()->Settings.bInvertY; },
				[this, SettingsPtr, Apply](bool bValue) { SettingsPtr->bInvertY = bValue; Apply(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(TEXT("SETTINGS_VIBRATION"), [this]() { return GetGI()->Settings.bVibration; },
				[this, SettingsPtr, Apply](bool bValue) { SettingsPtr->bVibration = bValue; Apply(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(TEXT("SETTINGS_PTT"), [this]() { return GetGI()->Settings.bPushToTalk; },
				[this, SettingsPtr, Apply](bool bValue) { SettingsPtr->bPushToTalk = bValue; Apply(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(TEXT("SETTINGS_MUTE"), [this]() { return GetGI()->Settings.bMicMuted; },
				[this, SettingsPtr, Apply](bool bValue) { SettingsPtr->bMicMuted = bValue; Apply(); })
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("SETTINGS_ACCESSIBILITY"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(TEXT("SETTINGS_SUBTITLES"), [this]() { return GetGI()->Settings.bSubtitles; },
				[this, SettingsPtr, Apply](bool bValue) { SettingsPtr->bSubtitles = bValue; Apply(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_SUBTITLE_SCALE"), [this]() { return GetGI()->Settings.SubtitleScale; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->SubtitleScale = Value; Apply(); }, 0.7f, 1.6f)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSliderRow(TEXT("SETTINGS_BRIGHTNESS"), [this]() { return GetGI()->Settings.Brightness; },
				[this, SettingsPtr, Apply](float Value) { SettingsPtr->Brightness = Value; Apply(); }, 0.6f, 1.6f)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(TEXT("SETTINGS_SHAKE"), [this]() { return GetGI()->Settings.bCameraShake; },
				[this, SettingsPtr, Apply](bool bValue) { SettingsPtr->bCameraShake = bValue; Apply(); })
		]

		+ SVerticalBox::Slot().AutoHeight()[MakeSectionHeader(TEXT("SETTINGS_LANGUAGE"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[
				MakeSmallButton(FText::FromString(TEXT("English")), [this]()
				{
					if (ATDGameInstance* GI = GetGI())
					{
						GI->SetLanguage(TEXT("en"));
						ApplyLanguageChange();
					}
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeSmallButton(FText::FromString(TEXT("فارسی")), [this]()
				{
					if (ATDGameInstance* GI = GetGI())
					{
						GI->SetLanguage(TEXT("fa"));
						ApplyLanguageChange();
					}
				})
			]
		];

	return BuildMenuFrame(Key(TEXT("MENU_SETTINGS")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildStatsPage()
{
	ATDGameInstance* GameInstance = GetGI();
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);

	auto AddStat = [&Body](const TCHAR* LabelKey, const FString& Value)
	{
		Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[MakeTextBlock(Key(LabelKey), 15, TD_Text)]
			+ SHorizontalBox::Slot().AutoWidth()[MakeTextBlock(FText::FromString(Value), 15, TD_Accent, true)]
		];
	};

	if (GameInstance)
	{
		AddStat(TEXT("STATS_INVESTIGATIONS"), FString::FromInt(GameInstance->Profile.Investigations));
		AddStat(TEXT("STATS_EVIDENCE"), FString::FromInt(GameInstance->Profile.EvidenceFound));
		AddStat(TEXT("STATS_DEATHS"), FString::FromInt(GameInstance->Profile.Deaths));
		AddStat(TEXT("STATS_HUNTS"), FString::FromInt(GameInstance->Profile.HuntsSurvived));
		AddStat(TEXT("STATS_MONEY"), FString::FromInt(GameInstance->Profile.Money));
		AddStat(TEXT("STATS_XP"), FString::FromInt(GameInstance->Profile.XP));
		AddStat(TEXT("STATS_LEVEL"), FString::FromInt(GameInstance->Profile.Level));
		AddStat(TEXT("STATS_PLAYTIME"), FString::Printf(TEXT("%.0f min"), GameInstance->Profile.TotalPlaySeconds / 60.0));
	}
	else
	{
		Body->AddSlot().AutoHeight()[MakeTextBlock(Key(TEXT("JOURNAL_NO_EVIDENCE")), 14, TD_Dim)];
	}

	return BuildMenuFrame(Key(TEXT("STATS_TITLE")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildCreditsPage()
{
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 10.f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("TILL DIE")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 40))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.84f, 0.78f)))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 26.f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Created by GHOST")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
			.ColorAndOpacity(FSlateColor(TD_Text))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 18.f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Telegram")))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
			.ColorAndOpacity(FSlateColor(TD_Dim))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("@Mah_S_5")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
			.ColorAndOpacity(FSlateColor(TD_Accent))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 34.f))
		[
			SNew(STextBlock)
			.Text(Key(TEXT("CREDITS_ENGINE")))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
			.ColorAndOpacity(FSlateColor(TD_Dim))
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(Key(TEXT("CREDITS_THANKS")))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
			.ColorAndOpacity(FSlateColor(TD_Dim))
		];

	return BuildMenuFrame(Key(TEXT("CREDITS_TITLE")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildLobbyPage()
{
	ATDGameState* GS = GetGS();
	ATDGameInstance* GameInstance = GetGI();
	ATDPlayerState* MyState = GetPC() ? GetPC()->GetPlayerState<ATDPlayerState>() : nullptr;

	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);

	// Mission summary + host IP.
	Body->AddSlot().AutoHeight()
	[
		MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s   •   %s   •   %s %s"),
			GS ? *FTDLocations::NameOf(GS->GetMissionConfig().MapIndex) : TEXT("-"),
			GS ? *FTDLibrary::DifficultyName(GS->GetMissionConfig().Difficulty) : TEXT("-"),
			*FTDStrings::GetRaw(TEXT("HOST_IP")),
			GameInstance ? *GameInstance->GetLocalIPv4() : TEXT("-"))), 15, TD_Text)
	];

	// Player slots.
	Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("LOBBY_TITLE"))];
	if (GS)
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS);
			if (!TDPState)
			{
				continue;
			}

			const bool bHost = TDPState->IsHostPlayer();
			const FString ReadyText = TDPState->IsReady() ? FTDStrings::GetRaw(TEXT("LOBBY_READY")) : FTDStrings::GetRaw(TEXT("LOBBY_NOT_READY"));

			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s%s"), *TDPState->GetPlayerName(), bHost ? TEXT("  [HOST]") : TEXT(""))), 15, TD_Text, bHost)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeTextBlock(FText::FromString(ReadyText), 13, TDPState->IsReady() ? TD_Accent : TD_Dim)
				];

			if (MyState && MyState->IsHostPlayer() && !bHost)
			{
				ATDPlayerState* Target = TDPState;
				Row->AddSlot().AutoWidth().Padding(FMargin(10.f, 0.f, 0.f, 0.f))
				[
					MakeSmallButton(Key(TEXT("HOST_KICK")), [this, Target]()
					{
						if (ATDPlayerController* PC = GetPC())
						{
							PC->RequestKick(Target);
						}
					})
				];
			}

			Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 3.f))
			[
				SNew(SBorder)
				.BorderImage(TDPanelBrush())
				.Padding(FMargin(12.f, 7.f))
				[
					Row
				]
			];
		}
	}

	// Host mission controls.
	if (MyState && MyState->IsHostPlayer())
	{
		Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("HOST_MAP"))];
		Body->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("<")), [this]()
			{
				if (ATDPlayerController* PC = GetPC())
				{
					const ATDGameState* State = GetGS();
					const int32 Current = State ? State->GetMissionConfig().MapIndex : 0;
					PC->RequestSetLobbyConfig(static_cast<uint8>((Current + FTDLocations::Count() - 1) % FTDLocations::Count()),
						State ? State->GetMissionConfig().Difficulty : ETDDifficulty::Standard);
				}
				LastLobbySignature.Reset();
			})]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					const ATDGameState* State = GetGS();
					return FText::FromString(State ? FTDLocations::NameOf(State->GetMissionConfig().MapIndex) : TEXT("-"));
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
				.ColorAndOpacity(FSlateColor(TD_Accent))
			]
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT(">")), [this]()
			{
				if (ATDPlayerController* PC = GetPC())
				{
					const ATDGameState* State = GetGS();
					const int32 Current = State ? State->GetMissionConfig().MapIndex : 0;
					PC->RequestSetLobbyConfig(static_cast<uint8>((Current + 1) % FTDLocations::Count()),
						State ? State->GetMissionConfig().Difficulty : ETDDifficulty::Standard);
				}
				LastLobbySignature.Reset();
			})]
		];

		Body->AddSlot().AutoHeight()[MakeSectionHeader(TEXT("HOST_DIFFICULTY"))];
		Body->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("<")), [this]()
			{
				if (ATDPlayerController* PC = GetPC())
				{
					const ATDGameState* State = GetGS();
					const ETDDifficulty Current = State ? State->GetMissionConfig().Difficulty : ETDDifficulty::Standard;
					PC->RequestSetLobbyConfig(State ? State->GetMissionConfig().MapIndex : 0,
						static_cast<ETDDifficulty>((static_cast<int32>(Current) + 3) % 4));
				}
				LastLobbySignature.Reset();
			})]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					const ATDGameState* State = GetGS();
					return FText::FromString(State ? FTDLibrary::DifficultyName(State->GetMissionConfig().Difficulty) : TEXT("-"));
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
				.ColorAndOpacity(FSlateColor(TD_Accent))
			]
			+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT(">")), [this]()
			{
				if (ATDPlayerController* PC = GetPC())
				{
					const ATDGameState* State = GetGS();
					const ETDDifficulty Current = State ? State->GetMissionConfig().Difficulty : ETDDifficulty::Standard;
					PC->RequestSetLobbyConfig(State ? State->GetMissionConfig().MapIndex : 0,
						static_cast<ETDDifficulty>((static_cast<int32>(Current) + 1) % 4));
				}
				LastLobbySignature.Reset();
			})]
		];
	}

	// Actions.
	Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 16.f))
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(4.f))
		[
			MakeMenuButton(TEXT("LOBBY_READY"), [this]()
			{
				ATDPlayerState* State = GetPC() ? GetPC()->GetPlayerState<ATDPlayerState>() : nullptr;
				if (State && GetPC())
				{
					GetPC()->RequestReady(!State->IsReady());
				}
				RefreshMenu();
			}, true)
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(4.f))
		[
			MakeMenuButton(TEXT("LOBBY_LOADOUT"), [this]() { SetPage(static_cast<uint8>(ETDPage::Equipment)); })
		]
	];

	if (MyState && MyState->IsHostPlayer())
	{
		Body->AddSlot().AutoHeight()
		[
			MakeMenuButton(TEXT("HOST_START"), [this]()
			{
				if (ATDPlayerController* PC = GetPC())
				{
					PC->RequestStartMission();
				}
			}, true)
		];
	}

	Body->AddSlot().AutoHeight()
	[
		MakeMenuButton(TEXT("MENU_LEAVE"), [this]()
		{
			if (ATDPlayerController* PC = GetPC())
			{
				PC->LeaveToMenu();
			}
		})
	];

	return BuildMenuFrame(Key(TEXT("LOBBY_TITLE")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildResultsPage()
{
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);

	Body->AddSlot().AutoHeight()
	[
		MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s: %s"),
			*FTDStrings::GetRaw(TEXT("RESULTS_ENTITY")), *ResultData.EntityName)), 18, TD_Text, true)
	];

	Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 10.f))[MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s: %d / %d"),
		*FTDStrings::GetRaw(TEXT("RESULTS_EVIDENCE")), ResultData.EvidenceCount, ResultData.EvidenceTotal)), 16, TD_Text)];

	Body->AddSlot().AutoHeight()[MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s: %d / %d"),
		*FTDStrings::GetRaw(TEXT("RESULTS_OBJECTIVES")), ResultData.ObjectivesCompleted, ResultData.ObjectivesTotal)), 16, TD_Text)];

	Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 10.f))
	[
		MakeTextBlock(FText::FromString(ResultData.bSurvived ? FTDStrings::GetRaw(TEXT("RESULTS_SURVIVED")) : FTDStrings::GetRaw(TEXT("RESULTS_DIED"))),
			18, ResultData.bSurvived ? TD_Accent : TD_Danger, true)
	];

	Body->AddSlot().AutoHeight()[MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s: $%d"),
		*FTDStrings::GetRaw(TEXT("RESULTS_MONEY")), ResultData.Money)), 16, TD_Text)];

	Body->AddSlot().AutoHeight()[MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s: %d"),
		*FTDStrings::GetRaw(TEXT("RESULTS_XP")), ResultData.XP)), 16, TD_Text)];

	Body->AddSlot().AutoHeight().Padding(FMargin(0.f, 16.f))
	[
		MakeTextBlock(FText::FromString(FString::Printf(TEXT("%s: %s"),
			*FTDStrings::GetRaw(TEXT("RESULTS_RATING")), *ResultData.Rating)), 34, TD_Accent, true)
	];

	Body->AddSlot().AutoHeight()
	[
		MakeMenuButton(TEXT("RESULTS_CONTINUE"), [this]()
		{
			SetPage(static_cast<uint8>(ETDPage::None));
		}, true)
	];

	return BuildMenuFrame(Key(TEXT("RESULTS_TITLE")), Body);
}

TSharedRef<SWidget> STillDieRoot::BuildPausePage()
{
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_CLOSE"), [this]() { TogglePause(); }, true)]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_JOURNAL"), [this]() { ToggleJournal(); })]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_SETTINGS"), [this]() { SetPage(static_cast<uint8>(ETDPage::Settings)); })]
		+ SVerticalBox::Slot().AutoHeight()[MakeMenuButton(TEXT("MENU_LEAVE"), [this]()
		{
			if (ATDPlayerController* PC = GetPC())
			{
				PC->LeaveToMenu();
			}
		})];

	return BuildMenuFrame(Key(TEXT("MENU_SETTINGS")), Body);
}

// ---------------------------------------------------------------------------
// HUD
// ---------------------------------------------------------------------------

TSharedRef<SWidget> STillDieRoot::BuildHUD()
{
	const TWeakObjectPtr<ATDPlayerController> WeakPC = Controller;

	auto StylePanel = [](TSharedRef<SWidget> Content)
	{
		return SNew(SBorder)
			.BorderImage(TDHudBrush())
			.Padding(FMargin(12.f, 8.f))
			[
				Content
			];
	};

	TSharedRef<SOverlay> HUD = SNew(SOverlay)

		// Look area (lowest layer so buttons win the hit test).
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SNew(STDLookArea)
			.PlayerController(WeakPC)
		]

		// Top-left: phase, objectives, team.
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(18.f, 16.f))
		[
			StylePanel(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return GetPhaseText(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
					.ColorAndOpacity(FSlateColor(TD_Accent))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return GetObjectivesText(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					.ColorAndOpacity(FSlateColor(TD_Text))
					.AutoWrapText(true)
				]
			)
		]

		// Top-right: evidence, readout, sanity, power, pause.
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(18.f, 16.f))
		[
			StylePanel(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return GetEvidenceText(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
					.ColorAndOpacity(FSlateColor(TD_Text))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return GetEquipmentReadout(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					.ColorAndOpacity(FSlateColor(TD_Accent))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return GetEquipmentReadoutSub(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					.ColorAndOpacity(FSlateColor(TD_Dim))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 8.f, 0.f, 2.f))
				[
					SNew(SBox).WidthOverride(180.f)
					[
						SNew(SProgressBar)
						.Percent_Lambda([this]() { return GetSanityPercent(); })
						.FillColorAndOpacity(FLinearColor(0.62f, 0.72f, 0.86f, 0.9f))
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return GetSanityText(); })
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
					.ColorAndOpacity(FSlateColor(TD_Dim))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]() {
							const ATDGameState* GS = GetGS();
							return FText::FromString(FString::Printf(TEXT("%s: %s"),
								*FTDStrings::GetRaw(TEXT("HUD_POWER")),
								GS && GS->IsPowerOn() ? TEXT("ON") : TEXT("OFF")));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
						.ColorAndOpacity(FSlateColor(TD_Dim))
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						MakeSmallButton(FText::FromString(TEXT("II")), [this]() { TogglePause(); })
					]
				]
			)
		]

		// Top-centre: hunt warning and toast.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 22.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(Key(TEXT("HUD_HUNT")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 26))
				.ColorAndOpacity_Lambda([this]()
				{
					const float Pulse = 0.55f + 0.45f * FMath::Abs(FMath::Sin(GetGS() && GetGS()->GetWorld() ? GetGS()->GetWorld()->GetTimeSeconds() * 4.f : 0.f));
					return FSlateColor(FLinearColor(0.85f, 0.12f, 0.1f, Pulse));
				})
				.Visibility_Lambda([this]()
				{
					const ATDGameState* GS = GetGS();
					return GS && (GS->IsHuntActive() || GS->IsHuntWarning()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 8.f))
			[
				SNew(SBorder)
				.BorderImage(TDHudBrush())
				.Padding(FMargin(18.f, 8.f))
				.Visibility_Lambda([this]() { return ToastTimer > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return ToastMessage; })
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
					.ColorAndOpacity(FSlateColor(TD_Text))
				]
			]
		]

		// Bottom-centre: prompt, subtitles, spectator controls.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 0.f, 150.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					const ATDPlayerController* PC = GetPC();
					return PC ? PC->GetCachedPrompt() : FText::GetEmpty();
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
				.ColorAndOpacity(FSlateColor(TD_Accent))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 8.f))
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetSubtitleText(); })
				.Visibility_Lambda([this]() { return GetSubtitleVisibility(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.82f, 0.85f, 0.9f)))
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				.Visibility_Lambda([this]()
				{
					const ATDPlayerController* PC = GetPC();
					return PC && PC->IsSpectating() ? EVisibility::Visible : EVisibility::Collapsed;
				})
				+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT("<")), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->CycleSpectator(-1); } })]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10.f, 0.f))
				[
					MakeTextBlock(Key(TEXT("HUD_SPECTATING")), 13, TD_Dim)
				]
				+ SHorizontalBox::Slot().AutoWidth()[MakeSmallButton(FText::FromString(TEXT(">")), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->CycleSpectator(1); } })]
			]
		]

		// Bottom-left: joystick, sanity bar, dead message.
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(24.f, 0.f, 0.f, 34.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))
			[
				SNew(SBox).WidthOverride(210.f)
				[
					SNew(SProgressBar)
					.Percent_Lambda([this]() { return GetBatteryPercent(); })
					.FillColorAndOpacity(FLinearColor(0.8f, 0.66f, 0.32f, 0.85f))
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).WidthOverride(230.f).HeightOverride(230.f)
				[
					SNew(STDVirtualJoystick)
					.PlayerController(WeakPC)
					.Diameter(230.f)
				]
			]
		]

		// Bottom-right: touch buttons.
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 22.f, 26.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[MakeTouchButton(TEXT("INT_USE"), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchUseEquipment(true); } }, [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchUseEquipment(false); } }, TD_Text)]
				+ SHorizontalBox::Slot().AutoWidth()[MakeTouchButton(TEXT("INT_OPEN"), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchInteract(); } }, nullptr, TD_Text)]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[MakeTouchButton(TEXT("HUD_TEAM"), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchSprint(true); } }, [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchSprint(false); } }, TD_Dim)]
				+ SHorizontalBox::Slot().AutoWidth()[MakeTouchButton(TEXT("EQ_FLASHLIGHT"), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchFlashlight(); } }, nullptr, TD_Text)]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[MakeTouchButton(TEXT("HUD_HIDE"), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchCrouch(); } }, nullptr, TD_Dim)]
				+ SHorizontalBox::Slot().AutoWidth()[MakeTouchButton(TEXT("MENU_JOURNAL"), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->ToggleJournal(); } }, nullptr, TD_Text)]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[MakeTouchButton(TEXT("SETTINGS_VIBRATION"), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchPushToTalk(true); } }, [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchPushToTalk(false); } }, TD_Accent)]
				+ SHorizontalBox::Slot().AutoWidth()[MakeTouchButton(TEXT("EQ_DROP"), [this]() { if (ATDPlayerController* PC = GetPC()) { PC->TouchDrop(); } }, nullptr, TD_Dim)]
			]
		];

	HUD->SetVisibility(MakeAttributeLambda([this]() { return GetHUDVisibility(); }));
	return HUD;
}

// ---------------------------------------------------------------------------
// HUD data
// ---------------------------------------------------------------------------

FText STillDieRoot::GetObjectivesText() const
{
	const ATDGameState* GS = GetGS();
	if (!GS)
	{
		return FText::GetEmpty();
	}

	FString Text = FTDStrings::GetRaw(TEXT("HUD_OBJECTIVES")) + TEXT("\n");
	for (const FTDObjective& Objective : GS->GetObjectives())
	{
		Text += FString::Printf(TEXT("%s %s\n"), Objective.bCompleted ? TEXT("✓") : TEXT("•"),
			*FTDStrings::GetRaw(Objective.DescriptionKey.ToString()));
	}

	if (GS->GetPhase() == ETDMatchPhase::Extraction)
	{
		Text += FString::Printf(TEXT("\n%s  %.0fs"), *FTDStrings::GetRaw(TEXT("HUD_EXIT_HINT")), GS->GetPhaseTimeLeft());
	}
	return FText::FromString(Text);
}

FText STillDieRoot::GetEvidenceText() const
{
	const ATDGameState* GS = GetGS();
	if (!GS)
	{
		return FText::GetEmpty();
	}

	FString Text = FTDStrings::GetRaw(TEXT("HUD_EVIDENCE")) + TEXT("\n");
	for (int32 Index = 1; Index < static_cast<int32>(ETDEvidence::Count); ++Index)
	{
		const ETDEvidence Evidence = static_cast<ETDEvidence>(Index);
		if (GS->HasEvidence(Evidence))
		{
			Text += TEXT("✓ ") + EvidenceLabel(Evidence) + TEXT("\n");
		}
	}
	return FText::FromString(Text);
}

FText STillDieRoot::GetSubtitleText() const
{
	const ATDGameState* GS = GetGS();
	if (!GS || GS->GetSubtitleKey().IsNone() || !GetGI() || !GetGI()->Settings.bSubtitles)
	{
		return FText::GetEmpty();
	}
	return FTDStrings::Get(*GS->GetSubtitleKey().ToString());
}

EVisibility STillDieRoot::GetSubtitleVisibility() const
{
	return (SubtitleTimer > 0.f && GetSubtitleText().IsEmpty() == false) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

FText STillDieRoot::GetPhaseText() const
{
	const ATDGameState* GS = GetGS();
	if (!GS)
	{
		return FText::GetEmpty();
	}
	switch (GS->GetPhase())
	{
	case ETDMatchPhase::Preparation: return Key(TEXT("PHASE_PREP"));
	case ETDMatchPhase::Investigation: return Key(TEXT("PHASE_INVESTIGATION"));
	case ETDMatchPhase::Extraction: return Key(TEXT("PHASE_EXTRACTION"));
	case ETDMatchPhase::Results: return Key(TEXT("PHASE_RESULTS"));
	default: return Key(TEXT("LOBBY_TITLE"));
	}
}

FText STillDieRoot::GetSanityText() const
{
	const ATDCharacter* Character = GetCharacter();
	if (!Character)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("%s  %.0f%%"), *FTDStrings::GetRaw(TEXT("HUD_SANITY")), Character->GetSanityNormalized() * 100.f));
}

float STillDieRoot::GetSanityPercent() const
{
	const ATDCharacter* Character = GetCharacter();
	return Character ? Character->GetSanityNormalized() : 1.f;
}

FText STillDieRoot::GetBatteryText() const
{
	const ATDCharacter* Character = GetCharacter();
	if (!Character || !Character->GetEquipmentActor())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("%s  %.0f%%"), *FTDStrings::GetRaw(TEXT("HUD_BATTERY")), Character->GetEquipmentActor()->GetBatteryPercent()));
}

float STillDieRoot::GetBatteryPercent() const
{
	const ATDCharacter* Character = GetCharacter();
	if (!Character || !Character->GetEquipmentActor())
	{
		return 0.f;
	}
	return Character->GetEquipmentActor()->GetBatteryPercent() / 100.f;
}

FText STillDieRoot::GetEquipmentReadout() const
{
	const ATDCharacter* Character = GetCharacter();
	if (!Character)
	{
		return FText::GetEmpty();
	}

	const ATDEquipmentActor* Equipment = Character->GetEquipmentActor();
	const FString Name = FTDLibrary::EquipmentName(Character->GetCurrentEquipment());
	if (!Equipment)
	{
		return FText::FromString(Name);
	}
	return FText::FromString(FString::Printf(TEXT("%s%s%s"), *Name,
		Equipment->GetReadoutText().IsEmpty() ? TEXT("") : TEXT("  •  "), *Equipment->GetReadoutText()));
}

FText STillDieRoot::GetEquipmentReadoutSub() const
{
	const ATDCharacter* Character = GetCharacter();
	const ATDEquipmentActor* Equipment = Character ? Character->GetEquipmentActor() : nullptr;
	if (!Equipment)
	{
		return FText::GetEmpty();
	}

	FString Sub = Equipment->GetReadoutSubtext();
	if (const ATDEquipment_VideoCamera* Video = Cast<ATDEquipment_VideoCamera>(Equipment))
	{
		if (Video->IsMonitoring())
		{
			Sub = TEXT("LIVE FEED ACTIVE");
		}
	}
	return FText::FromString(Sub);
}

FText STillDieRoot::GetPlayerListText() const
{
	const ATDGameState* GS = GetGS();
	if (!GS)
	{
		return FText::GetEmpty();
	}

	FString Text = FTDStrings::GetRaw(TEXT("HUD_TEAM")) + TEXT("\n");
	for (APlayerState* PS : GS->PlayerArray)
	{
		const ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS);
		if (!TDPState)
		{
			continue;
		}
		const TCHAR* Status = TEXT("");
		switch (TDPState->GetStatus())
		{
		case ETDPlayerStatus::Dead: Status = TEXT("  [X]"); break;
		case ETDPlayerStatus::Escaped: Status = TEXT("  [OUT]"); break;
		default: break;
		}
		Text += TDPState->GetPlayerName() + FString(Status) + TEXT("\n");
	}
	return FText::FromString(Text);
}

FText STillDieRoot::GetLobbySignature() const
{
	const ATDGameState* GS = GetGS();
	if (!GS)
	{
		return FText::GetEmpty();
	}

	FString Signature = FString::Printf(TEXT("%d|%d|"), static_cast<int32>(GS->GetPhase()), GS->GetMissionConfig().MapIndex);
	Signature += FString::FromInt(GS->GetMissionConfig().Difficulty);
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (const ATDPlayerState* TDPState = Cast<ATDPlayerState>(PS))
		{
			Signature += FString::Printf(TEXT("%s:%d:%d|"), *TDPState->GetPlayerName(), TDPState->IsReady() ? 1 : 0, static_cast<int32>(TDPState->GetStatus()));
		}
	}
	return FText::FromString(Signature);
}

FText STillDieRoot::GetToastText() const
{
	return ToastMessage;
}

EVisibility STillDieRoot::GetMenuVisibility() const
{
	return IsModalOpen() ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility STillDieRoot::GetHUDVisibility() const
{
	if (IsModalOpen())
	{
		return EVisibility::Collapsed;
	}
	return IsInMission() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
}

// ---------------------------------------------------------------------------
// State handling
// ---------------------------------------------------------------------------

bool STillDieRoot::IsModalOpen() const
{
	return CurrentPage != ETDPage::None || bJournalOpen || bPauseOpen;
}

void STillDieRoot::SetPage(uint8 Page)
{
	CurrentPage = static_cast<ETDPage>(Page);
	if (CurrentPage == ETDPage::Journal)
	{
		bJournalOpen = true;
	}
	else if (CurrentPage != ETDPage::Pause)
	{
		bJournalOpen = false;
	}
	if (CurrentPage == ETDPage::Pause)
	{
		bPauseOpen = true;
	}
	else if (CurrentPage != ETDPage::None)
	{
		bPauseOpen = false;
	}

	RefreshMenu();
}

void STillDieRoot::ToggleJournal()
{
	if (bJournalOpen)
	{
		bJournalOpen = false;
		CurrentPage = ETDPage::None;
	}
	else
	{
		bJournalOpen = true;
		CurrentPage = ETDPage::Journal;
	}
	RefreshMenu();
}

void STillDieRoot::TogglePause()
{
	if (bPauseOpen)
	{
		bPauseOpen = false;
		CurrentPage = ETDPage::None;
	}
	else
	{
		bPauseOpen = true;
		CurrentPage = ETDPage::Pause;
	}
	RefreshMenu();
}

void STillDieRoot::ShowToast(const FText& Message)
{
	ToastMessage = Message;
	ToastTimer = 4.5f;
}

void STillDieRoot::ShowResult(const FTDMissionResult& Result)
{
	ResultData = Result;
	bHasResult = true;
	SetPage(static_cast<uint8>(ETDPage::Results));
}

void STillDieRoot::RefreshMenu()
{
	if (!MenuLayer.IsValid())
	{
		return;
	}

	MenuLayer->ClearChildren();
	if (!IsModalOpen())
	{
		return;
	}

	ETDPage PageToBuild = CurrentPage;
	if (PageToBuild == ETDPage::None)
	{
		PageToBuild = ETDPage::Main;
	}

	TSharedPtr<SWidget> PageWidget;
	switch (PageToBuild)
	{
	case ETDPage::Main: PageWidget = BuildMainMenuPage(); break;
	case ETDPage::Host: PageWidget = BuildHostPage(); break;
	case ETDPage::Join: PageWidget = BuildJoinPage(); break;
	case ETDPage::Equipment: PageWidget = BuildEquipmentPage(); break;
	case ETDPage::Journal: PageWidget = BuildJournalPage(); break;
	case ETDPage::Settings: PageWidget = BuildSettingsPage(); break;
	case ETDPage::Stats: PageWidget = BuildStatsPage(); break;
	case ETDPage::Credits: PageWidget = BuildCreditsPage(); break;
	case ETDPage::Lobby: PageWidget = BuildLobbyPage(); break;
	case ETDPage::Results: PageWidget = BuildResultsPage(); break;
	case ETDPage::Pause: PageWidget = BuildPausePage(); break;
	default: PageWidget = BuildMainMenuPage(); break;
	}

	if (PageWidget.IsValid())
	{
		MenuLayer->AddSlot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			PageWidget.ToSharedRef()
		];
	}

	MenuLayer->SetVisibility(GetMenuVisibility());
}

void STillDieRoot::RebuildCurrentPage()
{
	RefreshMenu();
}

void STillDieRoot::RefreshLoadoutFromPlayer()
{
	if (LoadoutInitialised > 0)
	{
		return;
	}

	ATDPlayerState* PS = GetPC() ? GetPC()->GetPlayerState<ATDPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}

	Loadout = PS->GetLoadout();
	if (Loadout.Num() == 0)
	{
		Loadout = { ETDEquipment::Flashlight, ETDEquipment::EMFReader, ETDEquipment::Thermometer, ETDEquipment::WritingBook };
	}
	LoadoutInitialised = 1;
}

void STillDieRoot::ApplyLanguageChange()
{
	RefreshMenu();
}

void STillDieRoot::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	if (ToastTimer > 0.f)
	{
		ToastTimer = FMath::Max(0.f, ToastTimer - InDeltaTime);
	}

	// Subtitles live for a few seconds after the replicated key changes.
	if (const ATDGameState* GS = GetGS())
	{
		if (GS->GetSubtitleKey() != LastSubtitleKey && !GS->GetSubtitleKey().IsNone())
		{
			LastSubtitleKey = GS->GetSubtitleKey();
			SubtitleTimer = 6.f;
		}
	}
	if (SubtitleTimer > 0.f)
	{
		SubtitleTimer = FMath::Max(0.f, SubtitleTimer - InDeltaTime);
	}

	// React to phase changes.
	const ATDGameState* GS = GetGS();
	if (GS && GS->GetPhase() != LastPhase)
	{
		LastPhase = GS->GetPhase();

		if (LastPhase == ETDMatchPhase::Lobby)
		{
			CurrentPage = IsLobby() ? ETDPage::Lobby : ETDPage::Main;
			bJournalOpen = false;
			bPauseOpen = false;
			RefreshMenu();
		}
		else if (LastPhase == ETDMatchPhase::Results)
		{
			CurrentPage = ETDPage::Results;
			RefreshMenu();
		}
		else
		{
			CurrentPage = ETDPage::None;
			bJournalOpen = false;
			bPauseOpen = false;
			RefreshMenu();
		}
	}

	// Refresh the lobby as players ready up.
	if (CurrentPage == ETDPage::Lobby)
	{
		LobbyRefreshTimer += InDeltaTime;
		if (LobbyRefreshTimer > 1.f)
		{
			LobbyRefreshTimer = 0.f;
			const FString Signature = GetLobbySignature().ToString();
			if (Signature != LastLobbySignature)
			{
				LastLobbySignature = Signature;
				RefreshMenu();
			}
		}
		RefreshLoadoutFromPlayer();
	}

	// Local video camera monitoring keeps its render target active only while
	// the feed is actually on screen.
	if (ATDCharacter* Character = GetCharacter())
	{
		if (ATDEquipment_VideoCamera* Video = Cast<ATDEquipment_VideoCamera>(Character->GetEquipmentActor()))
		{
			const bool bShouldMonitor = IsInMission() && !IsModalOpen() && Video->IsPlacedInWorld();
			if (Video->IsMonitoring() != bShouldMonitor)
			{
				Video->SetMonitoringLocal(bShouldMonitor);
			}
		}
	}
}
