using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class GroupActivatedCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-1];
	public override int Num { get; set; } = -12;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		int groupId = ((GroupPointer)eventBase.Items[0].Loader).Id;

		var items = Exporter.Instance.GameData.Frames[(int)parameters["frameIndex"]].events.Items;
		List<int> groupIds = [groupId];
		int groupIndex = items.FindIndex(e => e.Conditions.Count > 0 && new GroupStartCondition().Equals(e.Conditions[0]) && (e.Conditions[0].Items[0].Loader as Group).Id == groupId);
		if (groupIndex >= 0) groupIds.AddRange(EventProcessor.GetEnclosingGroupIds(items, groupIndex));

		string active = string.Join(" && ", groupIds.Select(id => $"IsGroupActive({id})"));
		return $"{ifStatement}({active})) goto {nextLabel};";
	}
}
