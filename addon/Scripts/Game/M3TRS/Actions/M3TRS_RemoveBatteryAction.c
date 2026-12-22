//! Takes the battery out of an M3TRS radio and puts it into the user's inventory, with its charge.
//! Only with batteries enabled in the mission settings.
class M3TRS_RemoveBatteryAction : ScriptedUserAction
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
		return m_Battery && m_Battery.IsEnabled() && m_Battery.HasBattery();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// Runs on the user's machine and on the server: only the server changes state
		if (!m_Battery || !pUserEntity || !Replication.IsServer())
			return;

		m_Battery.RemoveBattery(pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_Battery)
			return false;

		outName = "Remove battery (" + M3TRS_BatteryItemComponent.FormatCharge(m_Battery.GetCharge()) + ")";
		return true;
	}
}
