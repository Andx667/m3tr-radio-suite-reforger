//! Fits an antenna from the user's inventory to an M3TRS radio that has none. Only antennas the
//! radio accepts (M3TRS_RadioAntennaComponent.AcceptsAntenna) fit.
//!
//! One action per antenna type lets the user choose: m_iAntennaType selects an entry of the
//! radio's m_aAntennas, and the action shows only while the user carries such an antenna, named
//! after it ("Attach MR3000P Antenna").
class M3TRS_AttachAntennaAction : ScriptedUserAction
{
	[Attribute("-1", UIWidgets.EditBox, "Entry of the radio's antenna list (M3TRS_RadioAntennaComponent.m_aAntennas) this action fits, from 0. -1: the first fitting antenna of any type")]
	protected int m_iAntennaType;

	protected M3TRS_RadioAntennaComponent m_Antenna;
	//! Antenna this action would fit, found while checking whether it shows (user's machine)
	protected IEntity m_FoundAntenna;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Antenna = M3TRS_RadioAntennaComponent.Cast(pOwnerEntity.FindComponent(M3TRS_RadioAntennaComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		m_FoundAntenna = null;
		if (!m_Antenna || m_Antenna.HasAntenna())
			return false;

		m_FoundAntenna = m_Antenna.FindAcceptedAntenna(user, m_iAntennaType);

		// A typed action only shows for an antenna the user carries; the untyped one also shows
		// without, to tell why it can't be used
		return m_FoundAntenna || m_iAntennaType < 0;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (m_Antenna && m_Antenna.FindAcceptedAntenna(user, m_iAntennaType))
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

		IEntity item = m_Antenna.FindAcceptedAntenna(pUserEntity, m_iAntennaType);
		if (!item)
			return;

		EntityPrefabData prefabData = item.GetPrefabData();
		if (!prefabData)
			return;

		ResourceName prefab = prefabData.GetPrefabName();
		if (m_Antenna.GetRangeFor(prefab) < 0)
			return;

		if (!M3TRS_Inventory.TakeFromUser(item, pUserEntity))
			return;

		m_Antenna.FitAntenna(prefab);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Attach antenna";
		if (!m_FoundAntenna)
			return true;

		InventoryItemComponent item = InventoryItemComponent.Cast(m_FoundAntenna.FindComponent(InventoryItemComponent));
		if (!item)
			return true;

		UIInfo info = item.GetUIInfo();
		if (info && !info.GetName().IsEmpty())
			outName = "Attach " + info.GetName();

		return true;
	}
}
