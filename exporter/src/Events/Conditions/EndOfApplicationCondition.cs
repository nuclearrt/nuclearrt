using CTFAK.CCN.Chunks.Frame;

public class EndOfApplicationCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-3];
	public override int Num { get; set; } = -4;
	public override bool IsTrueEvent => true;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		return $"if (!Application::Instance().IsEnding()) goto {nextLabel};";
	}
}
