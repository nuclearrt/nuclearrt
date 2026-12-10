using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.Utils;

public class ExtensionConditionBase : ConditionBase
{
	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		var exporter = ExtensionExporterRegistry.GetExporterByObjectInfo(eventBase.ObjectInfo, (int)parameters["frameIndex"]);
		if (exporter == null)
		{
			StringBuilder result = new();
			result.AppendLine($"//Exporter not found for ObjectInfo {eventBase.ObjectInfo} in condition ({eventBase.ObjectType}, {eventBase.Num})");
			result.AppendLine($"goto {nextLabel};");
			return result.ToString();
		}

		return exporter.ExportCondition(eventBase, Math.Abs(eventBase.Num) - 80, ref nextLabel, ref orIndex, parameters, ifStatement);
	}
}
