using System.Text;
using CTFAK.CCN.Chunks.Frame;

public class PathNodeNameReachedCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [2, 7];
	public override int Num { get; set; } = -35;
	public override bool IsTrueEvent => true;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		StringBuilder result = new();

		result.AppendLine($"for (ObjectIterator it({GetSelector(eventBase.ObjectInfo, eventBase.ObjectType)}); !it.end(); ++it) {{");
		result.AppendLine($"    auto instance = *it;");
		result.AppendLine($"    {ifStatement} (({ExpressionConverter.GetObjectClassName(eventBase.ObjectInfo, eventBase.ObjectType)}*)instance)->movements.GetCurrentMovement()->HasReachedNodeNamed({ConvertExpression(eventBase, 0)})) it.deselect();");
		result.AppendLine("}");

		result.AppendLine($"if ({GetSelector(eventBase.ObjectInfo, eventBase.ObjectType)}.Count() == 0) goto {nextLabel};");

		return result.ToString();
	}
}
