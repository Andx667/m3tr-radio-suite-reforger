[ComponentEditorProps(category: "M3TRS", description: "Battery of an M3TRS radio: drains while the radio is on, faster while transmitting; swappable.")]
class M3TRS_RadioBatteryComponentClass : ScriptComponentClass
{
}

//! Battery slot of a radio, as in the Arma 3 mod. Only active with batteries enabled in the
//! mission settings (M3TRS_Settings); otherwise the radio works without a battery and the
//! battery actions are hidden.
//!
//! - The server drains the charge every DRAIN_INTERVAL seconds while the radio is on, over
//!   m_fBatteryLife hours (times the settings' scale). Transmitting drains m_fTransmitFactor times
//!   as fast: the transmitting player's machine reports the time (modded SCR_PlayerController).
//! - Empty, the radio switches off. It can't be switched on without a charged battery.
//! - A radio that was on when its battery ran out or was taken out boots again when a charged
//!   battery goes in, like the Arma 3 mod's radios whose knob stays on.
//! - Taking a battery out gives the battery item with the charge, rounded down to whole percent,
//!   so taking it out and back in never adds charge.
//!
//! Battery, charge and whether batteries are enabled are replicated.
class M3TRS_RadioBatteryComponent : ScriptComponent
{
	protected static const float DRAIN_INTERVAL = 5;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Battery in the radio when it spawns, full. Also the battery that fits if Accepted Batteries is empty", "et", category: "M3TRS")]
	protected ResourceName m_sDefaultBattery;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Battery prefabs that fit this radio; prefabs inheriting from them fit too. Empty: only the default battery", "et", category: "M3TRS")]
	protected ref array<ResourceName> m_aAcceptedBatteries;

	[Attribute("10", UIWidgets.EditBox, "Hours a full battery lasts with the radio on and not transmitting", "0.01 100 0.01", category: "M3TRS")]
	protected float m_fBatteryLife;

	[Attribute("5", UIWidgets.EditBox, "How many times as fast the battery drains while transmitting", "1 20 0.1", category: "M3TRS")]
	protected float m_fTransmitFactor;

	//! Batteries enabled in the mission settings (set by the server)
	[RplProp()]
	protected bool m_bEnabled;

	//! Prefab of the battery in the radio, empty if none
	[RplProp(onRplName: "UpdateVisuals")]
	protected string m_sBattery;

	//! Charge of the battery in the radio, 0 to 1
	[RplProp(onRplName: "OnChargeReplicated")]
	protected float m_fCharge;

	//! The radio was on when it lost power: it boots when a charged battery goes in (server)
	protected bool m_bResumeOnPower;

	[Attribute(desc: "Collider of the radio's model around the battery, switched off while the battery is out (e.g. UBX_M3TRS_M3TR_battery). Empty: none")]
	protected string m_sBatteryCollider;

	protected BaseRadioComponent m_Radio;
	//! Index of m_sBatteryCollider in the physics (-1 none, -2 not looked up yet) and its layer mask
	protected int m_iBatteryGeom = -2;
	protected int m_iBatteryGeomLayer;
	//! Charge last seen on this machine, to notice the battery running out
	protected float m_fLastCharge = -1;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Radio = BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		if (!Replication.IsServer())
		{
			UpdateVisuals();
			return;
		}

		m_bEnabled = M3TRS_Settings.Get().AreBatteriesEnabled();
		if (!m_sDefaultBattery.IsEmpty())
		{
			m_sBattery = m_sDefaultBattery;
			m_fCharge = 1;
		}

		UpdateVisuals();

		m_fLastCharge = m_fCharge;

		if (!m_bEnabled)
			return;

		if (m_Radio)
			m_Radio.m_OnPowerChanged.Insert(OnPowerChanged);

		GetGame().GetCallqueue().CallLater(DrainTick, DRAIN_INTERVAL * 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_Radio)
			m_Radio.m_OnPowerChanged.Remove(OnPowerChanged);

		GetGame().GetCallqueue().Remove(DrainTick);
		GetGame().GetCallqueue().Remove(SwitchOffWithoutPower);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! True if batteries are enabled in the mission
	bool IsEnabled()
	{
		return m_bEnabled;
	}

