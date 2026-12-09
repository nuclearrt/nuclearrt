#include "Extension.hpp"

using namespace Extension;

namespace nSDK
{
#ifdef EXT_EDITOR
	// MENUS:
	// Each vector item contains:
	// - A/C/E ID (code) (ignored for sub-menus)
	// - Title string
	// - Enabled/disabled flag
	// -----
	std::vector<ACEMenu> actionMenus =
	{
		{ 0, ACE_TEXT("-- MOST A/C/Es DO NOTHING ON WINDOWS --"), false },
		EXT_MENU_SEPERATOR,
		{ 0, ACE_TEXT("Write to Visual Studio Output Window"), true },
		{ 1, ACE_TEXT("Trigger a breakpoint"), true }
	};
	std::vector<ACEMenu> conditionMenus =
	{
		{ 0, ACE_TEXT("Is running on NuclearRT?"), true },
		{
			NULL, ACE_TEXT("Check NuclearRT divisions"), true,
			{
				{ 1, ACE_TEXT("Is running a debug build?"), true },
				//{ 2, ACE_TEXT("Is running a compiled build?"), true },
				{ 0, ACE_TEXT(""), false },
				{ 2, ACE_TEXT("NuclearRT - Is running on Windows?"), true },
				{ 3, ACE_TEXT("NuclearRT - Is running on Mac?"), true },
				{ 4, ACE_TEXT("NuclearRT - Is running on Linux?"), true },
				{ 5, ACE_TEXT("NuclearRT - Is running on Web?"), true },
				{ 6, ACE_TEXT("NuclearRT - Is running on Android?"), true },
				{ 7, ACE_TEXT("NuclearRT - Is running on iOS?"), true },
				{ 8, ACE_TEXT("NuclearRT - Is running on Switch?"), true },
			}
		},
		EXT_MENU_SEPERATOR,
	};
	std::vector<ACEMenu> expressionMenus =
	{
		{ 0, ACE_TEXT("-- REFER TO HELP DOC FOR ANY POINTS OF CONFUSION --"), false },
		EXT_MENU_SEPERATOR,
		{ 0, ACE_TEXT("Get current NuclearRT Runtime Name"), true },
		{ 1, ACE_TEXT("Get current NuclearRT Version"), true },
		EXT_MENU_SEPERATOR,
		{ 2, ACE_TEXT("NuclearRT Windows - Get OS Version"), true },
		{ 3, ACE_TEXT("NuclearRT Mac - Get OS Name"), true }, // Returns Intel, Silicon, or N/A
		{ 4, ACE_TEXT("NuclearRT Linux - Get Kernel Name"), true },
		{ 5, ACE_TEXT("NuclearRT Web - Get Browser Name"), true },
		{ 6, ACE_TEXT("NuclearRT Android - Get API Version"), true },
		{ 7, ACE_TEXT("NuclearRT iOS - Get OS Version"), true },
		{ 8, ACE_TEXT("NuclearRT Switch - Get Homebrew Version"), true },		
	};
	// -----
#endif

	// DEFINITIONS:
	// Each vector item contains:
	// - A/C/E ID (code) (should match the corresponding menu ID)
	// - Display string
	// - Condition flags (not used in actions/expressions)
	// - Pointer to A/C/E function
	// - Parameters:
	//		- Data type
	//		- Title string
	// -----
	std::vector<ACE> actionDefinitions =
	{
		{
			0, ACE_TEXT("Write to Visual Studio Output Window: %0"), NULL, Actions::WriteToVS,
			{
				{ DataType_String, ACE_TEXT("Message to write") }
			}
		},
		{
			1, ACE_TEXT("Trigger a breakpoint"), NULL, Actions::TriggerBreakpoint
		},
	};
	std::vector<ACE> conditionDefinitions =
	{
		{
			0, ACE_TEXT("%o: Is running on NuclearRT?"), ConditionFlags_Negatable, Conditions::RunningOnNrt
		},
		{
			1, ACE_TEXT("%o: Is running in a debug build?"), ConditionFlags_Negatable, Conditions::RunningDebug
		},
		/*
		{
			2, ACE_TEXT("%o: Is running in a compiled build?"), ConditionFlags_Negatable, Conditions::RunningCompiled
		},
		*/
		{
			2, ACE_TEXT("%o: NuclearRT - Running on Windows?"), ConditionFlags_Negatable, Conditions::RunningOnNrtWin
		},
		{
			3, ACE_TEXT("%o: NuclearRT - Running on Mac?"), ConditionFlags_Negatable, Conditions::RunningOnNrtMac
		},
		{
			4, ACE_TEXT("%o: NuclearRT - Running on Linux?"), ConditionFlags_Negatable, Conditions::RunningOnNrtLnx
		},
		{
			5, ACE_TEXT("%o: NuclearRT - Running on Web?"), ConditionFlags_Negatable, Conditions::RunningOnNrtWeb
		},
		{
			6, ACE_TEXT("%o: NuclearRT - Running on Android?"), ConditionFlags_Negatable, Conditions::RunningOnNrtAnd
		},
		{
			7, ACE_TEXT("%o: NuclearRT - Running on iOS?"), ConditionFlags_Negatable, Conditions::RunningOnNrtiOS
		},
		{
			8, ACE_TEXT("%o: NuclearRT - Running on Switch?"), ConditionFlags_Negatable, Conditions::RunningOnNrtSwt
		},
	};
	// Note that the only acceptable data types for expressions are Numbers and Strings
	std::vector<ACE> expressionDefinitions =
	{
		{
			0, ACE_TEXT("NrtRTname$("), DataType_String, Expressions::GetNrtRTname
		},
		{
			1, ACE_TEXT("NrtVersion$("), DataType_String, Expressions::GetNrtVersion
		},
		{
			2, ACE_TEXT("NrtWinOS$("), DataType_String, Expressions::GetNrtWinOS
		},
		{
			3, ACE_TEXT("NrtMacType$("), DataType_String, Expressions::GetNrtMacType
		},
		{
			4, ACE_TEXT("NrtLnxKernel$("), DataType_String, Expressions::GetNrtLnxKernel
		},
		{
			5, ACE_TEXT("NrtWebBrowser$("), DataType_String, Expressions::GetNrtWebBrowser
		},
		{
			6, ACE_TEXT("NrtAndApi$("), DataType_String, Expressions::GetNrtAndApi
		},
		{
			7, ACE_TEXT("NrtiOSVersion$("), DataType_String, Expressions::GetNrtiOSVersion
		},
		{
			8, ACE_TEXT("NrtSwtVersion$("), DataType_String, Expressions::GetNrtSwtVersion
		},
	};
	// -----
}