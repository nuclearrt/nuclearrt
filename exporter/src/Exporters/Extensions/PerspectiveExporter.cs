using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.Memory;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class PerspectiveExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "tksp";
	public override string ExtensionName => "Perspective";
	public override string CppClassName => "PerspectiveExtention";

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new(extensionData);

		reader.Skip(4);
		short width = reader.ReadInt16();
		short height = reader.ReadInt16();
		byte effect = reader.ReadByte();
		string direction = reader.ReadBoolean().ToString().ToLower();
		reader.Skip(2);
		int zoomValue = reader.ReadInt32();
		int offset = reader.ReadInt32();
		int sineWaveWaves = reader.ReadInt32();
		string perspectiveDir = reader.ReadBoolean().ToString().ToLower();
		string resample = reader.ReadBoolean().ToString().ToLower();

		return CreateExtension($"{width}, {height}, {effect}, {direction}, {zoomValue}, {offset}, {sineWaveWaves}, {perspectiveDir}, {resample}");
	}

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (actionNum)
		{
			case 0: // Set Zoom Value
				result.Append(ForEachInstance(eventBase, $"SetZoomValue({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 1: // Set effect to Panorama
				result.Append(ForEachInstance(eventBase, "SetEffectType(0)"));
				break;
			case 2: // Set effect to Perspective
				result.Append(ForEachInstance(eventBase, "SetEffectType(1)"));
				break;
			case 3: // Set effect to Sine Waves
				result.Append(ForEachInstance(eventBase, "SetEffectType(2)"));
				break;
			case 4: // Set effect to Custom
				result.Append(ForEachInstance(eventBase, "SetEffectType(4)"));
				break;
			case 5: // Set Sine Wave Waves
				result.Append(ForEachInstance(eventBase, $"SetSineWaveWaves({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 6: // Set Offset
				result.Append(ForEachInstance(eventBase, $"SetOffset({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 7: // Set Horizontal
				result.Append(ForEachInstance(eventBase, "SetDirection(false)"));
				break;
			case 8: // Set Vertical
				result.Append(ForEachInstance(eventBase, "SetDirection(true)"));
				break;
			case 9: // Set Perspective Direction
				result.Append(ForEachInstance(eventBase, "SetPerspectiveDirection(false)"));
				break;
			case 10: // Set Perspective Direction
				result.Append(ForEachInstance(eventBase, "SetPerspectiveDirection(true)"));
				break;
			case 11: // Set Custom Value
				result.Append(ForEachInstance(eventBase, $"SetCustomValue({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)})"));
				break;
			case 12: // Set Width
				result.Append(ForEachInstance(eventBase, $"SetWidth({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 13: // Set Height
				result.Append(ForEachInstance(eventBase, $"SetHeight({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 14: // Set Resample On
				result.Append(ForEachInstance(eventBase, "SetResample(true)"));
				break;
			case 15: // Set Resample Off
				result.Append(ForEachInstance(eventBase, "SetResample(false)"));
				break;
			case 16: // Set effect to Sine Offset
				result.Append(ForEachInstance(eventBase, "SetEffectType(3)"));
				break;
			case 17: // Set effect to Custom Offset
				result.Append(ForEachInstance(eventBase, "SetEffectType(5)"));
				break;
			default:
				result.AppendLine($"// Perspective action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	public override string? ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string result;

		switch (expression.Num)
		{
			case 0: // Get Zoom Value
				result = $"{GetExtensionInstance(expression, eventBase)}->GetZoomValue()";
				break;
			case 1: // Get Offset
				result = $"{GetExtensionInstance(expression, eventBase)}->GetOffset()";
				break;
			case 2: // Get Sine Wave Waves
				result = $"{GetExtensionInstance(expression, eventBase)}->GetSineWaveWaves()";
				break;
			case 3: // Get Custom Value
				result = $"{GetExtensionInstance(expression, eventBase)}->GetCustomValue(";
				break;
			case 4: // Get Width
				result = $"{GetExtensionInstance(expression, eventBase)}->GetWidth()";
				break;
			case 5: // Get Height
				result = $"{GetExtensionInstance(expression, eventBase)}->GetHeight()";
				break;
			default:
				return null;
		}

		return result;
	}
}
