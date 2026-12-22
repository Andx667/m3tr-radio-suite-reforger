[ComponentEditorProps(category: "M3TRS", description: "Antenna connector of an M3TRS radio. The fitted antenna sets the range of all the radio's transceivers.")]
class M3TRS_RadioAntennaComponentClass : ScriptComponentClass
{
}

//! An antenna that fits a radio and the range the radio has with it: the same antenna gives a
//! 5 W handheld less range than a 10 W manpack.
[BaseContainerProps(), BaseContainerCustomStringTitleField("m_sAntenna")]
class M3TRS_AntennaRange
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Antenna prefab; prefabs inheriting from it fit too", "et")]
	ResourceName m_sAntenna;

	[Attribute("1500", UIWidgets.EditBox, "Transmitting range in metres of this radio with the antenna fitted", "0 100000 1")]
	float m_fRange;
}

//! Antenna connector of a radio. Holds which antenna is fitted and sets the range of every
//! transceiver of the radio's BaseRadioComponent from it: the range for that antenna on this radio
//! (m_aAntennas) while one is fitted, m_fRangeWithoutAntenna otherwise. Child entities with
//! M3TRS_AntennaVisualComponent show the fitted antenna's model.
//!
//! The state is set on the server and replicated. Range only matters on the server, which routes
//! radio VoN; clients apply it too, so their range readings agree.
class M3TRS_RadioAntennaComponent : ScriptComponent
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Antenna fitted when the radio spawns. Empty: no antenna", "et", category: "M3TRS")]
	protected ResourceName m_sDefaultAntenna;

	[Attribute(desc: "Antennas that fit this radio's connector, with the range each gives. Empty: only the default antenna, with the range set on the antenna item", category: "M3TRS")]
	protected ref array<ref M3TRS_AntennaRange> m_aAntennas;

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
			float range = GetRangeFor(m_sDefaultAntenna);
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
	//! True if the antenna item fits this radio (see m_aAntennas)
	bool AcceptsAntenna(notnull IEntity item)
	{
		if (!item.FindComponent(M3TRS_AntennaItemComponent))
			return false;

		array<ResourceName> accepted = {};
		if (m_aAntennas && !m_aAntennas.IsEmpty())
		{
			foreach (M3TRS_AntennaRange antenna : m_aAntennas)
			{
				accepted.Insert(antenna.m_sAntenna);
			}
		}
		else if (!m_sDefaultAntenna.IsEmpty())
		{
			accepted.Insert(m_sDefaultAntenna);
		}

		return M3TRS_Inventory.IsFromPrefab(item, accepted);
	}

	//------------------------------------------------------------------------------------------------
	//! Range of this radio with the antenna prefab fitted: from m_aAntennas, else the antenna
	//! item's own range.
	//! \return the range, or -1 if the prefab is no antenna
	float GetRangeFor(ResourceName antenna)
	{
		if (m_aAntennas)
		{
			foreach (M3TRS_AntennaRange entry : m_aAntennas)
			{
				if (M3TRS_Inventory.IsPrefabFrom(antenna, {entry.m_sAntenna}))
					return entry.m_fRange;
			}
		}

		return M3TRS_AntennaItemComponent.GetPrefabRange(antenna);
	}

	//------------------------------------------------------------------------------------------------
	//! Prefab of the fitted antenna, empty if none
	ResourceName GetFittedAntenna()
	{
		return m_sFittedAntenna;
	}

	//------------------------------------------------------------------------------------------------
	//! First antenna in the user's inventory that fits this radio, null if there is none.
	//! \param type Index into m_aAntennas: only antennas of that entry; -1: any that fits
	IEntity FindAcceptedAntenna(notnull IEntity user, int type = -1)
	{
		array<ResourceName> typePrefabs;
		if (type >= 0)
		{
			if (!m_aAntennas || !m_aAntennas.IsIndexValid(type))
				return null;

			typePrefabs = {m_aAntennas[type].m_sAntenna};
		}

		array<IEntity> items = {};
		M3TRS_Inventory.GetItemsWithComponent(user, M3TRS_AntennaItemComponent, items);
		foreach (IEntity item : items)
		{
			if (!AcceptsAntenna(item))
				continue;

			if (typePrefabs && !M3TRS_Inventory.IsFromPrefab(item, typePrefabs))
				continue;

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
	//! Server only. Fits an antenna; its range on this radio comes from GetRangeFor.
	void FitAntenna(ResourceName prefab)
	{
		float range = GetRangeFor(prefab);
		if (range < 0)
			return;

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
	//! Shows the antenna model of the fitted antenna (M3TRS_AntennaVisualComponent.ShowsAntenna),
	//! hides the others; all stay hidden while the radio is worn or stored
	void UpdateVisuals()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		bool hideAll = M3TRS_HideAttachmentsInSlotComponent.ShouldHide(owner);
		IEntity child = owner.GetChildren();
		while (child)
		{
			M3TRS_AntennaVisualComponent visual = M3TRS_AntennaVisualComponent.Cast(child.FindComponent(M3TRS_AntennaVisualComponent));
			if (visual)
			{
				if (!hideAll && visual.ShowsAntenna(m_sFittedAntenna))
					child.SetFlags(EntityFlags.VISIBLE);
				else
					child.ClearFlags(EntityFlags.VISIBLE);
			}

			child = child.GetSibling();
		}
	}
}
