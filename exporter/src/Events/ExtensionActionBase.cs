using CTFAK.CCN.Chunks.Frame;
using CTFAK.Utils;

public class ExtensionActionBase : ActionBase
{
	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		var exporter = ExtensionExporterRegistry.GetExporterByObjectInfo(eventBase.ObjectInfo, (int)parameters["frameIndex"]);
		if (exporter == null)
		{
			var objectInfoName = ExpressionConverter.GetObject(eventBase.ObjectInfo, eventBase.ObjectType).Item2;

			string logMessage = $"Action not found for unknown extension object: \"{objectInfoName}\" (OI: {eventBase.ObjectInfo}, Type: {eventBase.ObjectType}, Num: {eventBase.Num})";
			Logger.Log(logMessage, LogLevel.Error);
			return $"// {logMessage}";
		}

		return exporter.ExportAction(eventBase, eventBase.Num - 80, ref nextLabel, ref orIndex, parameters);
	}
}
