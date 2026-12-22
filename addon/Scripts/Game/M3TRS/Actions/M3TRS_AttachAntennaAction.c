//! Fits an antenna from the user's inventory to an M3TRS radio that has none.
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
		if (M3TRS_AntennaItemComponent.FindInInventory(user))
			return true;

		SetCannotPerformReason("No antenna in inventory");
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// Runs on the user's machine and on the server: only the server changes state
		if (!m_Antenna || !pUserEntity || !Replication.IsServer() || m_Antenna.HasAntenna())
			return;

		IEntity item = M3TRS_AntennaItemComponent.FindInInventory(pUserEntity);
		if (!item)
			return;

		M3TRS_AntennaItemComponent antenna = M3TRS_AntennaItemComponent.Cast(item.FindComponent(M3TRS_AntennaItemComponent));
		EntityPrefabData prefabData = item.GetPrefabData();
		if (!antenna || !prefabData)
			return;

		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(pUserEntity.FindComponent(InventoryStorageManagerComponent));
		if (!inventory || !inventory.TryDeleteItem(item))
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
