//! Dev project only (never published): promo screenshots of the photo scene (Worlds/M3TRS_Photo) in the
//! running game, at the full screen resolution and without the World Editor's overlays.
//! Active when started with -m3trsPhotos (tools/take_photos.py); logs "[M3TRS photo] DONE" at the end.
//! Pictures go to $profile:M3TRS_Photos/.
class M3TRS_PhotoMode
{
	protected static const string FOLDER = "$profile:M3TRS_Photos";
	//! Time for textures, grass and exposure to settle after a camera move, ms
	protected static const int SETTLE = 4000;
	//! MakeScreenshot captures a later frame: time before the camera moves on, ms
	protected static const int SAVE = 1500;
	protected static const float FOV = 40;
	protected static const ResourceName CAMERA = "{D6DE32D1C0FCC1C7}Prefabs/Editor/Camera/ManualCameraBase.et";

	protected CameraBase m_Camera;
	protected vector m_vTransform[4];
	protected int m_iShot;

	//------------------------------------------------------------------------------------------------
	//! Camera positions and look-at points, world space (scene centre: table at 3000, 3000, top at y 24.97;
	//! MR3000P front faces -z; the M3TR's controls are on its top, so its shots look down)
	protected static bool GetShot(int index, out string name, out vector position, out vector target)
	{
		switch (index)
		{
			case 0: name = "table"; position = "3000.35 25.85 2998.25"; target = "3000 25.05 3000"; return true;
			case 1: name = "mr3000p"; position = "3000.27 25.22 2999.47"; target = "3000.16 25.06 2999.88"; return true;
			case 2: name = "m3tr"; position = "2999.3 25.85 2999.45"; target = "2999.66 25.38 3000.06"; return true;
			case 3: name = "scene"; position = "2999.2 26.1 2995.4"; target = "3000 24.8 3000.6"; return true;
			case 4: name = "m3tr_ground"; position = "2998.45 25.05 2998.95"; target = "2998.95 24.45 2999.65"; return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	void Start()
	{
		FileIO.MakeDirectory(FOLDER);
		m_Camera = CameraBase.Cast(GetGame().SpawnEntityPrefab(Resource.Load(CAMERA), GetGame().GetWorld()));
		if (!m_Camera)
		{
			Print("[M3TRS photo] no camera", LogLevel.ERROR);
			return;
		}

		// The player spawns in front of the scene camera: move the character behind all cameras
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player)
			player.SetOrigin(Vector(3000, GetGame().GetWorld().GetSurfaceY(3000, 2980), 2980));

		Aim();
		GetGame().GetCallqueue().CallLater(Hold, 1, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Every frame: the player's own camera, input and the HUD would take over again
	protected void Hold()
	{
		CameraManager manager = GetGame().GetCameraManager();
		if (manager && manager.CurrentCamera() != m_Camera)
			manager.SetCamera(m_Camera);

		m_Camera.SetVerticalFOV(FOV);
		m_Camera.SetWorldTransform(m_vTransform);

		GetGame().GetMenuManager().CloseAllMenus();
		SCR_HUDManagerComponent hud = SCR_HUDManagerComponent.Cast(GetGame().GetHUDManager());
		if (hud)
			hud.SetVisible(false);

		Widget widget = GetGame().GetWorkspace().GetChildren();
		while (widget)
		{
			// The render target is the 3D view itself
			if (!RenderTargetWidget.Cast(widget))
				widget.SetVisible(false);

			widget = widget.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Aim()
	{
		string name;
		vector position, target;
		if (!GetShot(m_iShot, name, position, target))
		{
			GetGame().GetCallqueue().Remove(Hold);
			Print("[M3TRS photo] DONE", LogLevel.NORMAL);
			return;
		}

		Math3D.DirectionAndUpMatrix(vector.Direction(position, target).Normalized(), vector.Up, m_vTransform);
		m_vTransform[3] = position;
		GetGame().GetCallqueue().CallLater(Save, SETTLE, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Save()
	{
		string name;
		vector position, target;
		GetShot(m_iShot, name, position, target);
		bool saved = System.MakeScreenshot(string.Format("%1/%2.bmp", FOLDER, name));
		PrintFormat("[M3TRS photo] %1 %2", name, saved, level: LogLevel.NORMAL);
		m_iShot++;
		GetGame().GetCallqueue().CallLater(Aim, SAVE, false);
	}
}

modded class SCR_BaseGameMode
{
	protected ref M3TRS_PhotoMode m_M3TRS_PhotoMode;

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (!GetGame().InPlayMode() || !System.IsCLIParam("m3trsPhotos"))
			return;

		m_M3TRS_PhotoMode = new M3TRS_PhotoMode();
		GetGame().GetCallqueue().CallLater(m_M3TRS_PhotoMode.Start, 8000, false);
	}
}
