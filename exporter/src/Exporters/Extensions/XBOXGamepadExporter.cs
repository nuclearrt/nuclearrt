using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;

public class XBOXGamepadExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "JXBX";
	public override string ExtensionName => "XBOXGamepad";
	public override string CppClassName => "XBOXGamepadExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		return CreateExtension("");
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (conditionNum)
		{
			case 1: // Gamepad is connected
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"GamepadIsConnected({EvaluateExpression(eventBase, 0)})"));
				break;
			case 2: // Button A pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonAPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 3: // Button B pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonBPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 4: // Button X pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonXPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 5: // Button Y pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonYPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 6: // Button Back pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonBackPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 8: // Button Left Shoulder pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonLeftShoulderPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 9: // Button Left Stick pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonLeftStickPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 10: // Button Right Shoulder pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonRightShoulderPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 11: // Button Right Stick pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonRightStickPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 12: // Button Start pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonStartPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 13: // DPad Up pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"DPadUpPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 14: // DPad Down pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"DPadDownPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 15: // DPad Left pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"DPadLeftPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 16: // DPad Right pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"DPadRightPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			case 17: // Button pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"ButtonPressed({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})"));
				break;
			case 18: // Any button pressed
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"AnyButtonPressed({EvaluateExpression(eventBase, 0)})"));
				break;
			default:
				result.AppendLine($"// XBOX Gamepad condition {conditionNum} not implemented");
				result.AppendLine($"goto {nextLabel};");
				break;
		}

		return result.ToString();
	}

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (actionNum)
		{
			case 0: // Vibrate
				result.Append(ForEachInstance(eventBase, $"Vibrate({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 2)}, {EvaluateExpression(eventBase, 3)})"));
				break;
			default:
				result.AppendLine($"// XBOX Gamepad action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	public override string? ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string result;

		switch (expression.Num)
		{
			case 0: // StickLeftH
				result = $"{GetExtensionInstance(expression, eventBase)}->StickLeftH(";
				break;
			case 1: // StickLeftV
				result = $"{GetExtensionInstance(expression, eventBase)}->StickLeftV(";
				break;
			case 2: // StickRightH
				result = $"{GetExtensionInstance(expression, eventBase)}->StickRightH(";
				break;
			case 3: // StickRightV
				result = $"{GetExtensionInstance(expression, eventBase)}->StickRightV(";
				break;
			case 4: // TriggerLeft
				result = $"{GetExtensionInstance(expression, eventBase)}->TriggerLeft(";
				break;
			case 5: // TriggerRight
				result = $"{GetExtensionInstance(expression, eventBase)}->TriggerRight(";
				break;
			case 6: // Button A
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(0,";
				break;
			case 7: // Button B
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(1,";
				break;
			case 8: // Button X
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(2,";
				break;
			case 9: // Button Y
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(3,";
				break;
			case 10: // Button Back
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(6,";
				break;
			case 12: // Left shoulder
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(4,";
				break;
			case 13: // Left stick
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(8,";
				break;
			case 14: // Right shoulder
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(5,";
				break;
			case 15: // Right stick
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(9,";
				break;
			case 16: // Button Start
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(7,";
				break;
			case 17: // DPad Up
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(10,";
				break;
			case 18: // DPad Down
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(11,";
				break;
			case 19: // DPad Left
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(12,";
				break;
			case 20: // DPad Right
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedSpecificExpression(13,";
				break;
			case 21: // Button pressed
				result = $"{GetExtensionInstance(expression, eventBase)}->ButtonPressedExpression(";
				break;
			case 22: // Find pressed button
				result = $"{GetExtensionInstance(expression, eventBase)}->FindPressedButton(";
				break;
			default:
				return null;
		}

		return result;
	}
}