	//------------------------------------------------------------------------------------------------
	bool HasBattery()
	{
		return !m_sBattery.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! Child entities marked as battery model (M3TRS_BatteryVisualComponent) are visible only while
	//! a battery is in, and so is the battery collider; the models stay hidden while the radio is
	//! worn or stored
	void UpdateVisuals()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		M3TRS_Inventory.SetChildrenVisible(owner, M3TRS_BatteryVisualComponent, HasBattery());
		UpdateCollider(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Battery collider on or off with the battery, so a radio without one rests on its body.
	//! Physics is local, so this runs on every machine (from UpdateVisuals)
	protected void UpdateCollider(notnull IEntity owner)
	{
		if (m_sBatteryCollider.IsEmpty())
			return;

		Physics physics = owner.GetPhysics();
		if (!physics)
			return;

		if (m_iBatteryGeom == -2)
		{
			m_iBatteryGeom = physics.GetGeom(m_sBatteryCollider);
			if (m_iBatteryGeom == -1)
				Print(string.Format("[M3TRS] %1: no collider %2", owner.GetPrefabData().GetPrefabName(), m_sBatteryCollider), LogLevel.WARNING);
			else
				m_iBatteryGeomLayer = physics.GetGeomInteractionLayer(m_iBatteryGeom);
		}

		if (m_iBatteryGeom < 0)
			return;

		int layer;
		if (HasBattery())
			layer = m_iBatteryGeomLayer;

		if (physics.GetGeomInteractionLayer(m_iBatteryGeom) == layer)
			return;

		physics.SetGeomInteractionLayer(m_iBatteryGeom, layer);

		// A radio lying in the world keeps its contact with the ground through the changed collider,
		// even when woken: take it out of the simulation and back in, so it drops onto its body. Not
		// when it is stored, held or worn (a parent), where its physics is off
		if (!owner.GetParent() && physics.IsDynamic())
		{
			physics.ChangeSimulationState(SimulationState.NONE);
			physics.ChangeSimulationState(SimulationState.SIMULATION);
			physics.SetActive(ActiveState.ACTIVE);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Charge of the battery in the radio, 0 to 1; -1 without battery
	float GetCharge()
	{
		if (!HasBattery())
			return -1;

		return m_fCharge;
	}

	//------------------------------------------------------------------------------------------------
	//! True if the radio may be on: batteries disabled, or a battery with charge in it
	bool HasPower()
	{
		return !m_bEnabled || (HasBattery() && m_fCharge > 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Why the radio can't be switched on, empty if it can
	string GetNoPowerReason()
	{
		if (HasPower())
			return string.Empty;

		if (!HasBattery())
			return "No battery";

		return "Battery empty";
	}

	//------------------------------------------------------------------------------------------------
	//! True if the battery item fits this radio (see m_aAcceptedBatteries)
	bool AcceptsBattery(notnull IEntity item)
	{
		if (!item.FindComponent(M3TRS_BatteryItemComponent))
			return false;

		array<ResourceName> accepted = {};
		if (m_aAcceptedBatteries && !m_aAcceptedBatteries.IsEmpty())
			accepted.Copy(m_aAcceptedBatteries);
		else if (!m_sDefaultBattery.IsEmpty())
			accepted.Insert(m_sDefaultBattery);

		return M3TRS_Inventory.IsFromPrefab(item, accepted);
	}

	//------------------------------------------------------------------------------------------------
	//! The fullest battery in the user's inventory that fits this radio, null if there is none
	IEntity FindBestBattery(notnull IEntity user)
	{
		array<IEntity> items = {};
		M3TRS_Inventory.GetItemsWithComponent(user, M3TRS_BatteryItemComponent, items);

		IEntity best;
		float bestCharge = -1;
		foreach (IEntity item : items)
		{
			float charge = M3TRS_BatteryItemComponent.GetChargeOf(item);
			if (charge > bestCharge && AcceptsBattery(item))
			{
				best = item;
				bestCharge = charge;
			}
		}

		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Takes the battery out and gives it to the user, with its charge.
	//! \return true if a battery was taken out
	bool RemoveBattery(notnull IEntity user)
	{
		if (!HasBattery())
			return false;

		ResourceName prefab = m_sBattery;
		float charge = Math.Floor(m_fCharge * 100) / 100;

		if (m_Radio && m_Radio.IsPowered())
			m_bResumeOnPower = true;

		m_sBattery = string.Empty;
		m_fCharge = 0;
		Replication.BumpMe();
		UpdateVisuals();
		PowerLost();

		IEntity battery = M3TRS_Inventory.SpawnForUser(prefab, user);
		M3TRS_BatteryItemComponent component;
		if (battery)
			component = M3TRS_BatteryItemComponent.Cast(battery.FindComponent(M3TRS_BatteryItemComponent));

		if (component)
			component.SetCharge(charge);

		if (battery)
			M3TRS_Inventory.PutIntoInventory(battery, user);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Puts the fullest fitting battery from the user's inventory into the radio.
	//! \return true if a battery went in
	bool InsertBattery(notnull IEntity user)
	{
		if (HasBattery())
			return false;

		IEntity battery = FindBestBattery(user);
		if (!battery)
			return false;

		EntityPrefabData prefabData = battery.GetPrefabData();
		if (!prefabData)
			return false;

		ResourceName prefab = prefabData.GetPrefabName();
		float charge = M3TRS_BatteryItemComponent.GetChargeOf(battery);
		if (!M3TRS_Inventory.TakeFromUser(battery, user))
			return false;

		m_sBattery = prefab;
		m_fCharge = Math.Clamp(charge, 0, 1);
		Replication.BumpMe();
		UpdateVisuals();

		if (m_bResumeOnPower && m_fCharge > 0)
		{
			m_bResumeOnPower = false;
			SwitchOn();
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Adds the extra drain of transmitting for the given seconds.
	void AddTransmitTime(float seconds)
	{
		if (!m_bEnabled || !m_Radio || !m_Radio.IsPowered())
			return;

		Drain(Math.Clamp(seconds, 0, 10) * (m_fTransmitFactor - 1));
	}

	//------------------------------------------------------------------------------------------------
	protected void DrainTick()
	{
		if (m_Radio && m_Radio.IsPowered())
			Drain(DRAIN_INTERVAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Takes the charge for the given seconds of use off the battery
	protected void Drain(float seconds)
	{
		if (!HasBattery() || m_fCharge <= 0 || seconds <= 0)
			return;

		float life = m_fBatteryLife * 3600 * M3TRS_Settings.Get().GetBatteryLifeScale();
		if (life <= 0)
			return;

		float before = m_fCharge;
		m_fCharge = Math.Max(0, m_fCharge - seconds / life);

		// Replicate only when the shown percent changes, and when it runs out
		if (Math.Floor(before * 100) != Math.Floor(m_fCharge * 100) || m_fCharge <= 0)
			Replication.BumpMe();

		if (m_fCharge <= 0)
		{
			m_bResumeOnPower = true;
			PowerLost();
			OnChargeReplicated();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Switches the radio off and stops it booting
	protected void PowerLost()
	{
		if (!m_Radio)
			return;

		if (m_Radio.IsPowered())
			m_Radio.SetPower(false);

		M3TRS_RadioBootComponent boot = M3TRS_RadioBootComponent.Cast(GetOwner().FindComponent(M3TRS_RadioBootComponent));
		if (boot)
			boot.CancelBoot();
	}

	//------------------------------------------------------------------------------------------------
	//! Switches the radio on, booting first if it boots
	protected void SwitchOn()
	{
		if (!m_Radio || m_Radio.IsPowered())
			return;

		M3TRS_RadioBootComponent boot = M3TRS_RadioBootComponent.Cast(GetOwner().FindComponent(M3TRS_RadioBootComponent));
		if (boot)
			boot.StartBoot();
		else
			m_Radio.SetPower(true);
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Nothing switches the radio on without power (scripts, other mods, the VoN menu).
	protected void OnPowerChanged(bool powered)
	{
		// Not inside the power event: that is a recursive invoke, which the engine refuses
		if (powered && !HasPower())
			GetGame().GetCallqueue().CallLater(SwitchOffWithoutPower, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SwitchOffWithoutPower()
	{
		if (m_Radio && m_Radio.IsPowered() && !HasPower())
			m_Radio.SetPower(false);
	}

	//------------------------------------------------------------------------------------------------
	//! Tells the local player when the battery of a radio they carry runs out
	protected void OnChargeReplicated()
	{
		bool ranOut = m_fLastCharge > 0 && m_fCharge <= 0 && HasBattery();
		m_fLastCharge = m_fCharge;
		if (!ranOut)
			return;

		IEntity owner = GetOwner();
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!owner || !player || owner.GetRootParent() != player)
			return;

		SCR_HintManagerComponent.ShowCustomHint(GetRadioName(owner) + " battery empty", "Battery", 5);
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetRadioName(notnull IEntity radio)
	{
		InventoryItemComponent item = InventoryItemComponent.Cast(radio.FindComponent(InventoryItemComponent));
		if (item && item.GetUIInfo())
			return item.GetUIInfo().GetName();

		return "Radio";
	}
}
