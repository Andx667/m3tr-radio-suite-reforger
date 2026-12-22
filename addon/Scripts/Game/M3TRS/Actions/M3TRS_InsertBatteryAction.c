//! Puts the fullest fitting battery from the user's inventory into an M3TRS radio that has none.
//! Only with batteries enabled in the mission settings.
class M3TRS_InsertBatteryAction : ScriptedUserAction
{
	protected M3TRS_RadioBatteryComponent m_Battery;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Battery = M3TRS_RadioBatteryComponent.Cast(pOwnerEntity.FindComponent(M3TRS_RadioBatteryComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return m_Battery && m_Battery.IsEnabled() && !m_Battery.HasBattery();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (m_Battery.FindBestBattery(user))
			return true;

		SetCannotPerformReason("No fitting battery in inventory");
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// Runs on the user's machine and on the server: only the server changes state
		if (!m_Battery || !pUserEntity || !Replication.IsServer())
			return;

		m_Battery.InsertBattery(pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Insert battery";

		// The battery that would go in, for the local user
		IEntity user = SCR_PlayerController.GetLocalControlledEntity();
		if (m_Battery && user)
		{
			IEntity battery = m_Battery.FindBestBattery(user);
			if (battery)
				outName += " (" + M3TRS_BatteryItemComponent.FormatCharge(M3TRS_BatteryItemComponent.GetChargeOf(battery)) + ")";
		}

		return true;
	}
}
