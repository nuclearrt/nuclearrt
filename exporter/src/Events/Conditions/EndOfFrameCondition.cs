using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class EndOfFrameCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-3];
	public override int Num { get; set; } = -2;
	public override bool IsTrueEvent => true;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		return $"if (!Application::Instance().IsFrameEnding()) goto {nextLabel};";
	}
}
