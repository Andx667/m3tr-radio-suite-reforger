//! Dev project only (never published): automated part of docs/TEST_PLAN.md. Runs in the test world
//! when the game is started with -m3trsAutotest, logs one line per check:
//! "[M3TRS test] PASS|FAIL <section> <check> | <values>", and "[M3TRS test] DONE" at the end.
//! Every check spawns its own radios, so they don't affect each other and run at the same time.
//! Actions are run as the server runs them for a player, with a spawned character as the user.
//! With a screen (not on a dedicated server) the local player also takes over a character, for
//! the checks of the display and the VoN menu.
class M3TRS_AutoTest
{
	static const ResourceName MR3000P = "{E85CEBF1FDC3A9DF}Prefabs/Items/Equipment/Radios/M3TRS_MR3000P.et";
	static const ResourceName MR3000U = "{4701950E74BB6635}Prefabs/Items/Equipment/Radios/M3TRS_MR3000U.et";
	static const ResourceName MR3000H = "{DE5B51FE60CA026F}Prefabs/Items/Equipment/Radios/M3TRS_MR3000H.et";
	static const ResourceName ANT_P = "{F57069217387C7ED}Prefabs/Items/Equipment/Radios/M3TRS_MR3000P_Antenna.et";
	static const ResourceName ANT_M = "{857F503C5DB34624}Prefabs/Items/Equipment/Radios/M3TRS_M3TR_Antenna.et";
	static const ResourceName ANT_GPS = "{AA29C7466C4A9BA8}Prefabs/Items/Equipment/Radios/M3TRS_M3TR_GpsAntenna.et";
	static const ResourceName BAT_P = "{36F81F22DECC662A}Prefabs/Items/Equipment/Radios/M3TRS_MR3000P_Battery.et";
	static const ResourceName BAT_M = "{FB0368FF6CC1ADE3}Prefabs/Items/Equipment/Radios/M3TRS_M3TR_Battery.et";
	static const ResourceName TESTER = "{FC920F616B14F7C5}Prefabs/Characters/M3TRS_Test_Character.et";

	protected int m_iPass;
	protected int m_iFail;
	protected int m_iSpawned;
	protected bool m_bBatteries;
	protected ref map<string, IEntity> m_mE = new map<string, IEntity>();
	protected ref map<string, float> m_mV = new map<string, float>();

