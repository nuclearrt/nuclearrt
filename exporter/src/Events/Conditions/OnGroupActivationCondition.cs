using System.Text;
using CTFAK.CCN.Chunks.Frame;

public class OnGroupActivationCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-1];
	public override int Num { get; set; } = -23;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		StringBuilder result = new();

		var groupIds = (List<int>)parameters["groupIds"];
		string flag = $"{parameters["eventBaseName"]}_group_activation";

		string count = groupIds.Count == 0 ? "0" : string.Join(" + ", groupIds.Select(id => $"GetGroupActivationCount({id})"));
		bool negated = (eventBase.OtherFlags & 1) != 0;

		result.AppendLine($"if ({flag} != {count}) {{");
		result.AppendLine($"    {flag} = {count};");
		if (negated) result.AppendLine($"    goto {nextLabel};");
		result.AppendLine("}");
		if (!negated) result.AppendLine($"else goto {nextLabel};");

		return result.ToString();
	}
}
