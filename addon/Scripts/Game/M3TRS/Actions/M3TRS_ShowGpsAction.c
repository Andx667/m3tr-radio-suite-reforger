//! Shows the radio's GPS position (its GPS page, until the radio window exists) as a hint to the
//! user. Local only: nothing changes on the server.
class M3TRS_ShowGpsAction : ScriptedUserAction
{
	protected M3TRS_GpsComponent m_Gps;
	protected BaseRadioComponent m_Radio;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Gps = M3TRS_GpsComponent.Cast(pOwnerEntity.FindComponent(M3TRS_GpsComponent));
		m_Radio = BaseRadioComponent.Cast(pOwnerEntity.FindComponent(BaseRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return m_Gps != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (m_Radio && !m_Radio.IsPowered())
		{
			SetCannotPerformReason("Radio is off");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Gps)
			return;

		string grid;
		int altitude;
		string text = "NO FIX";
		if (m_Gps.GetPosition(grid, altitude))
			text = string.Format("GRID %1\nALT %2 m", grid, altitude);

		SCR_HintManagerComponent.ShowCustomHint(text, "GPS", 6);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Show GPS position";
		return true;
	}
}
