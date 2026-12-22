//! Plugs a GPS antenna from the user's inventory into the GPS socket of an M3TRS radio.
class M3TRS_AttachGpsAntennaAction : ScriptedUserAction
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
		return m_Gps && !m_Gps.IsBuiltIn() && !m_Gps.HasGpsAntenna();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (M3TRS_GpsAntennaItemComponent.FindInInventory(user))
			return true;

		SetCannotPerformReason("No GPS antenna in inventory");
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// Runs on the user's machine and on the server: only the server changes state
		if (!m_Gps || !pUserEntity || !Replication.IsServer() || m_Gps.HasGpsAntenna())
			return;

		IEntity item = M3TRS_GpsAntennaItemComponent.FindInInventory(pUserEntity);
		if (!item)
			return;

		EntityPrefabData prefabData = item.GetPrefabData();
		if (!prefabData)
			return;

		ResourceName prefab = prefabData.GetPrefabName();
		if (M3TRS_Inventory.TakeFromUser(item, pUserEntity))
			m_Gps.FitGpsAntenna(prefab);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Attach GPS antenna";
		return true;
	}
}
