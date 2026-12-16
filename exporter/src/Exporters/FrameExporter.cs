using System.Text;
using CTFAK.CCN.Chunks.Objects;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.Utils;
using CTFAK.MMFParser.EXE.Loaders;
using System.Globalization;
using System.Drawing;

public class FrameExporter : BaseExporter
{
	private readonly ExpressionConverter _expressionConverter;
	private readonly EventProcessor _eventProcessor;

	public FrameExporter(Exporter exporter) : base(exporter)
	{
		_expressionConverter = new ExpressionConverter(exporter);
		_eventProcessor = new EventProcessor(exporter);
	}

	public override void Export()
	{
		var frameHeaderTemplate = File.ReadAllText(Path.Combine(RuntimeBasePath.FullName, "include", "Frame.template.h"));
		var frameCppTemplate = File.ReadAllText(Path.Combine(RuntimeBasePath.FullName, "source", "Frame.template.cpp"));
		var frameFactoryCppTemplate = File.ReadAllText(Path.Combine(RuntimeBasePath.FullName, "source", "FrameFactory.template.cpp"));

		string frameIncludes = "";
		string frameCases = "";
		var currentFrames = new HashSet<string>();

		for (int i = 0; i < GameData.Frames.Count; i++)
		{
			if (GameData.Frames[i].flags.GetFlag("DontInclude")) continue;

			Logger.Log($"Exporting frame {GameData.Frames[i].name} ({i + 1}/{GameData.Frames.Count})...");
			_exporter.CurrentFrame = i;

			var frameCpp = ProcessFrameTemplate(frameCppTemplate, i);
			var frameHeader = ProcessFrameHeader(frameHeaderTemplate, i);

			// write frame files
			currentFrames.Add($"GeneratedFrame{i}");
			SaveFile(Path.Combine(OutputPath.FullName, "include", $"GeneratedFrame{i}.h"), frameHeader);
			SaveFile(Path.Combine(OutputPath.FullName, "source", $"GeneratedFrame{i}.cpp"), frameCpp);

			// add to factory
			frameIncludes += $"#include \"GeneratedFrame{i}.h\"\n";
			frameCases += $"        case {i}:\n            return std::make_unique<GeneratedFrame{i}>();\n";
		}

		// delete left over frames
		foreach (var folder in new[] { "include", "source" })
		{
			foreach (var file in Directory.GetFiles(Path.Combine(OutputPath.FullName, folder), "GeneratedFrame*"))
			{
				if (!currentFrames.Contains(Path.GetFileNameWithoutExtension(file))) File.Delete(file);
			}
		}

		// write factory implementation
		string frameFactoryCpp = frameFactoryCppTemplate.Replace("{{ FRAME_INCLUDES }}", frameIncludes);
		frameFactoryCpp = frameFactoryCpp.Replace("{{ FRAME_CASES }}", frameCases);
		frameFactoryCpp = frameFactoryCpp.Replace("{{ FRAME_COUNT }}", GameData.Frames.Count.ToString());

		SaveFile(Path.Combine(OutputPath.FullName, "source", "FrameFactory.cpp"), frameFactoryCpp);

		// delete the template files
		File.Delete(Path.Combine(OutputPath.FullName, "include", "Frame.template.h"));
		File.Delete(Path.Combine(OutputPath.FullName, "source", "Frame.template.cpp"));
		File.Delete(Path.Combine(OutputPath.FullName, "source", "FrameFactory.template.cpp"));
	}

