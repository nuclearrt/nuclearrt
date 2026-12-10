using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class RestartFrameAction : ActionBase
{
	public override int[] ObjectType { get; set; } = [-3];
	public override int Num { get; set; } = 6;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		return $"Application::Instance().QueueStateChange(GameState::RestartFrame);";
	}
}
