// Everything that fills the screen: the morning report, the reception computer and the staff meeting.
#include "RDGameMode.h"
#include "RDController.h"
#include "RDControls.h"
#include "RDHotel.h"
#include "RDPlayer.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor Cream(1.0f, 0.93f, 0.75f);
	const FLinearColor Yellow(1.0f, 0.75f, 0.1f);
	const FLinearColor Grey(0.62f, 0.62f, 0.62f);
	const FLinearColor Ink(0.01f, 0.01f, 0.05f);
	const FLinearColor Link(0.0f, 0.02f, 0.75f);
	const FLinearColor Beige(0.52f, 0.50f, 0.44f);

	TArray<const ARDPlayer*> StaffList(const UObject* World)
	{
		TArray<const ARDPlayer*> People;
		for (TActorIterator<ARDPlayer> It(World->GetWorld()); It; ++It)
		{
			if (It->IsStaff())
			{
				People.Add(*It);
			}
		}
		People.Sort([](const ARDPlayer& A, const ARDPlayer& B) { return A.GetStaffNumber() < B.GetStaffNumber(); });
		return People;
	}
}

float ARDHUD::Print(const FString& Text, float X, float Y, const FLinearColor& Colour, float Size)
{
	const float Scale = Size * FMath::Max(0.8f, Canvas->ClipY / 720.0f);
	DrawText(Text, Colour, X, Y, GEngine->GetMediumFont(), Scale);
	float Wide = 0.0f;
	float Tall = 0.0f;
	GetTextSize(Text, Wide, Tall, GEngine->GetMediumFont(), Scale);
	return Wide;
}

float ARDHUD::PrintWrapped(const FString& Text, float X, float Y, float Wide, const FLinearColor& Colour, float Size)
{
	const float Scale = Size * FMath::Max(0.8f, Canvas->ClipY / 720.0f);
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "));
	FString Row;
	float RowWide = 0.0f;
	float Tall = 0.0f;
	for (const FString& Word : Words)
	{
		const FString Longer = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word;
		GetTextSize(Longer, RowWide, Tall, GEngine->GetMediumFont(), Scale);
		if (RowWide > Wide && !Row.IsEmpty())
		{
			Print(Row, X, Y, Colour, Size);
			Y += Tall * 1.1f;
			Row = Word;
		}
		else
		{
			Row = Longer;
		}
	}
	Print(Row, X, Y, Colour, Size);
	return Y + Tall * 1.25f;
}

void ARDHUD::Button(const FString& Text, float X, float Y, float Wide, float Tall, int32 Id, const FLinearColor& Colour, bool bDull)
{
	const ARDController* Boss = Cast<ARDController>(GetOwningPlayerController());
	const bool bChosen = Boss && Boss->GetChosen() == Id;
	// A grey bevelled button, like the ones our grandparents clicked.
	DrawRect(bChosen ? Yellow : FLinearColor(0.02f, 0.02f, 0.02f), X - 3.0f, Y - 3.0f, Wide + 6.0f, Tall + 6.0f);
	DrawRect(FLinearColor(0.85f, 0.85f, 0.82f), X, Y, Wide, Tall);
	DrawRect(bDull ? FLinearColor(0.30f, 0.30f, 0.30f) : Colour, X + 2.0f, Y + 2.0f, Wide - 3.0f, Tall - 3.0f);
	const float Scale = FMath::Max(0.8f, Canvas->ClipY / 720.0f) * 0.95f;
	float TextWide = 0.0f;
	float TextTall = 0.0f;
	GetTextSize(Text, TextWide, TextTall, GEngine->GetMediumFont(), Scale);
	DrawText(Text, bDull ? Grey : FLinearColor::White, X + (Wide - TextWide) * 0.5f, Y + (Tall - TextTall) * 0.5f, GEngine->GetMediumFont(), Scale);
	Spots.Add({ X, Y, Wide, Tall, Id });
}

