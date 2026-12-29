#include "RDSelfTest.h"
#include "RoomDisservice.h"
#include "RDController.h"
#include "RDControls.h"
#include "RDFixture.h"
#include "RDGhost.h"
#include "RDGrabbable.h"
#include "RDHotel.h"
#include "RDMic.h"
#include "RDPlayer.h"
#include "RDProp.h"
#include "RDRoom.h"
#include "RDStalker.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "UnrealClient.h"

ARDSelfTest::ARDSelfTest()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
}

void ARDSelfTest::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARDSelfTest, HostPlayer);
	DOREPLIFETIME(ARDSelfTest, Friend);
	DOREPLIFETIME(ARDSelfTest, Dummy);
	DOREPLIFETIME(ARDSelfTest, Prop);
	DOREPLIFETIME(ARDSelfTest, TruthNow);
	DOREPLIFETIME(ARDSelfTest, Order);
	DOREPLIFETIME(ARDSelfTest, OrderCount);
}

void ARDSelfTest::Check(bool bOk, const FString& What) const
{
	UE_LOG(LogRoom, Display, TEXT("ROOMTEST %s [%s] %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *Side(), *What);
}

void ARDSelfTest::Shot(const TCHAR* Name) const
{
	if (FParse::Param(FCommandLine::Get(), TEXT("RoomShots")))
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("%s_%s.png"), Name, *Side()), true, false);
	}
}

void ARDSelfTest::Tell(FName What, const FVector& Truth)
{
	Order = What;
	TruthNow = Truth;
	++OrderCount;
	ForceNetUpdate();
}

void ARDSelfTest::OnRep_Order()
{
	ClientDo(Order);
}

void ARDSelfTest::Place(ARDPlayer* Who, const FVector& Where, const FVector& Facing) const
{
	Who->GetCharacterMovement()->StopMovementImmediately();
	Who->TeleportTo(Where, (Facing - Where).GetSafeNormal2D().Rotation());
}

void ARDSelfTest::LookAt(ARDPlayer* Who, const FVector& Point)
{
	if (AController* Brain = Who->GetController())
	{
		Brain->SetControlRotation((Point - Who->GetPawnViewLocation()).Rotation());
	}
}

ARDProp* ARDSelfTest::NewProp(const FVector& Where) const
{
	return GetWorld()->SpawnActor<ARDProp>(Where, FRotator::ZeroRotator);
}

void ARDSelfTest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		if (Friend && Friend->IsLocallyControlled())
		{
			const FVector Now = Friend->GetActorLocation();
			bSawTumble |= Friend->IsTumbling();
			if (Friend->IsTumbling())
			{
				// How far the friend's own view jumped beyond where their speed should have taken them.
				const float Jump = static_cast<float>((Now - LastSeen).Size() - Friend->GetVelocity().Size() * DeltaSeconds);
				if (Jump > 40.0f)
				{
					UE_LOG(LogRoom, Display, TEXT("ROOMTEST NOTE jump %.0f cm, frame %.0f ms, from %s to %s, speed %s, held %d"), Jump, DeltaSeconds * 1000.0f, *LastSeen.ToCompactString(), *Now.ToCompactString(), *Friend->GetVelocity().ToCompactString(), Friend->Grab->IsHeld());
				}
				WorstJump = FMath::Max(WorstJump, static_cast<float>((Now - LastSeen).Size() - Friend->GetVelocity().Size() * DeltaSeconds));
			}
			LastSeen = Now;
			if (bWalking)
			{
				Friend->AddMovementInput(FVector(0, 1, 0));
			}
		}
		return;
	}
	if (!bStarted)
	{
		TArray<ARDPlayer*> People;
		for (TActorIterator<ARDPlayer> It(GetWorld()); It; ++It)
		{
			if (!It->GetController())
			{
				Dummy = *It;
			}
			else if (It->IsLocallyControlled())
			{
				HostPlayer = *It;
			}
			else
			{
				Friend = *It;
			}
		}
		Timer = HostPlayer && Friend && Dummy ? Timer + DeltaSeconds : 0.0f;
		Waited += DeltaSeconds;
		if (Waited > 60.0f && Timer == 0.0f)
		{
			Check(false, FString::Printf(TEXT("everyone turns up (host %d, friend %d, dummy %d)"), HostPlayer != nullptr, Friend != nullptr, Dummy != nullptr));
			FPlatformMisc::RequestExit(false);
		}
		if (Timer > 4.0f)
		{
			bStarted = true;
			Timer = 0.0f;
			if (ARDHotel::Get(this)->IsOpen())
			{
				int32 Half = 0;
				FParse::Value(FCommandLine::Get(), TEXT("RoomPart="), Half);
				if (ARDHotel::Get(this)->IsLobby() && Half != 2)
				{
					BuildLobbySteps();
				}
				else if (ARDHotel::Get(this)->IsLobby())
				{
					ARDHotel::Get(this)->StartPhase(ERDPhase::Prep);
				}
				BuildHotelSteps();
			}
			else
			{
				BuildSteps();
			}
		}
		return;
	}
	Timer += DeltaSeconds;
	if (Steps.IsValidIndex(Current) && (Timer >= Steps[Current].Wait || (Steps[Current].Early && Steps[Current].Early())))
	{
		Timer = 0.0f;
		Steps[Current++].Run();
	}
}

/** The test happens in the empty middle of the room, well away from the furniture. */
static const FVector HostSpot(-300, 0, 90);
static const FVector FriendSpot(-100, 0, 90);
static const FVector DummySpot(-600, -500, 90);

