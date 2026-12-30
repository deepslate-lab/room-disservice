#pragma once

#include "CoreMinimal.h"
#include "RDArt.generated.h"

/** What is on a plate, in a pan, in a cup or in a glass. Also used for what somebody ordered. */
USTRUCT(BlueprintType)
struct FRDDish
{
	GENERATED_BODY()

	enum { Nothing = 0, Steak = 1, Burger = 2, Ham = 3, Water = 10, Coffee = 11, Cocktail = 12 };
	enum { Raw = 0, Good = 1, Burnt = 2 };

	UPROPERTY() uint8 Food = 0;
	/** How well each side is done. In a cup, A is how full it is, up to 4. In a cocktail, A, B and Salt are red, green and blue. */
	UPROPERTY() uint8 A = 0;
	UPROPERTY() uint8 B = 0;
	UPROPERTY() uint8 Salt = 0;
	UPROPERTY() uint8 Pepper = 0;

	bool IsEmpty() const { return Food == Nothing; }
	static const TCHAR* Name(int32 Food);
	/** "steak, 2 salt, 1 pepper" */
	FString Recipe() const;
	/** What it really is, for somebody holding it. */
	FString Look() const;
	/** How many times the usual tip this is worth for that order. 0 is a slap. Says why. */
	static float Judge(const FRDDish& Order, const FRDDish& Dish, bool bFussy, FString& Verdict);
};

class UStaticMesh;
class UStaticMeshComponent;

/** The downloaded furniture. See Art/tools/convert.py for where it comes from. */
namespace RDArt
{
	UStaticMesh* Mesh(const TCHAR* Name);
	/** Dresses a part as this model, standing on At, stretched to Size in centimetres. A 0 in Size keeps the shape. */
	void Fit(UStaticMeshComponent* Part, const TCHAR* Name, const FVector& Size, const FVector& At, float Yaw = 0.0f);
	/** A glass-like or glowing coat in this colour. */
	void Tint(UStaticMeshComponent* Part, const FLinearColor& Colour);
}