void ARDHUD::Portrait(const ARDPlayer* Who, float X, float Y, float Size, bool bGood)
{
	// A photo in a frame. The camera adds ten pounds and removes most of the detail.
	auto Bit = [this, X, Y, Size](const FLinearColor& Colour, float L, float T, float Wide, float Tall) { DrawRect(Colour, X + L * Size, Y + T * Size, Wide * Size, Tall * Size); };
	const FLinearColor Coat = ARDPlayer::UniformColour(Who->GetStaffNumber());
	const FLinearColor Face(0.75f, 0.45f, 0.28f);
	Bit(bGood ? FLinearColor(0.75f, 0.5f, 0.08f) : FLinearColor(0.18f, 0.18f, 0.18f), 0, 0, 1, 1);
	Bit(bGood ? FLinearColor(0.35f, 0.55f, 0.75f) : FLinearColor(0.30f, 0.27f, 0.22f), 0.06f, 0.06f, 0.88f, 0.88f);
	Bit(Coat, 0.22f, 0.66f, 0.56f, 0.28f);
	Bit(Face, 0.30f, 0.30f, 0.40f, 0.38f);
	Bit(Coat, 0.34f, 0.14f, 0.32f, 0.14f);
	Bit(FLinearColor(0.7f, 0.45f, 0.05f), 0.32f, 0.26f, 0.36f, 0.04f);
	for (const float Eye : { 0.37f, 0.53f })
	{
		Bit(FLinearColor::White, Eye, 0.38f, 0.11f, 0.12f);
		Bit(FLinearColor::Black, Eye + 0.04f, bGood ? 0.42f : 0.45f, 0.05f, 0.05f);
	}
	Bit(FLinearColor::Black, 0.40f, bGood ? 0.57f : 0.60f, 0.20f, 0.03f);
	Bit(FLinearColor::Black, 0.38f, bGood ? 0.55f : 0.62f, 0.03f, 0.03f);
	Bit(FLinearColor::Black, 0.59f, bGood ? 0.55f : 0.62f, 0.03f, 0.03f);
}

void ARDHUD::DrawStars(float Rating, float X, float Y, float Size)
{
	for (int32 i = 0; i < 5; ++i)
	{
		const float Full = FMath::Clamp(Rating - i, 0.0f, 1.0f);
		DrawRect(FLinearColor(0.12f, 0.11f, 0.10f), X + i * Size * 1.25f, Y, Size, Size);
		DrawRect(Yellow, X + i * Size * 1.25f + 2.0f, Y + 2.0f, (Size - 4.0f) * Full, Size - 4.0f);
	}
}

void ARDHUD::DrawPanel()
{
	ARDController* Boss = Cast<ARDController>(GetOwningPlayerController());
	const ARDHotel* Hotel = ARDHotel::Get(this);
	const ARDPlayer* Me = Cast<ARDPlayer>(GetOwningPawn());
	Spots.Reset();
	if (!Boss || !Hotel || !Me || Boss->GetPanel() == ERDPanel::None)
	{
		return;
	}
	switch (Boss->GetPanel())
	{
	case ERDPanel::Report: DrawReport(Hotel, Me); break;
	case ERDPanel::Computer: DrawComputer(Hotel, Boss->GetPage()); break;
	case ERDPanel::Meeting: DrawMeeting(Hotel, Me); break;
	default: break;
	}
	Boss->SetSpots(Spots);
}

