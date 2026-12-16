using CTFAK.Memory;
using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class KcRuntimeExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "emTR"; // Or RTme
	public override string ExtensionName => "KcRuntime";
	public override string CppClassName => "KcRuntimeExtension";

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
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeAnaconda()"));
				break;
			case 1:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeAndroid()"));
				break;
			case 2:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeExeStandard()"));
				break;
			case 3:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeExeHwa()"));
				break;
			case 4:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeiOS()"));
				break;
			case 5:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeJava()"));
				break;
			case 6:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeJavaMobile()"));
				break;
			case 7:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeMac()"));
				break;
			case 8:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeSwf()"));
				break;
			case 9:
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsRuntimeXna()"));
				break;
			default:
				result.AppendLine($"// Runtime object condition {conditionNum} not implemented");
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
			default:
				result.AppendLine($"// Runtime object action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	public override string? ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string result;

		switch (expression.Num)
		{
			case 0: // Get Runtime Name
				result = $"{GetExtensionInstance(expression, eventBase)}->GetRuntimeName(";
				break;
			default:
				return null;
		}

		return result;
	}
}
