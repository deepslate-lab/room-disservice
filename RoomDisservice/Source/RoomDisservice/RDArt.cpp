#include "RDArt.h"
#include "RoomDisservice.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

const TCHAR* FRDDish::Name(int32 Food)
{
	switch (Food)
	{
	case Steak: return TEXT("steak");
	case Burger: return TEXT("burger");
	case Ham: return TEXT("ham");
	case Water: return TEXT("water");
	case Coffee: return TEXT("coffee");
	case Cocktail: return TEXT("cocktail");
	default: return TEXT("nothing");
	}
}

FString FRDDish::Recipe() const
{
	if (Food == Cocktail)
	{
		FString Text;
		for (const TPair<uint8, const TCHAR*>& Each : { TPair<uint8, const TCHAR*>(A, TEXT("red")), TPair<uint8, const TCHAR*>(B, TEXT("green")), TPair<uint8, const TCHAR*>(Salt, TEXT("blue")) })
		{
			if (Each.Key > 0)
			{
				Text += FString::Printf(TEXT("%s%d %s"), Text.IsEmpty() ? TEXT("") : TEXT(", "), Each.Key, Each.Value);
			}
		}
		return Text;
	}
	return Food >= Water ? FString(Name(Food)) : FString::Printf(TEXT("%s, %d salt, %d pepper"), Name(Food), Salt, Pepper);
}

FString FRDDish::Look() const
{
	if (IsEmpty())
	{
		return TEXT("empty");
	}
	if (Food == Cocktail)
	{
		return Recipe();
	}
	if (Food >= Water)
	{
		return FString::Printf(TEXT("%s, %s"), Name(Food), A >= 4 ? TEXT("full") : *FString::Printf(TEXT("%d/4 full"), A));
	}
	static const TCHAR* const Done[] = { TEXT("raw"), TEXT("cooked"), TEXT("burnt") };
	return A == B ? FString::Printf(TEXT("%s %s, %d salt, %d pepper"), Done[A % 3], Name(Food), Salt, Pepper) : FString::Printf(TEXT("%s (%s on one side, %s on the other), %d salt, %d pepper"), Name(Food), Done[A % 3], Done[B % 3], Salt, Pepper);
}

float FRDDish::Judge(const FRDDish& Order, const FRDDish& Dish, bool bFussy, FString& Verdict)
{
	if (Order.Food == Cocktail)
	{
		const int32 Off = FMath::Abs(Order.A - Dish.A) + FMath::Abs(Order.B - Dish.B) + FMath::Abs(Order.Salt - Dish.Salt);
		Verdict = Off == 0 ? TEXT("Shaken, stirred and haunted. Perfect.") : Off == 1 ? TEXT("Nearly the drink I ordered.") : TEXT("What IS this? Drain cleaner?");
		return Off == 0 ? 1.6f : Off == 1 ? 0.8f : 0.3f;
	}
	const int32 Salty = Dish.Salt - Order.Salt;
	const int32 Peppery = Dish.Pepper - Order.Pepper;
	if (Salty >= 3 || Peppery >= 3)
	{
		Verdict = Salty >= 3 ? TEXT("SALT! It is ALL SALT!") : TEXT("My mouth! It is on FIRE!");
		return 0.0f;
	}
	int32 Faults = 0;
	auto Blame = [&Faults, &Verdict](int32 Much, const TCHAR* Why)
	{
		Faults += Much;
		Verdict = Why;
	};
	const int32 Slack = bFussy ? 1 : 2;
	if (FMath::Abs(Peppery) >= Slack) { Blame(1, Peppery > 0 ? TEXT("Too much pepper.") : TEXT("Did you forget the pepper?")); }
	if (FMath::Abs(Salty) >= Slack) { Blame(1, Salty > 0 ? TEXT("Too salty.") : TEXT("It tastes of nothing. Salt?")); }
	if (Dish.A == Burnt || Dish.B == Burnt) { Blame((Dish.A == Burnt) + (Dish.B == Burnt), TEXT("This is charcoal.")); }
	if (Dish.A == Raw || Dish.B == Raw) { Blame((Dish.A == Raw) + (Dish.B == Raw), TEXT("It is RAW. It mooed at me.")); }
	if (Dish.Food != Order.Food) { Blame(2, TEXT("That is not what I ordered.")); }
	if (Faults == 0)
	{
		Verdict = TEXT("Perfect. I could die again.");
	}
	return Faults == 0 ? 1.6f : Faults == 1 ? 1.0f : Faults == 2 ? 0.55f : 0.2f;
}

UStaticMesh* RDArt::Mesh(const TCHAR* Name)
{
	UStaticMesh* Found = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Art/%s.%s"), Name, Name));
	if (!Found)
	{
		UE_LOG(LogRoom, Warning, TEXT("No model called %s"), Name);
	}
	return Found;
}

void RDArt::Fit(UStaticMeshComponent* Part, const TCHAR* Name, const FVector& Size, const FVector& At, float Yaw)
{
	UStaticMesh* Shape = Mesh(Name);
	if (!Shape)
	{
		return;
	}
	const FBox Box = Shape->GetBoundingBox();
	const FVector Real = Box.GetSize().ComponentMax(FVector(0.1));
	FVector Scale(Size.X / Real.X, Size.Y / Real.Y, Size.Z / Real.Z);
	const double Same = Scale.X > 0.0 ? Scale.X : Scale.Y > 0.0 ? Scale.Y : Scale.Z > 0.0 ? Scale.Z : 1.0;
	for (int32 i = 0; i < 3; ++i)
	{
		Scale[i] = Scale[i] > 0.0 ? Scale[i] : Same;
	}
	if (Part->GetStaticMesh() != Shape)
	{
		Part->EmptyOverrideMaterials();
		Part->SetStaticMesh(Shape);
	}
	Part->SetRelativeScale3D(Scale);
	Part->SetRelativeLocationAndRotation(At, FRotator(0, Yaw, 0));
}

void RDArt::Tint(UStaticMeshComponent* Part, const FLinearColor& Colour)
{
	UMaterialInstanceDynamic* Coat = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
	if (!Coat)
	{
		static UMaterialInterface* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		Coat = UMaterialInstanceDynamic::Create(Part->GetMaterial(0) && Part->GetMaterial(0)->GetPathName().StartsWith(TEXT("/Game/")) ? Part->GetMaterial(0) : Basic, Part);
		Part->SetMaterial(0, Coat);
	}
	Coat->SetVectorParameterValue(TEXT("Color"), Colour);
	Coat->SetVectorParameterValue(TEXT("Tint"), Colour);
}