void ARDHUD::DrawReport(const ARDHotel* Hotel, const ARDPlayer* Me)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float X = W * 0.10f;
	const bool bPhotos = Hotel->GetBest() || Hotel->GetWorst();
	const float Wide = W * (bPhotos ? 0.55f : 0.76f);
	DrawRect(FLinearColor(0.03f, 0.02f, 0.02f, 0.96f), W * 0.08f, H * 0.08f, W * 0.84f, H * 0.84f);
	Line(TEXT("MORNING REPORT"), H * 0.10f, Yellow, 1.5f);
	float Y = H * 0.18f;
	const TArray<FString>& Reviews = Hotel->GetReviews();
	for (int32 i = 0; i < Reviews.Num(); ++i)
	{
		Y = PrintWrapped(Reviews[i], X, Y, Wide, i == 0 ? (Hotel->IsBankrupt() ? FLinearColor(1.0f, 0.25f, 0.15f) : FLinearColor(0.5f, 1.0f, 0.5f)) : Cream, 0.95f) + H * 0.008f;
	}
	for (const FString& Award : Hotel->GetAwards())
	{
		Y = PrintWrapped(Award, X, Y, Wide, FLinearColor(1.0f, 0.55f, 0.85f), 0.95f);
	}
	if (!Me->GetUnlocked().IsEmpty())
	{
		PrintWrapped(Me->GetUnlocked(), X, FMath::Max(Y, H * 0.755f), Wide, FLinearColor(0.5f, 0.85f, 1.0f), 0.95f);
	}
	const float Photo = H * 0.19f;
	const float PX = W * 0.70f;
	if (Hotel->GetBest())
	{
		Portrait(Hotel->GetBest(), PX, H * 0.19f, Photo, true);
		Print(TEXT("EMPLOYEE OF THE MONTH"), PX, H * 0.39f, Yellow, 0.85f);
		Print(Hotel->GetBest()->StaffName(), PX, H * 0.42f, Cream, 1.0f);
	}
	if (Hotel->GetWorst())
	{
		Portrait(Hotel->GetWorst(), PX, H * 0.49f, Photo, false);
		Print(TEXT("PLEASE TRY HARDER"), PX, H * 0.69f, Grey, 0.85f);
		Print(Hotel->GetWorst()->StaffName(), PX, H * 0.72f, Cream, 1.0f);
	}
	Button(TEXT("Dismiss"), W * 0.41f, H * 0.83f, W * 0.18f, H * 0.055f, ERDClick::Close, FLinearColor(0.05f, 0.35f, 0.08f));
}