void ARDSelfTest::BuildSteps()
{
	{
		const ERDPad Before = URDControls::Get();
		URDControls::Set(ERDPad::PlayStation);
		const bool bSony = URDControls::Name(ERDButton::Throw) == TEXT("R2") && URDControls::Name(ERDButton::Jump) == TEXT("Cross");
		URDControls::Set(ERDPad::Xbox);
		const bool bXbox = URDControls::Name(ERDButton::Throw) == TEXT("RT") && URDControls::Name(ERDButton::Jump) == TEXT("A");
		URDControls::Set(Before);
		Check(bSony && bXbox, TEXT("button names follow the chosen controller"));
	}
	// Host carries and throws a suitcase.
	Step(0.1f, [this]
	{
		Place(HostPlayer, HostSpot, FriendSpot);
		Place(Friend, FVector(-300, 400, 90), HostSpot);
		Place(Dummy, DummySpot, HostSpot);
		Prop = NewProp(FVector(-150, 0, 40));
	});
	Step(1.5f, [this] { LookAt(HostPlayer, Prop->GetActorLocation()); Shot(TEXT("1_look")); });
	Step(0.3f, [this] { HostPlayer->PressGrab(); });
	Step(1.0f, [this]
	{
		LookAt(HostPlayer, FVector(500, 0, 200));
		Check(HostPlayer->GetCarried() == Prop->Grab, TEXT("host picks up a suitcase"));
	});
	Step(1.0f, [this] { Shot(TEXT("2_carry")); Tell(TEXT("SeeCarry"), Prop->GetActorLocation()); });
	Step(0.7f, [this] { Mark = Prop->GetActorLocation(); HostPlayer->StartThrow(); });
	Step(1.0f, [this] { HostPlayer->FinishThrow(); });
	Step(3.5f, [this]
	{
		Check(!HostPlayer->GetCarried() && FVector::Dist(Mark, Prop->GetActorLocation()) > 300.0f, FString::Printf(TEXT("suitcase flies away (%.0f cm)"), FVector::Dist(Mark, Prop->GetActorLocation())));
		Tell(TEXT("SeeThrown"), Prop->GetActorLocation());
	});

	// Friend carries a suitcase while walking, then throws it.
	Step(0.7f, [this] { Prop = NewProp(FVector(-300, 250, 40)); });
	Step(1.5f, [this] { Tell(TEXT("GrabProp")); });
	Step(1.2f, [this] { Check(Friend->GetCarried() == Prop->Grab, TEXT("friend picks up a suitcase")); Mark = Friend->GetActorLocation(); Tell(TEXT("Walk")); });
	Step(1.0f, [this] { Tell(TEXT("Stop")); });
	Step(1.0f, [this]
	{
		Check(FVector::Dist(Mark, Friend->GetActorLocation()) > 200.0f, FString::Printf(TEXT("friend walks while carrying (%.0f cm)"), FVector::Dist(Mark, Friend->GetActorLocation())));
		Mark = Prop->GetActorLocation();
		Tell(TEXT("SeeSelf"), Friend->GetActorLocation());
	});
	Step(0.5f, [this] { Tell(TEXT("Charge")); });
	Step(1.0f, [this] { Tell(TEXT("Throw")); });
	Step(3.0f, [this] { Check(!Friend->GetCarried() && FVector::Dist(Mark, Prop->GetActorLocation()) > 250.0f, FString::Printf(TEXT("friend throws it (%.0f cm)"), FVector::Dist(Mark, Prop->GetActorLocation()))); });

	// Friend picks up the host and throws them.
	Step(0.1f, [this] { Place(HostPlayer, HostSpot, FriendSpot); Place(Friend, FriendSpot, HostSpot); });
	Step(1.0f, [this] { LookAt(HostPlayer, FriendSpot); Tell(TEXT("GrabHost")); });
	Step(1.5f, [this]
	{
		Check(HostPlayer->Grab->IsHeld() && HostPlayer->Grab->GetHolder() == Friend, TEXT("friend picks up the host"));
		Shot(TEXT("3_host_held"));
		Tell(TEXT("SeeHostHeld"), HostPlayer->GetActorLocation());
	});
	Step(0.7f, [this] { Mark = HostPlayer->GetActorLocation(); Tell(TEXT("Charge")); });
	Step(1.0f, [this] { Tell(TEXT("Throw")); });
	Until(1.5f, [this] { return HostPlayer->IsTumbling(); }, [this] { Check(HostPlayer->IsTumbling(), TEXT("host tumbles through the air")); });
	Step(3.0f, [this]
	{
		const float Far = FVector::Dist(Mark, HostPlayer->GetActorLocation());
		Check(Far > 300.0f && !HostPlayer->IsTumbling() && !HostPlayer->IsStunned() && HostPlayer->GetCharacterMovement()->IsMovingOnGround(), FString::Printf(TEXT("host lands and gets up (%.0f cm away)"), Far));
		Tell(TEXT("SeeHost"), HostPlayer->GetActorLocation());
	});

	// Host picks up the friend, who wriggles free.
	Step(0.7f, [this] { Place(HostPlayer, HostSpot, FriendSpot); Place(Friend, FriendSpot, HostSpot); });
	Step(1.0f, [this] { LookAt(HostPlayer, Friend->GetActorLocation()); });
	Step(0.3f, [this] { HostPlayer->PressGrab(); });
	Step(1.0f, [this] { Check(Friend->Grab->IsHeld(), TEXT("host picks up the friend")); Shot(TEXT("4_friend_held")); Tell(TEXT("SeeSelfHeld"), Friend->GetActorLocation()); });
	Step(0.7f, [this] { Tell(TEXT("Struggle")); });
	Step(1.0f, [this] { Check(!Friend->Grab->IsHeld() && !HostPlayer->GetCarried(), TEXT("friend wriggles free by mashing jump")); });

	// Host throws the friend.
	Step(1.0f, [this] { LookAt(HostPlayer, Friend->GetActorLocation()); });
	Step(0.3f, [this] { HostPlayer->PressGrab(); });
	Step(1.0f, [this] { LookAt(HostPlayer, FVector(500, 0, 200)); });
	Step(0.8f, [this] { Mark = Friend->GetActorLocation(); Tell(TEXT("WatchFlight")); HostPlayer->StartThrow(); });
	Step(1.0f, [this] { HostPlayer->FinishThrow(); });
	Step(0.5f, [this] { Shot(TEXT("5_friend_flying")); });
	Step(3.0f, [this]
	{
		const float Far = FVector::Dist(Mark, Friend->GetActorLocation());
		Check(Far > 300.0f && !Friend->IsTumbling(), FString::Printf(TEXT("friend is thrown and lands (%.0f cm away)"), Far));
		Tell(TEXT("SeeFlight"), Friend->GetActorLocation());
	});
	Step(1.0f, [this] { Mark = Friend->GetActorLocation(); Tell(TEXT("Walk")); });
	Step(1.0f, [this] { Tell(TEXT("Stop")); });
	Step(1.0f, [this] { Check(FVector::Dist(Mark, Friend->GetActorLocation()) > 200.0f, TEXT("friend can walk again after being thrown")); Tell(TEXT("SeeSelf"), Friend->GetActorLocation()); });

	// A thrown suitcase knocks the friend over.
	Step(0.7f, [this]
	{
		Place(HostPlayer, HostSpot, FriendSpot);
		Place(Friend, FVector(150, 0, 90), HostSpot);
		Prop = NewProp(FVector(-170, 0, 40));
	});
	Step(1.5f, [this] { LookAt(HostPlayer, Prop->GetActorLocation()); });
	Step(0.3f, [this] { HostPlayer->PressGrab(); });
	Step(1.0f, [this] { LookAt(HostPlayer, FVector(150, 0, 130)); });
	Step(0.8f, [this] { Tell(TEXT("WatchFlight")); HostPlayer->StartThrow(); });
	Step(1.0f, [this] { HostPlayer->FinishThrow(); });
	Step(2.5f, [this] { Tell(TEXT("SeeKnocked"), Friend->GetActorLocation()); });

	// A thrown colleague knocks the friend over too.
	Step(0.7f, [this]
	{
		Prop->Destroy();
		Place(HostPlayer, HostSpot, FriendSpot);
		Place(Dummy, FVector(-160, 0, 90), HostSpot);
		Place(Friend, FVector(250, 0, 90), HostSpot);
	});
	Step(1.0f, [this] { LookAt(HostPlayer, Dummy->GetActorLocation()); });
	Step(0.3f, [this] { HostPlayer->PressGrab(); });
	Step(1.0f, [this] { Check(Dummy->Grab->IsHeld(), TEXT("host picks up the practice dummy")); LookAt(HostPlayer, FVector(250, 0, 120)); });
	Step(0.8f, [this] { Tell(TEXT("WatchFlight")); HostPlayer->StartThrow(); });
	Step(1.0f, [this] { HostPlayer->FinishThrow(); });
	Step(2.5f, [this] { Tell(TEXT("SeeKnocked"), Friend->GetActorLocation()); });

	// The whole room from the balcony, then finish.
	Step(1.0f, [this] { Place(HostPlayer, FVector(-850, -550, 400), FVector::ZeroVector); });
	Step(1.0f, [this] { LookAt(HostPlayer, FVector(200, 100, 0)); });
	Step(0.6f, [this] { Shot(TEXT("6_room")); });
	// Pretend controller: the same buttons a real one sends.
	auto Pad = [this](const FKey& Key, EInputEvent Event = IE_Pressed)
	{
		CastChecked<ARDController>(HostPlayer->GetController())->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Key, Event, 0));
	};
	Step(0.3f, [this, Pad] { Place(HostPlayer, FVector(200, 100, 90), FVector::ZeroVector); });
	Step(0.8f, [Pad] { Pad(EKeys::Gamepad_FaceButton_Bottom); });
	Step(0.15f, [this, Pad] { Check(HostPlayer->GetVelocity().Z > 50.0, TEXT("controller button makes you jump")); Pad(EKeys::Gamepad_FaceButton_Bottom, IE_Released); });
	Step(1.2f, [this, Pad] { Pad(EKeys::Gamepad_Special_Right); Check(CastChecked<ARDController>(HostPlayer->GetController())->IsMenuOpen(), TEXT("controller opens the settings")); });
	Step(0.3f, [this, Pad]
	{
		URDControls::Set(ERDPad::Keyboard);
		for (int32 i = 0; i < static_cast<int32>(ERDSetting::Pad); ++i)
		{
			Pad(EKeys::Gamepad_DPad_Down);
		}
		Pad(EKeys::Gamepad_DPad_Right);
		Check(URDControls::Name(ERDButton::Grab) == TEXT("LT"), TEXT("controller switches the hints to Xbox names"));
		Pad(EKeys::Gamepad_DPad_Right);
		Check(URDControls::Name(ERDButton::Grab) == TEXT("L2"), TEXT("and to PlayStation names"));
	});
	Step(0.5f, [this] { Shot(TEXT("7_menu")); });
	Step(0.5f, [this]
	{
		// Every setting moves one way and back again. Not full screen, which would take over the whole laptop.
		URDControls& Mine = URDControls::Me();
		FString Stuck;
		for (const ERDSetting Each : { ERDSetting::Pad, ERDSetting::MouseSpeed, ERDSetting::StickSpeed, ERDSetting::InvertLook, ERDSetting::Quality, ERDSetting::Sound, ERDSetting::Music, ERDSetting::Mic, ERDSetting::ShoutLevel, ERDSetting::FrameLimit, ERDSetting::ShowFps })
		{
			const FString Before = Mine.Value(Each);
			Mine.Change(Each, -1);
			const FString Between = Mine.Value(Each);
			Mine.Change(Each, 1);
			if (Before == Between || Before != Mine.Value(Each))
			{
				Stuck += Mine.Title(Each) + TEXT(" ");
			}
		}
		Check(Stuck.IsEmpty(), FString::Printf(TEXT("every setting changes and changes back (%s)"), Stuck.IsEmpty() ? TEXT("all fine") : *Stuck));
	});
	Step(0.5f, [this, Pad] { Pad(EKeys::Gamepad_FaceButton_Right); Check(!CastChecked<ARDController>(HostPlayer->GetController())->IsMenuOpen(), TEXT("controller closes the settings")); });
	Step(1.0f, [this] { Tell(TEXT("Quit")); });
	Step(1.5f, [this] { UE_LOG(LogRoom, Display, TEXT("ROOMTEST DONE [host]")); FPlatformMisc::RequestExit(false); });
}

