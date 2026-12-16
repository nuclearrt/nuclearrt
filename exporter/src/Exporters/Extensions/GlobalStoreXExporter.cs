using System.Diagnostics.Contracts;
using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.Memory;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;
using CTFAK.Utils;

public class GlobalStoreXExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "RTSD";
	public override string ExtensionName => "gstorex";
	public override string CppClassName => "GlobalStoreXExtension";
	public override string[] Libraries => ["BinaryTools", "mINI"];

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new ByteReader(extensionData);
		reader.Skip(8); // 8 bytes unknown

		uint IntegerCount = reader.ReadUInt32();
		uint StringCount = reader.ReadUInt32();
		uint BoolCount = reader.ReadUInt32();
		uint ShortCount = reader.ReadUInt32();

		int flags = 0;
		if (!reader.ReadBoolean()) flags |= 0x01; // integer
		if (!reader.ReadBoolean()) flags |= 0x02; // string
		if (!reader.ReadBoolean()) flags |= 0x04; // bool
		if (!reader.ReadBoolean()) flags |= 0x08; // short

		return CreateExtension($"{IntegerCount}, {StringCount}, {BoolCount}, {ShortCount}, {flags}");
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (conditionNum)
		{
			case 1: // Compare Integer
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"GetInteger({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}) {ExpressionConverter.GetComparisonSymbol(((ExpressionParameter)eventBase.Items[1].Loader).Comparsion)} {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}"));
				break;
			case 2: // Compare Bool
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"GetBool({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}) {ExpressionConverter.GetComparisonSymbol(((ExpressionParameter)eventBase.Items[1].Loader).Comparsion)} {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}"));
				break;
			case 3: // Compare Short
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, $"GetShort({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}) {ExpressionConverter.GetComparisonSymbol(((ExpressionParameter)eventBase.Items[1].Loader).Comparsion)} {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}"));
				break;
			default:
				result.AppendLine($"// Global Store X condition {conditionNum} not implemented");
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
			case 0: // Set Integer
				result.Append(ForEachInstance(eventBase, $"SetInteger({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 1: // Set Bool
				result.Append(ForEachInstance(eventBase, $"SetBool({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 2: // Set String
				result.Append(ForEachInstance(eventBase, $"SetString({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 3: // Add Integer
				result.Append(ForEachInstance(eventBase, $"AddInteger({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 4: // Set Bool Range
				result.Append(ForEachInstance(eventBase, $"SetRangeBool({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)})"));
				break;
			case 5: // Add String
				result.Append(ForEachInstance(eventBase, $"AddString({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 6: // Subtract Integer
				result.Append(ForEachInstance(eventBase, $"SubtractInteger({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 7: // Clear Bools
				result.Append(ForEachInstance(eventBase, "ClearBools()"));
				break;
			case 8: // Set Integer Range
				result.Append(ForEachInstance(eventBase, $"SetRangeInteger({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)})"));
				break;
			case 9: // Set String Range
				result.Append(ForEachInstance(eventBase, $"SetRangeString({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)})"));
				break;
			case 10: // Clear Integers
				result.Append(ForEachInstance(eventBase, "ClearIntegers()"));
				break;
			case 11: // Resize Integers
				result.Append(ForEachInstance(eventBase, $"ResizeIntegers({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 12: // Expand Integers
				result.Append(ForEachInstance(eventBase, $"ExpandIntegers({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 13: // Clear Strings
				result.Append(ForEachInstance(eventBase, "ClearStrings()"));
				break;
			case 14: // Resize Strings
				result.Append(ForEachInstance(eventBase, $"ResizeStrings({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 15: // Expand Strings
				result.Append(ForEachInstance(eventBase, $"ExpandStrings({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 16: // Resize Bools
				result.Append(ForEachInstance(eventBase, $"ResizeBools({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 17: // Expand Bools
				result.Append(ForEachInstance(eventBase, $"ExpandBools({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 18: // Save Integer INI
				result.Append(ForEachInstance(eventBase, $"SaveIntegerINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 19: // Save String INI
				result.Append(ForEachInstance(eventBase, $"SaveStringINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 20: // Save Bool INI
				result.Append(ForEachInstance(eventBase, $"SaveBoolINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 21: // Save All INI
				result.Append(ForEachInstance(eventBase, $"SaveAllINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 22: // Load Integer INI
				result.Append(ForEachInstance(eventBase, $"LoadIntegerINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 23: // Load String INI
				result.Append(ForEachInstance(eventBase, $"LoadStringINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 24: // Load Bool INI
				result.Append(ForEachInstance(eventBase, $"LoadBoolINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 25: // Load All INI
				result.Append(ForEachInstance(eventBase, $"LoadAllINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 26: // Save Integer Binary
				result.Append(ForEachInstance(eventBase, $"SaveIntegerBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 27: // Save String Binary
				result.Append(ForEachInstance(eventBase, $"SaveStringBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 28: // Save Bool Binary
				result.Append(ForEachInstance(eventBase, $"SaveBoolBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 29: // Save All Binary
				result.Append(ForEachInstance(eventBase, $"SaveAllBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 30: // Load Integer Binary
				result.Append(ForEachInstance(eventBase, $"LoadIntegerBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 31: // Load String Binary
				result.Append(ForEachInstance(eventBase, $"LoadStringBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 32: // Load Bool Binary
				result.Append(ForEachInstance(eventBase, $"LoadBoolBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 33: // Load All Binary
				result.Append(ForEachInstance(eventBase, $"LoadAllBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 34: // Set Short
				result.Append(ForEachInstance(eventBase, $"SetShort({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 35: // Add Short
				result.Append(ForEachInstance(eventBase, $"AddShort({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 36: // Subtract Short
				result.Append(ForEachInstance(eventBase, $"SubtractShort({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)})"));
				break;
			case 37: // Set Short Range
				result.Append(ForEachInstance(eventBase, $"SetRangeShort({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[1].Loader, eventBase)}, {ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[2].Loader, eventBase)})"));
				break;
			case 38: // Clear Shorts
				result.Append(ForEachInstance(eventBase, "ClearShorts()"));
				break;
			case 39: // Resize Shorts
				result.Append(ForEachInstance(eventBase, $"ResizeShorts({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 40: // Expand Shorts
				result.Append(ForEachInstance(eventBase, $"ExpandShorts({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 41: // Save Short INI
				result.Append(ForEachInstance(eventBase, $"SaveShortINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 42: // Load Short INI
				result.Append(ForEachInstance(eventBase, $"LoadShortINI({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 43: // Save Short Binary
				result.Append(ForEachInstance(eventBase, $"SaveShortBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			case 44: // Load Short Binary
				result.Append(ForEachInstance(eventBase, $"LoadShortBinary({ExpressionConverter.ConvertExpression((ExpressionParameter)eventBase.Items[0].Loader, eventBase)})"));
				break;
			default:
				result.AppendLine($"// Global Store X action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	public override string? ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string result;

		switch (expression.Num)
		{
			case 0: // Get Integer
				result = $"{GetExtensionInstance(expression, eventBase)}->GetInteger(";
				break;
			case 1: // Get Bool
				result = $"{GetExtensionInstance(expression, eventBase)}->GetBool(";
				break;
			case 2: // Get String
				result = $"{GetExtensionInstance(expression, eventBase)}->GetString(";
				break;
			case 3: // Get Integer Array Size
				result = $"{GetExtensionInstance(expression, eventBase)}->GetIntegerArraySize()";
				break;
			case 4: // Get String Array Size
				result = $"{GetExtensionInstance(expression, eventBase)}->GetStringArraySize()";
				break;
			case 5: // Get Integer Base
				result = $"{GetExtensionInstance(expression, eventBase)}->GetIntegerBase()";
				break;
			case 6: // Get String Base
				result = $"{GetExtensionInstance(expression, eventBase)}->GetStringBase()";
				break;
			case 7: // Get Bool Size
				result = $"{GetExtensionInstance(expression, eventBase)}->GetBoolArraySize()";
				break;
			case 8: // Get Bool Base
				result = $"{GetExtensionInstance(expression, eventBase)}->GetBoolBase()";
				break;
			case 9: // Get Short
				result = $"{GetExtensionInstance(expression, eventBase)}->GetShort(";
				break;
			case 10: // Get Short Size
				result = $"{GetExtensionInstance(expression, eventBase)}->GetShortArraySize()";
				break;
			case 11: // Get Short Base
				result = $"{GetExtensionInstance(expression, eventBase)}->GetShortBase()";
				break;
			default:
				return null;
		}

		return result;
	}
}
