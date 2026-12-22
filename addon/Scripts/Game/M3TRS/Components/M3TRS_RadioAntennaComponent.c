[ComponentEditorProps(category: "M3TRS", description: "Antenna connector of an M3TRS radio. The fitted antenna sets the range of all the radio's transceivers.")]
class M3TRS_RadioAntennaComponentClass : ScriptComponentClass
{
}

//! Antenna connector of a radio. Holds which antenna is fitted and sets the range of every
//! transceiver of the radio's BaseRadioComponent from it: the antenna's range while one is fitted,
//! m_fRangeWithoutAntenna otherwise.
//!
//! The state is set on the server and replicated. Range only matters on the server, which routes
//! radio VoN; clients apply it too, so their range readings agree.
class M3TRS_RadioAntennaComponent : ScriptComponent
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Antenna fitted when the radio spawns. Empty: no antenna", "et", category: "M3TRS")]
	protected ResourceName m_sDefaultAntenna;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Antenna prefabs that fit this radio; prefabs inheriting from them fit too. Empty: only the default antenna", "et", category: "M3TRS")]
	protected ref array<ResourceName> m_aAcceptedAntennas;

	[Attribute("150", UIWidgets.EditBox, "Transmitting range in metres without an antenna", "0 100000 1", category: "M3TRS")]
	protected float m_fRangeWithoutAntenna;

	//! Prefab of the fitted antenna, empty if none
	[RplProp(onRplName: "OnAntennaChanged")]
	protected string m_sFittedAntenna;

	//! Range of the fitted antenna
	[RplProp(onRplName: "OnAntennaChanged")]
	protected float m_fFittedRange;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		if (Replication.IsServer() && !m_sDefaultAntenna.IsEmpty())
		{
			float range = M3TRS_AntennaItemComponent.GetPrefabRange(m_sDefaultAntenna);
			if (range >= 0)
			{
				m_sFittedAntenna = m_sDefaultAntenna;
				m_fFittedRange = range;
			}
			else
			{
				Print(string.Format("[M3TRS] %1: default antenna %2 has no M3TRS_AntennaItemComponent, radio starts without antenna", owner, m_sDefaultAntenna), LogLevel.WARNING);
			}
		}

		ApplyAntenna();
	}

	//------------------------------------------------------------------------------------------------
	bool HasAntenna()
	{
		return !m_sFittedAntenna.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! True if the antenna item fits this radio (see m_aAcceptedAntennas)
	bool AcceptsAntenna(notnull IEntity item)
	{
		if (!item.FindComponent(M3TRS_AntennaItemComponent))
			return false;

		array<ResourceName> accepted = {};
		if (m_aAcceptedAntennas && !m_aAcceptedAntennas.IsEmpty())
			accepted.Copy(m_aAcceptedAntennas);
		else if (!m_sDefaultAntenna.IsEmpty())
			accepted.Insert(m_sDefaultAntenna);

		return M3TRS_Inventory.IsFromPrefab(item, accepted);
	}

	//------------------------------------------------------------------------------------------------
	//! First antenna in the user's inventory that fits this radio, null if there is none
	IEntity FindAcceptedAntenna(notnull IEntity user)
	{
		array<IEntity> items = {};
		M3TRS_Inventory.GetItemsWithComponent(user, M3TRS_AntennaItemComponent, items);
		foreach (IEntity item : items)
		{
			if (AcceptsAntenna(item))
				return item;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Current transmitting range in metres, with or without antenna
	float GetRange()
	{
		if (HasAntenna())
			return m_fFittedRange;

		return m_fRangeWithoutAntenna;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Takes the antenna off.
	//! \return prefab of the antenna that was fitted, empty if none was
	ResourceName RemoveAntenna()
	{
		ResourceName prefab = m_sFittedAntenna;
		if (prefab.IsEmpty())
			return prefab;

		m_sFittedAntenna = string.Empty;
		m_fFittedRange = 0;
		Replication.BumpMe();
		ApplyAntenna();
		return prefab;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Fits an antenna with the given range.
	void FitAntenna(ResourceName prefab, float range)
	{
		m_sFittedAntenna = prefab;
		m_fFittedRange = range;
		Replication.BumpMe();
		ApplyAntenna();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnAntennaChanged()
	{
		ApplyAntenna();
	}

	//------------------------------------------------------------------------------------------------
	//! Sets the range of all transceivers and shows or hides the antenna model
	protected void ApplyAntenna()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		float range = GetRange();
		BaseRadioComponent radio = BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
		if (radio)
		{
			for (int i = 0, count = radio.TransceiversCount(); i < count; i++)
			{
				BaseTransceiver transceiver = radio.GetTransceiver(i);
				if (transceiver)
					transceiver.SetRange(range);
			}
		}

		UpdateVisuals();
	}

	//------------------------------------------------------------------------------------------------
	//! Child entities marked as antenna model are visible only while an antenna is fitted
	void UpdateVisuals()
	{
		IEntity owner = GetOwner();
		if (owner)
			M3TRS_Inventory.SetChildrenVisible(owner, M3TRS_AntennaVisualComponent, HasAntenna());
	}
}
