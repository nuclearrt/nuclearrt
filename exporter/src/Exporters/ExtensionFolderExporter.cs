using System.Text;
using CTFAK.CCN.Chunks.Objects;
using CTFAK.Utils;

public class ExtensionFolderExporter : BaseExporter
{
	public ExtensionFolderExporter(Exporter exporter) : base(exporter) { }

	public override void Export()
	{
		var extensions = GetUsedExtensions();

		//find each folder in runtime/extensions/ and copy them to the root output folder
		var extensionsFolder = Path.Combine(OutputPath.FullName, "extensions");
		foreach (var extension in extensions)
		{
			var extensionFolder = Path.Combine(extensionsFolder, extension.CppClassName);
			if (Directory.Exists(extensionFolder))
			{
				FileUtils.CopyFilesRecursively(extensionFolder, OutputPath.FullName);
			}
		}

		foreach (var library in extensions.SelectMany(e => e.Libraries).Distinct())
		{
			FileUtils.CopyFilesRecursively(Path.Combine(extensionsFolder, "libs", library), OutputPath.FullName);
		}

		Directory.Delete(extensionsFolder, true);
	}

	public List<string> GetAllExtensionClassNames()
	{
		return GetUsedExtensions().Select(e => e.CppClassName).ToList();
	}

	private List<ExtensionExporter> GetUsedExtensions()
	{
		var extensions = new List<ExtensionExporter>();
		foreach (var oi in GameData.frameitems)
		{
			if (oi.Value.properties is ObjectCommon common)
			{
				if (common.ExtensionOffset == 0 || common.ExtensionData == null)
					continue;

				ExtensionExporter extension = ExtensionExporterRegistry.GetExporter(common.Identifier);
				if (extension == null)
					continue;

				extensions.Add(extension);
			}
		}
		extensions = extensions.Distinct().ToList();

		return extensions;
	}
}