	private string ProcessFrameTemplate(string frameCpp, int frameIndex)
	{
		var frame = GameData.Frames[frameIndex];

		frameCpp = frameCpp.Replace("{{ FRAME_INDEX }}", frameIndex.ToString());
		frameCpp = frameCpp.Replace("{{ FRAME_NAME }}", SanitizeString(frame.name));
		frameCpp = frameCpp.Replace("{{ FRAME_WIDTH }}", frame.width.ToString());
		frameCpp = frameCpp.Replace("{{ FRAME_HEIGHT }}", frame.height.ToString());
		frameCpp = frameCpp.Replace("{{ FRAME_FLAGS }}", $"0x{frame.flags.flag:X8}");
		frameCpp = frameCpp.Replace("{{ FRAME_BACKGROUND_COLOR }}", ColorToRGB(frame.background).ToString());

		frameCpp = frameCpp.Replace("{{ FRAME_TRANSITIONS }}", BuildTransitions(frame));
		frameCpp = frameCpp.Replace("{{ LAYER_INIT }}", BuildLayers(frame));
		frameCpp = frameCpp.Replace("{{ OBJECT_INSTANCES }}", BuildObjectInstances(frame));
		frameCpp = frameCpp.Replace("{{ OBJECT_SELECTORS_INIT }}", BuildObjectSelectorsInit(frame));
		frameCpp = frameCpp.Replace("{{ GROUP_ACTIVE }}", BuildGroupActive(frameIndex));
		frameCpp = frameCpp.Replace("{{ SOUNDS_USED }}", BuildSoundsUsed(frame));

		_eventProcessor.PreProcessFrame(frameIndex);

		frameCpp = frameCpp.Replace("{{ EVENT_TIMER_UPDATE_LOOP }}", _eventProcessor.BuildEventUpdateLoop(frameIndex, EventProcessor.EventLoopType.Timer));
		frameCpp = frameCpp.Replace("{{ EVENT_NORMAL_UPDATE_LOOP }}", _eventProcessor.BuildEventUpdateLoop(frameIndex, EventProcessor.EventLoopType.Normal));
		frameCpp = frameCpp.Replace("{{ EVENT_FUNCTIONS }}", _eventProcessor.BuildEventFunctions(frameIndex));

		return frameCpp;
	}

	private string ProcessFrameHeader(string frameHeader, int frameIndex)
	{
		var frame = GameData.Frames[frameIndex];

		frameHeader = frameHeader.Replace("{{ FRAME_INDEX }}", frameIndex.ToString());
		frameHeader = frameHeader.Replace("{{ OBJECT_SELECTORS }}", BuildObjectSelectors(frame));
		frameHeader = frameHeader.Replace("{{ EVENT_INCLUDES }}", _eventProcessor.BuildEventIncludes(frameIndex));
		frameHeader = frameHeader.Replace("{{ LOOP_INCLUDES }}", _eventProcessor.BuildLoopIncludes(frameIndex));
		frameHeader = frameHeader.Replace("{{ TIMER_EVENT_INCLUDES }}", _eventProcessor.BuildTimerEventIncludes(frameIndex));
		frameHeader = frameHeader.Replace("{{ TRUE_EVENT_INCLUDES }}", _eventProcessor.BuildTrueEventInclude(frameIndex));
		frameHeader = frameHeader.Replace("{{ RUN_ONCE_CONDITION }}", _eventProcessor.BuildRunOnceCondition(frameIndex));
		frameHeader = frameHeader.Replace("{{ ONLY_ONE_ACTION_WHEN_LOOP_CONDITION }}", _eventProcessor.BuildOneActionLoop(frameIndex));

		return frameHeader;
	}

	private string BuildTransitions(Frame frame)
	{
		var sb = new StringBuilder();
		if (frame.fadeIn != null) sb.AppendLine($"FadeIn = {BuildTransitionData(frame.fadeIn)};");
		if (frame.fadeOut != null) sb.AppendLine($"FadeOut = {BuildTransitionData(frame.fadeOut)};");
		return sb.ToString();
	}

	private string BuildTransitionData(Transition transition)
	{
		string parameters = string.Join(", ", (transition.ParameterData ?? Array.Empty<byte>()).Select(b => $"0x{b:X2}"));
		return $"std::make_shared<TransitionData>(\"{SanitizeString(transition.Name ?? "")}\", {transition.Duration}, {transition.Flags}, {ColorToRGB(transition.Color)}, std::vector<unsigned char>{{ {parameters} }})";
	}

