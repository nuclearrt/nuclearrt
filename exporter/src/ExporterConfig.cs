using Newtonsoft.Json;

public class ExporterConfig
{
	static readonly string ConfigPath = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "NuclearRT", "config.json");

	public bool LaunchAfterBuild { get; set; } = true;

	public static ExporterConfig Load()
	{
		try
		{
			if (File.Exists(ConfigPath))
				return JsonConvert.DeserializeObject<ExporterConfig>(File.ReadAllText(ConfigPath)) ?? new();
		}
		catch (Exception e) when (e is IOException || e is UnauthorizedAccessException || e is JsonException) { }

		return new();
	}

	public void Save()
	{
		try
		{
			Directory.CreateDirectory(Path.GetDirectoryName(ConfigPath)!);
			File.WriteAllText(ConfigPath, JsonConvert.SerializeObject(this, Formatting.Indented));
		}
		catch (Exception e) when (e is IOException || e is UnauthorizedAccessException) { }
	}
}
