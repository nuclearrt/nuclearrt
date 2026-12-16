using CTFAK.Memory;
using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class AdvCommentExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "FAOC";
	public override string ExtensionName => "AdvComment";
	public override string CppClassName => "AdvCommentExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		// No props
		return string.Empty;
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();

		switch (conditionNum)
		{
			case 0:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndComment()"));
				break;
			case 1:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndCommentObject()"));
				break;
			case 2:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextRegComment()"));
				break;
			case 3:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextRegNote()"));
				break;
			case 4:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextRegReminder()"));
				break;
			case 5:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextRegImportant()"));
				break;
			case 6:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextRegAAE()"));
				break;
			case 7:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextCapComment()"));
				break;
			case 8:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextCapNote()"));
				break;
			case 9:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextCapReminder()"));
				break;
			case 10:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "CndTextCapImportant()"));
				break;
			default:
				result.AppendLine($"// Advanced Comment object condition {conditionNum} not implemented");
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
			case 0:
				result.Append(ForEachInstance(eventBase, "ActComment()"));
				break;
			case 1:
				result.Append(ForEachInstance(eventBase, "ActTextRegComment()"));
				break;
			case 2:
				result.Append(ForEachInstance(eventBase, "ActTextRegNote()"));
				break;
			case 3:
				result.Append(ForEachInstance(eventBase, "ActTextRegReminder()"));
				break;
			case 4:
				result.Append(ForEachInstance(eventBase, "ActTextRegImportant()"));
				break;
			case 5:
				result.Append(ForEachInstance(eventBase, "ActTextRegAAA()"));
				break;
			case 6:
				result.Append(ForEachInstance(eventBase, "ActTextRegAAB()"));
				break;
			case 7:
				result.Append(ForEachInstance(eventBase, "ActTextCapComment()"));
				break;
			case 8:
				result.Append(ForEachInstance(eventBase, "ActTextCapNote()"));
				break;
			case 9:
				result.Append(ForEachInstance(eventBase, "ActTextCapReminder()"));
				break;
			case 10:
				result.Append(ForEachInstance(eventBase, "ActTextCapImportant()"));
				break;
			default:
				result.AppendLine($"// Advanced Comment object action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}
}