	private string BuildSoundsUsed(Frame frame)
	{
		var preloadHandles = GameData.Sounds.Items.Where(s => ((s.Flags & 0x10) == 0)).Select(s => (int)s.Handle - 1).ToHashSet(); // events and the runtime SoundBank key sounds by Handle - 1
		var used = new SortedSet<int>();
		foreach (var evt in frame.events.Items)
		{
			foreach (var evtBase in evt.Conditions.Cast<EventBase>().Concat(evt.Actions))
			{
				foreach (var param in evtBase.Items)
				{
					if (param.Loader is Sample sample && preloadHandles.Contains(sample.Handle)) used.Add(sample.Handle);
				}
			}
		}
		return string.Join(", ", used);
	}

	private string BuildLayers(CTFAK.CCN.Chunks.Frame.Frame frame)
	{
		var layers = new StringBuilder();
		layers.AppendLine($"Layers.reserve({frame.layers.Items.Count});");
		for (int i = 0; i < frame.layers.Items.Count; i++)
		{
			var layer = frame.layers.Items[i];
			string layerName = $"layer_{i}";
			layers.AppendLine($"Layer {layerName} = Layer(\"{SanitizeString(layer.Name)}\", {layer.XCoeff.ToString(CultureInfo.InvariantCulture)}, {layer.YCoeff.ToString(CultureInfo.InvariantCulture)}, {(!layer.Flags.GetFlag("ToHide")).ToString().ToLower()});");

			if (ColorUtils.ColorToRGB(layer.RGBCoeff) != "0xFFFFFFFF") layers.AppendLine($"{layerName}.RGBCoefficient = {ColorToRGB(layer.RGBCoeff)};");
			if (layer.RGBCoeff.A != 255) layers.AppendLine($"{layerName}.SetEffectParameter({Math.Clamp(byte.MaxValue - layer.RGBCoeff.A, 0, 255)});");

			if (layer.Flags.GetFlag("SameEffectAsPreviousLayer")) layers.AppendLine($"{layerName}.usePreviousLayerEffect = true;");
			if (layer.Effect != 0 && layer.Effect != 4096) layers.AppendLine($"{layerName}.Effect = {layer.Effect};");

			if (layer.shaderData.hasShader)
			{
				Shader shader = GameData.shaders.ShaderList[layer.shaderData.ShaderHandle];
				layers.AppendLine($"{layerName}.effectInstance = EffectBank::CreateEffect_{SanitizeObjectName(shader.Name)}_{layer.shaderData.ShaderHandle}();");
				for (int j = 0; j < layer.shaderData.parameters.Count; j++)
				{
					var parameter = shader.Parameters[j];
					string value;
					switch (parameter.Type)
					{
						case 0: //int, also used as bool
							value = $"static_cast<int>({BitConverter.ToInt32(layer.shaderData.parameters[j].Value as byte[], 0)})";
							break;
						case 1:
							//read float from bytes
							value = $"static_cast<float>({((float)BitConverter.ToSingle(layer.shaderData.parameters[j].Value as byte[], 0)).ToString(CultureInfo.InvariantCulture)}";
							if (!value.Contains('.')) value += ".0";
							value += "f)";
							break;
						case 2: //color
							value = $"static_cast<int>(0x{BitConverter.ToInt32(layer.shaderData.parameters[j].Value as byte[], 0):X8})";
							break;
						default:
							value = $"static_cast<int>({BitConverter.ToInt32(layer.shaderData.parameters[j].Value as byte[], 0)})";
							break;
					}
					layers.AppendLine($"{layerName}.effectInstance->SetParameter(\"{parameter.Name}\", {value});");
				}
			}

			layers.AppendLine($"Layers.push_back({layerName});");
		}
		return layers.ToString();
	}

	private string BuildObjectInstances(CTFAK.CCN.Chunks.Frame.Frame frame)
	{
		var objectInstances = new StringBuilder();
		var objectsCount = 0;
		foreach (var obj in frame.objects)
		{
			// skip instances not created on start
			if (obj.parentType != 0) continue;
			if (GameData.frameitems[(int)obj.objectInfo].properties is ObjectCommon common && common.Flags.GetFlag("DoNotCreateAtStart")) continue;
			string objectName = SanitizeObjectName(GameData.frameitems[(int)obj.objectInfo].name);
			objectInstances.Append($"CreateInstance(factory.CreateInstance_{objectName}_{obj.objectInfo}(), {obj.x}, {obj.y}, {obj.layer}, {obj.instance}, {obj.objectInfo}, 0, false);\n");
			objectsCount += 1;
		}

		if (objectsCount != 0)
		{
			objectInstances.Insert(0, $"ObjectInstances.reserve({objectsCount});\n");
			objectInstances.AppendLine($"MaxObjectInstanceHandle = {objectsCount};");
		}


		return objectInstances.ToString();
	}

