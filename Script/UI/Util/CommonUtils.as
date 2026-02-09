
namespace CommonUtils
{
	FText GetDifficulteDescTextByID(int32 InDifficultID)
	{
		if (InDifficultID == 1)
		{
            return NeonL10N::GetCodeText("Difficulty1");
		}
		else if (InDifficultID == 2)
		{
			return NeonL10N::GetCodeText("Difficulty2");
		}
		else if (InDifficultID == 3)
		{
			return NeonL10N::GetCodeText("Difficulty3");
		}
		else if (InDifficultID == 4)
		{
			return NeonL10N::GetCodeText("Difficulty4");
		}

		return FText();
	}
}