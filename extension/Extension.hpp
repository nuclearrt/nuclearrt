#pragma once
#include <nSDK.hpp>

// General includes can be placed here:
// -----
#include "Resource.h"
// -----

// DEFINES:
// -----
// Define extension information here:
// ---
#define EXT_IDENTIFIER 'NRT!'
#define EXT_NAME _T("NuclearRT")
#define EXT_AUTHOR _T("RainbowHype")
#define EXT_COPYRIGHT _T("\u00A9 shishkabob & RainbowHype")
#define EXT_COMMENT _T("Provides some handy features relating to NuclearRT.")
#define EXT_HTTP _T("https://github.com/nuclearrt/nuclearrt")
#define EXT_HELP_FILENAME _T("NuclearRT.chm")
// If your extension depends on specific DLLs then you should define them here and Fusion will embed them automatically into the built app
// The DLL files must be placed in Data\Runtime\Unicode if your ext is unicode, or Data\Runtime if not
// Example: { _T("MyFirstDll.dll"), _T("MySecondDll.dll"), NULL }
// Must end witn NULL
#define EXT_DEPENDENCIES { NULL }
// Version of your extension, you should increment this for every version of your extension
// Important for property migration!
#define EXT_VERSION 1

// Minimum build of Fusion your extension is permitted to run in (e.g, 296)
#define	EXT_MIN_BUILD EXT_DEFAULT_MIN_BUILD
// Set to 1 if MMF2/CF2.5 developer only
#define EXT_DEVONLY 0

// OEFLAGs for this extension (see stock SDK docs)
#define EXT_OEFLAGS OEFLAG_RUNBEFOREFADEIN
// OEPREFs for this extension (see stock SDK docs)
#define EXT_OEPREFS 0
// Window procedure priority; see stock SDK docs
#define EXT_WINDOWPROC_PRIORITY 100
// ---
// -----

namespace Extension
{
	// EDITTIME OBJECT DATA:
	// Variables must be initialized in CreateObject
	// Pointers shouldn't be stored here as this entire structure is serialized to disk (in the MFA)
	// Everything must be plain data only!
	// -----
	struct EditData : nSDK::EditDataBase
	{
		/*
		word wImages[4];
		word nImages;
		tchar szText[256];
		COLORREF dwColor;
		bool32 nCheck;
		dword dwComboIndex;
		*/
	};

	/*
	// This is an example for UpdateEditStructure; this could have been the EditData of a previous version of this extension
	// It's ideal to keep old versions of your EditData so you can migrate them to the latest EditData you have
	struct EditData_V0 : nSDK::EditDataBase
	{
		tchar szText[256];
		COLORREF dwColor;
		bool32 nCheck;
		dword dwComboIndex;
	};
	*/
	// -----

	// RUNTIME OBJECT DATA:
	// Variables must be initialized in CreateRunObject
	// -----
	struct RunData : nSDK::RunDataBase
	{
		// rCom rc; // OEFLAG_MOVEMENTS or OEFLAG_ANIMATIONS
		// rMvt rm; // OEFLAG_MOVEMENTS
		// rAni ra; // OEFLAG_ANIMATIONS
		// rSpr rs; // OEFLAG_SPRITES
		// rVal rv; // OEFLAG_VALUES
	};
	// -----

	// PROPERTY IDs
	// -----
	enum PropID : uint32
	{
		PropID_Start = PROPID_EXTITEM_CUSTOM_FIRST//, // Fusion requires that extension property IDs begin with this

		// Example:
		// -----
		/*
		PropID_Images,
		PropID_Text,
		PropID_Color,
		PropID_Combo,
		PropID_Check,
		PropID_Copyright
		*/
		// -----
	};
	// -----

	// CUSTOM PARAMETER IDs:
	// -----
	enum CustomDataType
	{
		CustomDataType_Start = PARAM_EXTBASE/*, // Custom data types must start with this
		CustomDataType_Example*/
	};
	// -----

	namespace Actions
	{
		// int16 FUSION_API ExampleAction(RunData* rdPtr, long param1, long param2);

		int16 FUSION_API WriteToVS(RunData* rdPtr, long param1, long param2);
		int16 FUSION_API TriggerBreakpoint(RunData* rdPtr, long param1, long param2);
	}

	namespace Conditions
	{
		// long FUSION_API ExampleCondition(RunData* rdPtr, long param1, long param2);

		long FUSION_API RunningOnNrt(RunData* rdPtr, long param1, long param2);
		long FUSION_API RunningDebug(RunData* rdPtr, long param1, long param2);
		//long FUSION_API RunningCompiled(RunData* rdPtr, long param1, long param2);
		long FUSION_API RunningOnNrtWin(RunData* rdPtr, long param1, long param2);
		long FUSION_API RunningOnNrtMac(RunData* rdPtr, long param1, long param2);
		long FUSION_API RunningOnNrtLnx(RunData* rdPtr, long param1, long param2);
		long FUSION_API RunningOnNrtWeb(RunData* rdPtr, long param1, long param2);
		long FUSION_API RunningOnNrtAnd(RunData* rdPtr, long param1, long param2);
		long FUSION_API RunningOnNrtiOS(RunData* rdPtr, long param1, long param2);
		long FUSION_API RunningOnNrtSwt(RunData* rdPtr, long param1, long param2);
	}

	namespace Expressions
	{
		// long FUSION_API ExampleExpression(RunData* rdPtr, long param);

		long FUSION_API GetNrtRTname(RunData* rdPtr, long param);
		long FUSION_API GetNrtVersion(RunData* rdPtr, long param);
		long FUSION_API GetNrtWinOS(RunData* rdPtr, long param);
		long FUSION_API GetNrtMacType(RunData* rdPtr, long param);
		long FUSION_API GetNrtLnxKernel(RunData* rdPtr, long param);
		long FUSION_API GetNrtWebBrowser(RunData* rdPtr, long param);
		long FUSION_API GetNrtAndApi(RunData* rdPtr, long param);
		long FUSION_API GetNrtiOSVersion(RunData* rdPtr, long param);
		long FUSION_API GetNrtSwtVersion(RunData* rdPtr, long param);
	}
}