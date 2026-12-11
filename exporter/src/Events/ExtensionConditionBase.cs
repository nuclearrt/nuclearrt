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

			var objectInfoName = ExpressionConverter.GetObject(eventBase.ObjectInfo, eventBase.ObjectType).Item2;

			string logMessage = $"Condition not found for unknown extension object: \"{objectInfoName}\" (OI: {eventBase.ObjectInfo}, Type: {eventBase.ObjectType}, Num: {eventBase.Num})";

			Logger.Log(logMessage, LogLevel.Error);

			result.AppendLine(logMessage);
			result.AppendLine($"goto {nextLabel};");

			return $"// {result}";
		}

		return exporter.ExportCondition(eventBase, Math.Abs(eventBase.Num) - 80, ref nextLabel, ref orIndex, parameters, ifStatement);
	}
}