void ARDHUD::DrawComputer(const ARDHotel* Hotel, int32 Page)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float L = W * 0.10f;
	const float T = H * 0.06f;
	const float Wide = W * 0.80f;
	const double Now = GetWorld()->GetTimeSeconds();
	// The window, its title bar and an address nobody should visit.
	DrawRect(FLinearColor(0.0f, 0.18f, 0.18f, 0.97f), 0, 0, W, H);
	DrawRect(Beige, L, T, Wide, H * 0.88f);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.35f), L + 4.0f, T + 4.0f, Wide - 8.0f, H * 0.045f);
	Print(TEXT("Hauntscape Navigator 2.0 - [ROOM DISSERVICE HOTEL ~ Official Home Page]"), L + 12.0f, T + H * 0.010f, FLinearColor::White, 0.9f);
	Print(TEXT("Address:  http://www.room-disservice.boo/~reception/index.html"), L + 12.0f, T + H * 0.055f, Ink, 0.85f);
	const float BX = L + 8.0f;
	const float BY = T + H * 0.09f;
	const float BW = Wide - 16.0f;
	DrawRect(FLinearColor(0.80f, 0.74f, 0.40f), BX, BY, BW, H * 0.70f);
	const FString Banner = TEXT("***  WELCOME TO OUR HOTEL ON THE WORLD WIDE WEB  ***  NOW WITH ELECTRICITY  ***  THE BED BUGS ARE ALSO DEAD  ***");
	DrawRect(FLinearColor(0.45f, 0.0f, 0.30f), BX, BY, BW, H * 0.04f);
	const int32 Skip = static_cast<int32>(Now * 7.0) % Banner.Len();
	Print((Banner.Mid(Skip) + Banner).Left(82), BX + 10.0f, BY + H * 0.006f, FMath::Frac(Now) < 0.5 ? FLinearColor(0.2f, 1.0f, 0.2f) : Yellow, 0.9f);

	static const TCHAR* const Tabs[] = { TEXT("Upgrades"), TEXT("Supplies"), TEXT("Contracts"), TEXT("Reviews") };
	const float TabW = BW * 0.155f;
	for (int32 i = 0; i < 4; ++i)
	{
		Button(Tabs[i], BX + 10.0f + i * (TabW + 10.0f), BY + H * 0.055f, TabW, H * 0.042f, ERDClick::Tab + i, i == Page ? FLinearColor(0.55f, 0.05f, 0.05f) : FLinearColor(0.10f, 0.10f, 0.35f));
	}
	Print(FString::Printf(TEXT("Bank: $%d   Rent: $%d"), Hotel->GetMoney(), Hotel->GetRent()), BX + BW * 0.735f, BY + H * 0.063f, FLinearColor(0.0f, 0.22f, 0.02f), 0.95f);
	const float CX = BX + 16.0f;
	float Y = BY + H * 0.12f;
	const float Row = H * 0.058f;
	const float PayX = BX + BW * 0.80f;
	const float PayW = BW * 0.18f;
	if (Page == 0)
	{
		for (int32 i = 0; i < static_cast<int32>(ERDUpgrade::Count); ++i)
		{
			const ERDUpgrade What = static_cast<ERDUpgrade>(i);
			const int32 Have = Hotel->Level(What);
			const int32 Most = ARDHotel::Highest(What);
			const bool bTop = Have >= Most;
			Print(ARDHotel::UpgradeName(What), CX, Y, Link, 1.0f);
			Print(ARDHotel::UpgradeText(What), CX + BW * 0.21f, Y + 2.0f, Ink, 0.85f);
			Print(FString::Printf(TEXT("%d/%d"), Have, Most), PayX - BW * 0.06f, Y, Ink, 0.95f);
			Button(bTop ? FString(TEXT("OWNED")) : FString::Printf(TEXT("Buy  $%d"), Hotel->Price(What)), PayX, Y - 4.0f, PayW, Row * 0.74f, ERDClick::Upgrade + i, FLinearColor(0.02f, 0.30f, 0.05f), bTop || Hotel->GetMoney() < Hotel->Price(What));
			Y += Row;
		}
	}
	else if (Page == 1)
	{
		Print(FString::Printf(TEXT("In stock: %d bulbs, food for %d dinners.   Van on the road with %d orders."), Hotel->CountBulbs(), Hotel->GetMeals(), Hotel->OnTheWay()), CX, Y, FLinearColor(0.30f, 0.0f, 0.0f), 0.95f);
		Y += Row;
		for (int32 i = 0; i < static_cast<int32>(ERDGoods::Count); ++i)
		{
			const ERDGoods What = static_cast<ERDGoods>(i);
			Print(ARDHotel::GoodsText(What), CX, Y, Link, 1.0f);
			Print(ARDHotel::GoodsNote(What), CX + BW * 0.36f, Y + 2.0f, Ink, 0.85f);
			Button(FString::Printf(TEXT("Order  $%d"), ARDHotel::GoodsPrice(What)), PayX, Y - 4.0f, PayW, Row * 0.80f, ERDClick::Goods + i, FLinearColor(0.02f, 0.30f, 0.05f), Hotel->GetMoney() < ARDHotel::GoodsPrice(What));
			Y += Row * 1.25f;
		}
		PrintWrapped(TEXT("The van leaves everything outside the front door. Bulbs go in broken lamps. Take the food to the cooker in the kitchen. Orders are paid from the hotel's card, and we never say who ordered them."), CX, Y + H * 0.01f, BW * 0.92f, Ink, 0.85f);
	}
	else if (Page == 2)
	{
		Print(Hotel->IsLobby() ? TEXT("One contract for tonight. More trouble, more tips.") : TEXT("Contracts can only be signed while the hotel is closed."), CX, Y, FLinearColor(0.30f, 0.0f, 0.0f), 0.95f);
		Y += Row;
		for (int32 i = 0; i < static_cast<int32>(ERDContract::Count); ++i)
		{
			const ERDContract What = static_cast<ERDContract>(i);
			const bool bNow = Hotel->GetContract() == What;
			Print(FString::Printf(TEXT("%s  (tips x%.1f)"), *ARDHotel::ContractName(What), ARDHotel::ContractPay(What)), CX, Y, Link, 1.0f);
			Print(ARDHotel::ContractText(What), CX + BW * 0.27f, Y + 2.0f, Ink, 0.80f);
			Button(bNow ? TEXT("SIGNED") : TEXT("Sign"), PayX, Y - 4.0f, PayW, Row * 0.80f, ERDClick::Contract + i, bNow ? FLinearColor(0.55f, 0.05f, 0.05f) : FLinearColor(0.02f, 0.30f, 0.05f), !bNow && !Hotel->IsLobby());
			Y += Row * 1.2f;
		}
	}
	else
	{
		Print(TEXT("Our stars:"), CX, Y, Ink, 1.0f);
		DrawStars(Hotel->GetRating(), CX + BW * 0.11f, Y, H * 0.026f);
		Print(FString::Printf(TEXT("%.1f of 5.   Old key: %d of %d pieces"), Hotel->GetRating(), Hotel->IsSecretOpen() ? ARDHotel::KeysNeeded : Hotel->GetKeyPieces(), ARDHotel::KeysNeeded), CX + BW * 0.33f, Y, Ink, 0.95f);
		Y += Row;
		if (Hotel->GetReviews().IsEmpty())
		{
			Print(TEXT("No reviews yet. Nobody has survived long enough."), CX, Y, Ink, 0.95f);
		}
		for (const FString& Review : Hotel->GetReviews())
		{
			Y = PrintWrapped(Review, CX, Y, BW * 0.94f, Ink, 0.9f);
		}
		for (const FString& Award : Hotel->GetAwards())
		{
			Y = PrintWrapped(Award, CX, Y, BW * 0.94f, FLinearColor(0.45f, 0.0f, 0.30f), 0.9f);
		}
	}
	Print(TEXT("You are visitor no. 000013        Best viewed by candlelight        Under construction since 1996"), CX, BY + H * 0.665f, FLinearColor(0.25f, 0.2f, 0.05f), 0.8f);
	Button(TEXT("Log off"), L + Wide - W * 0.15f, T + H * 0.815f, W * 0.13f, H * 0.045f, ERDClick::Close, FLinearColor(0.35f, 0.05f, 0.05f));
	Print(TEXT("Use the mouse, the arrow keys or the stick. Esc, B or Circle logs off."), L + 12.0f, T + H * 0.825f, Ink, 0.8f);
}

