//! Dev project only (never published): promo screenshots of the photo scene (Worlds/M3TRS_Photo).
//! Runs alternate: one aims the World Editor camera at the next shot, the next one saves it.
//! MakeScreenshot captures the next frame drawn, after the plugin returns, so aiming in the same
//! run would save the new view under the old name. Run it twice per shot; the selection is
//! cleared so no selection box shows. The editor overlays (navigation cube top right, axis
//! bottom left) stay in the picture: crop them off afterwards (tools/crop_photos.py).
//! Pictures go to $profile:M3TRS_Photos/ (Documents/My Games/ArmaReforgerWorkbench/profile), as PNG
//! despite the .bmp name Workbench is given (it appends .png).
[WorkbenchPluginAttribute(name: "M3TRS Photo Shot", description: "Aim at the next photo scene shot, or save the one aimed at", wbModules: { "WorldEditor" }, category: "M3TRS", awesomeFontCode: 0xF030)]
class M3TRS_PhotoShotPlugin : WorkbenchPlugin
{
	protected static const string FOLDER = "$profile:M3TRS_Photos";

	//! Shot the camera was last aimed at, -1 none
	protected static int s_iAimed = -1;
	//! True once the aimed shot was saved: the next run aims at the next shot
	protected static bool s_bSaved = true;

	//------------------------------------------------------------------------------------------------
	//! Camera positions and look-at points, world space (scene centre: table at 3000, 3000, top at y 24.97;
	//! MR3000P front faces -z; the M3TR's controls are on its top, so its shots look down)
	protected static void GetShot(int index, out string name, out vector position, out vector target)
	{
		switch (index)
		{
			case 0: name = "table"; position = "3000.35 25.85 2998.25"; target = "3000 25.05 3000"; return;
			case 1: name = "mr3000p"; position = "3000.27 25.22 2999.47"; target = "3000.16 25.06 2999.88"; return;
			case 2: name = "m3tr"; position = "2999.3 25.85 2999.45"; target = "2999.66 25.38 3000.06"; return;
			case 3: name = "scene"; position = "2999.2 26.1 2995.4"; target = "3000 24.8 3000.6"; return;
			case 4: name = "m3tr_ground"; position = "2998.45 25.05 2998.95"; target = "2998.95 24.45 2999.65"; return;
		}

		name = "";
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		WorldEditor worldEditor = Workbench.GetModule(WorldEditor);
		if (!worldEditor)
			return;

		WorldEditorAPI api = worldEditor.GetApi();
		if (!api)
			return;

		string name;
		vector position, target;

		// Save the shot the last run aimed at, now drawn
		if (!s_bSaved && s_iAimed >= 0)
		{
			GetShot(s_iAimed, name, position, target);
			FileIO.MakeDirectory(FOLDER);
			string path = string.Format("%1/%2.bmp", FOLDER, name);
			bool saved = System.MakeScreenshot(path);
			s_bSaved = true;
			PrintFormat("[M3TRS photo] %1 %2", path, saved, level: LogLevel.NORMAL);
			return;
		}

		// Aim at the next shot; after the last one, start over
		int next = s_iAimed + 1;
		GetShot(next, name, position, target);
		if (name.IsEmpty())
		{
			s_iAimed = -1;
			Print("[M3TRS photo] all shots saved", LogLevel.NORMAL);
			return;
		}

		api.ClearEntitySelection();
		vector direction = target - position;
		direction.Normalize();
		api.SetCamera(position, direction);
		s_iAimed = next;
		s_bSaved = false;
		PrintFormat("[M3TRS photo] aimed at %1", name, level: LogLevel.NORMAL);
	}
}
