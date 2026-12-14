using Avalonia;
using CTFAK.EXE;
using CTFAK.Utils;

namespace NuclearRTExporter
{
	class Program
	{
		public static string[] StartupArgs { get; private set; } = Array.Empty<string>();

		public static void Main(string[] args)
		{
			StartupArgs = args;
			BuildAvaloniaApp().StartWithClassicDesktopLifetime(args);
		}

		public static AppBuilder BuildAvaloniaApp() => AppBuilder.Configure<App>()
			.UsePlatformDetect()
			.LogToTrace();

		public static ExportSettings? ParseArguments()
		{
			try
			{
				// Check if we have enough arguments
				if (StartupArgs.Length < 3)
				{
					return null;
				}

				BuildType buildType = Enum.Parse<BuildType>(StartupArgs[0]);
				string ccnPath = StartupArgs[1];
				string outputPath = StartupArgs[2];

				if (string.IsNullOrEmpty(ccnPath) || string.IsNullOrEmpty(outputPath))
				{
					return null;
				}

				return new ExportSettings
				{
					BuildType = buildType,
					CcnPath = ccnPath,
					OutputPath = outputPath,
				};
			}
			catch (Exception ex)
			{
				Console.WriteLine($"Error parsing arguments: {ex.Message}");
				return null;
			}
		}
	}

	public class ExportSettings
	{
		public BuildType BuildType { get; set; } = BuildType.SourceCode;
		public string CcnPath { get; set; } = string.Empty;
		public string OutputPath { get; set; } = string.Empty;
	}

	public class NuclearRTExporter
	{
		private Action<string>? logAction;

		public string? LaunchPath { get; private set; }

		public NuclearRTExporter(Action<string>? logger = null)
		{
			logAction = logger;
		}

		public bool Run(ExportSettings settings)
		{
			try
			{
				// Validate inputs
				if (string.IsNullOrEmpty(settings.CcnPath))
				{
					Logger.Log("CCN path cannot be empty!", LogLevel.Error);
					return false;
				}

				if (!File.Exists(settings.CcnPath))
				{
					Logger.Log("CCN file does not exist!", LogLevel.Error);
					return false;
				}

				if (string.IsNullOrEmpty(settings.OutputPath))
				{
					Logger.Log("Output path cannot be empty!", LogLevel.Error);
					return false;
				}

				DirectoryInfo outputDir = new DirectoryInfo(settings.OutputPath); // get the directory name because the output path is a file
				outputDir = outputDir.Parent;

				//find the runtime base directory by going up the current directory until we find the runtime directory somewhere in the folder structure
				DirectoryInfo runtimeBaseDir = new DirectoryInfo(Directory.GetCurrentDirectory());
				runtimeBaseDir = runtimeBaseDir.Parent;
				foreach (DirectoryInfo subDir in runtimeBaseDir.GetDirectories())
				{
					if (subDir.Name.Equals("runtime", StringComparison.OrdinalIgnoreCase))
					{
						runtimeBaseDir = subDir;
						break;
					}
				}

				if (!runtimeBaseDir.Name.Equals("runtime", StringComparison.OrdinalIgnoreCase))
				{
					Logger.Log("Runtime base directory not found!", LogLevel.Error);
					return false;
				}

				Logger.Log("Runtime base directory: " + runtimeBaseDir.FullName);

				Logger.Log("Reading .ccn file...");
				CCNFileReader ccnReader = new CCNFileReader();
				ccnReader.LoadGame(settings.CcnPath);

				//Read MFA file
				Logger.Log("Reading .mfa file...");
				MFAFileReader mfaReader = new MFAFileReader();
				mfaReader.LoadGame(ccnReader.Data.editorFilename);

				ProjectConfig config = ProjectConfig.Load(ccnReader.Data.editorFilename, ccnReader.Data, mfaReader.Data);

				Logger.Log("Exporting...");
				Exporter exporter = new Exporter(ccnReader, mfaReader, config, runtimeBaseDir, outputDir);
				exporter.Export();

				Logger.Log("Extracting resources...");
				PakBuilder pakBuilder = new PakBuilder();
				pakBuilder.Build(ccnReader, mfaReader, outputDir);

				Logger.Log("Compiling project...");
				Compiler compiler = new Compiler();
				LaunchPath = compiler.Compile(settings.BuildType, outputDir, config.ExecutableName);

				Logger.Log("Export completed successfully!");
				return true;
			}
			catch (Exception ex)
			{
				Logger.Log($"Export failed: {ex.Message}", LogLevel.Error);
				Logger.Log(ex.StackTrace, LogLevel.Error);
				return false;
			}
		}
	}
}
