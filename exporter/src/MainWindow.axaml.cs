using System.Collections.Concurrent;
using System.Diagnostics;
using Avalonia.Controls;
using Avalonia.Controls.Documents;
using Avalonia.Media;
using Avalonia.Threading;
using CTFAK.Utils;

namespace NuclearRTExporter
{
	public partial class MainWindow : Window
	{
		private static readonly IBrush WarningBrush = new SolidColorBrush(Color.Parse("#FFCC00"));
		private static readonly IBrush ErrorBrush = new SolidColorBrush(Color.Parse("#FF5555"));

		private TextBlock? logTextBlock;
		private ScrollViewer? logScrollViewer;

		private bool exportSuccess = false;
		private string? launchPath;

		private static readonly string AppDataDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "NuclearRT");
		private static readonly string LogDir = Path.Combine(AppDataDir, "Logs");
		private readonly ExporterConfig config = ExporterConfig.Load();

		private CheckBox? launchAfterBuildCheckBox;

		private const int MaxLogLines = 2000;
		private readonly ConcurrentQueue<LogEntry> pendingLogs = new();
		private readonly Queue<LogEntry> logLines = new();
		private DispatcherTimer? logFlushTimer;

		private readonly record struct LogEntry(string Text, LogLevel Level);

		public MainWindow()
		{
			InitializeComponent();
			InitializeControls();

			Logger.OnLogged += (log, level) => Log(log, level);
			Closing += (_, _) => Compiler.KillRunningProcess();

			var exportSettings = Program.ParseArguments();

			Setup(exportSettings);
		}

		private void Setup(ExportSettings settings)
		{
			if (launchAfterBuildCheckBox != null)
				launchAfterBuildCheckBox.IsEnabled = settings != null && (settings.BuildType == BuildType.WindowsDebug || settings.BuildType == BuildType.WindowsRelease);

			if (settings == null)
			{
				Log("No args provided.");
				return;
			}

			Log($"CCN Path: {settings.CcnPath}");
			Log($"Output Path: {settings.OutputPath}");
			Log($"Build Type: {settings.BuildType}");

			// Start export automatically
			_ = Task.Run(async () =>
			{
				await Task.Delay(500); // Brief delay to ensure UI is ready
				await Dispatcher.UIThread.InvokeAsync(async () =>
							{
								await StartExport(settings);
							});

				if (exportSuccess)
				{
					bool launch = await Dispatcher.UIThread.InvokeAsync(() => launchAfterBuildCheckBox?.IsChecked == true);
					if (launch)
						LaunchGame();

					await Task.Delay(2000);
					Environment.Exit(0);
				}
			});
		}
		private void InitializeControls()
		{
			logTextBlock = this.FindControl<TextBlock>("LogTextBlock");
			logScrollViewer = this.FindControl<ScrollViewer>("LogScrollViewer");

			launchAfterBuildCheckBox = this.FindControl<CheckBox>("LaunchAfterBuildCheckBox");
			if (launchAfterBuildCheckBox != null)
			{
				launchAfterBuildCheckBox.IsChecked = config.LaunchAfterBuild;
				launchAfterBuildCheckBox.IsCheckedChanged += (_, _) =>
				{
					config.LaunchAfterBuild = launchAfterBuildCheckBox.IsChecked == true;
					config.Save();
				};
			}

			var openLogFolderButton = this.FindControl<Button>("OpenLogFolderButton");
			if (openLogFolderButton != null)
				openLogFolderButton.Click += (_, _) => OpenLogFolder();

			logFlushTimer = new DispatcherTimer(TimeSpan.FromMilliseconds(100), DispatcherPriority.Background, (_, _) => FlushLogs());
			logFlushTimer.Start();
		}

		private async Task StartExport(ExportSettings settings)
		{
			try
			{
				await Task.Run(() => RunExport(settings));
			}
			catch (Exception ex)
			{
				Log($"Error: {ex.Message}");
			}
		}

		private void RunExport(ExportSettings settings)
		{
			NuclearRTExporter exporter = new NuclearRTExporter(message => Log(message));
			exportSuccess = exporter.Run(settings);
			launchPath = exporter.LaunchPath;
		}

		private void LaunchGame()
		{
			if (launchPath == null)
				return;

			try
			{
				Log($"Launching {launchPath}");
				Process.Start(new ProcessStartInfo(launchPath) { WorkingDirectory = Path.GetDirectoryName(launchPath), UseShellExecute = true });
			}
			catch (Exception ex)
			{
				Log($"Failed to launch game: {ex.Message}", LogLevel.Error);
			}
		}

		private void OpenLogFolder()
		{
			try
			{
				Directory.CreateDirectory(LogDir);
				Process.Start(new ProcessStartInfo(LogDir) { UseShellExecute = true });
			}
			catch (Exception ex)
			{
				Log($"Failed to open log folder: {ex.Message}", LogLevel.Error);
			}
		}

		public void Log(string message, LogLevel level = LogLevel.Info)
		{
			pendingLogs.Enqueue(new LogEntry($"[{DateTime.Now:HH:mm:ss}] {message}", level));
		}

		private void FlushLogs()
		{
			if (pendingLogs.IsEmpty || logTextBlock == null || logScrollViewer == null)
				return;

			while (pendingLogs.TryDequeue(out var line))
			{
				logLines.Enqueue(line);
				if (logLines.Count > MaxLogLines)
					logLines.Dequeue();
			}

			bool wasAtBottom = Math.Abs(logScrollViewer.Offset.Y - logScrollViewer.ScrollBarMaximum.Y) < 1.0;

			var inlines = new InlineCollection();
			bool first = true;
			foreach (var line in logLines)
			{
				if (!first)
					inlines.Add(new Run("\n"));
				first = false;

				var run = new Run(line.Text);
				if (line.Level == LogLevel.Warning)
					run.Foreground = WarningBrush;
				else if (line.Level == LogLevel.Error)
					run.Foreground = ErrorBrush;
				inlines.Add(run);
			}

			logTextBlock.Inlines = inlines;

			if (wasAtBottom)
			{
				logScrollViewer.ScrollToEnd();
			}
		}
	}
}
