#pragma once

#include <Settings.h>

class AppSettings : public Settings {
public:
	BEGIN_SETTINGS(AppSettings)
		SETTING(MainWindowPlacement, WINDOWPLACEMENT{}, SettingType::Binary);
		SETTING(Font, LOGFONT{}, SettingType::Binary);
		SETTING(AlwaysOnTop, 0, SettingType::Bool);
		SETTING(ViewToolBar, 1, SettingType::Bool);
		SETTING(ViewStatusBar, 1, SettingType::Bool);
		SETTING(DarkMode, 0, SettingType::Bool);
		SETTING(SingleInstance, 0, SettingType::Bool);
		SETTING(HideEmptyLayers, 1, SettingType::Bool);
		SETTING(AppendNetworkEvents, 0, SettingType::Bool);
		SETTING(ResolveNetworkAddresses, 0, SettingType::Bool);
		SETTING(MapHideFirewall, 0, SettingType::Bool);
		SETTING(MapColorByProvider, 0, SettingType::Bool);
		SETTING(LayerPropertiesSize, SIZE{}, SettingType::Binary);
		SETTING(FilterPropertiesSize, SIZE{}, SettingType::Binary);
		// the DPI each size (and the font) was saved at; 96 for those saved before the app was DPI aware
		SETTING(MainWindowPlacementDpi, 96, SettingType::Int32);
		SETTING(LayerPropertiesSizeDpi, 96, SettingType::Int32);
		SETTING(FilterPropertiesSizeDpi, 96, SettingType::Int32);
		SETTING(FontDpi, 96, SettingType::Int32);
	END_SETTINGS

	DEF_SETTING(DarkMode, bool)
	DEF_SETTING(Font, LOGFONT)
	DEF_SETTING(AlwaysOnTop, bool)
	DEF_SETTING(ViewToolBar, bool)
	DEF_SETTING(ViewStatusBar, bool)
	DEF_SETTING(SingleInstance, bool)
	DEF_SETTING(MainWindowPlacement, WINDOWPLACEMENT)
	DEF_SETTING(HideEmptyLayers, bool)
	DEF_SETTING(AppendNetworkEvents, bool)
	DEF_SETTING(ResolveNetworkAddresses, bool)
	DEF_SETTING(MapHideFirewall, bool)
	DEF_SETTING(MapColorByProvider, bool)
	DEF_SETTING(LayerPropertiesSize, SIZE)
	DEF_SETTING(FilterPropertiesSize, SIZE)
	DEF_SETTING(MainWindowPlacementDpi, int)
	DEF_SETTING(LayerPropertiesSizeDpi, int)
	DEF_SETTING(FilterPropertiesSizeDpi, int)
	DEF_SETTING(FontDpi, int)
};

