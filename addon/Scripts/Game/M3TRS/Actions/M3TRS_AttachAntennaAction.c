//! Fits an antenna from the user's inventory to an M3TRS radio that has none. Only antennas the
//! radio accepts (M3TRS_RadioAntennaComponent.AcceptsAntenna) fit.
class M3TRS_AttachAntennaAction : ScriptedUserAction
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
		return m_Antenna && !m_Antenna.HasAntenna();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (m_Antenna && m_Antenna.FindAcceptedAntenna(user))
			return true;

		SetCannotPerformReason("No fitting antenna in inventory");
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// Runs on the user's machine and on the server: only the server changes state
		if (!m_Antenna || !pUserEntity || !Replication.IsServer() || m_Antenna.HasAntenna())
			return;

		IEntity item = m_Antenna.FindAcceptedAntenna(pUserEntity);
		if (!item)
			return;

		M3TRS_AntennaItemComponent antenna = M3TRS_AntennaItemComponent.Cast(item.FindComponent(M3TRS_AntennaItemComponent));
		EntityPrefabData prefabData = item.GetPrefabData();
		if (!antenna || !prefabData)
			return;

		if (!M3TRS_Inventory.TakeFromUser(item, pUserEntity))
			return;

		m_Antenna.FitAntenna(prefabData.GetPrefabName(), antenna.GetRange());
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Attach antenna";
		return true;
	}
}