void ARDHUD::DrawMeeting(const ARDHotel* Hotel, const ARDPlayer* Me)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	DrawRect(FLinearColor(0.03f, 0.02f, 0.05f, 0.92f), W * 0.20f, H * 0.08f, W * 0.60f, H * 0.84f);
	Line(TEXT("STAFF MEETING"), H * 0.10f, Yellow, 1.6f);
	Line(TEXT("Who is possessed? The winner goes in the washing machine."), H * 0.165f, Cream, 0.95f);
	Line(FString::FromInt(FMath::CeilToInt(Hotel->MeetingLeft())), H * 0.20f, FLinearColor(1.0f, 0.3f, 0.15f), 1.6f);
	const TArray<const ARDPlayer*> People = StaffList(this);
	const float Row = FMath::Min(H * 0.072f, H * 0.56f / FMath::Max(1, People.Num() + 1));
	float Y = H * 0.27f;
	auto Votes = [&People](uint8 Number) { int32 Many = 0; for (const ARDPlayer* Each : People) { Many += Each->GetVote() == Number; } return Many; };
	for (const ARDPlayer* Each : People)
	{
		DrawRect(ARDPlayer::UniformColour(Each->GetStaffNumber()), W * 0.24f, Y, Row * 0.7f, Row * 0.7f);
		const bool bMine = Me->GetVote() == Each->GetStaffNumber();
		Button(FString::Printf(TEXT("%s%s"), *Each->StaffName(), Each == Me ? TEXT(" (you)") : Each->IsDead() ? TEXT(" (dead)") : TEXT("")), W * 0.30f, Y, W * 0.30f, Row * 0.72f, ERDClick::Vote + Each->GetStaffNumber(), bMine ? FLinearColor(0.55f, 0.05f, 0.05f) : FLinearColor(0.12f, 0.12f, 0.35f), Each->IsDead());
		Print(FString::Printf(TEXT("%d %s   %s"), Votes(Each->GetStaffNumber()), Votes(Each->GetStaffNumber()) == 1 ? TEXT("vote") : TEXT("votes"), Each->GetVote() == 255 && !Each->IsDead() ? TEXT("thinking...") : TEXT("")), W * 0.62f, Y + Row * 0.12f, Cream, 0.95f);
		Y += Row;
	}
	Button(TEXT("Nobody. It is just the pipes"), W * 0.30f, Y, W * 0.30f, Row * 0.72f, ERDClick::Vote + 99, Me->GetVote() == 99 ? FLinearColor(0.55f, 0.05f, 0.05f) : FLinearColor(0.12f, 0.12f, 0.35f));
	Print(FString::Printf(TEXT("%d"), Votes(99)), W * 0.62f, Y + Row * 0.12f, Cream, 0.95f);
	Line(TEXT("Wrong person: the hotel pays $60. No agreement: back to work."), H * 0.875f, Grey, 0.85f);
}
