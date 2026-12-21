using System.Drawing.Text;
using System.Text;
using CTFAK.CCN.Chunks.Banks;
using CTFAK.Utils;

public class FontBankExporter : BaseExporter
{
	public static List<string> bundledFontFiles = [];
	public static List<string> fallbackFontFiles = [];

	public FontBankExporter(Exporter exporter) : base(exporter) { }

	public override void Export()
	{
		var fontBankPath = Path.Combine(RuntimeBasePath.FullName, "source", "FontBank.template.cpp");
		var fontBank = File.ReadAllText(fontBankPath);

		var fontBankData = new StringBuilder();
		if (GameData.Fonts.Items.Count != 0) { fontBankData.AppendLine($"Fonts.reserve({GameData.Fonts.Items.Count});"); }

		var bundledFonts = FindBundledFonts(GameData.Fonts.Items.Select(font => GetFaceName(font)), Config.BundledFonts ?? []);
		bundledFontFiles = bundledFonts.Values.Distinct().ToList();
		fallbackFontFiles = GameData.Fonts.Items.Where(font => !bundledFonts.ContainsKey(GetFaceName(font))).Select(font => GetFallbackFontFileName(font.Value.PitchAndFamily)).Distinct().ToList();

		foreach (var font in GameData.Fonts.Items)
		{
			string fontFileName = Path.GetFileName(bundledFonts.GetValueOrDefault(GetFaceName(font), ""));
			fontBankData.Append($"Fonts[{font.Handle}] = new FontInfo({font.Handle}, \"{SanitizeString(GetFaceName(font))}\", \"{SanitizeString(fontFileName)}\", \"{GetFallbackFontFileName(font.Value.PitchAndFamily)}\", {font.Value.Width}, {font.Value.Height}, {font.Value.Escapement}, {font.Value.Orientation}, {font.Value.Weight}, {(font.Value.Italic == 1 ? true : false).ToString().ToLower()}, {(font.Value.Underline == 1 ? true : false).ToString().ToLower()}, {(font.Value.StrikeOut == 1 ? true : false).ToString().ToLower()});\n");
		}

		fontBank = fontBank.Replace("{{ FONTS }}", fontBankData.ToString());

		SaveFile(Path.Combine(OutputPath.FullName, "source", "FontBank.cpp"), fontBank.ToString());
		File.Delete(Path.Combine(OutputPath.FullName, "source", "FontBank.template.cpp"));
	}

	static string GetFaceName(FontItem font) => font.Value.FaceName.Replace("\0", string.Empty);

	public static Dictionary<string, string> FindBundledFonts(IEnumerable<string> faceNames, List<string> allowedFonts)
	{
		var result = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
		Dictionary<string, string>? installedFonts = null;

		foreach (string faceName in faceNames.Distinct(StringComparer.OrdinalIgnoreCase))
		{
			if (!allowedFonts.Contains(faceName, StringComparer.OrdinalIgnoreCase))
			{
				Logger.Log($"Font \"{faceName}\" is not bundled, a different font may be displayed here instead.", LogLevel.Warning);
				continue;
			}

			installedFonts ??= GetInstalledFonts();
			if (installedFonts.TryGetValue(faceName, out string? fontFile))
				result.Add(faceName, fontFile);
			else
				Logger.Log($"Font file not found for bundled font \"{faceName}\"", LogLevel.Warning);
		}

		return result;
	}

	static Dictionary<string, string> GetInstalledFonts()
	{
		var fonts = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
		var fontsFolders = new DirectoryInfo[] {
			new(Environment.GetFolderPath(Environment.SpecialFolder.Fonts)),
			new(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Microsoft", "Windows", "Fonts"))
		};
		foreach (var fontsFolder in fontsFolders)
		{
			if (!fontsFolder.Exists) continue;
			foreach (var fontFile in fontsFolder.GetFiles())
			{
				using PrivateFontCollection fontCollection = new PrivateFontCollection();
				fontCollection.AddFontFile(fontFile.FullName);
				foreach (var font in fontCollection.Families)
				{
					fonts.TryAdd(font.Name, fontFile.FullName);
				}
			}
		}
		return fonts;
	}

	public static string GetFallbackFontFileName(byte pitchAndFamily)
	{
		if ((pitchAndFamily & 0x03) == 1 || (pitchAndFamily & 0xF0) == 0x30) return "LiberationMono-Regular.ttf"; // FixedPitch, FamilyModern
		if ((pitchAndFamily & 0xF0) == 0x10) return "LiberationSerif-Regular.ttf"; // FamilyRoman
		return "LiberationSans-Regular.ttf";
	}
}
