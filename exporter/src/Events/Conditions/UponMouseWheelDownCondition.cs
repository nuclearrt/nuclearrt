using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class UponMouseWheelDownCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-6];
	public override int Num { get; set; } = -12;
	public override bool IsTrueEvent => true;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		return $"{ifStatement} (Application::Instance().GetInput()->GetMouseWheelMove() < 0)) goto {nextLabel};";
	}
}
