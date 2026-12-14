using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

public class TimerComparisonEveryCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-4];
	public override int Num { get; set; } = -8;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		string timer;
		if (eventBase.Items[0].Loader is Time time)
			timer = time.Timer.ToString();
		else if (eventBase.Items[0].Loader is Every every)
			timer = every.Delay.ToString();
		else
			timer = $"({ConvertExpression(eventBase, 0)}).GetIntValue()";

		return $"{ifStatement} (GameTimer.CheckEvent({parameters["eventIndex"]}, {timer}, TimerEventType::Every))) goto {nextLabel};";
	}
}

public class TimerComparisonEveryCondition2 : TimerComparisonEveryCondition
{
	public override int Num { get; set; } = -4;
}

public class TimerComparisonEqualToCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-4];
	public override int Num { get; set; } = -7;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		string timer;
		if (eventBase.Items[0].Loader is Time time)
			timer = time.Timer.ToString();
		else
			timer = $"({ConvertExpression(eventBase, 0)}).GetIntValue()";

		return $"{ifStatement} (GameTimer.CheckEvent({parameters["eventIndex"]}, {timer}, TimerEventType::Equals))) goto {nextLabel};";
	}
}

public class TimerComparisonEqualToCondition2 : TimerComparisonEqualToCondition
{
	public override int Num { get; set; } = -3;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		string timer;
		if (eventBase.Items[0].Loader is Time time)
			timer = time.Timer.ToString();
		else
			timer = $"({ConvertExpression(eventBase, 0)}).GetIntValue()";

		return $"{ifStatement} (GameTimer.CheckEvent({parameters["eventIndex"]}, {timer}, TimerEventType::Equals))) goto {nextLabel};";
	}
}

public class TimerComparisonLessThanCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-4];
	public override int Num { get; set; } = -2;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		string timer;
		if (eventBase.Items[0].Loader is Time time)
			timer = time.Timer.ToString();
		else
			timer = $"({ConvertExpression(eventBase, 0)}).GetIntValue()";

		return $"{ifStatement} (GameTimer.CheckEvent({parameters["eventIndex"]}, {timer}, TimerEventType::LessThan))) goto {nextLabel};";
	}
}

public class TimerComparisonGreaterThanCondition : ConditionBase
{
	public override int[] ObjectType { get; set; } = [-4];
	public override int Num { get; set; } = -1;

	public override string Build(EventBase eventBase, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (")
	{
		string timer;
		if (eventBase.Items[0].Loader is Time time)
			timer = time.Timer.ToString();
		else
			timer = $"({ConvertExpression(eventBase, 0)}).GetIntValue()";

		return $"{ifStatement} (GameTimer.CheckEvent({parameters["eventIndex"]}, {timer}, TimerEventType::GreaterThan))) goto {nextLabel};";
	}
}