	//------------------------------------------------------------------------------------------------
	protected void Check(string id, bool ok, string values = "")
	{
		string result = "FAIL";
		if (ok)
		{
			result = "PASS";
			m_iPass++;
		}
		else
		{
			m_iFail++;
		}

		Print("[M3TRS test] " + result + " " + id + " | " + values, LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void Info(string text)
	{
		Print("[M3TRS test] INFO " + text, LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity Spawn(ResourceName prefab, string key = "", vector at = "0 0 0")
	{
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return null;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		if (at == vector.Zero)
		{
			int row = m_iSpawned / 12;
			int column = m_iSpawned - row * 12;
			at = Vector(108 + column * 1.5, 1.1, 146 + row * 1.5);
			m_iSpawned++;
		}

		params.Transform[3] = at;
		IEntity entity = GetGame().SpawnEntityPrefab(resource, GetGame().GetWorld(), params);
		if (!key.IsEmpty())
			m_mE.Set(key, entity);

		return entity;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseRadioComponent Radio(IEntity e)
	{
		return BaseRadioComponent.Cast(e.FindComponent(BaseRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected M3TRS_RadioBatteryComponent Battery(IEntity e)
	{
		return M3TRS_RadioBatteryComponent.Cast(e.FindComponent(M3TRS_RadioBatteryComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected M3TRS_RadioAntennaComponent Antenna(IEntity e)
	{
		return M3TRS_RadioAntennaComponent.Cast(e.FindComponent(M3TRS_RadioAntennaComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected M3TRS_GpsComponent Gps(IEntity e)
	{
		return M3TRS_GpsComponent.Cast(e.FindComponent(M3TRS_GpsComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected M3TRS_RadioBootComponent Boot(IEntity e)
	{
		return M3TRS_RadioBootComponent.Cast(e.FindComponent(M3TRS_RadioBootComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected InventoryStorageManagerComponent Inv(IEntity user)
	{
		return InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! The index-th action of a type on the entity, in prefab order (tune: 0 down, 1 up)
	protected ScriptedUserAction Act(IEntity e, typename type, int index = 0)
	{
		ActionsManagerComponent manager = ActionsManagerComponent.Cast(e.FindComponent(ActionsManagerComponent));
		if (!manager)
			return null;

		array<BaseUserAction> actions = {};
		manager.GetActionsList(actions);
		foreach (BaseUserAction action : actions)
		{
			if (!action || !action.Type().IsInherited(type))
				continue;

			if (index == 0)
				return ScriptedUserAction.Cast(action);

			index--;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected string Name(ScriptedUserAction action)
	{
		string name;
		action.GetActionNameScript(name);
		return name;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs the action if the user could: shown and performable
	protected bool Do(IEntity e, typename type, IEntity user, int index = 0)
	{
		ScriptedUserAction action = Act(e, type, index);
		if (!action || !action.CanBeShownScript(user) || !action.CanBePerformedScript(user))
			return false;

		action.PerformAction(e, user);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Reason the action is refused with, "" if it isn't
	protected string Refusal(IEntity e, typename type, IEntity user, int index = 0)
	{
		ScriptedUserAction action = Act(e, type, index);
		if (!action)
			return "no action";

		if (action.CanBePerformedScript(user))
			return "";

		return action.GetCannotPerformReason();
	}

	//------------------------------------------------------------------------------------------------
	//! Number of visible child models of a type
	protected int Visible(IEntity e, typename type)
	{
		int count;
		IEntity child = e.GetChildren();
		while (child)
		{
			if (child.FindComponent(type) && (child.GetFlags() & EntityFlags.VISIBLE))
				count++;

			child = child.GetSibling();
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AntennaVisible(IEntity e, string prefab)
	{
		IEntity child = e.GetChildren();
		while (child)
		{
			M3TRS_AntennaVisualComponent visual = M3TRS_AntennaVisualComponent.Cast(child.FindComponent(M3TRS_AntennaVisualComponent));
			if (visual && visual.ShowsAntenna(prefab) && (child.GetFlags() & EntityFlags.VISIBLE))
				return true;

			child = child.GetSibling();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseInventoryStorageComponent ParentStorage(IEntity item)
	{
		InventoryItemComponent component = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (!component || !component.GetParentSlot())
			return null;

		return component.GetParentSlot().GetStorage();
	}

	//------------------------------------------------------------------------------------------------
	//! File name of the storage's prefab an item is in, "" if in none
	protected string StorageOf(IEntity item)
	{
		BaseInventoryStorageComponent storage = ParentStorage(item);
		if (!storage)
			return "";

		return PrefabName(storage.GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	protected string PrefabName(IEntity e)
	{
		if (!e || !e.GetPrefabData())
			return "?";

		return FilePath.StripPath(e.GetPrefabData().GetPrefabName());
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity InInventory(IEntity user, ResourceName prefab)
	{
		array<IEntity> items = {};
		Inv(user).GetItems(items);
		foreach (IEntity item : items)
		{
			if (item && item.GetPrefabData() && item.GetPrefabData().GetPrefabName() == prefab)
				return item;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	void Start()
	{
		m_bBatteries = M3TRS_Settings.Get().AreBatteriesEnabled();
		Info("start, batteries " + m_bBatteries + ", console " + System.IsConsoleApp());

		// One user per group of checks, as they move items around
		Spawn(TESTER, "user", "122 1 137");
		Spawn(TESTER, "antennaUser", "124 1 137");
		Spawn(TESTER, "batteryUser", "126 1 137");
		Spawn(TESTER, "gpsUser", "128 1 137");
		Spawn(TESTER, "dropUser", "130 1 137");

		float end = 24;
		if (m_bBatteries)
		{
			GetGame().GetCallqueue().CallLater(Prefabs, 1000, false);
			GetGame().GetCallqueue().CallLater(Defaults, 1000, false);
			GetGame().GetCallqueue().CallLater(Tuning, 1000, false);
			GetGame().GetCallqueue().CallLater(BootStart, 1000, false);
			GetGame().GetCallqueue().CallLater(RestStart, 1000, false);

			// The characters get their items over some frames
			GetGame().GetCallqueue().CallLater(Inventory, 5000, false);
			GetGame().GetCallqueue().CallLater(Antennas, 5000, false);
			GetGame().GetCallqueue().CallLater(GpsTest, 5000, false);
			GetGame().GetCallqueue().CallLater(DropStart, 5000, false);
			GetGame().GetCallqueue().CallLater(DrainStart, 5000, false);
			GetGame().GetCallqueue().CallLater(Batteries, 8000, false);
			end = 45;
		}
		else
		{
			// A second, short run: only what differs without batteries
			GetGame().GetCallqueue().CallLater(BatteriesOff, 5000, false);
			end = 30;
		}

		GetGame().GetCallqueue().CallLater(Arsenals, 2000, false);

		if (!System.IsConsoleApp())
			GetGame().GetCallqueue().CallLater(PlayerStart, 1000, false);

		GetGame().GetCallqueue().CallLater(Done, end * 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Done()
	{
		Print("[M3TRS test] DONE pass " + m_iPass + " fail " + m_iFail, LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Sections 1 and 5: every prefab loads and spawns; props have no actions
	protected void Prefabs()
	{
		array<ResourceName> items = {MR3000P, MR3000U, MR3000H, "{0756D4490FF6BD69}Prefabs/Items/Equipment/Radios/M3TRS_M3TR_base.et", ANT_P, ANT_M, ANT_GPS, BAT_P, BAT_M};
		foreach (ResourceName itemPrefab : items)
		{
			IEntity item = Spawn(itemPrefab);
			Check("1 spawn " + FilePath.StripPath(itemPrefab), item && item.GetVObject() && item.FindComponent(InventoryItemComponent));
		}

		array<ResourceName> props = {
			"{AA14C9DE8015A9C6}Prefabs/Props/Military/Radios/M3TRS/M3TRS_Handset.et",
			"{F4ED44E28B060F0A}Prefabs/Props/Military/Radios/M3TRS/M3TRS_Headset.et",
			"{562DBCCC3BE458AA}Prefabs/Props/Military/Radios/M3TRS/M3TRS_HeadsetStand.et",
			"{5E15CB2122C57976}Prefabs/Props/Military/Radios/M3TRS/M3TRS_M3TR_Prop.et",
			"{E805E52C7941EF0A}Prefabs/Props/Military/Radios/M3TRS/M3TRS_MR3000P_Prop.et",
			"{97F4EB789A3176B1}Prefabs/Props/Military/Radios/M3TRS/M3TRS_SpeakerMic.et"
		};
		foreach (ResourceName propPrefab : props)
		{
			IEntity prop = Spawn(propPrefab);
			int actions;
			if (prop)
			{
				ActionsManagerComponent manager = ActionsManagerComponent.Cast(prop.FindComponent(ActionsManagerComponent));
				if (manager)
					actions = manager.GetActionsCount();

				// Not in the frame it spawned in
				GetGame().GetCallqueue().CallLater(DeleteProp, 2000, false, prop);
			}

			Check("5 prop " + FilePath.StripPath(propPrefab), prop && prop.GetVObject() && actions == 0, "actions " + actions);
		}

		GetGame().GetCallqueue().CallLater(EditableProps, 500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DeleteProp(IEntity prop)
	{
		Info("deleting " + PrefabName(prop));
		SCR_EntityHelper.DeleteEntityAndChildren(prop);
	}

	//------------------------------------------------------------------------------------------------
	//! As Game Master places them
	protected void EditableProps()
	{
		array<ResourceName> props = {
			"{90F143B2D00FDF15}PrefabsEditable/M3TRS/E_M3TRS_Handset.et",
			"{EEC2B29A5AC28B5B}PrefabsEditable/M3TRS/E_M3TRS_Headset.et",
			"{4964882DB01ED79F}PrefabsEditable/M3TRS/E_M3TRS_HeadsetStand.et",
			"{E15756D3A9183B4D}PrefabsEditable/M3TRS/E_M3TRS_M3TR_Prop.et",
			"{995774D567C05112}PrefabsEditable/M3TRS/E_M3TRS_MR3000P_Prop.et",
			"{0C0DD6CF362926BB}PrefabsEditable/M3TRS/E_M3TRS_SpeakerMic.et"
		};
		foreach (ResourceName prefab : props)
		{
			Info("spawning " + FilePath.StripPath(prefab));
			IEntity prop = Spawn(prefab);
			Check("5 editable " + FilePath.StripPath(prefab), prop && prop.GetVObject() && prop.FindComponent(SCR_EditableEntityComponent));
			if (prop)
				GetGame().GetCallqueue().CallLater(DeleteProp, 2000, false, prop);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Section 8: the US arsenal box offers every item once, next to vanilla's; the Soviet one none
	protected void Arsenals()
	{
		array<ResourceName> items = {MR3000P, MR3000U, MR3000H, ANT_P, ANT_M, ANT_GPS, BAT_P, BAT_M};
		array<ResourceName> us = ArsenalItems("M3TRS_Test_Arsenal_US");
		array<ResourceName> ussr = ArsenalItems("M3TRS_Test_Arsenal_USSR");
		Check("8 vanilla items still there", us.Contains("{73950FBA2D7DB5C5}Prefabs/Items/Equipment/Radios/Radio_ANPRC68.et") && us.Contains("{9B6B61BB3FE3DFB0}Prefabs/Items/Equipment/Radios/Radio_ANPRC77.et") && ussr.Count() > 10, "US " + us.Count() + " items, USSR " + ussr.Count());

		SCR_EntityCatalogManagerComponent manager = SCR_EntityCatalogManagerComponent.GetInstance();
		SCR_Faction faction = SCR_Faction.Cast(GetGame().GetFactionManager().GetFactionByKey("US"));
		foreach (ResourceName item : items)
		{
			int count;
			foreach (ResourceName offered : us)
			{
				if (offered == item)
					count++;
			}

			string values = "offered " + count;
			SCR_EntityCatalogEntry entry = manager.GetEntryWithPrefabFromFactionCatalog(EEntityCatalogType.ITEM, item, faction);
			bool named;
			if (entry)
			{
				named = !entry.GetEntityName().IsEmpty();
				SCR_ArsenalItem data = SCR_ArsenalItem.Cast(entry.GetEntityDataOfType(SCR_ArsenalItem));
				values += ", " + entry.GetEntityName();
				if (data)
					values += ", supplies " + data.GetSupplyCost(SCR_EArsenalSupplyCostType.DEFAULT);
			}

			Check("8 arsenal " + FilePath.StripPath(item), count == 1 && named && !ussr.Contains(item), values);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected array<ResourceName> ArsenalItems(string box)
	{
		array<ResourceName> prefabs = {};
		IEntity entity = GetGame().GetWorld().FindEntityByName(box);
		if (!entity)
			return prefabs;

		SCR_ArsenalComponent arsenal = SCR_ArsenalComponent.Cast(entity.FindComponent(SCR_ArsenalComponent));
		if (arsenal)
			arsenal.GetAvailablePrefabs(prefabs);

		return prefabs;
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the US box as its action does, for a look at the items' previews
	protected void OpenArsenal()
	{
		m_Gadgets.SetGadgetMode(m_Held, EGadgetMode.IN_STORAGE);
		SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(Inv(m_Player));
		inventory.SetStorageToOpen(GetGame().GetWorld().FindEntityByName("M3TRS_Test_Arsenal_US"));
		inventory.OpenInventory();
		GetGame().GetCallqueue().CallLater(ArsenalShot, 3000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ArsenalShot()
	{
		Shot("arsenal");
	}

	//------------------------------------------------------------------------------------------------
	protected void Defaults()
	{
		CheckRadio(Spawn(MR3000P), "2 defaults MR3000P", {48000}, 25000, 146000, 1500, ANT_P);
		CheckRadio(Spawn(MR3000U), "4 defaults MR3000U", {48000, 56000}, 25000, 512000, 2500, ANT_M);
		CheckRadio(Spawn(MR3000H), "4 defaults MR3000H", {48000, 56000}, 1600, 108000, 2500, ANT_M);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckRadio(IEntity e, string id, array<int> frequencies, int min, int max, float range, ResourceName antenna)
	{
		BaseRadioComponent radio = Radio(e);
		bool ok = radio.TransceiversCount() == frequencies.Count() && radio.IsPowered();
		string values = "on " + radio.IsPowered();
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			BaseTransceiver t = radio.GetTransceiver(i);
			values += string.Format(" ch%1 %2 (%3-%4 step %5) range %6", i, t.GetFrequency(), t.GetMinFrequency(), t.GetMaxFrequency(), t.GetFrequencyResolution(), t.GetRange());
			ok = ok && t.GetFrequency() == frequencies[i] && t.GetMinFrequency() == min && t.GetMaxFrequency() == max && t.GetRange() == range && t.GetFrequencyResolution() == 200;
		}

		Check(id, ok, values);
		Check(id + " models", AntennaVisible(e, antenna) && Visible(e, M3TRS_AntennaVisualComponent) == 1 && Visible(e, M3TRS_BatteryVisualComponent) == 1 && Visible(e, M3TRS_GpsAntennaVisualComponent) == 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tuning()
	{
		TuneRadio(MR3000P, "2 tune MR3000P", 25000, 146000);
		TuneRadio(MR3000U, "4 tune MR3000U", 25000, 512000);
		TuneRadio(MR3000H, "4 tune MR3000H", 1600, 108000);
	}

	//------------------------------------------------------------------------------------------------
	protected void TuneRadio(ResourceName prefab, string id, int min, int max)
	{
		IEntity user = m_mE.Get("user");
		IEntity e = Spawn(prefab);
		BaseTransceiver t = Radio(e).GetTransceiver(0);

		string name = Name(Act(e, M3TRS_RadioTuneAction, 1));
		bool upDone = Do(e, M3TRS_RadioTuneAction, user, 1);
		int up = t.GetFrequency();
		bool downDone = Do(e, M3TRS_RadioTuneAction, user, 0);
		Check(id + " step", upDone && downDone && up == 48200 && t.GetFrequency() == 48000, "up " + up + " down " + t.GetFrequency());
		Check(id + " name", name.Contains("48.2"), name);
		if (Radio(e).TransceiversCount() > 1)
			Check(id + " second channel unchanged", Radio(e).GetTransceiver(1).GetFrequency() == 56000);

		t.SetFrequency(max);
		string top = Refusal(e, M3TRS_RadioTuneAction, user, 1);
		t.SetFrequency(min);
		string bottom = Refusal(e, M3TRS_RadioTuneAction, user, 0);
		Check(id + " band ends", top == "End of band" && bottom == "End of band", top + " / " + bottom);

		Do(e, M3TRS_RadioPowerAction, user);
		string off = Refusal(e, M3TRS_RadioTuneAction, user, 1);
		Check(id + " refused while off", !Radio(e).IsPowered() && off == "Radio is off", off);
	}

	//------------------------------------------------------------------------------------------------
	protected void OtherBooting(IEntity e)
	{
		Check("2 boots when switched on by other scripts", Boot(e).IsBooting() && !Radio(e).IsPowered(), "booting " + Boot(e).IsBooting() + " on " + Radio(e).IsPowered());
	}

	//------------------------------------------------------------------------------------------------
	protected void OtherOn(IEntity e)
	{
		Check("2 on after that boot", !Boot(e).IsBooting() && Radio(e).IsPowered());
	}

	//------------------------------------------------------------------------------------------------
	protected void BootStart()
	{
		// Switched on by something else than our action (vanilla, other mods): boots as well
		IEntity other = Spawn(MR3000P);
		Boot(other).TogglePower();
		Radio(other).SetPower(true);
		GetGame().GetCallqueue().CallLater(OtherBooting, 300, false, other);
		GetGame().GetCallqueue().CallLater(OtherOn, 4500, false, other);

		BootRadio(MR3000P, "2 boot MR3000P");
		BootRadio(MR3000U, "4 boot MR3000U");
		BootRadio(MR3000H, "4 boot MR3000H");
	}

	//------------------------------------------------------------------------------------------------
	protected void BootRadio(ResourceName prefab, string id)
	{
		IEntity user = m_mE.Get("user");
		IEntity e = Spawn(prefab);
		Do(e, M3TRS_RadioPowerAction, user);
		string offName = Name(Act(e, M3TRS_RadioPowerAction));
		Do(e, M3TRS_RadioPowerAction, user);
		string bootName = Name(Act(e, M3TRS_RadioPowerAction));
		Check(id + " starts", Boot(e).IsBooting() && !Radio(e).IsPowered() && offName == "#AR-UserAction_TurnOn" && bootName == "Turn off (booting)", offName + " / " + bootName);

		IEntity cancelled = Spawn(prefab);
		Do(cancelled, M3TRS_RadioPowerAction, user);
		Do(cancelled, M3TRS_RadioPowerAction, user);
		GetGame().GetCallqueue().CallLater(BootCancel, 1000, false, cancelled);
		GetGame().GetCallqueue().CallLater(BootBefore, 2700, false, e, id);
		GetGame().GetCallqueue().CallLater(BootAfter, 4500, false, e, cancelled, id);
	}

	//------------------------------------------------------------------------------------------------
	protected void BootCancel(IEntity e)
	{
		Do(e, M3TRS_RadioPowerAction, m_mE.Get("user"));
	}

	//------------------------------------------------------------------------------------------------
	protected void BootBefore(IEntity e, string id)
	{
		Check(id + " still booting after 2.7 s", Boot(e).IsBooting() && !Radio(e).IsPowered());
	}

	//------------------------------------------------------------------------------------------------
	protected void BootAfter(IEntity e, IEntity cancelled, string id)
	{
		string name = Name(Act(e, M3TRS_RadioPowerAction));
		Check(id + " on afterwards", !Boot(e).IsBooting() && Radio(e).IsPowered() && name == "#AR-UserAction_TurnOff", name);
		Check(id + " cancelled stays off", !Boot(cancelled).IsBooting() && !Radio(cancelled).IsPowered());
	}

	//------------------------------------------------------------------------------------------------
	protected void Inventory()
	{
		IEntity user = m_mE.Get("user");
		string where = "";
		array<ResourceName> carried = {MR3000P, BAT_P, MR3000U, BAT_M, ANT_M, ANT_GPS};
		array<string> expected = {"Pants_US_BDU.et", "Pants_US_BDU.et", "Backpack_ALICE_Medium.et", "Vest_ALICE_buttpack.et", "Jacket_US_BDU.et", "Jacket_US_BDU.et"};
		bool ok = true;
		for (int i = 0; i < carried.Count(); i++)
		{
			IEntity item = InInventory(user, carried[i]);
			string storageName = "missing";
			if (item)
				storageName = StorageOf(item);

			where += FilePath.StripPath(carried[i]) + " in " + storageName + "; ";
			ok = ok && storageName == expected[i];
		}

		Check("0 loadout", ok, where);

		// Where each item fits
		array<ResourceName> all = {ANT_P, ANT_M, ANT_GPS, BAT_P, BAT_M, MR3000P, MR3000U, MR3000H};
		foreach (ResourceName prefab : all)
		{
			IEntity candidate = Spawn(prefab);
			array<BaseInventoryStorageComponent> storages = {};
			Inv(user).GetStorages(storages);
			string fits = "";
			foreach (BaseInventoryStorageComponent storage : storages)
			{
				if (Inv(user).CanInsertItemInStorage(candidate, storage))
					fits += PrefabName(storage.GetOwner()) + "(" + storage.Type().ToString() + ") ";
			}

			bool uniform = fits.Contains("Pants") || fits.Contains("Jacket");
			bool small = prefab != BAT_M && prefab != MR3000U && prefab != MR3000H;
			Check("2/4 fit " + FilePath.StripPath(prefab), uniform == small, fits);
		}

		// Pick up and drop
		IEntity radio = Spawn(MR3000P);
		bool picked = M3TRS_Inventory.PutIntoInventory(radio, user);
		string into = StorageOf(radio);
		bool dropped = picked && Inv(user).TryRemoveItemFromStorage(radio, ParentStorage(radio));
		Check("2 pick up and drop", picked && dropped && StorageOf(radio).IsEmpty(), "into " + into);
	}

	//------------------------------------------------------------------------------------------------
	protected void Antennas()
	{
		IEntity user = m_mE.Get("antennaUser");
		IEntity p = Spawn(MR3000P);
		ScriptedUserAction attachP = Act(p, M3TRS_AttachAntennaAction, 0);
		ScriptedUserAction attachM = Act(p, M3TRS_AttachAntennaAction, 1);

		bool removed = Do(p, M3TRS_RemoveAntennaAction, user);
		IEntity item = InInventory(user, ANT_P);
		string storage = "";
		if (item)
			storage = StorageOf(item);

		Check("2 remove antenna", removed && !storage.IsEmpty() && Radio(p).GetTransceiver(0).GetRange() == 150 && Visible(p, M3TRS_AntennaVisualComponent) == 0, "in " + storage + ", range " + Radio(p).GetTransceiver(0).GetRange());

		bool shownP = attachP.CanBeShownScript(user);
		bool shownM = attachM.CanBeShownScript(user);
		string names = Name(attachP) + " / " + Name(attachM);
		Check("2 attach actions", shownP && shownM && names == "Attach MR3000P Antenna / Attach M3TR Antenna", names);

		Do(p, M3TRS_AttachAntennaAction, user, 1);
		Check("2 M3TR whip on MR3000P", AntennaVisible(p, ANT_M) && Visible(p, M3TRS_AntennaVisualComponent) == 1 && Radio(p).GetTransceiver(0).GetRange() == 2000 && !InInventory(user, ANT_M), "range " + Radio(p).GetTransceiver(0).GetRange());

		// Whip off again, both antennas in the inventory
		Do(p, M3TRS_RemoveAntennaAction, user);

		array<ResourceName> manpacks = {MR3000U, MR3000H};
		foreach (ResourceName prefab : manpacks)
		{
			string id = "4 " + FilePath.StripPath(prefab);
			IEntity m = Spawn(prefab);
			bool off = Do(m, M3TRS_RemoveAntennaAction, user);
			float bare = Radio(m).GetTransceiver(1).GetRange();
			bool on = Do(m, M3TRS_AttachAntennaAction, user, 1);
			Check(id + " short antenna", off && on && bare == 150 && AntennaVisible(m, ANT_P) && Radio(m).GetTransceiver(0).GetRange() == 1800 && Radio(m).GetTransceiver(1).GetRange() == 1800, "bare " + bare + ", short " + Radio(m).GetTransceiver(0).GetRange());
			Do(m, M3TRS_RemoveAntennaAction, user);
			Do(m, M3TRS_AttachAntennaAction, user, 0);
			Check(id + " whip back", AntennaVisible(m, ANT_M) && Radio(m).GetTransceiver(0).GetRange() == 2500);
		}

		// The user carries no antenna: no attach action
		array<IEntity> antennas = {};
		M3TRS_Inventory.GetItemsWithComponent(user, M3TRS_AntennaItemComponent, antennas);
		foreach (IEntity antenna : antennas)
		{
			Inv(user).TryDeleteItem(antenna);
		}

		GetGame().GetCallqueue().CallLater(AntennasGone, 1000, false);
		m_mE.Set("bareP", p);
	}

	//------------------------------------------------------------------------------------------------
	protected void AntennasGone()
	{
		IEntity user = m_mE.Get("antennaUser");
		IEntity p = m_mE.Get("bareP");
		bool shownP = Act(p, M3TRS_AttachAntennaAction, 0).CanBeShownScript(user);
		bool shownM = Act(p, M3TRS_AttachAntennaAction, 1).CanBeShownScript(user);
		Check("2 no attach action without antenna", !shownP && !shownM);
	}

	//------------------------------------------------------------------------------------------------
	protected void GpsTest()
	{
		IEntity user = m_mE.Get("gpsUser");
		string grid;
		int altitude;
		IEntity p = Spawn(MR3000P);
		bool fix = Gps(p).GetPosition(grid, altitude);

		// 100 m grid squares
		vector origin = p.GetOrigin();
		string expected = PadGrid(Math.Floor(origin[0] / 100)) + " " + PadGrid(Math.Floor(origin[2] / 100));
		Check("2 GPS MR3000P", fix && grid == expected, "grid " + grid + " expected " + expected + " altitude " + altitude);
		Do(p, M3TRS_RadioPowerAction, user);
		string off = Refusal(p, M3TRS_ShowGpsAction, user);
		Check("2 GPS refused while off", off == "Radio is off", off);

		array<ResourceName> manpacks = {MR3000U, MR3000H};
		foreach (ResourceName prefab : manpacks)
		{
			IEntity m = Spawn(prefab);
			bool before = Gps(m).GetPosition(grid, altitude);
			bool attached = Do(m, M3TRS_AttachGpsAntennaAction, user);
			bool after = Gps(m).GetPosition(grid, altitude);
			int shown = Visible(m, M3TRS_GpsAntennaVisualComponent);
			bool removed = Do(m, M3TRS_RemoveGpsAntennaAction, user);
			bool back = InInventory(user, ANT_GPS) != null;
			bool still = Gps(m).GetPosition(grid, altitude);
			string values = string.Format("fix before %1, attached %2, fix %3, shown %4, removed %5, back %6, still fix %7", before, attached, after, shown, removed, back, still);
			Check("4 GPS antenna " + FilePath.StripPath(prefab), !before && attached && after && shown == 1 && removed && back && !still && Visible(m, M3TRS_GpsAntennaVisualComponent) == 0, values);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string PadGrid(int value)
	{
		string text = value.ToString();
		while (text.Length() < 3)
		{
			text = "0" + text;
		}

		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! Radio in the backpack hides its attachments, dropped it shows them
	protected void DropStart()
	{
		IEntity user = m_mE.Get("dropUser");
		IEntity u = InInventory(user, MR3000U);
		int hidden = Visible(u, M3TRS_AntennaVisualComponent) + Visible(u, M3TRS_BatteryVisualComponent);
		Check("4 attachments hidden in backpack", hidden == 0, "visible " + hidden);

		bool dropped = Inv(user).TryRemoveItemFromStorage(u, ParentStorage(u));
		Info("manpack dropped " + dropped);
		m_mE.Set("dropped", u);
		GetGame().GetCallqueue().CallLater(DropEnd, 3000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DropEnd()
	{
		IEntity u = m_mE.Get("dropped");
		Check("4 attachments shown when dropped", AntennaVisible(u, ANT_M) && Visible(u, M3TRS_BatteryVisualComponent) == 1);
		bool back = M3TRS_Inventory.PutIntoInventory(u, m_mE.Get("dropUser"));
		int visible = Visible(u, M3TRS_AntennaVisualComponent) + Visible(u, M3TRS_BatteryVisualComponent);
		Check("4 manpack picked up into the backpack", back && StorageOf(u).Contains("Backpack") && visible == 0, StorageOf(u));
	}

	//------------------------------------------------------------------------------------------------
	//! Lets radios fall and settle: they rest on the ground, manpacks upright
	protected void RestStart()
	{
		Spawn(MR3000P, "restP");
		Spawn(MR3000U, "restU");
		Spawn(MR3000H, "restH");
		array<string> keys = {"restP", "restU", "restH"};
		foreach (string key : keys)
		{
			Physics physics = m_mE.Get(key).GetPhysics();
			if (physics)
				physics.SetActive(ActiveState.ACTIVE);
		}

		GetGame().GetCallqueue().CallLater(RestEnd, 6000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected float Above(IEntity e)
	{
		vector mins, maxs;
		e.GetWorldBounds(mins, maxs);
		float bottom = mins[1];
		// The battery is a child model below the body
		IEntity child = e.GetChildren();
		while (child)
		{
			if (child.GetFlags() & EntityFlags.VISIBLE)
			{
				child.GetWorldBounds(mins, maxs);
				bottom = Math.Min(bottom, mins[1]);
			}

			child = child.GetSibling();
		}

		TraceParam trace = new TraceParam();
		trace.Start = e.GetOrigin() + vector.Up;
		trace.End = e.GetOrigin() - vector.Up * 5;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.Exclude = e;
		float hit = GetGame().GetWorld().TraceMove(trace, null);
		vector start = trace.Start;
		return bottom - (start[1] - 6 * hit);
	}

	//------------------------------------------------------------------------------------------------
	protected void RestEnd()
	{
		array<string> keys = {"restP", "restU", "restH"};
		foreach (string key : keys)
		{
			IEntity e = m_mE.Get(key);
			vector up = e.GetTransformAxis(1);
			string id = "4 rests upright ";
			float above = Above(e);
			bool ok = Math.AbsFloat(above) < 0.03;
			if (key == "restP")
				id = "2 rests on ground ";
			else
				ok = ok && up[1] > 0.95;

			Check(id + key, ok, "bottom above ground " + above + ", up " + up);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Batteries()
	{
		IEntity user = m_mE.Get("batteryUser");
		SwapBattery(MR3000P, BAT_P, "6 MR3000P", user);
		SwapBattery(MR3000U, BAT_M, "6 MR3000U", user);

		IEntity p = Spawn(MR3000P);
		IEntity u = Spawn(MR3000U);
		IEntity batP = Spawn(BAT_P);
		IEntity batM = Spawn(BAT_M);
		Check("6 battery types", Battery(p).AcceptsBattery(batP) && !Battery(p).AcceptsBattery(batM) && Battery(u).AcceptsBattery(batM) && !Battery(u).AcceptsBattery(batP));

		// Battery collider: a manpack drops onto its body without the battery
		IEntity drop = m_mE.Get("restU");
		vector origin = drop.GetOrigin();
		m_mV.Set("dropBefore", origin[1]);
		Info("manpack before: " + PhysicsText(drop));
		Battery(drop).RemoveBattery(m_mE.Get("user"));
		Info("manpack after: " + PhysicsText(drop));

		// The same with one that spawns, loses its battery at once and then falls
		IEntity falling = Spawn(MR3000U, "falling");
		Battery(falling).RemoveBattery(m_mE.Get("user"));
		falling.GetPhysics().SetActive(ActiveState.ACTIVE);
		GetGame().GetCallqueue().CallLater(ColliderEnd, 4000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected string PhysicsText(IEntity e)
	{
		Physics physics = e.GetPhysics();
		if (!physics)
			return "no physics";

		string text = string.Format("active %1 dynamic %2 y %3 above ground %4 parent %5 geoms", physics.IsActive(), physics.IsDynamic(), e.GetOrigin()[1], Above(e), e.GetParent());
		for (int i = 0; i < physics.GetNumGeoms(); i++)
		{
			text += string.Format(" [%1 layer %2]", i, physics.GetGeomInteractionLayer(i));
		}

		return text + " battery collider " + physics.GetGeom("UBX_M3TRS_M3TR_battery");
	}

	//------------------------------------------------------------------------------------------------
	protected void ColliderEnd()
	{
		Info("manpack 4 s later: " + PhysicsText(m_mE.Get("restU")));
		Info("manpack that fell without battery: " + PhysicsText(m_mE.Get("falling")));
		IEntity radio = m_mE.Get("restU");
		vector origin = radio.GetOrigin();
		float fell = m_mV.Get("dropBefore") - origin[1];
		Check("6 manpack drops without battery", fell > 0.08 && fell < 0.16, "fell " + fell + " m");

		// Battery back in while it lies on its body
		bool inserted = Battery(radio).InsertBattery(m_mE.Get("user"));
		Info("battery back in " + inserted);
		GetGame().GetCallqueue().CallLater(ColliderBack, 4000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ColliderBack()
	{
		IEntity radio = m_mE.Get("restU");
		vector up = radio.GetTransformAxis(1);
		float above = Above(radio);
		Check("6 manpack stands on its battery again", Battery(radio).HasBattery() && Math.AbsFloat(above) < 0.03 && up[1] > 0.95, PhysicsText(radio) + ", up " + up);
	}

	//------------------------------------------------------------------------------------------------
	protected void SwapBattery(ResourceName prefab, ResourceName batteryPrefab, string id, IEntity user)
	{
		// The user's own full battery goes in the charge order too: make it nearly empty
		IEntity own = InInventory(user, batteryPrefab);
		if (own)
			M3TRS_BatteryItemComponent.Cast(own.FindComponent(M3TRS_BatteryItemComponent)).SetCharge(0.05);

		IEntity e = Spawn(prefab);
		M3TRS_RadioBatteryComponent battery = Battery(e);
		// About 31.x%, to see it rounded down
		while (battery.GetCharge() > 0.32)
		{
			battery.AddTransmitTime(0.5);
		}

		float before = battery.GetCharge();
		string name = Name(Act(e, M3TRS_RemoveBatteryAction));
		bool removed = Do(e, M3TRS_RemoveBatteryAction, user);
		int percent = Math.Floor(before * 100);

		float charge = -1;
		array<IEntity> items = {};
		M3TRS_Inventory.GetItemsWithComponent(user, M3TRS_BatteryItemComponent, items);
		foreach (IEntity item : items)
		{
			if (item.GetPrefabData().GetPrefabName() == batteryPrefab)
				charge = Math.Max(charge, M3TRS_BatteryItemComponent.GetChargeOf(item));
		}

		Check(id + " remove battery", removed && Math.AbsFloat(charge - percent / 100.0) < 0.001 && !Radio(e).IsPowered() && Visible(e, M3TRS_BatteryVisualComponent) == 0, "radio " + before + " item in inventory " + charge);
		Check(id + " remove action name", name == "Remove battery (" + percent + "%)", name);
		string reason = Refusal(e, M3TRS_RadioPowerAction, user);
		Check(id + " no battery, refused", reason == "No battery", reason);

		bool inserted = Do(e, M3TRS_InsertBatteryAction, user);
		Check(id + " inserts fullest, boots again", inserted && Math.AbsFloat(battery.GetCharge() - percent / 100.0) < 0.001 && Boot(e).IsBooting() && Visible(e, M3TRS_BatteryVisualComponent) == 1, "inserted " + inserted + " charge " + battery.GetCharge());
		GetGame().GetCallqueue().CallLater(SwapEnd, 4500, false, e, id);
	}

	//------------------------------------------------------------------------------------------------
	protected void SwapEnd(IEntity e, string id)
	{
		Check(id + " on after boot", Radio(e).IsPowered());
	}

	//------------------------------------------------------------------------------------------------
	protected void DrainStart()
	{
		Spawn(MR3000P, "drainP");
		Spawn(MR3000U, "drainU");
		Spawn(MR3000P, "drainOff");
		Boot(m_mE.Get("drainOff")).TogglePower();

		// Transmitting: the reported seconds drain factor - 1 times on top
		IEntity p = Spawn(MR3000P);
		IEntity u = Spawn(MR3000U);
		Battery(p).AddTransmitTime(5);
		Battery(u).AddTransmitTime(5);
		float dp = 1 - Battery(p).GetCharge();
		float du = 1 - Battery(u).GetCharge();
		Check("6 transmit drain (server side)", Math.AbsFloat(dp - 20 / 360.0) < 0.001 && Math.AbsFloat(du - 35 / 432.0) < 0.001, "MR3000P " + dp + " M3TR " + du);

		// Empty
		while (Battery(p).GetCharge() > 0)
		{
			Battery(p).AddTransmitTime(10);
		}

		bool wentOff = !Radio(p).IsPowered();
		string reason = Refusal(p, M3TRS_RadioPowerAction, m_mE.Get("user"));
		Radio(p).SetPower(true);
		Check("6 empty", wentOff && reason == "Battery empty", reason);
		GetGame().GetCallqueue().CallLater(EmptyStaysOff, 300, false, p);
		GetGame().GetCallqueue().CallLater(DrainEnd, 22000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void EmptyStaysOff(IEntity e)
	{
		Check("6 empty stays off when switched on by other scripts", !Radio(e).IsPowered() && !Boot(e).IsBooting());
	}

	//------------------------------------------------------------------------------------------------
	protected void DrainEnd()
	{
		// 4 ticks of 5 s in 22 s
		float dp = 1 - Battery(m_mE.Get("drainP")).GetCharge();
		float du = 1 - Battery(m_mE.Get("drainU")).GetCharge();
		float off = 1 - Battery(m_mE.Get("drainOff")).GetCharge();
		Check("6 idle drain", Math.AbsFloat(dp - 20 / 360.0) < 0.002 && Math.AbsFloat(du - 20 / 432.0) < 0.002 && off == 0, "MR3000P " + dp * 3 + "/min, M3TR " + du * 3 + "/min, switched off " + off);
	}

	//------------------------------------------------------------------------------------------------
	protected void BatteriesOff()
	{
		IEntity user = m_mE.Get("user");
		array<ResourceName> radios = {MR3000P, MR3000U, MR3000H};
		foreach (ResourceName prefab : radios)
		{
			string id = "6 batteries off " + FilePath.StripPath(prefab);
			IEntity e = Spawn(prefab);
			bool removeShown = Act(e, M3TRS_RemoveBatteryAction).CanBeShownScript(user);
			Battery(e).AddTransmitTime(10);
			float charge = Battery(e).GetCharge();
			Battery(e).RemoveBattery(user);
			bool insertShown = Act(e, M3TRS_InsertBatteryAction).CanBeShownScript(user);

			// Taking the battery out by script switches the radio off; without one it boots all the same
			bool toggled = Do(e, M3TRS_RadioPowerAction, user);
			Check(id, !removeShown && !insertShown && charge == 1 && toggled && Boot(e).IsBooting(), string.Format("remove shown %1, insert shown %2, charge %3, booting %4", removeShown, insertShown, charge, Boot(e).IsBooting()));
			GetGame().GetCallqueue().CallLater(SwapEnd, 4500, false, e, id + " without battery");
		}
	}

	//================================================================================================
	// Checks with the local player and a screen
	protected SCR_GadgetManagerComponent m_Gadgets;
	protected IEntity m_Player;
	protected IEntity m_Held;
	protected string m_sOwn;

	//------------------------------------------------------------------------------------------------
	protected SCR_VONController Von()
	{
		return SCR_VONController.Cast(GetGame().GetPlayerController().FindComponent(SCR_VONController));
	}

	//------------------------------------------------------------------------------------------------
	protected void PlayerStart()
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
		{
			Info("no local player");
			return;
		}

		GetGame().GetMenuManager().CloseAllMenus();
		m_Player = Spawn(TESTER, "player", "125 1 139");
		controller.SetInitialMainEntity(m_Player);
		GetGame().GetCallqueue().CallLater(PlayerVon, 5000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected string VonList()
	{
		array<ref SCR_VONEntry> entries = {};
		Von().GetVONEntries(entries);
		string list = "";
		foreach (SCR_VONEntry entry : entries)
		{
			SCR_VONEntryRadio radio = SCR_VONEntryRadio.Cast(entry);
			if (radio && radio.GetTransceiver())
				list += PrefabName(radio.GetTransceiver().GetRadio().GetOwner()) + ":" + radio.GetTransceiver().GetFrequency() + " ";
		}

		return list;
	}

	//------------------------------------------------------------------------------------------------
	protected M3TRS_RadioDisplayComponent Display()
	{
		return M3TRS_RadioDisplayComponent.Cast(m_Held.FindComponent(M3TRS_RadioDisplayComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected void Shot(string name)
	{
		FileIO.MakeDirectory("$profile:M3TRS_AutoTest");
		System.MakeScreenshot("$profile:M3TRS_AutoTest/" + name + ".bmp");
	}

	//------------------------------------------------------------------------------------------------
	protected void PlayerVon()
	{
		GetGame().GetMenuManager().CloseAllMenus();
		bool controlled = SCR_PlayerController.GetLocalControlledEntity() == m_Player;
		string list = VonList();
		Check("2/4 VoN entries", controlled && list.Contains("M3TRS_MR3000P.et:48000") && list.Contains("M3TRS_MR3000U.et:48000") && list.Contains("M3TRS_MR3000U.et:56000"), "controlled " + controlled + " " + list);

		m_Held = InInventory(m_Player, MR3000P);
		m_Gadgets = SCR_GadgetManagerComponent.GetGadgetManager(m_Player);
		Check("3 hidden while stored", Display().m_iOpacityMapId == 0);
		m_Gadgets.SetGadgetMode(m_Held, EGadgetMode.IN_HAND);
		GetGame().GetCallqueue().CallLater(DisplayOn, 4000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayOn()
	{
		m_sOwn = Display().M3TRS_TestText("Own");
		if (!m_bBatteries)
		{
			DisplayBars();
			return;
		}

		string shown = Display().M3TRS_TestShown();
		Check("3 on", Display().m_iOpacityMapId == 1 && shown == "on|RX|48.000|4|5W" && m_sOwn.Length() == 6, shown + " " + m_sOwn);
		Shot("display_on");
		GetGame().GetCallqueue().CallLater(DisplayTune, 500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayTune()
	{
		Do(m_Held, M3TRS_RadioTuneAction, m_Player, 1);
		Do(m_Held, M3TRS_RemoveAntennaAction, m_Player);
		GetGame().GetCallqueue().CallLater(DisplayTuned, 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayTuned()
	{
		string shown = Display().M3TRS_TestShown();
		Check("3 tuned, no antenna", shown == "on|RX|48.200|4|LO", shown);
		string list = VonList();
		Check("2 VoN entry follows tuning", list.Contains("M3TRS_MR3000P.et:48200"), list);
		m_mV.Set("txCharge", Battery(m_Held).GetCharge());
		Von().M3TRS_TestTransmit(m_Held, true);
		GetGame().GetCallqueue().CallLater(DisplayTx, 4000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayTx()
	{
		string shown = Display().M3TRS_TestShown();
		Check("3 TX while transmitting", shown.Contains("|TX|"), shown);
		Info("charge used in 4 s of transmitting " + (m_mV.Get("txCharge") - Battery(m_Held).GetCharge()));
		Von().M3TRS_TestTransmit(m_Held, false);
		GetGame().GetCallqueue().CallLater(DisplayRx, 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayRx()
	{
		string shown = Display().M3TRS_TestShown();
		Check("3 RX after release", shown.Contains("|RX|"), shown);
		Do(m_Held, M3TRS_RadioPowerAction, m_Player);
		GetGame().GetCallqueue().CallLater(DisplayOff, 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayOff()
	{
		string shown = Display().M3TRS_TestShown();
		Check("3 off", shown.StartsWith("off|") && !Display().M3TRS_TestVisible("Content"), shown);
		Shot("display_off");
		GetGame().GetCallqueue().CallLater(DisplaySwitchOn, 500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplaySwitchOn()
	{
		Do(m_Held, M3TRS_RadioPowerAction, m_Player);
		GetGame().GetCallqueue().CallLater(DisplayBoot, 1500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayBoot()
	{
		string shown = Display().M3TRS_TestShown();
		Check("3 booting", shown.StartsWith("boot|") && Display().M3TRS_TestText("Message") == "M3TR" && Display().M3TRS_TestVisible("Message") && !Display().M3TRS_TestVisible("Frequency"), shown);
		Shot("display_boot");
		GetGame().GetCallqueue().CallLater(DisplayLow, 3000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayLow()
	{
		if (m_bBatteries)
		{
			while (Battery(m_Held).GetCharge() > 0.45)
			{
				Battery(m_Held).AddTransmitTime(0.5);
			}
		}

		GetGame().GetCallqueue().CallLater(DisplayBars, 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayBars()
	{
		string shown = Display().M3TRS_TestShown();
		if (m_bBatteries)
			Check("3/6 two bars at 45%", shown.Contains("|2|"), shown);
		else
			Check("6 four bars with batteries off", shown.Contains("|4|"), shown);

		m_Gadgets.SetGadgetMode(m_Held, EGadgetMode.IN_STORAGE);
		GetGame().GetCallqueue().CallLater(DisplayAway, 3000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayAway()
	{
		Check("3 hidden when put away", Display().m_iOpacityMapId == 0 && !Display().M3TRS_TestActive());
		m_Gadgets.SetGadgetMode(m_Held, EGadgetMode.IN_HAND);
		GetGame().GetCallqueue().CallLater(DisplayAgain, 4000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayAgain()
	{
		string own = Display().M3TRS_TestText("Own");
		Check("3 same OWN number again", own == m_sOwn && Display().M3TRS_TestActive(), own);
		if (!m_bBatteries)
			GetGame().GetCallqueue().CallLater(OpenArsenal, 500, false);
	}
}

//! Access to what the display shows, for the checks
modded class M3TRS_RadioDisplayComponent
{
	//------------------------------------------------------------------------------------------------
	string M3TRS_TestShown()
	{
		return m_sShown;
	}

	//------------------------------------------------------------------------------------------------
	bool M3TRS_TestActive()
	{
		return m_wRoot != null;
	}

	//------------------------------------------------------------------------------------------------
	string M3TRS_TestText(string name)
	{
		if (!m_wRoot)
			return "";

		TextWidget text = TextWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!text)
			return "";

		return text.GetText();
	}

	//------------------------------------------------------------------------------------------------
	bool M3TRS_TestVisible(string name)
	{
		if (!m_wRoot)
			return false;

		Widget widget = m_wRoot.FindAnyWidget(name);
		return widget && widget.IsVisible();
	}
}

modded class SCR_VONController
{
	//------------------------------------------------------------------------------------------------
	//! Transmits on the radio as the radio VoN key does
	void M3TRS_TestTransmit(IEntity radio, bool transmit)
	{
		if (!transmit)
		{
			DeactivateVON(EVONTransmitType.CHANNEL);
			return;
		}

		foreach (SCR_VONEntry entry : m_aEntries)
		{
			SCR_VONEntryRadio radioEntry = SCR_VONEntryRadio.Cast(entry);
			if (radioEntry && radioEntry.GetTransceiver() && radioEntry.GetTransceiver().GetRadio().GetOwner() == radio)
			{
				ActivateVON(entry, EVONTransmitType.CHANNEL);
				return;
			}
		}
	}
}

modded class SCR_BaseGameMode
{
	protected ref M3TRS_AutoTest m_M3TRS_AutoTest;

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (!GetGame().InPlayMode() || !System.IsCLIParam("m3trsAutotest") || !Replication.IsServer())
			return;

		m_M3TRS_AutoTest = new M3TRS_AutoTest();
		GetGame().GetCallqueue().CallLater(m_M3TRS_AutoTest.Start, 3000, false);
	}
}
