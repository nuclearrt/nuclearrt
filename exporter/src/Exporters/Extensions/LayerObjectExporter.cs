using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class LayerObjectExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "RYAL";
	public override string ExtensionName => "Layer";
	public override string CppClassName => "LayerObjectExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		return CreateExtension("");
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (conditionNum)
		{
			case 11:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"IsLayerVisible(({EvaluateExpression(eventBase, 0)}).GetIntValue()-1)"));
				break;
			case 12:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"IsLayerVisible(({EvaluateExpression(eventBase, 0)}).GetStringValue())"));
				break;
			default:
				result.AppendLine($"// Layer Object condition {conditionNum} not implemented");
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
			case 12:
				result.Append(ForEachInstance(eventBase, "XSort(false)"));
				break;
			case 13:
				result.Append(ForEachInstance(eventBase, "YSort(false)"));
				break;
			case 14:
				result.Append(ForEachInstance(eventBase, "XSort()"));
				break;
			case 15:
				result.Append(ForEachInstance(eventBase, "YSort()"));
				break;
			case 26:
				{
					int altIndex = ((AlterableValue)eventBase.Items[0].Loader).Value;
					string defaultValue = ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase);
					result.Append(ForEachInstance(eventBase, $"AltValueSort(false, {altIndex}, {defaultValue})"));
				}
				break;
			case 27:
				{
					int altIndex = ((AlterableValue)eventBase.Items[0].Loader).Value;
					string defaultValue = ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase);
					result.Append(ForEachInstance(eventBase, $"AltValueSort(true, {altIndex}, {defaultValue})"));
				}
				break;
			case 31:
				result.Append(ForEachInstance(eventBase, $"ShowLayer(({EvaluateExpression(eventBase, 0)}).GetIntValue()-1)"));
				break;
			case 32:
				result.Append(ForEachInstance(eventBase, $"HideLayer(({EvaluateExpression(eventBase, 0)}).GetIntValue()-1)"));
				break;
			case 36:
				result.Append(ForEachInstance(eventBase, $"ShowLayer(({EvaluateExpression(eventBase, 0)}).GetStringValue())"));
				break;
			case 37:
				result.Append(ForEachInstance(eventBase, $"HideLayer(({EvaluateExpression(eventBase, 0)}).GetStringValue())"));
				break;
			default:
				result.AppendLine($"// Layer Object action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	public override string? ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string result;

		switch (expression.Num)
		{
			case 23:
				result = $"{GetExtensionInstance(expression, eventBase)}->GetLayerEffectParameter(";
				break;
			default:
				return null;
		}

		return result;
	}
}