void ARDSelfTest::ClientDo(FName What)
{
	if (!Friend || !HostPlayer)
	{
		Check(false, TEXT("the joined copy knows both players"));
		return;
	}
	auto Agree = [this](const AActor* Thing, const TCHAR* Name, float Slack)
	{
		const float Off = FVector::Dist(Thing->GetActorLocation(), TruthNow);
		Check(Off < Slack, FString::Printf(TEXT("%s is where the host says (%.0f cm off)"), Name, Off));
	};
	if (What == TEXT("SeeCarry"))
	{
		Check(Prop && Prop->Grab->IsHeld(), TEXT("sees the host carrying"));
		Agree(Prop, TEXT("carried suitcase"), 30.0f);
		LookAt(Friend, Prop->GetActorLocation());
	}
	else if (What == TEXT("SeeThrown"))
	{
		Shot(TEXT("2_watch"));
		Agree(Prop, TEXT("thrown suitcase"), 30.0f);
	}
	else if (What == TEXT("GrabProp"))
	{
		LookAt(Friend, Prop->GetActorLocation());
		Friend->PressGrab();
	}
	else if (What == TEXT("Walk"))
	{
		bWalking = true;
	}
	else if (What == TEXT("Stop"))
	{
		bWalking = false;
	}
	else if (What == TEXT("SeeSelf"))
	{
		Agree(Friend, TEXT("friend"), 15.0f);
	}
	else if (What == TEXT("Charge"))
	{
		LookAt(Friend, FVector(500, 0, 200));
		Friend->StartThrow();
	}
	else if (What == TEXT("Throw"))
	{
		Friend->FinishThrow();
	}
	else if (What == TEXT("GrabHost"))
	{
		LookAt(Friend, HostPlayer->GetActorLocation());
		Friend->PressGrab();
	}
	else if (What == TEXT("SeeHostHeld"))
	{
		Shot(TEXT("3_host_held"));
		Check(Friend->GetCarried() == HostPlayer->Grab, TEXT("knows it is carrying the host"));
		Agree(HostPlayer, TEXT("carried host"), 30.0f);
	}
	else if (What == TEXT("SeeHost"))
	{
		Agree(HostPlayer, TEXT("host after landing"), 15.0f);
	}
	else if (What == TEXT("SeeSelfHeld"))
	{
		Shot(TEXT("4_friend_held"));
		Check(Friend->Grab->IsHeld(), TEXT("knows it is being carried"));
		Agree(Friend, TEXT("carried friend"), 30.0f);
	}
	else if (What == TEXT("Struggle"))
	{
		for (int32 i = 0; i < ARDPlayer::StrugglesToEscape; ++i)
		{
			Friend->PressJump();
		}
	}
	else if (What == TEXT("WatchFlight"))
	{
		WorstJump = 0.0f;
		bSawTumble = false;
	}
	else if (What == TEXT("SeeFlight") || What == TEXT("SeeKnocked"))
	{
		Check(bSawTumble && !Friend->IsTumbling(), What == TEXT("SeeFlight") ? TEXT("feels itself being thrown") : TEXT("is knocked over by a flying object"));
		Agree(Friend, TEXT("friend after landing"), 15.0f);
		if (What == TEXT("SeeFlight"))
		{
			Check(WorstJump < 60.0f, FString::Printf(TEXT("flight looks smooth (worst jump %.0f cm)"), WorstJump));
		}
	}
	else if (What == TEXT("Ready"))
	{
		Friend->PressReady();
	}
	else if (What == TEXT("SeeLobby"))
	{
		const ARDHotel* Hotel = ARDHotel::Get(this);
		int32 Hidden = 0;
		for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It)
		{
			Hidden += It->Kind == ERDFixtureKind::HotelGate && It->IsShut();
		}
		Check(Hotel->IsLobby() && Hidden == 4 && HostPlayer->StaffName() == TEXT("Mop") && Friend->StaffName() == TEXT("mop 2") && HostPlayer->GetStaffNumber() == 9, FString::Printf(TEXT("sees the closed lobby, names and uniforms (%s, %s, %d shutters)"), *HostPlayer->StaffName(), *Friend->StaffName(), Hidden));
		LookAt(Friend, HostPlayer->GetActorLocation() + FVector(0, 0, 20));
		Shot(TEXT("L6_friend_view"));
	}
	else if (What == TEXT("Smoke"))
	{
		Friend->PressSmoke();
	}
	else if (What == TEXT("Dance"))
	{
		Friend->PressJump();
	}
	else if (What == TEXT("Scream"))
	{
		Friend->PressScream();
	}
	else if (What.ToString().StartsWith(TEXT("Hotel")))
	{
		// The host packs what it knows into numbers; this copy must know the same.
		const ARDHotel* Hotel = ARDHotel::Get(this);
		int32 Red = 0;
		int32 Bright = 0;
		int32 Cold = 0;
		for (const ARDRoom* Room : Hotel->GetRooms())
		{
			Red += Room && Room->WallColour() == ERDPaint::Red;
			Bright += Room && Room->IsBright();
			Cold += Room && Room->IsCold();
		}
		const FVector Mine(static_cast<int32>(Hotel->GetPhase()) * 100 + Hotel->GetGuests().Num() * 10 + Hotel->GetReviews().Num(), Hotel->GetMoney(), Red * 1000 + Bright * 100 + Cold * 10 + Hotel->HasPower());
		Check(Mine.Equals(TruthNow, 0.5), FString::Printf(TEXT("sees the same hotel %s (%s, host says %s)"), *What.ToString(), *Mine.ToCompactString(), *TruthNow.ToCompactString()));
		Shot(*What.ToString());
	}
	else if (What == TEXT("Possessed"))
	{
		Check(Friend->IsPossessed() == (TruthNow.X > 0.5), FString::Printf(TEXT("only knows about its own possession (%d)"), Friend->IsPossessed()));
		Shot(TEXT("h5_possessed"));
	}
	else if (What == TEXT("Dead"))
	{
		Check(HostPlayer->IsDead() == (TruthNow.X > 0.5), FString::Printf(TEXT("sees whether a colleague is a ghost (%d)"), HostPlayer->IsDead()));
		Shot(HostPlayer->IsDead() ? TEXT("h7c_ghost") : TEXT("h7d_alive"));
	}
	else if (What == TEXT("Quit"))
	{
		UE_LOG(LogRoom, Display, TEXT("ROOMTEST DONE [friend]"));
		FPlatformMisc::RequestExit(false);
	}
}

// ---------------------------------------------------------------- A whole night at the hotel