	private string BuildObjectSelectors(CTFAK.CCN.Chunks.Frame.Frame frame)
	{
		var eventObjects = new StringBuilder();
		var uniqueHandles = new List<uint>();

		foreach (var obj in frame.objects)
		{
			if (!uniqueHandles.Contains(obj.objectInfo))
			{
				uniqueHandles.Add(obj.objectInfo);
				string objectName = GameData.frameitems[(int)obj.objectInfo].name;
				int objectType = GameData.frameitems[(int)obj.objectInfo].ObjectType;
				if (objectType == 0 || objectType == 1) continue;
				eventObjects.AppendLine($"ObjectSelector {SanitizeObjectName(objectName)}_{obj.objectInfo}_selector;");
			}
		}

		// qualifiers
		foreach (var qualifier in frame.events.QualifiersList)
		{
			string objectName = Utilities.GetQualifierName(qualifier.Qualifier, qualifier.Type);
			eventObjects.AppendLine($"ObjectSelector {SanitizeObjectName(objectName)}_{qualifier.ObjectInfo}_selector;");
		}

		return eventObjects.ToString();
	}

	private string BuildObjectSelectorsInit(CTFAK.CCN.Chunks.Frame.Frame frame)
	{
		var objectSelectorsInit = new StringBuilder();
		var uniqueHandles = new List<uint>();

		foreach (var obj in frame.objects)
		{
			if (!uniqueHandles.Contains(obj.objectInfo))
			{
				uniqueHandles.Add(obj.objectInfo);
				string objectName = GameData.frameitems[(int)obj.objectInfo].name;
				int objectType = GameData.frameitems[(int)obj.objectInfo].ObjectType;
				if (objectType == 0 || objectType == 1) continue;
				objectSelectorsInit.AppendLine($"{SanitizeObjectName(objectName)}_{obj.objectInfo}_selector.Initialize(ObjectInstances, {obj.objectInfo}, false);");
				objectSelectorsInit.AppendLine($"Selectors.push_back(&{SanitizeObjectName(objectName)}_{obj.objectInfo}_selector);");
			}
		}

		// qualifiers
		foreach (var qualifier in frame.events.QualifiersList)
		{
			string objectName = Utilities.GetQualifierName(qualifier.ObjectInfo & 0x7FFF, qualifier.Type);
			uint qualifierHandle = ((uint)qualifier.ObjectInfo & 0x7FFF) | ((uint)qualifier.Type << 16);
			objectSelectorsInit.AppendLine($"{SanitizeObjectName(objectName)}_{qualifier.ObjectInfo}_selector.Initialize(ObjectInstances, {qualifierHandle}, true);");
			objectSelectorsInit.AppendLine($"Selectors.push_back(&{SanitizeObjectName(objectName)}_{qualifier.ObjectInfo}_selector);");
		}

		return objectSelectorsInit.ToString();
	}

	private string BuildGroupActive(int frameIndex)
	{
		var groupActive = new StringBuilder();
		for (int j = 0; j < GameData.Frames[frameIndex].events.Items.Count; j++)
		{
			var evt = GameData.Frames[frameIndex].events.Items[j];
			if (evt.Conditions[0].ObjectType == -1 && evt.Conditions[0].Num == -10)
			{
				int groupId = (evt.Conditions[0].Items[0].Loader as Group).Id;
				bool isActiveOnStart = !(evt.Conditions[0].Items[0].Loader as Group).Flags.GetFlag("InactiveOnStart");
				groupActive.Append($"SetGroupActive({groupId}, {isActiveOnStart.ToString().ToLower()});\n");
			}
		}
		return groupActive.ToString();
	}
}
