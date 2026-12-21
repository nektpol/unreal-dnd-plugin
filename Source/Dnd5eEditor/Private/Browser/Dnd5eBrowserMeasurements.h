// Developed by Neko Creative Technologies
#pragma once
#include "Browser/Dnd5eBrowserText.h"
#include "Values/Dnd5eMoney.h"
#include "Values/Dnd5eMass.h"

namespace Dnd5eBrowserText
{
	inline TArray<FString> CostParts(const TArray<FDnd5eMoney>& Cost)
	{
		TArray<FString> Parts;
		for (const FDnd5eMoney& Money : Cost)
		{
			if (Cost.Num() == 1 && Money.Currency == EDnd5eCurrency::Copper &&
				Money.Amount.Kind == EDnd5eNumberKind::Integer && Money.Amount.Integer > 0 &&
				Money.Amount.Integer % 100 == 0)
			{
				Parts.Add(FText::AsNumber(Money.Amount.Integer / 100).ToString() + TEXT(" gp"));
				continue;
			}
			FString Amount = FormatNumber(Money.Amount);
			if (Amount.IsEmpty()) { continue; }
			const FString Unit = FormatCurrency(Money.Currency);
			if (!Unit.IsEmpty()) { Amount += TEXT(" ") + Unit; }
			Parts.Add(MoveTemp(Amount));
		}
		return Parts;
	}

	inline FString FormatWeight(const FDnd5eMass& Mass)
	{
		const FString Amount = FormatNumber(Mass.Amount);
		if (Amount.IsEmpty()) { return {}; }
		switch (Mass.Unit)
		{
		case EDnd5eMassUnit::Ounces: return Amount + TEXT(" oz");
		case EDnd5eMassUnit::Pounds: return Amount + TEXT(" lb");
		case EDnd5eMassUnit::Grams: return Amount + TEXT(" g");
		case EDnd5eMassUnit::Tons: return Amount + (Amount == TEXT("1") ? TEXT(" ton") : TEXT(" tons"));
		case EDnd5eMassUnit::Kilograms: return Amount + TEXT(" kg");
		default: return Amount;
		}
	}
}