void ARDSelfTest::BuildLobbySteps()
{
	auto Hotel = [this] { return ARDHotel::Get(this); };
	auto Find = [this](ERDFixtureKind Kind, int32 Slot = 0)
	{
		for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It)
		{
			if (It->Kind == Kind && It->Slot == Slot) { return *It; }
		}
		return static_cast<ARDFixture*>(nullptr);
	};
	auto Stand = [this](const ARDFixture* At, float Far, float Up)
	{
		const FVector Spot = At->GetActorLocation() + At->GetActorForwardVector() * Far;
		Place(HostPlayer, FVector(Spot.X, Spot.Y, 90), At->GetActorLocation());
		LookAt(HostPlayer, At->GetActorLocation() + FVector(0, 0, Up));
	};
	Step(0.1f, [this, Hotel]
	{
		Check(Hotel()->IsLobby() && Hotel()->Countdown() < 0.0f && Hotel()->GetGuests().IsEmpty(), TEXT("the hotel starts closed, with no clock running"));
		HostPlayer->Introduce(TEXT("Mop<>"), 9, FRDLook());
		Friend->Introduce(TEXT("mop"), 9, FRDLook());
		Check(HostPlayer->GetStaffNumber() == 9 && Friend->GetStaffNumber() != 9, TEXT("two people cannot arrive in the same uniform"));
		Place(HostPlayer, FVector(500, 100, 90), FVector(1200, 0, 100));
		Place(Friend, FVector(850, 250, 90), FVector(500, 100, 90));
		LookAt(HostPlayer, FVector(1200, 60, 130));
	});
	Step(0.6f, [this] { Shot(TEXT("L1_door")); Tell(TEXT("Ready")); });
	Step(1.0f, [this] { Tell(TEXT("SeeLobby")); });
	Step(0.8f, [this, Hotel]
	{
		Check(Friend->IsReady() && !HostPlayer->IsReady(), TEXT("a friend ticks ready"));
		// Nobody gets into the hotel early, even past a shutter.
		Place(HostPlayer, FVector(-300, 0, 90), FVector(0, 0, 90));
	});
	Step(1.2f, [this, Hotel]
	{
		Check(!Hotel()->IsOffLimits(HostPlayer->GetActorLocation()), TEXT("somebody who slips into the closed hotel is sent back"));
		Place(HostPlayer, FVector(400, 0, 90), FVector(0, 0, 90));
		LookAt(HostPlayer, FVector(0, 60, 180));
	});
	Step(0.6f, [this] { Shot(TEXT("L2_shutter")); HostPlayer->GetCharacterMovement()->Velocity = FVector(-600, 0, 0); });
	// Lockers.
	Step(0.4f, [this, Stand, Find] { Stand(Find(ERDFixtureKind::Locker, 7), 120.0f, 100.0f); });
	Step(0.5f, [this] { HostPlayer->PressUse(); });
	Step(0.5f, [this, Stand, Find]
	{
		Check(HostPlayer->GetStaffNumber() == 7, FString::Printf(TEXT("a locker changes the uniform (%d)"), HostPlayer->GetStaffNumber()));
		Shot(TEXT("L3_lockers"));
	});
	Step(0.4f, [this, Stand, Find] { Stand(Find(ERDFixtureKind::Locker, Friend->GetStaffNumber()), 120.0f, 100.0f); });
	Step(0.5f, [this] { HostPlayer->PressUse(); });
	Step(0.5f, [this] { Check(HostPlayer->GetStaffNumber() == 7, TEXT("a uniform somebody else wears is refused")); });
	// Mirror and wardrobe.
	Step(0.1f, [this] { Place(HostPlayer, FVector(230, 950, 90), FVector(20, 950, 90)); LookAt(HostPlayer, FVector(24, 950, 130)); HostPlayer->PickUniform(2); });
	Step(0.8f, [this] { Shot(TEXT("L4_mirror")); });
	Step(0.4f, [this, Find]
	{
		Place(HostPlayer, FVector(140, 830, 90), FVector(20, 830, 90));
		LookAt(HostPlayer, Find(ERDFixtureKind::Wardrobe, 2)->GetActorLocation());
		OldHat = HostPlayer->GetLook().Hat;
	});
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(0.5f, [this]
	{
		Check(HostPlayer->GetLook().Hat == OldHat + 1, TEXT("the wardrobe changes the hat"));
		// A fashion show, for the picture.
		FRDLook Outfit;
		int32 i = 0;
		for (ARDPlayer* Each : { Friend.Get(), Dummy.Get() })
		{
			Outfit.Hair = 3 + i; Outfit.HairColour = 2 + i; Outfit.Hat = i ? 5 : 3; Outfit.Bottoms = 1 + i; Outfit.Skin = 1 + 2 * i;
			Each->Introduce(FString(), 255, Outfit);
			Place(Each, FVector(280 + 130 * i, 1010, 90), FVector(280 + 130 * i, 700, 90));
			++i;
		}
		Place(HostPlayer, FVector(345, 760, 90), FVector(345, 1010, 90));
		LookAt(HostPlayer, FVector(345, 1010, 90));
	});
	Step(0.6f, [this] { Shot(TEXT("L5_fashion")); });
	// Lobby toys.
	Step(0.4f, [this, Hotel]
	{
		Place(Friend, FVector(850, 250, 90), FVector(500, 100, 90));
		Place(Dummy, FVector(500, 500, 90), FVector(500, 200, 90));
		Place(HostPlayer, FVector(400, 440, 90), FVector(0, 440, 90));
		LookAt(HostPlayer, FVector(12, 440, 235));
		Prop = NewProp(FVector(68, 440, 330));
		Prop->Grab->LastHolder = HostPlayer;
	});
	Step(0.25f, [this] { Shot(TEXT("L7_hoop")); });
	Step(1.2f, [this]
	{
		Check(HostPlayer->GetHoops() == 1, FString::Printf(TEXT("luggage through the hoop scores (%d)"), HostPlayer->GetHoops()));
		Prop->Destroy();
		Place(HostPlayer, FVector(500, 370, 90), FVector(500, 500, 90));
		LookAt(HostPlayer, Dummy->GetActorLocation() + FVector(0, 0, 20));
		Mark = Dummy->GetActorLocation();
	});
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(1.6f, [this] { Check(FVector::Dist2D(Mark, Dummy->GetActorLocation()) > 60.0f, FString::Printf(TEXT("Gary can be punched (%.0f cm)"), FVector::Dist2D(Mark, Dummy->GetActorLocation()))); });
	// The sign.
	Step(0.4f, [this, Stand, Find] { Stand(Find(ERDFixtureKind::Sign), 130.0f, 0.0f); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(1.0f, [this, Hotel] { Check(Hotel()->Countdown() > 2.0f, TEXT("the sign starts a countdown")); Shot(TEXT("L8_countdown")); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(5.0f, [this, Hotel, Find]
	{
		Check(Hotel()->IsLobby() && Hotel()->Countdown() < 0.0f, TEXT("turning the sign back cancels it"));
		Place(Friend, FVector(400, 1000, 90), FVector(400, 700, 90));
		HostPlayer->PressUse();
	});
	Step(6.5f, [this, Hotel, Find]
	{
		int32 Open = 0;
		for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It) { Open += It->Kind == ERDFixtureKind::HotelGate && !It->IsShut(); }
		Check(Hotel()->GetPhase() == ERDPhase::Prep && Open == 4 && Find(ERDFixtureKind::LockerGate)->IsShut(), TEXT("the sign opens the hotel and shuts the locker room"));
		Check(!Hotel()->IsOffLimits(Friend->GetActorLocation()), TEXT("nobody is left behind in the locker room"));
		Check(!Friend->IsReady() && HostPlayer->GetHoops() == 0, TEXT("everything from the lobby is reset"));
		const int32 Before = HostPlayer->GetStaffNumber();
		Find(ERDFixtureKind::Locker, 11)->UseBy(HostPlayer);
		Check(HostPlayer->GetStaffNumber() == Before, TEXT("no changing clothes during a shift"));
		// Back to plain names for the rest of the test.
		HostPlayer->Introduce(FString(), 0, FRDLook());
		Friend->Introduce(FString(), 1, FRDLook());
	});
}

void ARDSelfTest::BuildHotelSteps()
{
	auto Hotel = [this] { return ARDHotel::Get(this); };
	auto Room = [Hotel](int32 Number) { return Hotel()->GetRooms()[Number - 1].Get(); };
	auto Guest = [Hotel](int32 Number) { return Hotel()->GetGuests()[Number - 1].Get(); };
	auto Fixture = [this](ERDFixtureKind Kind, const ARDRoom* In = nullptr)
	{
		for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It)
		{
			if (It->Kind == Kind && It->Room == In)
			{
				return *It;
			}
		}
		return static_cast<ARDFixture*>(nullptr);
	};
	auto Compare = [this, Hotel](const TCHAR* Name)
	{
		int32 Red = 0;
		int32 Bright = 0;
		int32 Cold = 0;
		for (const ARDRoom* Each : Hotel()->GetRooms())
		{
			Red += Each->WallColour() == ERDPaint::Red;
			Bright += Each->IsBright();
			Cold += Each->IsCold();
		}
		Tell(FName(FString::Printf(TEXT("Hotel%s"), Name)), FVector(static_cast<int32>(Hotel()->GetPhase()) * 100 + Hotel()->GetGuests().Num() * 10 + Hotel()->GetReviews().Num(), Hotel()->GetMoney(), Red * 1000 + Bright * 100 + Cold * 10 + Hotel()->HasPower()));
	};
	auto GiveProp = [this](ERDPropKind Kind, const FVector& Where)
	{
		Prop = GetWorld()->SpawnActorDeferred<ARDProp>(ARDProp::StaticClass(), FTransform(Where));
		Prop->Kind = Kind;
		Prop->FinishSpawning(FTransform(Where));
	};

	Step(0.1f, [this, Hotel]
	{
		Check(Hotel()->GetRooms().Num() == 8 && Hotel()->RoomsOpen() == 4 && Hotel()->GetRooms()[7]->IsClosed() && !Hotel()->GetRooms()[3]->IsClosed() && Hotel()->GetGuests().Num() == 3 && Hotel()->GetPhase() == ERDPhase::Prep, TEXT("hotel opens with 4 of 8 rooms and 3 guests booked"));
		LookAt(HostPlayer, FVector(385, -200, 100));
	});
	Step(0.4f, [this] { Shot(TEXT("h1_lobby")); });

	// The test comes in two halves that can run at the same time: -RoomPart=1 or 2. Without it, both run in a row.
	int32 Part = 0;
	FParse::Value(FCommandLine::Get(), TEXT("RoomPart="), Part);
	if (Part != 2)
	{
	// Paint a wall by throwing a bucket at it.
	Step(0.3f, [this, Room, GiveProp]
	{
		const FVector Middle = Room(1)->GetActorLocation();
		Place(HostPlayer, Middle + FVector(-40, -60, 90), Middle + FVector(230, -60, 90));
		Place(Friend, Middle + FVector(150, -180, 90), Middle);
		GiveProp(ERDPropKind::PaintRed, Middle + FVector(90, -60, 25));
	});
	Step(1.2f, [this] { LookAt(HostPlayer, Prop->GetActorLocation()); });
	Step(0.3f, [this] { HostPlayer->PressGrab(); });
	Step(0.8f, [this, Room] { Check(HostPlayer->GetCarried() != nullptr, TEXT("picks up a paint bucket")); LookAt(HostPlayer, Room(1)->GetActorLocation() + FVector(0, 270, 150)); HostPlayer->StartThrow(); });
	Step(1.0f, [this] { HostPlayer->FinishThrow(); });
	Step(1.2f, [this, Room]
	{
		Check(Room(1)->WallPainted(2) == ERDPaint::Red, TEXT("a bucket thrown by hand paints the wall it hits"));
		Room(1)->PaintAll(ERDPaint::Plain);
	});
	Step(0.1f, [this, Room, GiveProp]
	{
		const FVector Middle = Room(1)->GetActorLocation();
		Prop->Destroy();
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector Way = i == 0 ? FVector(-1, 0, 0) : i == 1 ? FVector(1, 0, 0) : FVector(0, 1, 0);
			GiveProp(ERDPropKind::PaintRed, Middle + FVector(0, 0, 150 + 45 * i) + Way * 60);
			Prop->Grab->Release(Way * 900);
		}
	});
	Step(1.5f, [this, Room, Compare]
	{
		Check(Room(1)->WallColour() == ERDPaint::Red, TEXT("three thrown buckets paint the room red"));
		LookAt(HostPlayer, Room(1)->GetActorLocation() + FVector(100, 270, 140));
		Compare(TEXT("Painted"));
	});
	Step(0.4f, [this] { Shot(TEXT("h2_room")); });

	// Break and mend a lamp, then use the light switch.
	Step(0.3f, [this, Room, GiveProp]
	{
		Room(2)->FixLamp();
		const FVector Middle = Room(2)->GetActorLocation();
		Place(HostPlayer, Middle + FVector(0, -100, 90), Middle);
		GiveProp(ERDPropKind::Vase, Middle + FVector(0, 0, 180));
		Prop->Grab->Release(FVector(0, 0, 900));
	});
	Step(0.8f, [this, Room, GiveProp]
	{
		Check(Room(2)->IsLampBroken(), TEXT("a vase thrown at the lamp breaks it"));
		Prop->Destroy();
		GiveProp(ERDPropKind::Bulb, Room(2)->GetActorLocation() + FVector(0, 0, 20));
	});
	Step(1.0f, [this] { LookAt(HostPlayer, Prop->GetActorLocation()); });
	Step(0.3f, [this] { HostPlayer->PressGrab(); });
	Step(0.7f, [this] { HostPlayer->PressUse(); });
	Step(0.5f, [this, Room] { Check(!Room(2)->IsLampBroken() && Room(2)->IsBright(), TEXT("a new bulb mends the lamp")); });
	Step(0.1f, [this, Room, Fixture]
	{
		const FVector Switch = Fixture(ERDFixtureKind::LightSwitch, Room(2))->GetActorLocation();
		Place(HostPlayer, FVector(Switch.X, Switch.Y - 120, 90), Switch);
	});
	Step(0.4f, [this, Room, Fixture] { LookAt(HostPlayer, Fixture(ERDFixtureKind::LightSwitch, Room(2))->GetActorLocation()); });
	Step(0.4f, [this] { Shot(TEXT("h3_corridor")); HostPlayer->PressUse(); });
	Step(0.4f, [this, Room, Fixture] { Check(!Room(2)->IsBright(), TEXT("light switch works from the corridor")); LookAt(HostPlayer, Fixture(ERDFixtureKind::Thermostat, Room(2))->GetActorLocation()); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(0.4f, [this, Room, Compare] { Check(Room(2)->IsCold(), TEXT("thermostat freezes the room")); Compare(TEXT("Switches")); });

	}
	else
	{
		Step(0.1f, [Room] { Room(1)->PaintAll(ERDPaint::Red); });
	}

	// Open the hotel and check in the first guest.
	Step(0.4f, [this, Fixture] { const FVector Bell = Fixture(ERDFixtureKind::Bell)->GetActorLocation(); Place(HostPlayer, FVector(520, -200, 90), Bell); });
	Step(0.4f, [this, Fixture] { LookAt(HostPlayer, Fixture(ERDFixtureKind::Bell)->GetActorLocation()); });
	Step(0.4f, [this, Hotel] { Coins = Hotel()->GetMoney(); HostPlayer->PressUse(); });
	Until(8.0f, [Guest] { return Guest(1)->GetState() == ERDGuestState::AtDesk; }, [this, Hotel, Guest] { Check(Hotel()->GetPhase() == ERDPhase::Night && Guest(1)->GetState() == ERDGuestState::AtDesk, TEXT("the bell opens the hotel and the Bride arrives")); });
	Step(2.4f, [this, Guest]
	{
		const FVector At = Guest(1)->GetActorLocation();
		Place(HostPlayer, FVector(At.X - 170, At.Y, 90), At);
		Place(Friend, FVector(At.X - 420, At.Y + 160, 90), At);
	});
	Step(0.5f, [this, Guest] { LookAt(HostPlayer, Guest(1)->GetActorLocation() + FVector(0, 0, 110)); });
	Step(0.5f, [this] { Shot(TEXT("h4_guest")); HostPlayer->PressUse(); });
	Step(0.3f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Settling, TEXT("the Bride is checked in")); });
	Until(16.0f, [Guest] { return Guest(1)->GetState() == ERDGuestState::Content; }, [this, Hotel, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content && Hotel()->GetMoney() > Coins, FString::Printf(TEXT("the Bride likes her red room (money %d)"), Hotel()->GetMoney())); });

	if (Part != 1)
	{
	// The friend screams at a guest who asked for it.
	Step(0.2f, [this, Guest] { Guest(1)->ForceWant(ERDWant::Scream, 30.0f); Place(Friend, Guest(1)->GetActorLocation() + FVector(0, -220, 85), Guest(1)->GetActorLocation()); });
	Step(0.8f, [this] { Tell(TEXT("Scream")); });
	Step(0.8f, [this] { Tell(TEXT("Scream")); });
	Step(0.8f, [this] { Tell(TEXT("Scream")); });
	Step(0.8f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("three screams make a guest happy")); });
	// The same again with a pretend microphone: quiet talking does nothing, two real roars do it.
	auto Mic = [this](float Loud) { if (URDMic* Ear = URDMic::Get(this)) { Ear->Pretend(Loud); } };
	Step(1.5f, [this, Guest, Mic] { Guest(1)->ForceWant(ERDWant::Scream, 40.0f); Place(HostPlayer, Guest(1)->GetActorLocation() + FVector(130, -200, 85), Guest(1)->GetActorLocation() + FVector(0, 0, 100)); Mic(0.5f); });
	Step(0.8f, [this, Guest, Mic] { Check(Guest(1)->GetState() == ERDGuestState::Waiting, TEXT("talking normally is not a scream")); Mic(0.95f); });
	Step(1.0f, [this, Mic] { Shot(TEXT("h4f_mic")); Mic(0.0f); });
	Step(1.0f, [Mic] { Mic(0.95f); });
	Step(0.8f, [this, Guest, Mic] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("shouting into the microphone makes a guest happy")); Mic(-1.0f); });

	// The newer wishes.
	auto Near = [this, Guest](ARDPlayer* Who, double X) { const FVector At = Guest(1)->GetRoom()->GetActorLocation(); Place(Who, At + FVector(X, -120, 90), At + FVector(0, 110, 90)); };
	auto Happy = [this, Guest](const TCHAR* Text) { Check(Guest(1)->GetState() == ERDGuestState::Content, Text); };
	Step(0.4f, [this, Guest, Near] { Guest(1)->ForceWant(ERDWant::Dance, 60.0f); Near(HostPlayer, 0); Near(Friend, 130); });
	for (int32 i = 0; i < 7; ++i)
	{
		Step(1.0f, [this] { HostPlayer->PressJump(); });
		Step(0.15f, [this] { HostPlayer->StopJumping(); });
	}
	Step(0.5f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Waiting && Guest(1)->GetProgress() > 0.6f, TEXT("one dancer is not enough for a show")); Shot(TEXT("h4g_dance")); Tell(TEXT("Dance")); });
	Step(1.3f, [this] { Tell(TEXT("Dance")); });
	Step(1.3f, [this] { Tell(TEXT("Dance")); });
	Until(8.0f, [Guest] { return Guest(1)->GetState() == ERDGuestState::Content; }, [Happy] { Happy(TEXT("two dancers make a guest happy")); });
	Step(0.4f, [this, Guest, Near] { Guest(1)->ForceWant(ERDWant::Story, 60.0f); Near(HostPlayer, 0); });
	Step(6.0f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Waiting && Guest(1)->GetProgress() > 0.3f, TEXT("a bedtime story takes a while")); Shot(TEXT("h4h_story")); });
	Until(8.0f, [Guest] { return Guest(1)->GetState() == ERDGuestState::Content; }, [Happy] { Happy(TEXT("a whole story makes a guest happy")); });
	Step(0.4f, [this, Guest, Near] { Guest(1)->ForceWant(ERDWant::Choir, 60.0f); Near(HostPlayer, 0); Near(Friend, 130); });
	Step(0.8f, [this] { HostPlayer->PressScream(); });
	Step(0.8f, [this] { HostPlayer->PressScream(); });
	Step(0.3f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Waiting, TEXT("one person is not a duet")); Tell(TEXT("Scream")); });
	Step(1.0f, [Happy] { Happy(TEXT("two people screaming together make a guest happy")); });
	Step(0.4f, [this, Guest, Near] { Guest(1)->ForceWant(ERDWant::Colleague, 60.0f); const FVector At = Guest(1)->GetActorLocation(); Place(HostPlayer, At + FVector(60, -330, 90), At); Place(Friend, At + FVector(190, -400, 90), At); Place(Dummy, At + FVector(0, -220, 90), At); });
	Step(0.8f, [this, Guest] { Dummy->Grab->Take(HostPlayer); LookAt(HostPlayer, Guest(1)->GetActorLocation() + FVector(0, 0, 110)); });
	Step(0.6f, [this] { HostPlayer->StartThrow(); });
	Step(0.6f, [this] { Shot(TEXT("h4i_colleague")); HostPlayer->FinishThrow(); });
	Step(1.5f, [Happy] { Happy(TEXT("Gary thrown at a guest makes them happy")); });
	for (const TPair<ERDWant, ERDPropKind>& Each : { TPair<ERDWant, ERDPropKind>(ERDWant::Cat, ERDPropKind::Cat), TPair<ERDWant, ERDPropKind>(ERDWant::Wine, ERDPropKind::Wine), TPair<ERDWant, ERDPropKind>(ERDWant::Armchair, ERDPropKind::Armchair) })
	{
		Step(0.4f, [this, Guest, GiveProp, Each] { Guest(1)->ForceWant(Each.Key, 30.0f); GiveProp(Each.Value, Guest(1)->GetRoom()->GetActorLocation() + FVector(100, -100, 60)); });
		Step(2.4f, [this, Guest, Each] { Check(Guest(1)->GetState() == ERDGuestState::Content, FString::Printf(TEXT("delivering what is asked for works (%s)"), *ARDGhost::WantText(Each.Key))); if (IsValid(Prop)) { Prop->Destroy(); } });
	}
	Step(0.4f, [this, Guest] { Guest(1)->ForceWant(ERDWant::Hide, 90.0f); Place(HostPlayer, FVector(500, 0, 90), FVector::ZeroVector); Place(Friend, FVector(650, 0, 90), FVector::ZeroVector); });
	Step(14.0f, [this, Guest] { Mark = Guest(1)->GetActorLocation(); Check(Guest(1)->IsHiding() && FVector::Dist(Mark, Guest(1)->GetRoom()->GetActorLocation()) > 600.0, FString::Printf(TEXT("a guest hides somewhere in the hotel (%s)"), *Mark.ToCompactString())); HostPlayer->TeleportTo(Mark + FVector(0, 0, 90), FRotator::ZeroRotator, false, true); });
	Step(1.0f, [this, Happy] { Shot(TEXT("h4j_found")); Happy(TEXT("finding them makes a guest happy")); });

	// Breakdowns.
	auto BreakIt = [this](ERDFixtureKind Kind) { for (TActorIterator<ARDFixture> It(GetWorld()); It; ++It) { if (It->Kind == Kind) { Machine = *It; } } };
	Step(0.4f, [this, BreakIt] { BreakIt(ERDFixtureKind::Pipe); Machine->Break(nullptr); const FVector At = Machine->GetActorLocation(); Place(HostPlayer, At + Machine->GetActorForwardVector() * 150.0 - FVector(0, 0, 8), At); });
	Step(0.8f, [this, Hotel] { LookAt(HostPlayer, Machine->GetActorLocation()); Check(Hotel()->IsWet(HostPlayer->GetActorLocation()) && HostPlayer->GetCharacterMovement()->GroundFriction < 1.0f, TEXT("a burst pipe makes the floor slippery")); });
	Step(0.6f, [this] { Shot(TEXT("h4k_pipe")); });
	for (int32 i = 0; i < 6; ++i)
	{
		Step(0.25f, [this] { HostPlayer->PressUse(); });
	}
	Step(0.4f, [this, Hotel] { Check(!Machine->IsBroken() && !Hotel()->IsWet(HostPlayer->GetActorLocation()), TEXT("hitting a pipe six times fixes it")); });
	Step(0.2f, [this, BreakIt, Room, Hotel] { BreakIt(ERDFixtureKind::Boiler); if (Room(1)->IsCold()) { Room(1)->ToggleCold(); } Machine->Break(nullptr); Check(Room(1)->IsCold(), TEXT("a dead boiler freezes the rooms")); Place(HostPlayer, Machine->GetActorLocation() + FVector(-190, -190, 90), Machine->GetActorLocation()); });
	Step(0.6f, [this] { LookAt(HostPlayer, Machine->GetActorLocation() + FVector(0, 0, 110)); });
	Step(0.6f, [this, Room] { Shot(TEXT("h4l_boiler")); Machine->Repair(); Check(!Room(1)->IsCold(), TEXT("a mended boiler warms them up again")); });
	// Sabotage with a delay.
	Step(0.2f, [this, BreakIt, Guest] { BreakIt(ERDFixtureKind::Pipe); HostPlayer->BecomePossessed(Guest(1)); const FVector At = Machine->GetActorLocation(); Place(HostPlayer, At + Machine->GetActorForwardVector() * 150.0 - FVector(0, 0, 8), At); });
	Step(0.5f, [this] { LookAt(HostPlayer, Machine->GetActorLocation()); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(0.4f, [this] { Check(Machine->IsLoose() && !Machine->IsBroken(), TEXT("a possessed player can loosen a pipe")); Machine->UseBy(Friend); Check(!Machine->IsLoose(), TEXT("a colleague who notices can tighten it")); Machine->Loosen(HostPlayer); });
	Step(ARDFixture::FuseTime + 1.0f, [this, Hotel] { Check(Machine->IsBroken(), TEXT("a loosened pipe bursts later")); Machine->Repair(); Hotel()->EndPossession(HostPlayer, true); });

	}
	if (Part != 2)
	{
	Step(0.2f, [this, Guest] { const FVector At(700, 300, 90); Place(Friend, At, At + FVector(-200, 0, 0)); Place(HostPlayer, At - FVector(190, 0, 0), At); });
	Step(0.4f, [this] { LookAt(HostPlayer, Friend->GetActorLocation() + FVector(0, 0, 40)); Tell(TEXT("Smoke")); });
	Step(1.8f, [this] { Shot(TEXT("h4c_smoke")); Check(Friend->IsSmoking(), TEXT("the friend's smoke break is seen by the host")); });

	// Room service: one head.
	Step(0.2f, [this, Guest, GiveProp] { Guest(1)->ForceWant(ERDWant::Head, 30.0f); GiveProp(ERDPropKind::Head, Guest(1)->GetRoom()->GetActorLocation() + FVector(100, -100, 60)); });
	Step(2.5f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("a delivered head makes a guest happy")); });

	// Cursed luggage: wriggles free, then gets delivered.
	Step(0.2f, [this, Guest, GiveProp]
	{
		const FVector Lobby(700, 350, 0);
		Place(HostPlayer, Lobby + FVector(0, 0, 90), Lobby + FVector(120, 0, 30));
		GiveProp(ERDPropKind::Luggage, Lobby + FVector(120, 0, 40));
	});
	Step(0.4f, [this] { LookAt(HostPlayer, Prop->GetActorLocation()); });
	Step(0.2f, [this] { Shot(TEXT("h4b_luggage")); LookAt(HostPlayer, Prop->GetActorLocation()); HostPlayer->PressGrab(); });
	Step(0.5f, [this] { Check(HostPlayer->GetCarried() != nullptr, TEXT("cursed luggage can be caught")); });
	Until(11.0f, [this] { return HostPlayer->GetCarried() == nullptr; }, [this, Guest] { Check(HostPlayer->GetCarried() == nullptr, TEXT("cursed luggage wriggles free")); Guest(1)->ForceWant(ERDWant::Luggage, 30.0f); });
	Step(0.5f, [this, Guest] { Prop->Grab->Release(FVector::ZeroVector); Prop->SetActorLocation(Guest(1)->GetRoom()->GetActorLocation() + FVector(100, -100, 60), false, nullptr, ETeleportType::TeleportPhysics); });
	Step(2.5f, [this, Guest] { Check(Guest(1)->GetState() == ERDGuestState::Content, TEXT("delivered luggage makes a guest happy")); });

	// Ignore a guest: they get inside somebody. A hot wash cures it.
	// Cook a dinner, fetch it and serve it.
	Step(0.3f, [this, Guest, Fixture] { Guest(1)->ForceWant(ERDWant::Dinner, 60.0f); const FVector Pot = Fixture(ERDFixtureKind::Cooker)->GetActorLocation(); Place(HostPlayer, Pot + FVector(-170, 0, 90), Pot + FVector(0, 0, 70)); });
	Step(0.8f, [this, Fixture] { LookAt(HostPlayer, Fixture(ERDFixtureKind::Cooker)->GetActorLocation() + FVector(0, 0, 70)); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(0.8f, [this, Fixture] { Check(Fixture(ERDFixtureKind::Cooker)->IsCooking(), TEXT("the cooker starts cooking")); Shot(TEXT("h4d_cooker")); });
	auto Dinner = [this]() { for (TActorIterator<ARDProp> It(GetWorld()); It; ++It) { if (It->Kind == ERDPropKind::Dinner) { return *It; } } return static_cast<ARDProp*>(nullptr); };
	Until(10.0f, [Dinner] { return Dinner() != nullptr; }, [this, Dinner] { Check(Dinner() != nullptr, TEXT("dinner flies out when it is ready")); });
	Step(1.2f, [this, Dinner] { if (Dinner()) { LookAt(HostPlayer, Dinner()->GetActorLocation()); } });
	Step(0.4f, [this] { Shot(TEXT("h4e_dinner")); });
	Step(1.0f, [this, Guest, Dinner]
	{
		if (ARDProp* Plate = Dinner())
		{
			Plate->Grab->Take(HostPlayer);
			Plate->Grab->Release(FVector::ZeroVector);
			Plate->SetActorLocation(Guest(1)->GetRoom()->GetActorLocation() + FVector(100, -100, 60));
		}
	});
	Step(2.0f, [this, Guest, Dinner] { Check(Guest(1)->GetState() == ERDGuestState::Content && !Dinner(), TEXT("a served dinner makes a guest happy and is eaten")); });
	Step(0.2f, [this, Hotel]
	{
		int32 Gatecrashers = 0;
		for (TActorIterator<ARDGhost> It(GetWorld()); It; ++It) { Gatecrashers += It->GetState() != ERDGuestState::Away && !Hotel()->GetGuests().Contains(*It); }
		Check(Gatecrashers == 0, TEXT("only booked guests turn up"));
	});
	Step(0.2f, [Guest] { Guest(1)->ForceWant(ERDWant::Vase, 0.5f); });
	Step(2.5f, [this, Guest]
	{
		Check(HostPlayer->IsPossessed() != Friend->IsPossessed() && Guest(1)->GetState() == ERDGuestState::Possessing, FString::Printf(TEXT("an ignored guest possesses one person (%s)"), HostPlayer->IsPossessed() ? TEXT("host") : TEXT("friend")));
		Shot(TEXT("h5_possessed"));
		Tell(TEXT("Possessed"), FVector(Friend->IsPossessed() ? 1 : 0, 0, 0));
	});
	Step(0.4f, [this, Hotel]
	{
		ARDPlayer* Who = HostPlayer->IsPossessed() ? HostPlayer.Get() : Friend.Get();
		Coins = Hotel()->GetMoney();
		Hotel()->Deed(Who->GetSecretJob(), Who);
		Check(Hotel()->GetMoney() < Coins, TEXT("doing the secret job costs the hotel money"));
		Coins = Hotel()->GetMoney();
		Place(Who, FVector(-460, -460, -260), FVector(-560, -560, -260));
	});
	Step(0.4f, [this, Fixture]
	{
		ARDPlayer* Who = HostPlayer->IsPossessed() ? HostPlayer.Get() : Friend.Get();
		Who->TeleportTo(Fixture(ERDFixtureKind::Washer)->GetActorTransform().TransformPosition(FVector(20, 0, 115)), Who->GetActorRotation());
	});
	Step(1.0f, [this] { Check(HostPlayer->Grab->IsPinned() != Friend->Grab->IsPinned(), TEXT("the washing machine starts")); });
	Until(5.0f, [this] { return !HostPlayer->IsPossessed() && !Friend->IsPossessed(); }, [this, Hotel] { Check(!HostPlayer->IsPossessed() && !Friend->IsPossessed() && Hotel()->GetMoney() > Coins, TEXT("a hot wash cures possession and earns a reward")); });

	// Throw Gary into the washing machine from a distance.
	Step(3.5f, [this] { Place(HostPlayer, FVector(-300, -300, -260), FVector(-560, -560, -260)); Place(Dummy, FVector(-390, -390, -260), FVector(-300, -300, -260)); Place(Friend, FVector(-220, -440, -260), FVector(-560, -560, -260)); });
	Step(1.0f, [this] { LookAt(HostPlayer, Dummy->GetActorLocation()); });
	Step(0.3f, [this] { HostPlayer->PressGrab(); });
	Step(1.0f, [this] { LookAt(HostPlayer, FVector(-560, -560, -220)); HostPlayer->StartThrow(); });
	Step(0.4f, [this] { Shot(TEXT("h6_laundry")); HostPlayer->FinishThrow(); });
	Step(1.2f, [this] { Check(Dummy->Grab->IsPinned(), TEXT("Gary can be thrown into the washing machine")); });

	// Past midnight with nobody possessed yet: the hotel makes sure somebody is.
	Step(3.0f, [this, Hotel, Guest] { Guest(1)->ReturnFrom(Guest(1)->GetRoom()->GetActorLocation(), true); Hotel()->SkipToLate(); });
	Step(1.0f, [this, Hotel]
	{
		ARDPlayer* Who = HostPlayer->IsPossessed() ? HostPlayer.Get() : Friend->IsPossessed() ? Friend.Get() : nullptr;
		Check(Who != nullptr, TEXT("every night has a possession after midnight"));
		Hotel()->EndPossession(Who, true);
		Hotel()->SetPower(true, nullptr);
	});

	// The Previous Manager: frozen while watched, comes closer when nobody looks.
	Step(3.0f, [this, Hotel]
	{
		Hotel()->SetPower(false, nullptr);
		Place(HostPlayer, FVector(900, 100, 90), FVector(200, 100, 90));
		Place(Friend, FVector(1000, 100, 90), FVector(200, 100, 90));
	});
	Step(7.0f, [this, Hotel]
	{
		Check(Hotel()->GetStalker()->IsHunting(), TEXT("something comes out in the dark"));
		Hotel()->GetStalker()->SetActorLocation(FVector(450, 100, 0));
		LookAt(HostPlayer, FVector(450, 100, 150));
	});
	Step(0.4f, [this, Hotel] { Mark = Hotel()->GetStalker()->GetActorLocation(); Shot(TEXT("h7a_stalker")); });
	Step(1.2f, [this, Hotel] { Check(Hotel()->GetStalker()->IsWatched() && FVector::Dist(Mark, Hotel()->GetStalker()->GetActorLocation()) < 5.0, TEXT("it stands still while somebody watches")); LookAt(HostPlayer, FVector(1200, 100, 90)); if (APlayerController* Remote = Cast<APlayerController>(Friend->GetController())) { Remote->ClientSetRotation(FRotator::ZeroRotator); } });
	Until(6.0f, [Hotel] { return Hotel()->GetStalker()->GetCatches() > 0; }, [this, Hotel] { Check(Hotel()->GetStalker()->GetCatches() > 0, TEXT("it catches somebody who looked away")); Hotel()->SetPower(true, nullptr); });

	// Whoever was caught is a useless ghost until washed.
	Step(1.8f, [this, Hotel, GiveProp]
	{
		Check(HostPlayer->IsDead() || Friend->IsDead(), TEXT("being caught turns you into a ghost bellhop"));
		HostPlayer->Die();
		Friend->Revive();
		Place(HostPlayer, FVector(300, 100, 90), FVector(600, 100, 90));
		Place(Friend, FVector(600, 100, 90), FVector(300, 100, 90));
		if (APlayerController* Remote = Cast<APlayerController>(Friend->GetController())) { Remote->ClientSetRotation(FRotator(0, 180, 0)); }
	});
	Step(0.8f, [this] { LookAt(HostPlayer, Friend->GetActorLocation()); });
	Step(0.5f, [this] { Shot(TEXT("h7b_dead")); Tell(TEXT("Dead"), FVector(HostPlayer->IsDead(), 0, 0)); Place(Friend, FVector(480, 100, 90), FVector(300, 100, 90)); });
	Step(0.8f, [this] { LookAt(HostPlayer, Friend->GetActorLocation()); HostPlayer->PressGrab(); });
	Step(0.4f, [this] { Check(!HostPlayer->GetCarried(), TEXT("a ghost bellhop cannot pick anything up")); HostPlayer->Wash(); });
	Step(0.6f, [this] { Check(!HostPlayer->IsDead(), TEXT("the washing machine brings them back")); Tell(TEXT("Dead"), FVector(HostPlayer->IsDead(), 0, 0)); });

	// Power cut, then the morning.
	Step(3.0f, [this, Hotel] { Hotel()->SetPower(false, nullptr); Place(HostPlayer, FVector(-100, 0, 90), FVector(-900, 0, 90)); });
	Step(0.8f, [this, Compare] { Shot(TEXT("h7_dark")); Compare(TEXT("Dark")); });
	Step(0.5f, [this, Hotel, Fixture] { const FVector Box = Fixture(ERDFixtureKind::FuseBox)->GetActorLocation(); Place(HostPlayer, FVector(Box.X - 150, Box.Y, Box.Z - 48), Box); });
	Step(0.6f, [this, Fixture] { LookAt(HostPlayer, Fixture(ERDFixtureKind::FuseBox)->GetActorLocation()); });
	Step(0.4f, [this] { Shot(TEXT("h8_fuse")); HostPlayer->PressUse(); });
	Step(0.4f, [this, Hotel] { Check(Hotel()->HasPower(), TEXT("the fuse box brings the power back")); Hotel()->StartPhase(ERDPhase::Morning); });
	Step(0.8f, [this, Hotel, Compare] { Check(Hotel()->GetReviews().Num() >= 2, TEXT("morning reviews are written")); for (const FString& Each : Hotel()->GetReviews()) { UE_LOG(LogRoom, Display, TEXT("ROOMTEST NOTE %s"), *Each); } Shot(TEXT("h9_reviews")); Compare(TEXT("Morning")); });
	Step(0.3f, [this, Hotel, Fixture]
	{
		Check(!Hotel()->IsBankrupt(), FString::Printf(TEXT("rent is paid ($%d left)"), Hotel()->GetMoney()));
		Hotel()->Earn(500);
		const FVector Board = Fixture(ERDFixtureKind::Upgrade)->GetActorLocation();
		Place(HostPlayer, FVector(Board.X, Board.Y - 170, 90), Board);
	});
	Step(0.5f, [this, Hotel, Fixture] { LookAt(HostPlayer, Fixture(ERDFixtureKind::Upgrade)->GetActorLocation()); Coins = Hotel()->GetMoney(); });
	Step(0.4f, [this] { HostPlayer->PressUse(); });
	Step(0.5f, [this, Hotel, Fixture] { const ERDUpgrade What = Fixture(ERDFixtureKind::Upgrade)->Sells; Check(Hotel()->Level(What) == 1 && Hotel()->GetMoney() < Coins, TEXT("an upgrade can be bought from its board")); });
	Step(0.2f, [this, Hotel] { Hotel()->RingBell(HostPlayer); Check(Hotel()->IsLobby(), TEXT("clocking off closes the hotel again")); Hotel()->StartPhase(ERDPhase::Prep); });
	Step(1.0f, [this, Hotel] { Shot(TEXT("hb_shop")); Check(Hotel()->GetTwist() != ERDTwist::None, FString::Printf(TEXT("the second night has a twist (%s)"), *ARDHotel::TwistText(Hotel()->GetTwist()))); });
	Step(0.8f, [this, Hotel, Compare] { Check(Hotel()->GetPhase() == ERDPhase::Prep && Hotel()->GetNight() == 2, TEXT("the next night begins")); TSet<ARDRoom*> Booked; TSet<ERDWant> Wishes; TSet<ERDGuestKind> Kinds; bool bEasy = false; for (ARDGhost* Each : Hotel()->GetGuests()) { Booked.Add(Each->GetRoom()); Wishes.Add(Each->FirstWish()); Kinds.Add(Each->GetKind()); bEasy |= Each->IsRoomReady() && Each->FirstWish() != ERDWant::Dark; } Check(Booked.Num() == 3 && Wishes.Num() == 3 && Kinds.Num() == 3 && !bEasy, TEXT("new bookings: three rooms, guests and wishes, none ready yet")); Compare(TEXT("Night2")); });
	// MORE ROOMS, twice: every bedroom opens and two more guests come.
	Step(0.3f, [this, Hotel] { Hotel()->Earn(3000); Coins = Hotel()->GetMoney(); Hotel()->Buy(ERDUpgrade::Rooms, HostPlayer); Hotel()->Buy(ERDUpgrade::Rooms, HostPlayer); Hotel()->Buy(ERDUpgrade::Rooms, HostPlayer); Hotel()->StartPhase(ERDPhase::Lobby); Hotel()->StartPhase(ERDPhase::Prep); });
	Step(0.8f, [this, Hotel]
	{
		int32 Shut = 0;
		for (const ARDRoom* Each : Hotel()->GetRooms()) { Shut += Each->IsClosed(); }
		Check(Hotel()->Level(ERDUpgrade::Rooms) == 2 && Hotel()->GetMoney() < Coins && Shut == 0 && Hotel()->GetGuests().Num() == 5, FString::Printf(TEXT("buying more rooms opens them all and brings 5 guests (%d shut, %d guests)"), Shut, Hotel()->GetGuests().Num()));
	});
	Step(0.3f, [this, Hotel] { Hotel()->Earn(-9000); Hotel()->StartPhase(ERDPhase::Morning); });
	Step(0.5f, [this, Hotel] { Check(Hotel()->IsBankrupt(), TEXT("missing the rent means bankruptcy")); Shot(TEXT("hc_bankrupt")); Hotel()->RingBell(HostPlayer); Hotel()->StartPhase(ERDPhase::Prep); });
	Step(0.5f, [this, Hotel, Compare] { Check(Hotel()->GetNight() == 1 && Hotel()->GetMoney() == 0 && Hotel()->Level(ERDUpgrade::Coffee) == 0, TEXT("a bankrupt hotel starts again from the first night")); Check(Hotel()->GetRooms()[7]->IsClosed() && Hotel()->GetGuests().Num() == 3, TEXT("and its extra rooms are locked again")); Compare(TEXT("Again")); });
	Step(0.5f, [this, Hotel]
	{
		// A group photo of the two newest guests.
		bool bUsual = true;
		for (ARDGhost* Each : Hotel()->GetGuests()) { bUsual &= Each->GetKind() == Each->UsualKind(); }
		Check(bUsual, TEXT("the first night has its usual guests"));
		Hotel()->StartPhase(ERDPhase::Night);
		Hotel()->GetGuests()[0]->BecomeKind(ERDGuestKind::Diva);
		Hotel()->GetGuests()[1]->BecomeKind(ERDGuestKind::Chef);
		Hotel()->GetGuests()[0]->ReturnFrom(FVector(520, 40, 5), true);
		Hotel()->GetGuests()[1]->ReturnFrom(FVector(520, 200, 5), true);
		Place(HostPlayer, FVector(1000, 120, 90), FVector(520, 120, 150));
	});
	Step(0.4f, [this, Hotel] { LookAt(HostPlayer, FVector(450, 120, 150)); });
	Step(0.3f, [this] { Shot(TEXT("hd_guests")); });
	Step(0.7f, [this] {});
	// Every ghost has its own way of being furious.
	Step(0.2f, [this, Hotel] { Hotel()->GetGuests()[0]->ThrowTantrum(); Hotel()->GetGuests()[1]->ThrowTantrum(); });
	Step(0.3f, [this, Hotel]
	{
		int32 Broken = 0;
		int32 Plates = 0;
		for (const ARDRoom* Each : Hotel()->GetRooms()) { Broken += Each->IsLampBroken(); }
		for (TActorIterator<ARDProp> It(GetWorld()); It; ++It) { Plates += It->Kind == ERDPropKind::Dinner; }
		Check(Broken == Hotel()->GetRooms().Num() && Plates == 3, FString::Printf(TEXT("the Diva breaks every bulb (%d) and the Chef throws plates (%d)"), Broken, Plates));
		Shot(TEXT("he_tantrum"));
		Hotel()->GetGuests()[1]->BecomeKind(ERDGuestKind::Miner);
		Hotel()->GetGuests()[1]->ThrowTantrum();
		Check(!Hotel()->HasPower(), TEXT("the Miner takes the power out"));
		Hotel()->SetPower(true, nullptr);
		Hotel()->GetGuests()[1]->BecomeKind(ERDGuestKind::Bride);
		Hotel()->GetGuests()[1]->ThrowTantrum();
		Hotel()->GetGuests()[1]->BecomeKind(ERDGuestKind::Colonel);
		Hotel()->GetGuests()[1]->ThrowTantrum();
	});
	Step(4.0f, [this] {});
	}
	// The friend drops out at the worst moment: possessed, with something in their hands.
	Step(0.5f, [this, Hotel, GiveProp]
	{
		Hotel()->GetGuests()[0]->ForceWant(ERDWant::Scream, 60.0f);
		Friend->BecomePossessed(Hotel()->GetGuests()[0]);
		GiveProp(ERDPropKind::Vase, Friend->GetActorLocation() + FVector(0, 0, 120));
		Prop->Grab->Take(Friend);
	});
	Step(1.0f, [this] { Check(Friend->IsPossessed() && Friend->GetCarried() == Prop->Grab, TEXT("friend is possessed and carrying something")); Tell(TEXT("Quit")); });
	Until(12.0f, [Hotel] { return Hotel()->StaffCount() == 1; }, [this, Hotel]
	{
		Check(Hotel()->StaffCount() == 1 && !Prop->Grab->IsHeld() && Hotel()->GetGuests()[0]->GetState() == ERDGuestState::Content, TEXT("when a friend drops out, the ghost comes back and nothing is left hanging"));
	});
	Step(1.5f, [this] { UE_LOG(LogRoom, Display, TEXT("ROOMTEST DONE [host]")); FPlatformMisc::RequestExit(false); });
}
