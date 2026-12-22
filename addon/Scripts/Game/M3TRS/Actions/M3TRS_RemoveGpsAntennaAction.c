//! Unplugs the GPS antenna of an M3TRS radio and puts it into the user's inventory.
class M3TRS_RemoveGpsAntennaAction : ScriptedUserAction
{
	protected M3TRS_GpsComponent m_Gps;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Gps = M3TRS_GpsComponent.Cast(pOwnerEntity.FindComponent(M3TRS_GpsComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return m_Gps && m_Gps.HasGpsAntenna();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// Runs on the user's machine and on the server: only the server changes state
		if (!m_Gps || !pUserEntity || !Replication.IsServer())
			return;

		ResourceName antenna = m_Gps.RemoveGpsAntenna();
		if (!antenna.IsEmpty())
			M3TRS_Inventory.GiveToUser(antenna, pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Remove GPS antenna";
		return true;
	}
}
