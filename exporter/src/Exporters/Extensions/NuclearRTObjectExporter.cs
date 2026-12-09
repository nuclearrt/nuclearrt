using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;

public class NuclearRTObjectExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "NRT!";
	public override string ExtensionName => "NuclearRT";
	public override string CppClassName => "NuclearRTObjectExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		return string.Empty;
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);
		string? method = conditionNum switch
		{
			0 => "IsRunningOnNuclearRT",
			1 => "IsDebugBuild",
			2 => "IsRunningOnWindows",
			3 => "IsRunningOnMac",
			4 => "IsRunningOnLinux",
			5 => "IsRunningOnWeb",
			6 => "IsRunningOnAndroid",
			7 => "IsRunningOniOS",
			8 => "IsRunningOnSwitch",
			_ => null
		};

		StringBuilder result = new();
		if (method == null)
		{
			result.AppendLine($"// NuclearRT object condition {conditionNum} not implemented");
			result.AppendLine($"goto {nextLabel};");
		}
		else
		{
			result.AppendLine($"{ifStatement} {instance}->{method}()) goto {nextLabel};");
		}
		return result.ToString();
	}

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);
		StringBuilder result = new();

		switch (actionNum)
		{
			case 0: // Write to Visual Studio output window
			case 1: // Trigger a breakpoint
				break;
			default:
				result.AppendLine($"// NuclearRT object action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	public override string ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string instance = GetExtensionInstance(expression.ObjectInfo, expression.ObjectType);

		return expression.Num switch
		{
			_ => $"{instance}->NotAvailable(",
		};
	}
}
