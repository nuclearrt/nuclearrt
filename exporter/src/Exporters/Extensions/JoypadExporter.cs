using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;

public class JoypadExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "XYOJ";
	public override string ExtensionName => "joystick";
	public override string CppClassName => "JoypadExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		return CreateExtension("");
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();

		string? method = conditionNum switch
		{
			1 => $"RepeatWhileButtonPressed({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})",
			2 => $"RepeatWhileAnyButtonPressed({EvaluateExpression(eventBase, 0)})",
			3 => $"IsPluggedIn({EvaluateExpression(eventBase, 0)})",
			4 => $"IsIgnored({EvaluateExpression(eventBase, 0)})",
			5 or 6 => $"ButtonPressed({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})", // these are the same conditions
			7 => $"ButtonReleased({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})",
			8 => $"AnyButtonPressed({EvaluateExpression(eventBase, 0)})",
			9 => $"PointOfViewIs({EvaluateExpression(eventBase, 0)}, 0)", // pov forward
			10 => $"PointOfViewIs({EvaluateExpression(eventBase, 0)}, 18000)", // pov backward
			11 => $"PointOfViewIs({EvaluateExpression(eventBase, 0)}, 27000)", // pov left
			12 => $"PointOfViewIs({EvaluateExpression(eventBase, 0)}, 9000)", // pov right
			13 => $"PointOfViewIs({EvaluateExpression(eventBase, 0)}, 0xFFFF)", // pov centered
			14 => $"ButtonChanged({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})",
			15 => $"ButtonExclusivePressed({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})",
			16 => $"ButtonExclusiveReleased({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})",
			17 => $"AnyButtonReleased({EvaluateExpression(eventBase, 0)})",
			18 => $"DirectionIs({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})",
			19 => $"ButtonsAnd({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 2)})",
			20 => $"ButtonsAnd({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 2)}, {EvaluateExpression(eventBase, 3)})",
			21 => $"ButtonsOr({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 2)})",
			22 => $"ButtonsOr({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 2)}, {EvaluateExpression(eventBase, 3)})",
			23 => $"HasCapability({EvaluateExpression(eventBase, 0)}, JoypadExtension::HasZ)",
			24 => $"HasCapability({EvaluateExpression(eventBase, 0)}, JoypadExtension::HasR)",
			25 => $"HasCapability({EvaluateExpression(eventBase, 0)}, JoypadExtension::HasU)",
			26 => $"HasCapability({EvaluateExpression(eventBase, 0)}, JoypadExtension::HasV)",
			27 => $"HasCapability({EvaluateExpression(eventBase, 0)}, JoypadExtension::HasPointOfView)",
			28 => $"DirectionChanged({EvaluateExpression(eventBase, 0)})",
			_ => null
		};

		if (method == null)
		{
			result.AppendLine($"// Joypad condition {conditionNum} not implemented");
			result.AppendLine($"goto {nextLabel};");
		}
		else
		{
			result.AppendLine($"{ifStatement} {GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->{method}) goto {nextLabel};");
		}

		return result.ToString();
	}

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new();

		string? method = actionNum switch
		{
			0 => "IgnoreControl",
			1 => "RestoreControl",
			2 => "ResetLastButtonPressed",
			3 => "ResetLastButtonReleased",
			_ => null
		};

		if (method == null)
			result.AppendLine($"// Joypad action {actionNum} not implemented");
		else
			result.AppendLine($"{GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType)}->{method}({EvaluateExpression(eventBase, 0)});");

		return result.ToString();
	}

	public override string? ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string? exp = expression.Num switch
		{
			0 => "RawAxis(JoypadExtension::AxisX, ",
			1 => "RawAxis(JoypadExtension::AxisY, ",
			2 => "RawAxis(JoypadExtension::AxisZ, ",
			3 => "RawAxis(JoypadExtension::AxisR, ",
			4 => "RawAxis(JoypadExtension::AxisU, ",
			5 => "RawAxis(JoypadExtension::AxisV, ",
			6 => "PointOfViewDegrees(",
			>= 7 and <= 12 => "MinAxis(", // X, Y, Z, R, U, V
			>= 13 and <= 18 => "MaxAxis(", // X, Y, Z, R, U, V
			19 => "AxesCount(",
			20 => "ButtonsCount(",
			21 => "Direction(",
			22 => "LastButtonPressed(",
			23 => "LastButtonReleased(",
			24 => "JoypadCount()",
			_ => null
		};

		if (exp == null)
			return null;

		return $"{GetExtensionInstance(expression.ObjectInfo, expression.ObjectType)}->{exp}";
	}
}
