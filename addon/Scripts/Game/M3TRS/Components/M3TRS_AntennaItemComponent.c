[ComponentEditorProps(category: "M3TRS", description: "Makes this item a radio antenna. A radio with it fitted transmits as far as its range.")]
class M3TRS_AntennaItemComponentClass : ScriptComponentClass
{
}

//! An inventory item that can be fitted to an M3TRS radio (M3TRS_RadioAntennaComponent).
//! The radio takes over the antenna's range while it is fitted.
class M3TRS_AntennaItemComponent : ScriptComponent
{
	[Attribute("1500", UIWidgets.EditBox, "Transmitting range in metres of a radio with this antenna fitted", "0 100000 1", category: "M3TRS")]
	protected float m_fRange;

	//------------------------------------------------------------------------------------------------
	float GetRange()
	{
		return m_fRange;
	}

	//------------------------------------------------------------------------------------------------
	//! Range set in an antenna prefab, read without spawning it.
	//! \return the range, or -1 if the prefab cannot be loaded or has no antenna component
	static float GetPrefabRange(ResourceName prefab)
	{
		if (prefab.IsEmpty())
			return -1;

		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return -1;

		IEntitySource source = resource.GetResource().ToEntitySource();
		if (!source)
			return -1;

		for (int i = 0, count = source.GetComponentCount(); i < count; i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (!component)
				continue;

			typename type = component.GetClassName().ToType();
			if (!type || !type.IsInherited(M3TRS_AntennaItemComponent))
				continue;

			float range;
			if (component.Get("m_fRange", range))
				return range;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Puts an antenna prefab into the user's inventory, or next to the user when the
	//! inventory is full.
	static void GiveToUser(ResourceName prefab, notnull IEntity user)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (inventory && inventory.TrySpawnPrefabToStorage(prefab))
			return;

		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		user.GetWorldTransform(params.Transform);
		params.Transform[3] = params.Transform[3] + vector.Up * 0.1;
		GetGame().SpawnEntityPrefab(resource, user.GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	//! First antenna item in the user's inventory, null if there is none.
	static IEntity FindInInventory(notnull IEntity user)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (!inventory)
			return null;

		array<IEntity> items = {};
		inventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (item && item.FindComponent(M3TRS_AntennaItemComponent))
				return item;
		}

		return null;
	}
}
