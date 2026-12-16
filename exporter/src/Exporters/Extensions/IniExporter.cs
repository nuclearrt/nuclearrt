using CTFAK.Memory;
using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class IniExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "0INI";
	public override string ExtensionName => "kcini";
	public override string CppClassName => "IniExtension";
	public override string[] Libraries => ["mINI"];

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new ByteReader(extensionData);

		short flags = reader.ReadInt16();
		string name = reader.ReadWideString();
		if (string.IsNullOrWhiteSpace(name))
		{
			name = "default.ini";
		}

		return CreateExtension($"{flags}, \"{name}\"");
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (conditionNum)
		{
			default:
				result.AppendLine($"// Ini condition {conditionNum} not implemented");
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
			case 0: // Set Current Group
				result.Append(ForEachInstance(eventBase, $"SetCurrentGroup({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 1: // Set Current Item
				result.Append(ForEachInstance(eventBase, $"SetCurrentItem({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 2: // Set Value
				result.Append(ForEachInstance(eventBase, $"SetValue({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 3: // Save Position
				ParamObject paramObject = (ParamObject)eventBase.Items[0].Loader;
				string objectSelector = ExpressionConverter.GetSelector(paramObject.ObjectInfo, paramObject.ObjectType);
				result.Append(ForEachInstance(eventBase, $"SavePosition(*{objectSelector}.begin())"));
				break;
			case 4: // Load Position
				ParamObject paramObject2 = (ParamObject)eventBase.Items[0].Loader;
				string objectSelector2 = ExpressionConverter.GetSelector(paramObject2.ObjectInfo, paramObject2.ObjectType);
				result.Append(ForEachInstance(eventBase, $"LoadPosition(*{objectSelector2}.begin())"));
				break;
			case 6: // Set File Name
				result.Append(ForEachInstance(eventBase, $"SetFileName({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 7: // Set Value (Item)
				result.Append(ForEachInstance(eventBase, $"SetValue({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 8: // Set Value (Group - Item)
				result.Append(ForEachInstance(eventBase, $"SetValue({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)})"));
				break;
			case 5: // Set String
				result.Append(ForEachInstance(eventBase, $"SetString({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 9: // Set String (Item)
				result.Append(ForEachInstance(eventBase, $"SetString({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 10: // Set String (Group - Item)
				result.Append(ForEachInstance(eventBase, $"SetString({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)})"));
				break;
			case 11: // Delete Item
				result.Append(ForEachInstance(eventBase, $"DeleteItem({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 12: // Delete Item (Group - Item)
				result.Append(ForEachInstance(eventBase, $"DeleteItem({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 13: // Delete Group
				result.Append(ForEachInstance(eventBase, $"DeleteGroup({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			default:
				result.AppendLine($"// Ini action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	public override string? ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string result;

		switch (expression.Num)
		{
			case 0: // Get Value
			case 2: // Get Value (Item)
			case 3: // Get Value (Group - Item)
				result = $"{GetExtensionInstance(expression, eventBase)}->GetValue(";
				break;
			case 1: // Get String
			case 4: // Get String (Item)
			case 5: // Get String (Group - Item)
				result = $"{GetExtensionInstance(expression, eventBase)}->GetString(";
				break;
			default:
				return null;
		}

		return result;
	}
}
