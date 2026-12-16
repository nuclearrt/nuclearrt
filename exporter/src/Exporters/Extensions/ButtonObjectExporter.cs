using CTFAK.Memory;
using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.Utils;

public class ButtonObjectExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "0ntB";
	public override string ExtensionName => "kcbutton";
	public override string CppClassName => "ButtonObjectExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new ByteReader(extensionData);

		short Width = reader.ReadInt16();
		short Height = reader.ReadInt16();

		short Type = reader.ReadInt16();
		reader.ReadInt16();
		short Flags = reader.ReadInt16();

		return CreateExtension($"{Width}, {Height}, {Type}, {Flags}");
	}

	public override bool IsTrueEvent(int conditionNum)
	{
		return conditionNum == 2; // Button is clicked
	}

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new StringBuilder();

		switch (conditionNum)
		{
			case 2: // "Button is clicked" condition
				result.Append(FilterInstances(eventBase, ifStatement, nextLabel, "IsClicked()"));
				break;

			default:
				result.AppendLine($"// Button condition {conditionNum} not implemented");
				result.AppendLine($"goto {nextLabel};");
				break;
		}

		return result.ToString();
	}

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new StringBuilder();

		switch (actionNum)
		{
			case 1: // Show button
				result.Append(ForEachInstance(eventBase, "SetShown(true)"));
				break;
			case 2: // Hide button
				result.Append(ForEachInstance(eventBase, "SetShown(false)"));
				break;
			case 3: // Enable button
				result.Append(ForEachInstance(eventBase, "SetEnabled(true)"));
				break;
			case 4: // Disable button
				result.Append(ForEachInstance(eventBase, "SetEnabled(false)"));
				break;
			default:
				result.AppendLine($"// Button action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}
}
