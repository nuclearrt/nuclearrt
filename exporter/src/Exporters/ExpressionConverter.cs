using CTFAK.CCN.Chunks.Frame;
using CTFAK.CCN.Chunks.Objects;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;
using CTFAK.Utils;
using System.Text;

// TODO: use enums for each objetc expression id for readablity?
public class ExpressionConverter
{
	private readonly Exporter _exporter;

	public ExpressionConverter(Exporter exporter)
	{
		_exporter = exporter;
	}

	private enum ObjectType
	{
		Player = -7,
		Keyboard = -6,
		Create = -5,
		Timer = -4,
		Game = -3,
		Speaker = -2,
		System = -1,
		Arithmetic = 0,
		Backdrop = 1,
		Active = 2,
		Text = 3,
		Question = 4,
		Score = 5,
		Lives = 6,
		Counter = 7,
		Rtf = 8,
		SubApplication = 9,
		Extension = 32,
	}

	private static readonly Dictionary<(ObjectType, int), Func<Expression, string>> expressionsLookup = new()
	{
		//Player
		{ (ObjectType.Player, 0), e => $"Application::Instance().GetAppData()->GetPlayerScore({e.ObjectInfo})" }, // Player Score
		{ (ObjectType.Player, 1), e => $"Application::Instance().GetAppData()->GetPlayerLives({e.ObjectInfo})" }, // Player Lives
		{ (ObjectType.Player, 2), e => $"Application::Instance().GetInput()->GetControlType({e.ObjectInfo})" }, // Player Input device
		// { (ObjectType.Player, 3), _ => "" }, // Key
		// { (ObjectType.Player, 4), _ => "" }, // Player Name

		//Keyboard / Mouse
		{ (ObjectType.Keyboard, 0), _ => "CValue(GetMouseX())" }, // XMouse
		{ (ObjectType.Keyboard, 1), _ => "CValue(GetMouseY())" }, // YMouse
		{ (ObjectType.Keyboard, 2), _ => "Application::Instance().GetInput()->GetMouseWheelMove()" }, // WheelDelta

		//Create
		{ (ObjectType.Create, 0), _ => $"CValue(ObjectInstances.size())" }, // Total Objects

		//Timer
		{ (ObjectType.Timer, 0), _ => "CValue(GameTimer.GetTime())" }, // Timer
		{ (ObjectType.Timer, 1), _ => "CValue(GameTimer.GetHundreds())" }, // Hundreds
		{ (ObjectType.Timer, 2), _ => "CValue(GameTimer.GetSeconds())" }, // seconds
		{ (ObjectType.Timer, 3), _ => "CValue(GameTimer.GetHours())" }, // Hours
		{ (ObjectType.Timer, 4), _ => "CValue(GameTimer.GetMinutes())" }, // Minutes
		{ (ObjectType.Timer, 5), _ => "CValue(GameTimer.GetEventIndex())" }, // Event Index

		//Game
		{ (ObjectType.Game, 0),  _ => $"CValue(Index + 1)" }, // Frame
		{ (ObjectType.Game, 2), _ => $"GetXLeftEdge()" }, // XLeftEdge
		{ (ObjectType.Game, 3), _ => $"GetXRightEdge()" }, // XRightEdge
		{ (ObjectType.Game, 4), _ => $"GetYTopEdge()" }, // YTopEdge
		{ (ObjectType.Game, 5), _ => $"GetYBottomEdge()" }, // YBottomEdge
		{ (ObjectType.Game, 6), _ => $"CValue(Width)" }, // Frame Width
		{ (ObjectType.Game, 7), _ => $"CValue(Height)" }, // Frame Height
		{ (ObjectType.Game, 8),  _ => $"CValue(Index + 1)" }, // Frame
		{ (ObjectType.Game, 10), _ => "CValue(Application::Instance().GetCurrentFPS())" }, // FrameRate
		{ (ObjectType.Game, 11), _ => $"CValue(Width)" }, // VirtualWidth
		{ (ObjectType.Game, 12), _ => $"CValue(Height)" }, // VirtualHeight
		{ (ObjectType.Game, 13), _ => "CValue(BackgroundColor)" }, // FrameBkdColor
		{ (ObjectType.Game, 14), _ => "CValue(8)" }, // DisplayMode //TODO : acts as DirectX 9
		{ (ObjectType.Game, 15), _ => "CValue(0)" }, // PixelShaderVersion // TODO

		//Speaker
		{ (ObjectType.Speaker, 0), _ => "Application::Instance().GetBackend()->audio->GetSampleVolume(CValue(-1))" }, // Main Volume
		{ (ObjectType.Speaker, 1), e => $"Application::Instance().GetBackend()->audio->GetSampleVolume(" }, // Sample Volume
		{ (ObjectType.Speaker, 2), e => $"Application::Instance().GetBackend()->audio->GetChannelVolume("}, // Channel Volume
		{ (ObjectType.Speaker, 3), _ => "Application::Instance().GetBackend()->audio->GetSamplePan(CValue(-1), false)" }, // Main Pan
		{ (ObjectType.Speaker, 4), e => $"Application::Instance().GetBackend()->audio->GetSamplePan(Application::Instance().GetBackend()->audio->FindSample({(e.Loader as StringExp).Value}), false)" }, // Sample Pan
		{ (ObjectType.Speaker, 5), e => $"Application::Instance().GetBackend()->audio->GetSamplePan(CValue({(e.Loader as DoubleExp).Value}), true)"}, // Channel Pan
		{ (ObjectType.Speaker, 6), e => $"Application::Instance().GetBackend()->audio->GetSamplePos({(e.Loader as StringExp).Value}, false)" }, // Sample Position
		{ (ObjectType.Speaker, 7), e => $"Application::Instance().GetBackend()->audio->GetSamplePos(CValue({(e.Loader as DoubleExp).Value}), true)" }, // Channel Position
		{ (ObjectType.Speaker, 8), e => $"Application::Instance().GetBackend()->audio->GetSampleDuration({(e.Loader as StringExp).Value}, false)"}, // Sample Duration
		{ (ObjectType.Speaker, 9), e => $"Application::Instance().GetBackend()->audio->GetSampleDuration(CValue({(e.Loader as DoubleExp).Value}), true)" }, // Channel Duration
		{ (ObjectType.Speaker, 10), e => $"Application::Instance().GetBackend()->audio->GetSampleFreq(CValue({(e.Loader as StringExp).Value}), true" }, // Sample Frequency
		{ (ObjectType.Speaker, 11), e => $"Application::Instance().GetBackend()->audio->GetSampleFreq(CValue({(e.Loader as DoubleExp).Value}), true" }, // Channel Frequency
		{ (ObjectType.Speaker, 12), _ => $"Application::Instance().GetBackend()->audio->GetChannelName(" }, // Channel Sample Name

		// System
		{ (ObjectType.System, -3), _ => ", " },
		{ (ObjectType.System, -2), _ => ")" },
		{ (ObjectType.System, -1), _ => "(" },
		{ (ObjectType.System, 1),  _ => "Application::Instance().Random(" }, // Random(
		{ (ObjectType.System, 2),  _ => $"Application::Instance().GetAppData()->GetGlobalValue(" }, // Global Value
		{ (ObjectType.System, 3),  e => $"CValue(\"{StringUtils.SanitizeString(e.Loader.ToString())}\")" },
		{ (ObjectType.System, 4),  _ => $"CValue(" }, // Str$
		{ (ObjectType.System, 5),  _ => $"MathHelper::ToValue(" }, // Val(
		{ (ObjectType.System, 6),  _ => "CValue(Application::Instance().GetBackend()->platform->GetAppDrive())" }, // Appdrive$
		{ (ObjectType.System, 7),  _ => "CValue(Application::Instance().GetBackend()->platform->GetAppDirectory())" }, // Appdir$
		{ (ObjectType.System, 8),  _ => "CValue(Application::Instance().GetBackend()->platform->GetAppPath())" }, // Apppath$
		{ (ObjectType.System, 9),  _ => "CValue(\"\")" }, // Appname$ // TODO
		{ (ObjectType.System, 10), _ => "MathHelper::Sin(" }, // Sin
		{ (ObjectType.System, 11), _ => "MathHelper::Cos(" }, // Cos
		{ (ObjectType.System, 12), _ => "MathHelper::Tan(" }, // Tan
		{ (ObjectType.System, 13), _ => "MathHelper::Sqrt(" }, // Square Root
		{ (ObjectType.System, 14), _ => "std::log10(" }, // Log10
		{ (ObjectType.System, 15), _ => "std::log(" }, // Ln
		{ (ObjectType.System, 16), _ => "Hex(" }, // Hex
		{ (ObjectType.System, 17), _ => "Bin(" }, // Bin
		{ (ObjectType.System, 18), _ => "std::exp(" }, // Exp
		{ (ObjectType.System, 19), _ => "StringLeft(" }, // String Left
		{ (ObjectType.System, 20), _ => "StringRight(" }, // String Right
		{ (ObjectType.System, 21), _ => "Mid(" }, // Mid
		{ (ObjectType.System, 22), _ => "StringLength(" }, // String Length
	  	{ (ObjectType.System, 23), e => $"CValue({Convert.ToDouble(((DoubleExp)e.Loader).Value).ToString("0.0###############", System.Globalization.CultureInfo.InvariantCulture)})" },
		{ (ObjectType.System, 24), e => $"Application::Instance().GetAppData()->GetGlobalValue({GetGlobalValueIndex(e.Loader as GlobalCommon)})" }, // Global Value
		{ (ObjectType.System, 28), _ => "MathHelper::Trunc(" }, // Int
		{ (ObjectType.System, 29), _ => "MathHelper::Abs(" }, // Abs(
		{ (ObjectType.System, 30), _ => "MathHelper::Ceil(" }, // Ceil
		{ (ObjectType.System, 31), _ => "MathHelper::Floor(" }, // Floor
		{ (ObjectType.System, 32), _ => "MathHelper::ACos(" }, // ACos
		{ (ObjectType.System, 33), _ => "MathHelper::ASin(" }, // ASin
		{ (ObjectType.System, 34), _ => "MathHelper::ATan(" }, // ATan
		{ (ObjectType.System, 35), _ => "~(" }, // NOT
		{ (ObjectType.System, 36), _ => "CValue(0)" }, // Number of Dropped Files
		{ (ObjectType.System, 37), _ => "CValue(\"\")" }, // Dropped File Path$(index) // TODO
		{ (ObjectType.System, 38), _ => "CValue(\"\")" }, // Command Line$ // TODO
		{ (ObjectType.System, 39), _ => "CValue(\"\")" }, // Command Item$ // TODO
		{ (ObjectType.System, 40), _ => "MathHelper::Min(" }, // Min(
		{ (ObjectType.System, 41), _ => "MathHelper::Max(" }, // Max(
		{ (ObjectType.System, 42), _ => "MathHelper::GetRGB(" }, // GetRGB
		{ (ObjectType.System, 43), _ => "MathHelper::GetRed(" }, // GetRed
		{ (ObjectType.System, 44), _ => "MathHelper::GetGreen(" }, // GetGreen
		{ (ObjectType.System, 45), _ => "MathHelper::GetBlue(" }, // GetBlue
		{ (ObjectType.System, 46), _ => "Loopindex(" }, // LoopIndex
		{ (ObjectType.System, 47), _ => "NewLine()" },
		{ (ObjectType.System, 48), _ => "MathHelper::Round(" },
		{ (ObjectType.System, 49), _ => "Application::Instance().GetAppData()->GetGlobalString(" },
		{ (ObjectType.System, 50), e => $"Application::Instance().GetAppData()->GetGlobalString({GetGlobalValueIndex(e.Loader as GlobalCommon)})" },
		{ (ObjectType.System, 51), _ => "Lower(" },
		{ (ObjectType.System, 52), _ => "Upper(" },
		{ (ObjectType.System, 53), _ => "Find(" },
		{ (ObjectType.System, 54), _ => "ReverseFind(" },
		{ (ObjectType.System, 56), _ => "CValue(\"\")" }, // AppTempPath$ // TODO
		{ (ObjectType.System, 58), _ => "CValue(" },
		{ (ObjectType.System, 59), _ => "MathHelper::ATan2(" },
		{ (ObjectType.System, 62), _ => "MathHelper::Distance(" },
		{ (ObjectType.System, 63), _ => "MathHelper::VAngle(" },
		{ (ObjectType.System, 64), _ => "MathHelper::Range(" },
		{ (ObjectType.System, 65), _ => "Application::Instance().RandomRange(" }, // RRandom
		{ (ObjectType.System, 67), _ => "Application::Instance().GetBackend()->platform->GetPlatformName()" }, // RuntimeName$
		{ (ObjectType.System, 68), _ => "ReplaceString(" }, // ReplaceString$


		// Arithmetic
		{ (ObjectType.Arithmetic, 2), _ => " + " }, // Add
		{ (ObjectType.Arithmetic, 4), _ => " - " }, // Sub
		{ (ObjectType.Arithmetic, 6), _ => " * " }, // Multiply
		{ (ObjectType.Arithmetic, 8), _ => " / " }, // Division
		{ (ObjectType.Arithmetic, 10), _ => " % " },
		{ (ObjectType.Arithmetic, 12), _ => " /MathHelper::GetPower()/ " },
		{ (ObjectType.Arithmetic, 14), _ => " & " },
		{ (ObjectType.Arithmetic, 16), _ => " | " },
		{ (ObjectType.Arithmetic, 18), _ => " ^ " }
	};

	public static int GetGlobalValueIndex(GlobalCommon value)
	{
		if ((int)value.Value < short.MinValue)
		{
			return (int)value.Value + ushort.MaxValue + 1;
		}

		return (int)value.Value;
	}

	private static StringBuilder? HandleSystemExpr(StringBuilder stringBuilder, Expression expression, EventBase eventBase = null)
	{
		switch (expression.Num)
		{
			case 0: //
				ExpressionLoader loader = (ExpressionLoader)expression.Loader;

				if (loader is StringExp) stringBuilder.Append($"CValue(\"{(loader as StringExp).Value}\")");
				else if (loader is DoubleExp) stringBuilder.Append($"CValue({Convert.ToDouble(loader.Value).ToString("0.0###############", System.Globalization.CultureInfo.InvariantCulture)})");
				else stringBuilder.Append($"CValue({loader.Value})");
				return stringBuilder;
			default:
				return null;
		}
	}

	private static bool UseInstance(Expression expression, EventBase eventBase)
	{
		return eventBase != null
			&& eventBase.ObjectType > 0
			&& expression.ObjectInfo == eventBase.ObjectInfo;
	}

	private static StringBuilder? HandleRuntimeObjectExpr(StringBuilder stringBuilder, Expression expression, EventBase eventBase = null)
	{
		var objectSelector = GetSelector(expression.ObjectInfo, expression.ObjectType);
		// common expressions
		switch (expression.Num)
		{
			case 12: // Fixed Value
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("instance->FixedValue");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (*{objectSelector}.begin())->FixedValue : 0)");
				}
			case 15: // NObjects (number of this object)
				return stringBuilder.Append($"CValue({objectSelector}.Size())");
			case 17: // Get semi transparency ratio
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("(instance->GetBlendCoefficient() / CValue(255.0 / 128.0))");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((*{objectSelector}.begin())->GetBlendCoefficient() / CValue(255.0 / 128.0)) : 0)");
				}
			case 45: // NSelectedObjects (number of selected objects)
				return stringBuilder.Append($"CValue({objectSelector}.Count())");
			case 46: // InstanceValue
				return stringBuilder.Append("CValue(instance->InstanceValue)");
			case 23: // Layer
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("CValue(instance->Layer)");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? CValue((*{objectSelector}.begin())->Layer) : CValue(0))");
				}
			case 27: // Alpha Coefficient
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("instance->GetBlendCoefficient()");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (*{objectSelector}.begin())->GetBlendCoefficient() : 0)");
				}
			case 28: // RGBCoef
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("instance->GetRGBCoefficient()");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (*{objectSelector}.begin())->GetRGBCoefficient() : CValue(0))");
				}
			case 29: // Effect Parameter
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("instance->GetEffectInstanceParameter(");
					else
						return stringBuilder.Append($"(*{objectSelector}.begin())->GetEffectInstanceParameter(");
				}
			case 44: // OName$
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("instance->Name");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (*{objectSelector}.begin())->Name : CValue(\"\"))");
				}
			case 1: // Y Position
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("instance->GetY()");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (*{objectSelector}.begin())->GetY() : CValue(0))");
				}
			case 11: // X Position
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append("instance->GetX()");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (*{objectSelector}.begin())->GetX() : CValue(0))");
				}
			case 13: // Flag(index)
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->Flags.GetFlagValue(");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? &(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->Flags : &AlterableFlags::Empty)->GetFlagValue(");
				}
			case 30: // AltValN(index)
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->Values.GetValue(");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? &(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->Values : &AlterableValues::Empty)->GetValue(");
				}
			case 31: // AltStrN$(index)
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->Strings.GetString(");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? &(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->Strings : &AlterableStrings::Empty)->GetString(");
				}
			case 19: // AltStr (alterable string A-J by fixed index)
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"CValue((({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->Strings.GetString({((ShortExp)expression.Loader).Value}))");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? CValue((({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->Strings.GetString({((ShortExp)expression.Loader).Value})) : CValue(\"\"))");
				}
			case 16: // Alterable Value
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->Values.GetValue({((ShortExp)expression.Loader).Value})");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->Values.GetValue({((ShortExp)expression.Loader).Value}) : CValue(0))");
				}
			case 32: // Distance with a point
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"ODistance(instance, ");
					else
						return stringBuilder.Append($"ODistance({objectSelector}, ");
				}
			case 33: // OAngle
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"OAngle(instance, ");
					else
						return stringBuilder.Append($"OAngle({objectSelector}, ");
				}
			case 40: // Object Width
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"CValue((({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->GetWidth())");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? CValue((({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->GetWidth()) : CValue(0))");
				}
			case 41: // Object Height
				{
					if (UseInstance(expression, eventBase))
						return stringBuilder.Append($"CValue((({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->GetHeight())");
					else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? CValue((({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->GetHeight()) : CValue(0))");
				}
		}

		// object expressions
		// Extension
		if (expression.ObjectType >= 32)
		{
			var exporter = ExtensionExporterRegistry.GetExporterByObjectInfo(expression.ObjectInfo, Exporter.Instance.CurrentFrame);
			if (exporter == null)
			{
				var objectInfoName = GetObject(expression.ObjectInfo, expression.ObjectType).Item2;
				var common = Exporter.Instance.GameData.frameitems.GetValueOrDefault(GetObject(expression.ObjectInfo, Exporter.Instance.CurrentFrame).Item1)?.properties as ObjectCommon;

				Logger.Log($"Expression not found for unknown extension object: \"{objectInfoName}\" ({common?.Identifier ?? ""}) (OI: {expression.ObjectInfo}, Type: {expression.ObjectType})", LogLevel.Error);
				return null;
			}

			expression.Num -= 80;
			string? exported = exporter.ExportExpression(expression, eventBase);
			expression.Num += 80;

			return exported == null ? null : stringBuilder.Append(exported);
		}

		// Active/Backdrop specific
		if (expression.ObjectType == (int)ObjectType.Active)
		{
			switch (expression.Num)
			{
				case 2: // Image
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->animations.GetCurrentFrameIndex()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->animations.GetCurrentFrameIndex() : 0)");
					}
				case 3: // Speed (real movement speed)
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append($"(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->movements.GetCurrentMovement()->GetRealSpeed()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->movements.GetCurrentMovement()->GetRealSpeed() : 0)");
					}
				case 6: // Dir (animation direction)
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->animations.GetCurrentDirection()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->animations.GetCurrentDirection() : 0)");
					}
				case 7: // X Left
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->GetXLeft()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->GetXLeft() : 0)");
					}
				case 8: // X Right
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->GetXRight()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->GetXRight() : 0)");
					}
				case 9: // Y Top
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->GetYTop()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->GetYTop() : 0)");
					}
				case 10: // Y Bottom
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->GetYBottom()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->GetYBottom() : 0)");
					}
				case 14: // Anim Number
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->animations.GetCurrentSequenceIndex()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->animations.GetCurrentSequenceIndex() : 0)");
					}
				case 18: // NMovement
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->movements.currentMovementIndex");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->movements.currentMovementIndex : 0)");
					}
				case 25: // XActionPoint
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->GetXActionPoint()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->GetXActionPoint() : 0)");
					}
				case 26: // YActionPoint
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->GetYActionPoint()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Active*)*({objectSelector}.begin()))->GetYActionPoint() : 0)");
					}
				case 81: // XScale
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("CValue(((Active*)instance)->GetXScale())");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? CValue(((Active*)*({objectSelector}.begin()))->GetXScale()) : CValue(0))");
					}
				case 82: // YScale
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Active*)instance)->GetYScale()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? CValue(((Active*)*({objectSelector}.begin()))->GetYScale()) : CValue(0))");
					}
				case 83: // Angle
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("CValue(instance->GetAngle())");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? CValue((*{objectSelector}.begin())->GetAngle()) : CValue(0))");
					}
			}
		}
		else if (expression.ObjectType == (int)ObjectType.Counter)
		{
			switch (expression.Num)
			{
				case 3: // Speed (real movement speed)
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append($"(({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)instance)->movements.GetCurrentMovement()->GetRealSpeed()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? (({GetObjectClassName(expression.ObjectInfo, expression.ObjectType)}*)*({objectSelector}.begin()))->movements.GetCurrentMovement()->GetRealSpeed() : 0)");
					}
				case 80: // Value
					{
						// TODO: there is most likely something wrong with the way we check for instances,
						// since it attempts to get a instance even tho it isn't applicable
						// so we just check for the first instance in the selector for now

						//if (UseInstance(expression, eventBase))
						//	return stringBuilder.Append("((Counter*)instance)->GetValue()");
						//else
						return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Counter*)*({objectSelector}.begin()))->GetValue() : CValue(0))");
					}
				case 81: // minvalue
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Counter*)instance)->MinValue");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Counter*)*({objectSelector}.begin()))->MinValue : CValue(0))");
					}
				case 82: // MaxValue
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Counter*)instance)->MaxValue");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Counter*)*({objectSelector}.begin()))->MaxValue : CValue(0))");
					}
				case 83: // cColor (Color1)
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Counter*)instance)->shape.Color1");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Counter*)*({objectSelector}.begin()))->shape.Color1 : CValue(0))");
					}
				case 84: // cColor2 (Color2)
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((Counter*)instance)->shape.Color2");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((Counter*)*({objectSelector}.begin()))->shape.Color2 : CValue(0))");
					}
			}
		}
		else if (expression.ObjectType == (int)ObjectType.Text)
		{
			switch (expression.Num)
			{
				case 3: // paragraph
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((StringObject*)instance)->GetNumberOfCurrentParagraph()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((StringObject*)*({objectSelector}.begin()))->GetNumberOfCurrentParagraph() : 0)");
					}
				case 22: // Font Color
					return stringBuilder.Append("CValue(0)");
				case 81: // string$ (text content)
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((StringObject*)instance)->GetText()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((StringObject*)*({objectSelector}.begin()))->GetText() : CValue(\"\"))");
					}
				case 82: // paragraph$ (get text of paragraph)
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((StringObject*)instance)->GetTextOfParagraph(");
						else
							return stringBuilder.Append($"StringObject::GetTextOfParagraph({objectSelector}, ");
					}
				case 84: // npara (num paragraphs)
					{
						if (UseInstance(expression, eventBase))
							return stringBuilder.Append("((StringObject*)instance)->GetParagraphCount()");
						else
							return stringBuilder.Append($"({objectSelector}.Count() > 0 ? ((StringObject*)*({objectSelector}.begin()))->GetParagraphCount() : 0)");
					}
			}
		}

		return null;
	}

	private static string? ConvertToken(Expression expression, EventBase eventBase)
	{
		if (expressionsLookup.TryGetValue(((ObjectType)expression.ObjectType, expression.Num), out var generator))
			return generator(expression);

		StringBuilder? result = null;

		if (expression.ObjectType == (int)ObjectType.System)
			result = HandleSystemExpr(new StringBuilder(), expression, eventBase);
		else if (expression.ObjectType > 0)
			result = HandleRuntimeObjectExpr(new StringBuilder(), expression, eventBase);

		if (result == null && expression.ObjectType < 32)
			Logger.Log($"No expression match, ObjectType: {expression.ObjectType}, Num: {expression.Num}", LogLevel.Error);

		return result?.ToString();
	}

	private static bool IsSystemToken(Expression expression, int num) => expression.ObjectType == (int)ObjectType.System && expression.Num == num;
	private static bool IsComma(Expression expression) => IsSystemToken(expression, -3);
	private static bool IsCloseParen(Expression expression) => IsSystemToken(expression, -2);

	public static string ConvertExpression(ExpressionParameter expressions, EventBase eventBase = null)
	{
		List<Expression> items = expressions.Items;
		string?[] tokens = [.. items.Select(item => ConvertToken(item, eventBase))];

		if (!tokens.Contains(null))
			return string.Concat(tokens);

		bool[] openParentheses = new bool[items.Count];
		for (int i = 0; i < items.Count; i++)
		{
			if (tokens[i] != null)
				openParentheses[i] = !IsComma(items[i]) && (tokens[i]!.TrimEnd().EndsWith('(') || tokens[i]!.TrimEnd().EndsWith(','));
			else if (i + 1 < items.Count)
				openParentheses[i] = items[i + 1].ObjectType != (int)ObjectType.Arithmetic && !IsComma(items[i + 1]) && !IsCloseParen(items[i + 1]);
		}

		// check if there are any unmatched closing parentheses
		int unmatched = items.Count(IsCloseParen) - openParentheses.Count(open => open);
		for (int i = 0; i + 1 < items.Count && unmatched > 0; i++)
		{
			bool isMinus = items[i + 1].ObjectType == (int)ObjectType.Arithmetic && items[i + 1].Num == 4;
			if (tokens[i] == null && !openParentheses[i] && (isMinus || IsCloseParen(items[i + 1])))
			{
				openParentheses[i] = true;
				unmatched--;
			}
		}

		// drop the entire expression
		if (unmatched != 0)
			return "CValue(0)";

		StringBuilder result = new();
		for (int i = 0; i < items.Count; i++)
		{
			result.Append(tokens[i] ?? $"CValue(0) /* Expression not found: ({items[i].ObjectType}, {items[i].Num}) */");

			if (tokens[i] != null || !openParentheses[i])
				continue;

			int depth = 1;
			while (depth > 0 && i + 1 < items.Count)
			{
				i++;
				if (IsCloseParen(items[i])) depth--;
				else if (openParentheses[i]) depth++;
			}
		}
		return result.ToString();
	}

	public static string GetComparisonSymbol(short comparison)
	{
		switch (comparison)
		{
			case 0: return "==";
			case 1: return "!=";
			case 2: return "<=";
			case 3: return "<";
			case 4: return ">=";
			case 5: return ">";
			default: return "==";
		}
	}

	public static string GetOppositeComparison(short comparison)
	{
		switch (comparison)
		{
			case 0: return "!=";
			case 1: return "==";
			case 2: return ">";
			case 3: return ">=";
			case 4: return "<";
			case 5: return "<=";
			default: return "!=";
		}
	}

	public static string GetSelector(int objectInfo, int objectType)
	{
		var obj = GetObject(objectInfo, objectType);
		return $"{StringUtils.SanitizeObjectName(obj.Item2)}_{obj.Item1}_selector";
	}

	public static string GetObjectClassName(int objectInfo, int objectType)
	{
		switch (objectType)
		{
			case 0: return "QuickBackdrop";
			case 1: return "Backdrop";
			case 2: return "Active";
			case 3: return "StringObject";
			case 5: return "Score";
			case 6: return "Lives";
			case 7: return "Counter";
			case >= 32:
				ObjectCommon common = Exporter.Instance.GameData.frameitems[objectInfo].properties as ObjectCommon;
				ExtensionExporter exporter = ExtensionExporterRegistry.GetExporter(common.Identifier);
				return exporter?.CppClassName ?? "Extension";
			default: return "ObjectInstance";
		}
	}

	static int GetQualifierType(string qualifier)
	{
		string type = qualifier.Split('.')[1];
		switch (type)
		{
			case "Sprite": return 2;
			case "Text": return 3;
			case "Question": return 4;
			case "Score": return 5;
			case "Lives": return 6;
			case "Counter": return 7;
			default: return 32;
		}
	}

	public static Tuple<int, string> GetObject(int objectInfo, int objectType)
	{
		string objectName;

		if (objectInfo > short.MaxValue) // is qualifier
		{
			string qualifierName = Utilities.GetQualifierName(objectInfo & 0x7FFF, objectType);
			objectName = qualifierName;

		}
		else
		{
			ObjectInfo objInfo = Exporter.Instance.GameData.frameitems[objectInfo];
			objectName = objInfo.name;
		}

		return new Tuple<int, string>(objectInfo, objectName);
	}
}

