//! Takes the antenna off an M3TRS radio and puts it into the user's inventory.
class M3TRS_RemoveAntennaAction : ScriptedUserAction
{
	protected M3TRS_RadioAntennaComponent m_Antenna;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Antenna = M3TRS_RadioAntennaComponent.Cast(pOwnerEntity.FindComponent(M3TRS_RadioAntennaComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return m_Antenna && m_Antenna.HasAntenna();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// Runs on the user's machine and on the server: only the server changes state
		if (!m_Antenna || !pUserEntity || !Replication.IsServer())
			return;

		ResourceName antenna = m_Antenna.RemoveAntenna();
		if (!antenna.IsEmpty())
			M3TRS_AntennaItemComponent.GiveToUser(antenna, pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Remove antenna";
		return true;
	}
}
